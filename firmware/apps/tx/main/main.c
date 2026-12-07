/*
 * BLIP PAD transmitter — 2 sticks, 2 pots, 2 switches over ESP-NOW.
 *
 * Pin map: docs/pinout.md (ESP32-S3-WROOM-1U-N4R8)
 *  IO4-IO7   left X/Y, right X/Y (ADC1_CH3..CH6)
 *  IO8, IO9  pot 1, pot 2       (ADC1_CH7, CH8)
 *  IO10      battery sense      (ADC1_CH9)
 *  IO11-IO14 switch 1, switch 2, stick L, stick R
 *  IO21      analog rail enable (active low)
 *  IO47/48   LEDs
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "blip.h"
#include "blip_pad.h"

#define PIN_SW1         11
#define PIN_SW2         12
#define PIN_STICK_L_SW  13
#define PIN_STICK_R_SW  14
#define PIN_RAIL_EN     21
#define PIN_LED_OK      47
#define PIN_LED_ERR     48

#define SAMPLE_PERIOD_MS 20      /* 50 Hz while the sticks move */
#define IDLE_TICKS       10      /* 2 Hz stream when nothing moves */
#define DEADZONE         6
#define KEYFRAME_EVERY   50      /* ack'd frame roughly once per second */
#define PAIR_WINDOW_MS   20000
#define LONG_PRESS_MS    2500

static const char *TAG = "blip-pad";

/* ADC1 only: ADC2 is unavailable while Wi-Fi is running (and IO3 is a strap). */
static const adc_channel_t k_axis_ch[BLIP_PAD_AXES] = {
    ADC_CHANNEL_3,  /* IO4  left X  */
    ADC_CHANNEL_4,  /* IO5  left Y  */
    ADC_CHANNEL_5,  /* IO6  right X */
    ADC_CHANNEL_6,  /* IO7  right Y */
    ADC_CHANNEL_7,  /* IO8  pot 1   */
    ADC_CHANNEL_8,  /* IO9  pot 2   */
};
#define VBAT_CH ADC_CHANNEL_9   /* IO10 */

static const gpio_num_t k_buttons[4] = {
    PIN_SW1, PIN_SW2, PIN_STICK_L_SW, PIN_STICK_R_SW,
};

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t         s_cali;
static bool                      s_cali_ok;

/* ------------------------------------------------------------------------- */

static void gpio_setup(void)
{
    gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << PIN_LED_OK) | (1ULL << PIN_LED_ERR) |
                        (1ULL << PIN_RAIL_EN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&outputs));
    gpio_set_level(PIN_LED_OK, 0);
    gpio_set_level(PIN_LED_ERR, 0);
    gpio_set_level(PIN_RAIL_EN, 1);   /* pots unpowered until ADC is ready */

    gpio_config_t inputs = {
        .pin_bit_mask = (1ULL << PIN_SW1) | (1ULL << PIN_SW2) |
                        (1ULL << PIN_STICK_L_SW) | (1ULL << PIN_STICK_R_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&inputs));
}

static void blink(gpio_num_t pin, int times, int on_ms)
{
    for (int i = 0; i < times; i++) {
        gpio_set_level(pin, 1);
        vTaskDelay(pdMS_TO_TICKS(on_ms));
        gpio_set_level(pin, 0);
        vTaskDelay(pdMS_TO_TICKS(on_ms));
    }
}

static bool held_long(gpio_num_t pin)
{
    if (gpio_get_level(pin) != 0) {
        return false;
    }
    const int64_t start = esp_timer_get_time();
    while (esp_timer_get_time() - start < (int64_t)LONG_PRESS_MS * 1000) {
        if (gpio_get_level(pin) != 0) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
    return true;
}

static void adc_setup(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id  = ADC_UNIT_1,
        .clk_src  = ADC_RTC_CLK_SRC_DEFAULT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &s_adc));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten     = ADC_ATTEN_DB_12,      /* 0 - 2.9 V */
        .bitwidth  = ADC_BITWIDTH_DEFAULT,
    };
    for (int i = 0; i < BLIP_PAD_AXES; i++) {
        ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, k_axis_ch[i], &chan_cfg));
    }
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, VBAT_CH, &chan_cfg));

    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id  = ADC_UNIT_1,
        .chan     = VBAT_CH,
        .atten    = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    s_cali_ok = (adc_cali_create_scheme_curve_fitting(&cali_cfg, &s_cali) == ESP_OK);
}

