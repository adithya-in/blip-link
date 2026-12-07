#include "blip.h"

#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_now.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "blip";

#define NVS_NAMESPACE      "blip"
#define NVS_PEER_KEY       "peer"

#define BIT_ACK            (1u << 0)
#define BIT_PAIRED         (1u << 1)

#define REPLY_QUEUE_DEPTH  8
#define REPLY_TASK_STACK   4096
#define TX_LOCK_TIMEOUT_MS 1000

#if CONFIG_BLIP_LONG_RANGE
#define BLIP_LR_STR ", LR"
#else
#define BLIP_LR_STR ""
#endif

typedef struct {
    uint8_t  mac[6];
    uint8_t  type;
    uint32_t seq;
    uint8_t  len;
    uint8_t  payload[BLIP_NODE_ID_LEN];
} blip_reply_t;

static const uint8_t BCAST[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static bool               s_ready;
static bool               s_nvs_ready;
static uint8_t            s_self[6];
static uint8_t            s_peer[6];
static bool               s_have_peer;

static SemaphoreHandle_t  s_tx_lock;    /* serialises esp_now_send() */
static SemaphoreHandle_t  s_txn_lock;   /* serialises send+ack transactions */
static EventGroupHandle_t s_ev;
static QueueHandle_t      s_replies;

static blip_rx_cb_t       s_rx_cb;
static void              *s_rx_ctx;

static volatile int8_t    s_rssi;
static volatile uint32_t  s_seq;
static volatile uint32_t  s_tx_count;
static volatile uint32_t  s_rx_count;
static volatile uint32_t  s_ack_seq;

static uint32_t           s_last_seq;
static uint8_t            s_last_src[6];
static bool               s_last_valid;

static volatile bool      s_pairing;
static volatile int64_t   s_pair_deadline_us;

/* ------------------------------------------------------------------------- */
/* helpers                                                                   */

static inline void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
    p[2] = (uint8_t)((v >> 16) & 0xff);
    p[3] = (uint8_t)((v >> 24) & 0xff);
}

static inline uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t crc16_update(uint16_t crc, const uint8_t *data, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 0x8000u) ? (uint16_t)((uint16_t)(crc << 1) ^ 0x1021u)
                                  : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static bool mac_is_broadcast(const uint8_t mac[6])
{
    return memcmp(mac, BCAST, sizeof(BCAST)) == 0;
}

static bool pairing_window_open(void)
{
    return s_pairing && (esp_timer_get_time() < s_pair_deadline_us);
}

/* ------------------------------------------------------------------------- */
/* NVS                                                                       */

static esp_err_t nvs_ensure(void)
{
    if (s_nvs_ready) {
        return ESP_OK;
    }
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err == ESP_OK) {
        s_nvs_ready = true;
    }
    return err;
}

