# BOM and cost

Two BOMs, one board. See `hardware/BOM-blip-I.csv` and `hardware/BOM-blip-E.csv`;
this page explains the choices.

## What differs between variants

| Ref | BLIP·I | BLIP·E |
|---|---|---|
| U1 | `ESP32-S3-WROOM-1-N4R8` (18 × 25.5) | `ESP32-S3-WROOM-1U-N4R8` (18 × 19.2) |
| ANT1 | — | 2.4 GHz 2 dBi dipole, IPEX MHF1 pigtail, 10 cm |
| J10 | — | SMA bulkhead, optional |

Everything else is identical. The `-I` board is 6.3 mm longer; the extra area is the
PCB-antenna keep-out.

## Key parts

| Part | Why |
|---|---|
| `ESP32-S3-WROOM-1U-N4R8` | 39 GPIO, 10 ADC1 channels, native USB, ₹363 at Robu |
| `TPS562201` | 2 A synchronous buck, 4.5–17 V in — 2S plus USB OR-ing in one part |
| `4.7 µH / 3 A` inductor | buck energy storage; the only layout-sensitive part |
| `AO3401A` | P-FET that gates the pot rail (boot-safety + 2 mA saving) |
| `USBLC6-2SC6` | ESD on D+/D−; the USB connector is the most touched part |
| 1 M / 470 k divider | 8.4 V → 2.69 V for the battery ADC |

## Why a buck, not an LDO

2S is 8.4 V. An LDO to 3.3 V at the S3's 500 mA TX peak burns **2.55 W**; a buck burns
~0.18 W. The AMS1117 also has 5 mA quiescent, which would flatten a pack in days.
Numbers: [`../docs/architecture.md`](architecture.md).

## Cost, qty 10, India (₹, incl. GST, Dec 2026)

| Line | Unit |
|---|---|
| ESP32-S3-WROOM-1U-N4R8 | 363 |
| TPS562201, inductor, ferrite, fuse | 95 |
| USB-C, ESD, passives, LEDs, tact switches | 210 |
| Headers, XT30, JST-XH | 110 |
| PCB (2-layer, 38 × 55, 5 pcs) | 120 |
| Antenna + pigtail (`-E`) | 180 |
| SMA bulkhead (`-E`, optional) | 90 |
| **Board, `-I`** | **≈ 900** |
| **Board, `-E`** | **≈ 1 080** |

Sticks (~₹80–150 each), pots (~₹40) and panel switches (~₹40) are extra, and are the
user's choice of feel.

## Ordering notes

- **Module memory:** `N4R8` = 4 MB flash + 8 MB octal PSRAM. Flash config is 4 MB, and
  GPIO33–37 are consumed by the PSRAM. If you find `N4` (no PSRAM) cheaper, it is a
  drop-in — just confirm the pad layout is the same family.
- **Do not buy the DevKit** for the PCB; it is a different footprint. A DevKit is fine
  for proving the sticks before you commit to a board.
- 16-pin USB-C receptacles are **not pin-compatible** across manufacturers. Check your
  exact MPN against the symbol before routing.
- The buck needs its input cap within ~2 mm of VIN/GND and a tight SW node. If you have
  never laid out a switcher, copy the TPS562201 EVM layout.

## Charging

There is no charger on the board. A 2S pack needs 8.4 V CV **and** cell balancing:

- Use a **protected 2S pack** (built-in BMS) and a proper 2S balance charger.
- J3 is a pass-through for the balance lead so you can charge without opening the case.
- Never charge unattended. 2S is twice the stored energy of a 1S design.
