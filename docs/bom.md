# BOM and cost

Two BOMs, one board. Everything is in `hardware/BOM-blip-I.csv` and
`hardware/BOM-blip-E.csv`; this page explains the choices.

## What actually differs

| Ref | BLIP·I | BLIP·E |
|---|---|---|
| U1 | `ESP32-C3-MINI-1-N4X` | `ESP32-C3-MINI-1U-N4X` |
| ANT1 | — | 2.4 GHz 2 dBi dipole, IPEX MHF1 pigtail, 10 cm |
| J3 | — | SMA bulkhead (optional, for a panel-mount antenna) |

Everything else is identical. The `-E` BOM is the `-I` BOM plus three lines.

## Optional blocks

The battery path is marked `optional` in the BOM. Omit it entirely for a USB-only
board and save ~$1.20:

| Ref | Part | Why |
|---|---|---|
| U3 | `MCP73831T-2ACI/OT` | 1S LiPo charger, 500 mA (2 kΩ PROG) |
| Q1 | `AO3401A` | P-FET power path: battery when USB absent, USB when present |
| J2 | `S2B-PH-SM4-TB` | JST-PH battery connector |
| R3 | 2 kΩ | charge current set |
| R5 | 100 kΩ | Q1 gate pull-down |
| R6, R7, C5 | 1 MΩ / 1 MΩ / 100 nF | battery voltage divider on IO0 |
| D3, R4 | charge-status LED + 1 kΩ | optional, nice to have |

Fit the battery block only if you fit a cell. A LiPo with no charger is a bad time.

## Key parts

| Part | Why this one |
|---|---|
| `ESP32-C3-MINI-1` / `-1U` | certified module (no RF layout work), 4 MB flash, native USB, 15 GPIO, ~$1.9 |
| `AP2112K-3.3` | 600 mA, 55 µA quiescent, stable with 1 µF ceramic, cheap |
| `USBLC6-2SC6` | ESD array on D+/D−; the USB connector is the most touched part |
| `MCP73831` | simplest 1S charger with a status pin, no inductor |
| `AO3401A` | −4 A P-FET, low Rds, SOT-23, handles the 330 mA TX burst |
| `SS14` | VBUS OR-ing diode; 0.3 V drop is irrelevant at 5 V |
| 16-pin USB-C | USB 2.0 only, no SuperSpeed pins, hand-solderable |

Avoid the `-A` (AWS ExpressLink) module variants: flash encryption is on and you
cannot program them over USB.

## Cost, qty 10, JLCPCB-style pricing (2026, USD)

| Line | Unit |
|---|---|
| Module | 1.90 |
| PCB (2-layer, 22×40, 5 pcs) | 0.60 |
| USB-C, ESD, LDO | 0.80 |
| Passives, LEDs, buttons | 0.55 |
| Battery block (optional) | 1.20 |
| **Board, no battery** | **≈ 3.85** |
| **Board + battery block** | **≈ 5.05** |
| Antenna + pigtail (`-E` only) | 1.50–3.00 |
| SMA bulkhead (`-E` only) | 1.00 |

Assembly (SMT) is extra; the module is the only part that really wants a stencil and
reflow. Hand-soldering the module is possible with hot air and a lot of flux, but the
EPAD needs vias and patience.

## Ordering notes

- Verify MPN stock and lifecycle before ordering; the passives are generic on purpose.
- The USB-C footprint differs between 16-pin receptacles. `TYPE-C-31-M-12` is the
  common cheap one, but **check the datasheet pin map against your symbol** — this is
  the #1 source of "USB doesn't work" on hobby boards.
- Ask for impedance control only if you care about USB signal quality; USB full-speed
  at 12 Mbps is forgiving on a 2-layer 1.6 mm board. Keep D+/D− as a short, equal-length
  pair with ground underneath.
