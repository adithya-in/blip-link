<p align="center">
  <img src="docs/img/banner.svg" alt="BLIP — a whisper of a radio link" width="720">
</p>

<p align="center">
  <a href="https://github.com/adithya-in/blip-link/actions/workflows/ci.yml"><img src="https://github.com/adithya-in/blip-link/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/firmware-ESP--IDF%205.2-blue" alt="ESP-IDF 5.2">
  <img src="https://img.shields.io/badge/MCU-ESP32--C3-red" alt="ESP32-C3">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT">
</p>

**BLIP** is a pair of matchbox-sized ESP32-C3 boards that talk to each other over
ESP-NOW — no router, no network, no phone app. Press the button on **BLIP TX** and
the LED on **BLIP RX** lights up a few milliseconds later, up to a kilometre away.

Two antenna variants, one PCB. Two firmware roles, one board. Four products.

| Variant | Module | Antenna | Typical open-field range | Use it when |
|---|---|---|---|---|
| **BLIP·I** | `ESP32-C3-MINI-1` | on-board PCB antenna | 120–250 m | cheapest, smallest, plastic enclosure |
| **BLIP·E** | `ESP32-C3-MINI-1U` | U.FL → SMA whip (2 dBi) | 300 m – 1 km | metal enclosure, long range, directional antenna |

Both variants use the **same board layout**: lay out the longer `-1` land pattern and
the `-1U` drops straight onto it (same 53 pads, 4.1 mm shorter body, connector on the
module). One Gerber set, two BOMs.

---

## How it works

```
  ┌──────────────┐        ESP-NOW (2.4 GHz, no association)        ┌──────────────┐
  │  BLIP TX     │  ── 16-byte header + payload, ACK'd, retried ──▶ │  BLIP RX     │
  │  button →    │                                                  │  → LED       │
  │  deep sleep  │ ◀────────────── ACK (same seq) ───────────────── │  → UART log  │
  └──────────────┘                                                  └──────────────┘
```

- **Connectionless.** ESP-NOW sends vendor action frames; no DHCP, no handshake.
- **Paired by button.** Hold the button on both boards at boot; they exchange MACs
  and store them in NVS. Nothing else to configure.
- **Acknowledged.** Every event is ACK'd and retried; the TX LED tells you whether
  the packet actually landed.
- **Sips power.** TX sleeps at ~5 µA between presses and wakes on the button.
- **Long range mode.** 802.11 LR PHY (512/256 kbps) is a `Kconfig` switch, on by default.

## Hardware at a glance

| | |
|---|---|
| MCU | ESP32-C3 (RISC-V, 160 MHz, 400 KB SRAM, 4 MB flash, Wi-Fi 4 + BLE 5) |
| Radio | ESP-NOW v2.0, up to 1470 B payloads, 20 peers; 802.11 LR for range |
| Power | USB-C 5 V → AP2112 3.3 V LDO; optional 1S LiPo + MCP73831 charger |
| Sleep | ~95 µA total (MCU 5 µA + LDO + button pull-up); wake on GPIO3 |
| UI | 1 button, green status LED, red error LED |
| Debug | Native USB-Serial-JTAG console, UART0 test pads, battery ADC on IO0 |
| Board | 22 × 40 mm, 2-layer, 1.6 mm FR4, 4 × M2 holes |
| BOM | ≈ $4–5 per board at qty 10 (excluding antenna/cable on the `-E` variant) |

Full pin map: [`docs/pinout.md`](docs/pinout.md) · Net-by-net connections:
[`hardware/netlist.md`](hardware/netlist.md) · BOM: [`hardware/`](hardware/)

## Quick start

### 1. Build the firmware

Requires [ESP-IDF 5.2+](https://docs.espressif.com/projects/esp-idf/en/v5.2/esp32c3/get-started/).

```bash
git clone https://github.com/adithya-in/blip-link
cd blip-link/firmware/apps/tx && idf.py set-target esp32c3 && idf.py build flash monitor
```

Repeat in `firmware/apps/rx` for the receiver. Both apps target the same board.

### 2. Pair

1. Power both boards (USB-C or battery).
2. Hold the button on **both** boards while powering them on (≈2.5 s).
3. Green LED flashes on both → paired. The MAC is stored in NVS, so this is a
   one-time step per pair.

If no peer is stored at boot, each board opens a 20–30 s pairing window automatically —
power them up together and they will find each other.

### 3. Use

Press the TX button. RX blinks and prints:

```
I (8123) blip-rx: EVENT seq=17 rssi=-58 len=5 payload="press"
```

Hold the button for 2.5 s at boot to re-pair.

## Range testing

`apps/rx` logs every packet in a machine-readable form:

```
I (9012) blip-rx: EVENT seq=42 rssi=-71 len=5 payload="press"
```

Feed a captured log to the plotter to get a CSV and a summary:

```bash
python3 tools/range_plot.py monitor.log --csv range.csv
```

Procedure and expected numbers: [`docs/range-test.md`](docs/range-test.md).

## Repository layout

```
docs/          architecture, pinout, protocol, antenna guide, bring-up, range test
firmware/
  components/blip/   shared ESP-NOW link layer (framing, ACK, pairing, NVS)
  apps/tx/           button → send → deep sleep
  apps/rx/           receive → LED → UART log
hardware/      netlist, BOM per variant, layout rules, pin map
enclosure/     3D-print notes and dimensions
tools/         range log plotter, BOM/doc consistency checks
```

## Status

| Piece | State |
|---|---|
| Firmware (tx + rx) | ✅ v1, builds in CI for `esp32c3` |
| Protocol + docs | ✅ v1 |
| Netlist, BOM, layout rules | ✅ v1 (authoritative: `hardware/netlist.md`) |
| KiCad schematic + layout | 🚧 next milestone — see [`hardware/README.md`](hardware/README.md) |
| Enclosure | 🚧 dimensions defined, STEP/STL to follow |
| Measured range data | 🚧 needs hardware |

Everything above is designed to be built and measured, not just read: the firmware
is complete, and the hardware is specified down to reference designators so the
layout can be drawn without re-deriving anything.

## Notes and limits

- **Regulatory.** The `-E` variant's antenna must be a 2.4 GHz, 50 Ω, ≤ 2.33 dBi type
  (Espressif's module certification covers that class). Anything else needs your own
  EMC/radio testing. The `-I` variant uses the module's certified PCB antenna.
- **Security.** v1 is not encrypted. ESP-NOW supports CCMP with a PMK/LMK; that is the
  next hardening step. Do not use this for locks, gates, or anything where a spoofed
  packet matters.
- **Range numbers** are estimates from the datasheets, not measurements. This repo's
  rev-A exists to produce the measurements.

## License

MIT — see [`LICENSE`](LICENSE).
