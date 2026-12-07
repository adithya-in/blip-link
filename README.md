<p align="center">
  <img src="docs/img/banner.svg" alt="BLIP — a whisper of a radio link" width="720">
</p>

<p align="center">
  <a href="https://github.com/adithya-in/blip-link/actions/workflows/ci.yml"><img src="https://github.com/adithya-in/blip-link/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/firmware-ESP--IDF%205.2-blue" alt="ESP-IDF 5.2">
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-red" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT">
</p>

**BLIP PAD** is a wireless controller board: two sticks, two pots, two switches, and an
ESP32-S3 talking to a receiver over ESP-NOW — no router, no pairing app, no host.
Stick state streams at 50 Hz; a keyframe is acknowledged once a second so the pad knows
the link is alive.

Two antenna variants, one PCB. Same firmware both ends.

| Variant | Module | Antenna | Typical open-field range | Use it when |
|---|---|---|---|---|
| **BLIP·I** | `ESP32-S3-WROOM-1-N4R8` | on-board PCB antenna | 150–300 m | cheapest, plastic enclosure |
| **BLIP·E** | `ESP32-S3-WROOM-1U-N4R8` | U.FL → SMA whip (2 dBi) | 400 m – 1 km | metal enclosure, long range |

Same 40 pads + EPAD, so the `-1U` drops onto the `-1` land pattern (only 6.3 mm shorter).
One Gerber set, two BOMs.

---

## What it does

```
  ┌──────────────────────────────┐                    ┌──────────────────┐
  │  BLIP PAD (TX)               │   ESP-NOW 2.4 GHz  │  BLIP RX         │
  │  IO4-IO7  4 stick axes       │  ────────────────▶ │  decode, log     │
  │  IO8-IO9  2 pots             │  10-byte state     │  link LED        │
  │  IO11-14  2 switches + 2 SW  │  50 Hz + 1 Hz ACK  │                  │
  └──────────────────────────────┘                    └──────────────────┘
```

- **6 analog inputs on ADC1.** IO4–IO7 (sticks), IO8–IO9 (pots), IO10 (2S battery).
  ADC2 is skipped because it does not work while Wi-Fi is on.
- **Pins chosen by position**, not just function: pads 4–7 are four consecutive pads on
  the module's left edge, pads 19–25 one continuous run on the bottom edge. Cleaner
  escapes, shorter analog runs, fewer vias.
- **Gated pot rail.** A P-FET keeps `3V3_A` off at boot — the S3 requires ADC pins to be
  ≤1.4 V or ≥2.0 V for the first 5 ms, and a centred stick is 1.65 V. It also removes
  2 mA of idle draw.
- **2S LiPo + buck.** 6.0–8.4 V into a TPS562201 synchronous buck, 3.3 V at 2 A.
  USB 5 V is diode-OR'd in so the board runs on the bench with no pack.

## Pin map at a glance

Module **pad numbers** are the castellation numbers (1–40 + EPAD), **not** GPIO numbers.
On the WROOM the pads run 1→14 down the left edge, 15→27 across the bottom, 28→40 up the
right edge. Design from the pad number; firmware uses the GPIO number.

| Function | GPIO | Pad | ADC | Connector |
|---|---|---|---|---|
| Left stick X / Y | IO4 / IO5 | 4 / 5 | ADC1_CH3 / CH4 | J4-3 / J4-4 |
| Right stick X / Y | IO6 / IO7 | 6 / 7 | ADC1_CH5 / CH6 | J5-3 / J5-4 |
| Pot 1 / Pot 2 | IO8 / IO9 | 12 / 17 | ADC1_CH7 / CH8 | J6-2 / J7-2 |
| Battery sense (2S) | IO10 | 18 | ADC1_CH9 | R12 / R13 |
| Switch 1 / Switch 2 | IO11 / IO12 | 19 / 20 | — | J8 / J9 |
| Stick L / R button | IO13 / IO14 | 21 / 22 | — | J4-5 / J5-5 |
| Analog rail enable | IO21 | 23 | — | Q1 gate |
| Status / error LED | IO47 / IO48 | 24 / 25 | — | — |
| USB D− / D+ | IO19 / IO20 | 13 / 14 | — | J1 |
| UART TX / RX | IO43 / IO44 | 37 / 36 | — | TP3 / TP4 |
| BOOT / RESET | IO0 / EN | 27 / 3 | — | SW2 / SW1 |

