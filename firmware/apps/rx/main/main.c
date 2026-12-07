/*
 * BLIP RX — listen forever, blink on an event, log RSSI for range testing.
 *
 * Pin map: docs/pinout.md
 *  IO3  button to GND (100k pull-up), hold at boot to re-pair
 *  IO10 green LED (event), IO6 red LED (no peer)
 *
 * Log format consumed by tools/range_plot.py:
 *   I (8123) blip-rx: EVENT seq=17 rssi=-58 len=5 payload="press"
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

#define PIN_BTN        3
#define PIN_LED_OK     10
#define PIN_LED_ERR    6
#define PAIR_WINDOW_MS 30000
#define HEARTBEAT_US   (10LL * 1000 * 1000)

#if CONFIG_BLIP_LONG_RANGE
#define LR_STRING "on"
#else
#define LR_STRING "off"
#endif

static const char *TAG = "blip-rx";

static volatile bool s_blink;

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
        .pin_bit_mask = 1ULL << PIN_BTN,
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
    if (gpio_get_level(PIN_BTN) != 0) {
        return false;
    }
    const int64_t start = esp_timer_get_time();
    while (esp_timer_get_time() - start < 2500LL * 1000) {
        if (gpio_get_level(PIN_BTN) != 0) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
    return true;
}

static void on_rx(const blip_rx_t *rx, void *ctx)
{
    (void)ctx;

    if (rx->type == BLIP_MSG_EVENT) {
        char text[BLIP_MAX_PAYLOAD + 1];
        const uint8_t n = (rx->len <= BLIP_MAX_PAYLOAD) ? rx->len : BLIP_MAX_PAYLOAD;
        memcpy(text, rx->payload, n);
        text[n] = '\0';
        ESP_LOGI(TAG, "EVENT seq=%u rssi=%d len=%u payload=\"%s\"",
                 (unsigned)rx->seq, (int)rx->rssi, (unsigned)rx->len, text);
        s_blink = true;
    } else {
        ESP_LOGI(TAG, "type=%u seq=%u rssi=%d len=%u",
                 (unsigned)rx->type, (unsigned)rx->seq, (int)rx->rssi, (unsigned)rx->len);
    }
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
        ESP_LOGW(TAG, "pairing for %d s - hold the button on the TX board too",
                 PAIR_WINDOW_MS / 1000);
        gpio_set_level(PIN_LED_ERR, 1);
        err = blip_pair(PAIR_WINDOW_MS, peer);
        gpio_set_level(PIN_LED_ERR, 0);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "no peer - waiting for events anyway");
            gpio_set_level(PIN_LED_ERR, 1);
        }
    }

    ESP_LOGI(TAG, "listening (ch %d, LR %s)", CONFIG_BLIP_CHANNEL, LR_STRING);

    int64_t last_beat = esp_timer_get_time();
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10));

        if (s_blink) {
            s_blink = false;
            gpio_set_level(PIN_LED_OK, 1);
            vTaskDelay(pdMS_TO_TICKS(80));
            gpio_set_level(PIN_LED_OK, 0);
        }

        if (esp_timer_get_time() - last_beat > HEARTBEAT_US) {
            last_beat = esp_timer_get_time();
            ESP_LOGI(TAG, "alive tx=%u rx=%u rssi=%d",
                     (unsigned)blip_tx_count(), (unsigned)blip_rx_count(),
                     (int)blip_last_rssi());
        }
    }
}