static int adc_read_avg(adc_channel_t ch, int samples)
{
    int sum = 0;
    int n = 0;
    for (int i = 0; i < samples; i++) {
        int raw = 0;
        if (adc_oneshot_read(s_adc, ch, &raw) == ESP_OK) {
            sum += raw;
            n++;
        }
    }
    return n ? (sum / n) : 2048;
}

static int8_t axis_from_raw(int raw)
{
    int v = (raw - 2048) / 16;          /* 4096 counts -> -128..127 */
    if (v > 127) {
        v = 127;
    }
    if (v < -127) {
        v = -127;
    }
    if (v > -DEADZONE && v < DEADZONE) {
        v = 0;
    }
    return (int8_t)v;
}

/* 2S pack through a 1 M / 470 k divider: VBAT = Vadc x 3.128 */
static uint16_t vbat_mv(void)
{
    const int raw = adc_read_avg(VBAT_CH, 8);
    int mv = raw * 2900 / 4095;

    if (s_cali_ok) {
        int calibrated = 0;
        if (adc_cali_raw_to_voltage(s_cali, raw, &calibrated) == ESP_OK) {
            mv = calibrated;
        }
    }
    return (uint16_t)(mv * 3128 / 1000);
}

static uint8_t read_buttons(void)
{
    uint8_t buttons = 0;
    for (int i = 0; i < 4; i++) {
        if (gpio_get_level(k_buttons[i]) == 0) {
            buttons |= (uint8_t)(1u << i);
        }
    }
    return buttons;
}

/* ------------------------------------------------------------------------- */

void app_main(void)
{
    gpio_setup();

    const bool force_pair = held_long(PIN_SW1);

    ESP_ERROR_CHECK(blip_init("pad"));
    adc_setup();

    /* Rail on, then let the 1k/100nF filters and the wipers settle. */
    gpio_set_level(PIN_RAIL_EN, 0);
    vTaskDelay(pdMS_TO_TICKS(10));

    uint8_t peer[6];
    esp_err_t err = blip_peer_load(peer);

    if (force_pair && err == ESP_OK) {
        ESP_LOGW(TAG, "forgetting stored peer");
        blip_peer_clear();
        err = ESP_ERR_NOT_FOUND;
    }

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "pairing for %d s - hold switch 1 on the RX too",
                 PAIR_WINDOW_MS / 1000);
        blink(PIN_LED_ERR, 3, 60);
        err = blip_pair(PAIR_WINDOW_MS, peer);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "pairing failed - streaming anyway");
            gpio_set_level(PIN_LED_ERR, 1);
        }
    } else {
        blink(PIN_LED_OK, 3, 40);
    }

    blip_pad_state_t state;
    blip_pad_state_t prev;
    memset(&state, 0, sizeof(state));
    memset(&prev, 0, sizeof(prev));
    state.ver = BLIP_PAD_VERSION;

    uint32_t frame = 0;
    int idle = IDLE_TICKS;

    ESP_LOGI(TAG, "streaming: %d Hz active, %d Hz idle", 1000 / SAMPLE_PERIOD_MS,
             1000 / (SAMPLE_PERIOD_MS * IDLE_TICKS));

    for (;;) {
        for (int i = 0; i < BLIP_PAD_AXES; i++) {
            state.axis[i] = axis_from_raw(adc_read_avg(k_axis_ch[i], 4));
        }
        state.buttons = read_buttons();
        if ((frame % 10) == 0) {
            state.vbat_mv = vbat_mv();
        }

        const bool moved = (state.buttons != prev.buttons) ||
                           (memcmp(state.axis, prev.axis, sizeof(state.axis)) != 0);
        if (moved) {
            idle = 0;
        } else if (idle < IDLE_TICKS) {
            idle++;
        }

        if (moved || idle >= IDLE_TICKS) {
            const bool keyframe = (frame % KEYFRAME_EVERY) == 0;
            const esp_err_t tx = blip_send_peer(BLIP_MSG_EVENT, &state,
                                                sizeof(state), keyframe);
            if (keyframe) {
                if (tx == ESP_OK) {
                    gpio_set_level(PIN_LED_ERR, 0);
                    gpio_set_level(PIN_LED_OK, 1);
                    vTaskDelay(pdMS_TO_TICKS(30));
                    gpio_set_level(PIN_LED_OK, 0);
                } else {
                    gpio_set_level(PIN_LED_ERR, 1);
                    vTaskDelay(pdMS_TO_TICKS(100));
                    gpio_set_level(PIN_LED_ERR, 0);
                }
            }
            prev = state;
            frame++;
            idle = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}
