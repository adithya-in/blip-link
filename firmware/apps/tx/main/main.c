/*
 * BLIP TX — press a button, send one acknowledged event, go back to sleep.
 *
 * Pin map: docs/pinout.md
 *  IO3  button to GND (100k pull-up), RTC GPIO, deep-sleep wake source
 *  IO10 green LED (status), IO6 red LED (error)
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "blip.h"

#define PIN_BTN      3
#define PIN_LED_OK   10
#define PIN_LED_ERR  6

/* Set to 0 for bench testing: the board idles instead of sleeping. */
#define TX_DEEP_SLEEP   1
#define PAIR_WINDOW_MS  20000
#define LONG_PRESS_MS   2500

static const char *TAG = "blip-tx";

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

static bool button_down(void)
{
    return gpio_get_level(PIN_BTN) == 0;
}

/* True if the button is still held after LONG_PRESS_MS. Returns early when
 * released, so a normal tap costs only a few milliseconds. */
static bool button_held_long(void)
{
    if (!button_down()) {
        return false;
    }
    const int64_t start = esp_timer_get_time();
    while (esp_timer_get_time() - start < (int64_t)LONG_PRESS_MS * 1000) {
        if (!button_down()) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
    return true;
}

static void blink(int pin, int times, int on_ms)
{
    for (int i = 0; i < times; i++) {
        gpio_set_level(pin, 1);
        vTaskDelay(pdMS_TO_TICKS(on_ms));
        gpio_set_level(pin, 0);
        vTaskDelay(pdMS_TO_TICKS(on_ms));
    }
}

void app_main(void)
{
    gpio_setup();

    const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    const bool was_woken_by_button = (cause == ESP_SLEEP_WAKEUP_GPIO);

    /* Only a cold boot needs long-press detection; a wake is already a press. */
    const bool force_pair = !was_woken_by_button && button_held_long();

    ESP_LOGI(TAG, "boot (cause %d%s)", (int)cause, force_pair ? ", force pair" : "");

    ESP_ERROR_CHECK(blip_init("tx"));

    uint8_t peer[6];
    esp_err_t err = blip_peer_load(peer);

    if (force_pair && err == ESP_OK) {
        ESP_LOGW(TAG, "forgetting stored peer");
        blip_peer_clear();
        err = ESP_ERR_NOT_FOUND;
    }

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "pairing for %d s - hold the button on the RX board too",
                 PAIR_WINDOW_MS / 1000);
        blink(PIN_LED_ERR, 2, 60);
        err = blip_pair(PAIR_WINDOW_MS, peer);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "pairing failed - no event sent");
            blink(PIN_LED_ERR, 8, 80);
            goto idle;
        }
    }

    const char *event = was_woken_by_button ? "press" : "boot";
    err = blip_send(peer, BLIP_MSG_EVENT, event, (uint8_t)strlen(event), true);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "sent '%s' (acked)", event);
        blink(PIN_LED_OK, 3, 40);
    } else {
        ESP_LOGE(TAG, "send failed: %s", esp_err_to_name(err));
        blink(PIN_LED_ERR, 5, 80);
    }

idle:
#if TX_DEEP_SLEEP
    /* Everything is down; wait for the button to pull IO3 low again. */
    ESP_ERROR_CHECK(esp_wifi_stop());
    ESP_ERROR_CHECK(esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_BTN,
                                                     ESP_GPIO_WAKEUP_GPIO_LOW));
    ESP_LOGI(TAG, "sleeping");
    vTaskDelay(pdMS_TO_TICKS(20));   /* let the log flush */
    esp_deep_sleep_start();
#else
    ESP_LOGW(TAG, "TX_DEEP_SLEEP is 0 - idling instead of sleeping");
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#endif
}
