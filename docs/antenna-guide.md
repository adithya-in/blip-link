# Antenna guide

The radio is the part of this project that a DRC cannot check. Read this before
moving the module 1 mm.

## The two variants

| | BLIP·I | BLIP·E |
|---|---|---|
| Module | `ESP32-C3-MINI-1` | `ESP32-C3-MINI-1U` |
| Body | 13.2 × 16.6 × 2.4 mm | 13.2 × 12.5 × 2.4 mm |
| Antenna | PCB trace antenna on the module | U.FL (W.FL/MHF III/AMC compatible) on the module |
| Base-board keep-out | **required** | not required |
| Best for | plastic case, cost, size | metal case, range, external/remote antenna |

Both modules have the **same 53-pad footprint**; the `-1U` is 4.1 mm shorter because it
has no printed antenna. Lay the board out for the `-1` (longer land pattern) and the
`-1U` mounts on the same pads with 4.1 mm of unused board past the module. One PCB,
two BOMs, no re-spin.

## Layout rules for the `-I` variant (mandatory)

Espressif's `ESP32-C3` hardware design guidelines, distilled:

1. **No copper on any layer** under or beside the module's antenna area — no ground
   pour, no traces, no vias, no power plane. Use a KiCad rule area (keepout) that
   forbids copper *and* footprints, on F.Cu, B.Cu and both inner layers.
2. **15 mm of clear space** in all directions from the antenna, in 3D. That includes
   the enclosure, screws, the battery, standoffs and your hand.
3. **Module at the board edge**, antenna end flush with or overhanging the edge by up
   to ~2 mm. The antenna radiates outward, not through FR4.
4. **Do not put the LiPo under the antenna.** The cell is a sheet of foil; it will
   detune the antenna and eat 10 dB.
5. **Ground plane under the module body** (the RF shield part), stitched to the
   bottom layer. Ground is good; ground *under the antenna* is the problem.
6. Enclosure: ABS/PLA/PETG only near the antenna. No metal case, no metallised
   coating, no carbon-filled filament.
7. Keep the antenna away from the USB-C shell by ≥ 10 mm if you can; the shield is
   metal and it is right where your thumb goes.

## Layout rules for the `-E` variant

- The U.FL connector is on the module; the base board needs nothing except clearance
  for the cable.
- Route the pigtail away from the antenna, the battery and the USB shield. A 10 cm
  pigtail costs ~1 dB; a 20 cm one costs ~2 dB.
- SMA bulkhead: ground the shell to the board ground (short, wide connection) and to
  the chassis if there is one. The centre pin carries RF — keep the pigtail's U.FL end
  strain-relieved.
- Antenna must be 2.4 GHz, 50 Ω. For the module's existing certification, gain must be
  **≤ 2.33 dBi** (the type Espressif tested). A 2 dBi dipole is the sensible default;
  a 5 dBi whip is *not* covered and needs your own EMC/radio testing.
- Point the dipole vertically if the other board's antenna is vertical. Cross-polarised
  antennas lose ~20 dB — this is the single biggest cause of "the range is terrible".

## Which module/chip variant to order

| Part number | Flash | Temp | Note |
|---|---|---|---|
| `ESP32-C3-MINI-1-N4X` | 4 MB | −40…85 °C | recommended, PCB antenna |
| `ESP32-C3-MINI-1-H4X` | 4 MB | −40…105 °C | hot environments |
| `ESP32-C3-MINI-1U-N4X` | 4 MB | −40…85 °C | recommended, U.FL |
| `ESP32-C3-MINI-1U-H4X` | 4 MB | −40…105 °C | hot environments |

Avoid the `-A` suffix (AWS ExpressLink firmware): flash encryption and secure boot are
enabled, joint download boot is disabled, and you cannot flash BLIP over USB.

## Range reality check

| Configuration | Open field, antenna at 1 m, LOS | Indoors (2 walls) |
|---|---|---|
| `-I`, LR off | 80–150 m | 15–25 m |
| `-I`, LR on | 200–350 m | 30–50 m |
| `-E`, 2 dBi dipole, LR off | 200–400 m | 40–70 m |
| `-E`, 2 dBi dipole, LR on | 600 m – 1 km | 80–150 m |

These are estimates, not measurements. Espressif's "up to 1 km" is a best case with
LR, ideal height and no interference. Your log is the truth — see
[`range-test.md`](range-test.md).

## Bring-up checks for the radio

1. Measure the 3.3 V rail at the module (not at the LDO) during a TX burst: it must not
   dip below 3.0 V. A 10 µF + 100 nF at the module pins is not optional.
2. Check the spectrum with a phone Wi-Fi analyser: pick a channel with the least
   traffic in your area, and set the same `CONFIG_BLIP_CHANNEL` on both boards.
3. Two boards 1 m apart should ACK 100 %. If not, it is the board, not the range.
4. RSSI at 1 m should be roughly −35 to −50 dBm. −70 at 1 m means the antenna is
   detuned, the module is in a keep-out violation, or you are on the wrong channel.
5. Rotate each board 90° and watch RSSI: a healthy link varies by ~5–10 dB, a broken
   one by 20 dB+.
