/*
 * BLIP PAD receiver — prints stick/pot/switch state and keeps a link LED lit
 * while packets arrive.
 *
 *  IO11  switch 1 (hold at boot to re-pair)
 *  IO47  status LED: on while the link is alive
 *  IO48  error LED
 *  IO10  battery sense (printed for the local pack)
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "blip.h"
#include "blip_pad.h"

#define PIN_SW1        11
#define PIN_LED_OK     47
#define PIN_LED_ERR    48
#define PAIR_WINDOW_MS 30000
#define LINK_TIMEOUT_US (300LL * 1000)
#define HEARTBEAT_US   (10LL * 1000 * 1000)

#if CONFIG_BLIP_LONG_RANGE
#define LR_STRING "on"
#else
#define LR_STRING "off"
#endif

static const char *TAG = "blip-rx";

static volatile int64_t s_last_rx_us;

static void gpio_setup(void)
{
    gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << PIN_LED_OK) | (1ULL << PIN_LED_ERR),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&outputs));

    gpio_config_t input = {
        .pin_bit_mask = 1ULL << PIN_SW1,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&input));

    gpio_set_level(PIN_LED_OK, 0);
    gpio_set_level(PIN_LED_ERR, 0);
}

static bool button_held_long(void)
{
    if (gpio_get_level(PIN_SW1) != 0) {
        return false;
    }
    const int64_t start = esp_timer_get_time();
    while (esp_timer_get_time() - start < 2500LL * 1000) {
        if (gpio_get_level(PIN_SW1) != 0) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
    return true;
}

static void on_rx(const blip_rx_t *rx, void *ctx)
{
    (void)ctx;

    if (rx->type == BLIP_MSG_EVENT && rx->len == sizeof(blip_pad_state_t)) {
        blip_pad_state_t st;
        memcpy(&st, rx->payload, sizeof(st));
        if (st.ver == BLIP_PAD_VERSION) {
            ESP_LOGI(TAG,
                     "PAD seq=%u rssi=%d lx=%d ly=%d rx=%d ry=%d p1=%d p2=%d "
                     "btn=0x%02x batt=%u.%02uV",
                     (unsigned)rx->seq, (int)rx->rssi,
                     st.axis[0], st.axis[1], st.axis[2],
                     st.axis[3], st.axis[4], st.axis[5],
                     st.buttons,
                     (unsigned)(st.vbat_mv / 1000),
                     (unsigned)((st.vbat_mv % 1000) / 10));
            s_last_rx_us = esp_timer_get_time();
            return;
        }
    }

    ESP_LOGI(TAG, "type=%u seq=%u rssi=%d len=%u",
             (unsigned)rx->type, (unsigned)rx->seq, (int)rx->rssi, (unsigned)rx->len);
}

void app_main(void)
{
    gpio_setup();

    ESP_ERROR_CHECK(blip_init("rx"));
    blip_set_rx_cb(on_rx, NULL);

    uint8_t peer[6];
    const bool force_pair = button_held_long();
    esp_err_t err = blip_peer_load(peer);

    if (force_pair && err == ESP_OK) {
        ESP_LOGW(TAG, "forgetting stored peer");
        blip_peer_clear();
        err = ESP_ERR_NOT_FOUND;
    }

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "pairing for %d s - hold switch 1 on the pad too",
                 PAIR_WINDOW_MS / 1000);
        gpio_set_level(PIN_LED_ERR, 1);
        err = blip_pair(PAIR_WINDOW_MS, peer);
        gpio_set_level(PIN_LED_ERR, 0);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "no peer - listening anyway");
        }
    }

    ESP_LOGI(TAG, "listening (ch %d, LR %s)", CONFIG_BLIP_CHANNEL, LR_STRING);

    int64_t last_beat = esp_timer_get_time();
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(20));

        gpio_set_level(PIN_LED_OK,
                       (esp_timer_get_time() - s_last_rx_us) < LINK_TIMEOUT_US);

        if (esp_timer_get_time() - last_beat > HEARTBEAT_US) {
            last_beat = esp_timer_get_time();
            ESP_LOGI(TAG, "alive rx=%u rssi=%d",
                     (unsigned)blip_rx_count(), (int)blip_last_rssi());
        }
    }
}