Pads 4–7 (four consecutive left-edge pads) carry the sticks, 19–25 (one run across the
bottom) carries the switches, rail enable and LEDs, and 13/14 sit next to the USB-C — so
every bus is a straight fan-out with no crossing.

**Reserved:** IO3, IO45, IO46 are strapping pins; IO26–IO32 are the flash bus; IO33–IO37
belong to the octal PSRAM. **ADC2 (IO11–IO20) is unusable while Wi-Fi is on**, so every
analog input lives on ADC1.

## Specs

| | |
|---|---|
| MCU | ESP32-S3, dual LX7 @240 MHz, 4 MB flash, 8 MB octal PSRAM |
| Radio | ESP-NOW v2, 802.11 LR PHY, ~500 B/s stream |
| Inputs | 2 × analog stick (4 axes), 2 × pot, 2 × switch, 2 × stick buttons |
| ADC | 12-bit, 0–2.9 V range, 4× averaging per sample |
| Power | 2S LiPo 6.0–8.4 V → 3.3 V 2 A buck; external balance charger |
| Current | ≈ 150 mA average streaming, ≈ 2 mA extra when the pot rail is on |
| Board | 38 × 55 mm, 2-layer, 1.6 mm, 4 × M2 |
| BOM | ≈ ₹900–1,100 per board at qty 5–10, sticks excluded |

Pin map: [`docs/pinout.md`](docs/pinout.md) · connections:
[`hardware/netlist.md`](hardware/netlist.md) · BOM: [`hardware/`](hardware/)

## Quick start

```bash
git clone https://github.com/adithya-in/blip-link
cd blip-link/firmware/apps/tx
idf.py set-target esp32s3 && idf.py build flash monitor
```

Flash `apps/rx` onto the receiver board. Then:

1. Power both, hold **switch 1** on both for ~2.5 s at boot → they exchange MACs.
2. Green LED: 3 blinks at boot = paired; a 30 ms pulse each second = keyframe ACK'd.
3. Move a stick on the pad, watch the RX print:

```
I (4310) blip-rx: PAD seq=212 rssi=-61 lx=12 ly=-3 rx=0 ry=0 p1=-127 p2=127 btn=0x01 batt=7.94V
```

Range procedure: [`docs/range-test.md`](docs/range-test.md).

## Repository layout

```
docs/          architecture, pinout, protocol, antenna guide, bring-up, range test, BOM
firmware/
  components/blip/   link layer + blip_pad.h payload
  apps/tx/           50 Hz sampler and streamer
  apps/rx/           decoder, logger, link LED
hardware/      netlist, BOM per variant, layout rules, pin map
enclosure/     case dimensions and cut-outs
tools/         range log plotter, BOM/pinmap consistency check
```

## Status

| Piece | State |
|---|---|
| Firmware (tx + rx) | ✅ builds in CI for `esp32s3` |
| Link protocol + pad payload | ✅ v1 |
| Pin map, netlist, BOMs, layout rules | ✅ v1 |
| KiCad schematic + layout | 🚧 next — see [`hardware/README.md`](hardware/README.md) |
| Enclosure | 🚧 dimensions defined |
| Measured range / stick linearity | 🚧 needs hardware |

## Notes and limits

- **No on-board charger.** A 2S pack needs 8.4 V CV and balancing; the balance lead goes
  to J3 and to an external charger. USB-C is data + bench power only.
- **No encryption yet.** ESP-NOW CCMP with PMK/LMK is the next hardening step. Don't use
  this for anything where a spoofed packet matters.
- **ADC2 is dead with Wi-Fi on** — plan every analog input on ADC1 (IO1–IO10).
- **GPIO33–37 belong to the octal PSRAM**, GPIO26–32 to flash. Never route them.
- Range numbers are datasheet estimates, not measurements. This revision exists to
  produce the measurements.

## License

MIT — see [`LICENSE`](LICENSE). The previous C3 button-remote design is preserved at tag
`c3-rev-a`.
