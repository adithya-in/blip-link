# Antenna guide

The radio is the part of this project a DRC cannot check.

## The two modules

| | BLIP·I | BLIP·E |
|---|---|---|
| Module | `ESP32-S3-WROOM-1-N4R8` | `ESP32-S3-WROOM-1U-N4R8` |
| Body | 18 × 25.5 × 3.2 mm | 18 × 19.2 × 3.2 mm |
| Antenna | PCB trace on the module | U.FL on the module |
| Board keep-out | **required** | not required |
| GPIO brought out | 36 (1U has 36, `-1` 39 minus antenna area) | 36 |

Both use the same 40 pads + EPAD, same pitch. Lay out for the `-1` (longer) and the
`-1U` mounts on the same pads, leaving 6.3 mm free at the antenna end.

**Do not** use the DevKit footprint for the PCB — different part.

## Layout rules for `-I` (mandatory)

1. **No copper on any layer** under or beside the module's antenna area: no pour, no
   traces, no vias, no planes. Implement it as a KiCad rule area that forbids copper
   *and* footprints on every layer.
2. **15 mm of clear 3D space** from the antenna, including enclosure, screws, battery.
3. Module at the **top edge**, antenna end flush or overhanging ≤2 mm.
4. **No battery under the antenna** — a LiPo pouch is a metal sheet and will detune it.
5. Solid ground under the module body, stitched; ground under the *antenna* is the
   problem, not ground under the shield.
6. Plastic enclosure only near the antenna (ABS/PLA/PETG). No metal, no metallised
   paint, no carbon filament.

## Rules for `-E`

- U.FL is on the module; the board needs only clearance for the cable.
- 10 cm pigtail ≈ 1 dB loss; 20 cm ≈ 2 dB. Keep it short and away from the battery.
- SMA bulkhead: bond the shell to board GND with a short wide connection.
- Antenna: 2.4 GHz, 50 Ω, **≤ 2.33 dBi** to stay inside the module's certification.
  A 5 dBi whip needs your own EMC testing.
- Vertical antennas at both ends. Cross-polarisation costs ~20 dB and is the #1 cause
  of "the range is terrible".

## Which part numbers

| Part | Flash | PSRAM | Note |
|---|---|---|---|
| `ESP32-S3-WROOM-1-N4R8` | 4 MB | 8 MB octal | recommended for `-I` |
| `ESP32-S3-WROOM-1U-N4R8` | 4 MB | 8 MB octal | recommended for `-E` |
| `...-N8R8` / `...-N16R8` | 8/16 MB | 8 MB octal | more flash than you need |

The octal PSRAM variants consume **GPIO33–37**. The pin map already avoids them, but
do not "free up" those pins later.

## Range reality check

| Configuration | Open field, 1 m high, LOS | Indoors |
|---|---|---|
| `-I`, LR off | 100–200 m | 20–30 m |
| `-I`, LR on | 250–400 m | 40–60 m |
| `-E`, 2 dBi, LR on | 600 m – 1 km | 80–150 m |

Estimates, not measurements. Your log is the truth.

## Bring-up checks for the radio

1. 3.3 V at the module during a TX burst must stay above 3.0 V (scope it).
2. RSSI at 1 m should be −35…−50 dBm. −70 means detuning, a keep-out violation, or the
   wrong channel.
3. Rotate a board 90°: a healthy link varies 5–10 dB, a broken one 20 dB+.
4. Two boards at 1 m must ACK 100 %; if not, it is the board, not the range.