esp_err_t blip_peer_save(const uint8_t mac[6])
{
    if (mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t err = nvs_ensure();
    if (err != ESP_OK) {
        return err;
    }

    nvs_handle_t handle;
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_set_blob(handle, NVS_PEER_KEY, mac, 6);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    if (err == ESP_OK) {
        memcpy(s_peer, mac, 6);
        s_have_peer = true;
    } else {
        ESP_LOGE(TAG, "peer save failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t blip_peer_load(uint8_t mac[6])
{
    if (mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t err = nvs_ensure();
    if (err != ESP_OK) {
        return err;
    }

    nvs_handle_t handle;
    err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return err;
    }
    size_t len = 6;
    uint8_t tmp[6];
    err = nvs_get_blob(handle, NVS_PEER_KEY, tmp, &len);
    nvs_close(handle);

    if (err == ESP_OK && len == 6) {
        memcpy(s_peer, tmp, 6);
        memcpy(mac, tmp, 6);
        s_have_peer = true;
    }
    return err;
}

esp_err_t blip_peer_clear(void)
{
    esp_err_t err = nvs_ensure();
    if (err != ESP_OK) {
        return err;
    }
    nvs_handle_t handle;
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_erase_key(handle, NVS_PEER_KEY);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    if (err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND) {
        s_have_peer = false;
        memset(s_peer, 0, sizeof(s_peer));
        err = ESP_OK;
    }
    return err;
}

bool blip_peer_present(void)
{
    return s_have_peer;
}

/* ------------------------------------------------------------------------- */
/* transmit                                                                  */

static bool add_peer(const uint8_t mac[6])
{
    esp_now_peer_info_t info;
    memset(&info, 0, sizeof(info));
    memcpy(info.peer_addr, mac, 6);
    info.channel = 0;              /* follow the current channel */
    info.ifidx = WIFI_IF_STA;
    info.encrypt = false;

    esp_err_t err = esp_now_add_peer(&info);
    if (err == ESP_OK || err == ESP_ERR_ESPNOW_EXIST) {
        return true;
    }
    ESP_LOGW(TAG, "add_peer failed: %s", esp_err_to_name(err));
    return false;
}

static esp_err_t send_frame(const uint8_t mac[6], uint8_t type, uint8_t flags,
                            uint32_t seq, const void *payload, uint8_t len)
{
    if (mac == NULL || len > BLIP_MAX_PAYLOAD) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t frame[BLIP_HEADER_LEN + BLIP_MAX_PAYLOAD];
    frame[0] = 'B';
    frame[1] = 'L';
    frame[2] = BLIP_VERSION;
    frame[3] = type;
    put_u32(&frame[4], seq);
    put_u32(&frame[8], (uint32_t)(esp_timer_get_time() / 1000));
    frame[12] = flags;
    frame[13] = len;

    uint16_t crc = crc16_update(0xffff, frame, 14);
    if (len > 0) {
        memcpy(&frame[BLIP_HEADER_LEN], payload, len);
        crc = crc16_update(crc, (const uint8_t *)payload, len);
    }
    frame[14] = (uint8_t)(crc & 0xff);
    frame[15] = (uint8_t)((crc >> 8) & 0xff);

    if (!add_peer(mac)) {
        return ESP_FAIL;
    }
    if (xSemaphoreTake(s_tx_lock, pdMS_TO_TICKS(TX_LOCK_TIMEOUT_MS)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    esp_err_t err = esp_now_send(mac, frame, (size_t)BLIP_HEADER_LEN + len);
    xSemaphoreGive(s_tx_lock);

    if (err == ESP_OK) {
        s_tx_count++;
    } else {
        ESP_LOGW(TAG, "send failed: %s", esp_err_to_name(err));
    }
    return err;
}

/* ------------------------------------------------------------------------- */
/* receive                                                                   */

static void on_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    if (info == NULL || data == NULL || len < BLIP_HEADER_LEN) {
        return;
    }
    if (data[0] != 'B' || data[1] != 'L' || data[2] != BLIP_VERSION) {
        return;
    }

    const uint8_t plen = data[13];
    if (plen > BLIP_MAX_PAYLOAD || (int)BLIP_HEADER_LEN + plen != len) {
        return;
    }

    uint16_t crc = crc16_update(0xffff, data, 14);
    crc = crc16_update(crc, data + BLIP_HEADER_LEN, plen);
    const uint16_t rx_crc = (uint16_t)(data[14] | ((uint16_t)data[15] << 8));
    if (crc != rx_crc) {
        ESP_LOGD(TAG, "crc mismatch");
        return;
    }

    const uint8_t  type  = data[3];
    const uint8_t  flags = data[12];
    const uint32_t seq   = get_u32(&data[4]);
    const int8_t   rssi  = info->rx_ctrl ? (int8_t)info->rx_ctrl->rssi : 0;

    s_rx_count++;
    s_rssi = rssi;

    if (type == BLIP_MSG_ACK) {
        if (seq == s_ack_seq) {
            xEventGroupSetBits(s_ev, BIT_ACK);
        }
        return;
    }

    if (type == BLIP_MSG_PAIR_REQ || type == BLIP_MSG_PAIR_ACK) {
        if (!pairing_window_open()) {
            return;
        }
        if (!s_have_peer || memcmp(s_peer, info->src_addr, 6) != 0) {
            /* Persisting from the Wi-Fi task is acceptable here: pairing is rare
             * and happens before any traffic flows. */
            blip_peer_save(info->src_addr);
        }
        xEventGroupSetBits(s_ev, BIT_PAIRED);

        if (type == BLIP_MSG_PAIR_REQ) {
            blip_reply_t reply;
            memset(&reply, 0, sizeof(reply));
            memcpy(reply.mac, info->src_addr, 6);
            reply.type = BLIP_MSG_PAIR_ACK;
            reply.seq = seq;
            reply.len = BLIP_NODE_ID_LEN;
            memcpy(reply.payload, s_self, BLIP_NODE_ID_LEN);
            xQueueSend(s_replies, &reply, 0);
        }
        return;
    }

    /* Dedupe on (src, seq) so retries are acked but delivered once. */
    const bool dup = s_last_valid && s_last_seq == seq &&
                     memcmp(s_last_src, info->src_addr, 6) == 0;
    if (!dup) {
        s_last_valid = true;
        s_last_seq = seq;
        memcpy(s_last_src, info->src_addr, 6);
    }

    if (flags & BLIP_FLAG_ACK_REQ) {
        blip_reply_t reply;
        memset(&reply, 0, sizeof(reply));
        memcpy(reply.mac, info->src_addr, 6);
        reply.type = BLIP_MSG_ACK;
        reply.seq = seq;
        reply.len = 0;
        xQueueSend(s_replies, &reply, 0);
    }

    if (dup || s_rx_cb == NULL) {
        return;
    }

    blip_rx_t rx;
    memset(&rx, 0, sizeof(rx));
    memcpy(rx.src, info->src_addr, 6);
    rx.type = type;
    rx.retry = (flags & BLIP_FLAG_RETRY) != 0;
    rx.rssi = rssi;
    rx.seq = seq;
    rx.uptime_ms = get_u32(&data[8]);
    rx.len = plen;
    rx.payload = &data[BLIP_HEADER_LEN];
    s_rx_cb(&rx, s_rx_ctx);
}

static void reply_task(void *arg)
{
    (void)arg;
    blip_reply_t reply;
    for (;;) {
        if (xQueueReceive(s_replies, &reply, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        esp_err_t err = send_frame(reply.mac, reply.type, 0, reply.seq,
                                   reply.len ? reply.payload : NULL, reply.len);
        if (err != ESP_OK) {
            ESP_LOGD(TAG, "reply failed: %s", esp_err_to_name(err));
        }
        vTaskDelay(1);
    }
}

/* ------------------------------------------------------------------------- */
/* public API                                                                */

esp_err_t blip_init(const char *node_name)
{
    if (s_ready) {
        return ESP_OK;
    }

    s_tx_lock  = xSemaphoreCreateMutex();
    s_txn_lock = xSemaphoreCreateMutex();
    s_ev       = xEventGroupCreate();
    s_replies  = xQueueCreate(REPLY_QUEUE_DEPTH, sizeof(blip_reply_t));
    if (s_tx_lock == NULL || s_txn_lock == NULL || s_ev == NULL || s_replies == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = nvs_ensure();
    if (err != ESP_OK) {
        return err;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    if (esp_netif_create_default_wifi_sta() == NULL) {
        return ESP_FAIL;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&cfg);
    if (err != ESP_OK) {
        return err;
    }
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

#if CONFIG_BLIP_LONG_RANGE
    ESP_ERROR_CHECK(esp_wifi_set_protocol(WIFI_IF_STA,
        WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR));
#endif
    ESP_ERROR_CHECK(esp_wifi_set_channel(CONFIG_BLIP_CHANNEL, WIFI_SECOND_CHAN_NONE));

    err = esp_now_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_init failed: %s", esp_err_to_name(err));
        return err;
    }
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_recv));
    if (!add_peer(BCAST)) {
        return ESP_FAIL;
    }

    esp_read_mac(s_self, ESP_MAC_WIFI_STA);

    if (xTaskCreate(reply_task, "blip_reply", REPLY_TASK_STACK, NULL, 6, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }

    uint8_t stored[6];
    s_have_peer = (blip_peer_load(stored) == ESP_OK);

    s_ready = true;
    ESP_LOGI(TAG, "BLIP %s up, ch %d, mac " MACSTR "%s%s",
             node_name ? node_name : "node", CONFIG_BLIP_CHANNEL, MAC2STR(s_self),
             BLIP_LR_STR, s_have_peer ? ", peer stored" : "");
    return ESP_OK;
}

esp_err_t blip_set_channel(uint8_t channel)
{
    if (channel < 1 || channel > 13) {
        return ESP_ERR_INVALID_ARG;
    }
    return esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

esp_err_t blip_send(const uint8_t mac[6], uint8_t type, const void *payload,
                    uint8_t len, bool want_ack)
{
    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (mac == NULL || len > BLIP_MAX_PAYLOAD) {
        return ESP_ERR_INVALID_ARG;
    }

    const bool use_ack = want_ack && !mac_is_broadcast(mac);
    const int attempts = use_ack ? (1 + CONFIG_BLIP_TX_RETRIES) : 1;
    const uint32_t seq = ++s_seq;

    if (xSemaphoreTake(s_txn_lock, pdMS_TO_TICKS(TX_LOCK_TIMEOUT_MS)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }

    esp_err_t result = ESP_FAIL;
    for (int attempt = 0; attempt < attempts; attempt++) {
        uint8_t flags = use_ack ? BLIP_FLAG_ACK_REQ : 0;
        if (attempt > 0) {
            flags |= BLIP_FLAG_RETRY;
        }
        s_ack_seq = seq;
        xEventGroupClearBits(s_ev, BIT_ACK);

        esp_err_t err = send_frame(mac, type, flags, seq, payload, len);
        if (err != ESP_OK) {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
        if (!use_ack) {
            result = ESP_OK;
            break;
        }

        EventBits_t bits = xEventGroupWaitBits(s_ev, BIT_ACK, pdTRUE, pdFALSE,
                                               pdMS_TO_TICKS(CONFIG_BLIP_ACK_TIMEOUT_MS));
        if (bits & BIT_ACK) {
            result = ESP_OK;
            break;
        }
        ESP_LOGD(TAG, "no ack, attempt %d/%d", attempt + 1, attempts);
    }

    xSemaphoreGive(s_txn_lock);
    return result;
}

esp_err_t blip_send_peer(uint8_t type, const void *payload, uint8_t len, bool want_ack)
{
    if (!s_have_peer) {
        return ESP_ERR_INVALID_STATE;
    }
    return blip_send(s_peer, type, payload, len, want_ack);
}

esp_err_t blip_pair(uint32_t window_ms, uint8_t out_mac[6])
{
    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (out_mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_have_peer) {
        memcpy(out_mac, s_peer, 6);
        return ESP_OK;
    }

    const int64_t deadline = esp_timer_get_time() + (int64_t)window_ms * 1000;
    s_pair_deadline_us = deadline;
    s_pairing = true;
    xEventGroupClearBits(s_ev, BIT_PAIRED);

    ESP_LOGW(TAG, "pairing window open for %u ms", (unsigned)window_ms);

    esp_err_t result = ESP_ERR_TIMEOUT;
    uint32_t pair_seq = 0;
    while (esp_timer_get_time() < deadline) {
        send_frame(BCAST, BLIP_MSG_PAIR_REQ, 0, ++pair_seq, s_self, BLIP_NODE_ID_LEN);

        EventBits_t bits = xEventGroupWaitBits(s_ev, BIT_PAIRED, pdTRUE, pdFALSE,
                                               pdMS_TO_TICKS(350));
        if (bits & BIT_PAIRED) {
            memcpy(out_mac, s_peer, 6);
            result = ESP_OK;
            break;
        }
    }

    s_pairing = false;
    if (result == ESP_OK) {
        ESP_LOGI(TAG, "paired with " MACSTR, MAC2STR(out_mac));
    } else {
        ESP_LOGE(TAG, "pairing timed out");
    }
    return result;
}

void blip_set_rx_cb(blip_rx_cb_t cb, void *ctx)
{
    s_rx_cb = cb;
    s_rx_ctx = ctx;
}

int8_t blip_last_rssi(void)
{
    return s_rssi;
}

uint32_t blip_tx_count(void)
{
    return s_tx_count;
}

uint32_t blip_rx_count(void)
{
    return s_rx_count;
}

void blip_self_mac(uint8_t mac[6])
{
    if (mac != NULL) {
        memcpy(mac, s_self, 6);
    }
}
