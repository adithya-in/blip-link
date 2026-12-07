/*
 * Payload shared by the BLIP PAD transmitter and receiver.
 * This is application data, not link-layer data — `blip` only moves bytes.
 */

#pragma once

#include <stdint.h>

#define BLIP_PAD_VERSION 1
#define BLIP_PAD_AXES    6

/* Button bit positions in blip_pad_state_t.buttons */
#define BLIP_PAD_BTN_SW1        (1u << 0)
#define BLIP_PAD_BTN_SW2        (1u << 1)
#define BLIP_PAD_BTN_STICK_L    (1u << 2)
#define BLIP_PAD_BTN_STICK_R    (1u << 3)

/*
 * 10 bytes on the wire.
 * axis order: left X, left Y, right X, right Y, pot 1, pot 2
 * axis values: -127..127, 0 at centre
 */
typedef struct __attribute__((packed)) {
    uint8_t  ver;                       /* BLIP_PAD_VERSION */
    int8_t   axis[BLIP_PAD_AXES];
    uint8_t  buttons;                   /* BLIP_PAD_BTN_* */
    uint16_t vbat_mv;                   /* pack voltage, millivolts */
} blip_pad_state_t;
