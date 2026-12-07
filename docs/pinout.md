# Pin map

One board, one pin map, both roles. Firmware decides what each pin does.

## Connector / module pins used

| Signal | GPIO | Dir | Board connection | Notes |
|---|---|---|---|---|
| Button | **IO3** | in | push-button to GND, 100 kΩ pull-up to 3V3 | RTC GPIO: wakes TX from deep sleep (level low) |
| LED status (green) | **IO10** | out | LED + 470 Ω to GND, active high | "packet delivered" / heartbeat |
| LED error (red) | **IO6** | out | LED + 470 Ω to GND, active high | "no peer" / "send failed" |
| Battery sense | **IO0** | ADC1_CH0 | 1 MΩ / 1 MΩ divider from BAT+ | optional, `ADC_ATTEN_DB_11`, 2.1 V at 4.2 V |
| I²C SDA | **IO4** | od | test pad; 4.7 kΩ pull-up (DNP) | spare for a sensor/OLED |
| I²C SCL | **IO5** | od | test pad; 4.7 kΩ pull-up (DNP) | spare |
| Spare | **IO7** | — | test pad | buzzer / relay driver later |
| UART0 TX | **IO21** | out | test pad TP_TX | 115200 8N1, mirror of console |
| UART0 RX | **IO20** | in | test pad TP_RX | 115200 8N1 |
| USB D− | **IO18** | — | USB-C D− via USBLC6 | native USB-Serial-JTAG |
| USB D+ | **IO19** | — | USB-C D+ via USBLC6 | native USB-Serial-JTAG |
| BOOT | **IO9** | in | push-button to GND | strapping: low at reset = download mode |
| Reset | **EN** | in | push-button to GND, 10 kΩ to 3V3, 1 µF to GND | power-on reset |
| Strap — do not load | **IO2** | — | test pad only | must be HIGH at boot |
| Strap — do not load | **IO8** | — | test pad only | must be HIGH at boot |
| 3V3 | — | pwr | TP_3V3 | 3.3 V rail |
| GND | — | pwr | TP_GND | ground |

## Pins deliberately left alone

- **IO2, IO8** are ESP32-C3 strapping pins that must be high at reset. No LEDs, no
  buttons, no capacitor to ground — only a test pad. This is why the LEDs are on IO6
  and IO10 rather than the "obvious" IO2.
- **IO9** is the boot-mode strap; the BOOT button only ever pulls it to GND.
- **IO18/IO19** are the USB pins. Do not use them for anything else if you want the
  native USB console.

## Test pads

| Pad | Signal | Why |
|---|---|---|
| TP_3V3 | +3V3 | power the board from a bench supply, measure rail |
| TP_GND | GND | scope ground |
| TP_TX / TP_RX | IO21 / IO20 | UART log if USB is busy or broken |
| TP_IO2 / TP_IO8 | IO2 / IO8 | verify straps are high at boot |
| TP_ADC | IO0 | battery voltage, sanity-check the divider |
| TP_IO7 | IO7 | spare |

## LED truth table (both roles)

| Pattern | Meaning |
|---|---|
| Green ×3, short | TX: packet sent and ACK'd |
| Red ×5, long | TX: no ACK after 4 attempts (RX off / out of range) |
| Red ×8, long | TX: no peer stored (pairing failed) |
| Red ×2 at boot | pairing window open |
| Green 120 ms | RX: valid EVENT received |
| — | RX: heartbeat is logged every 10 s (no LED) |

## ESP-NOW channel

All boards must use the same Wi-Fi channel. Default **1**; change
`CONFIG_BLIP_CHANNEL` in menuconfig. The channel is not discovered automatically —
if the LEDs say "no ACK", check the channel first.
