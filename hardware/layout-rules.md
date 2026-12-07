# Layout rules (rev B)

Board: **38 × 55 mm**, 2-layer, 1.6 mm FR4, 1 oz copper. Module 18 × 19.2 mm at the top
edge, USB-C at the bottom, sticks left/right of the module, buttons on the bottom edge.

```
        ┌───────────────────────────────────────┐
        │      U1  ESP32-S3-WROOM-1U            │  ← antenna end
        │  ┌─────────────────────────────┐      │
        │  │  keep-out (`-I` only)       │      │
        │  └─────────────────────────────┘      │
        │  J4 (L stick)          J5 (R stick)   │
        │  5-pin                5-pin           │
        │                                       │
        │  J6 pot   J7 pot  TP  TP              │
        │                                       │
        │      U2 buck + L1 + caps              │
        │  J8 sw  J9 sw  SW1 SW2                │
        │         ┌─────────────┐               │
        │         │  USB-C  J1  │               │
        └─────────┴─────────────┴───────────────┘
```

## Clearances

| Rule | Value |
|---|---|
| Min trace / space | 0.15 / 0.15 mm (0.2/0.2 preferred) |
| Min via | 0.3 mm drill / 0.6 mm pad |
| Copper to edge | 0.3 mm |
| Mounting | 4 × M2, 2.2 mm drill, 4.5 mm keep-out |

## Trace widths (1 oz copper, 10 °C rise)

| Net | Width | Current | Note |
|---|---|---|---|
| VBAT_F (pack → buck) | 0.8 mm | 0.35 A | keep the input loop short and wide |
| SW (U2.SW → L1) | 1.0 mm, ≤ 5 mm long | 0.5 A pulse | small copper area, no pour |
| **+3V3 (buck → module)** | **0.5 mm** | 0.5 A peak | ≈ 15 mV drop over 30 mm |
| +3V3 to C7/C8 | 0.5 mm | | caps within 3 mm of module pad 2 |
| 3V3_F / 3V3_A | 0.3 mm | 2–6 mA | route away from SW |
| LED branches | 0.2 mm | 5 mA | |
| GND | pour both layers | — | stitch every 5 mm |

- 1 oz external at 10 °C: 0.30 mm ≈ 1 A, 0.42 mm ≈ 1.5 A, 0.78 mm ≈ 2 A. The 0.5 mm trunk
  is sized for the S3's 500 mA TX bursts, not the 150 mA average.
- **Do not neck down at module pad 2.** It is a single 0.6 mm pad: fan in from two sides
  or taper, so the highest-current point is not the narrowest trace.
- Layer change on the 3V3 trunk: **two** 0.3/0.6 mm vias (one via ≈ 1 A).
- 0.5 oz copper: double every width above.
- Buck loop first: C1 + → U2 VIN → U2 GND → C1 − must be a few mm of wide copper. Trace
  width is irrelevant if that loop is long.

## Buck layout (the only genuinely critical part)

- **C1/C2 within 2 mm of VIN and GND**, on the same side as U2.
- **SW node as small as possible**: U2.SW → L1 only, plus the C6 bootstrap trace.
  Nothing else touches it. No via, no test point, no plane under it if you can help it.
- **L1 directly at the SW pad**, output cap C3/C4 at the other end of L1.
- **Feedback (R3/R4) taken from the output capacitor**, not from the inductor pad.
  Keep the FB trace away from SW and from the inductor's field.
- Ground: local pour under U2 → C1 → C3 with vias to the bottom pour; the input loop
  (C1 + → U2 VIN → U2 GND → C1 −) must be tiny.
- Do not route the analog or USB pair under L1.

If you have never laid out a switcher: copy the TPS562201 EVM placement 1:1.

## Analog front end

| Rule | Value |
|---|---|
| 1 kΩ resistor | **at the module pin**, not at the connector |
| 100 nF cap | at the module pin, shortest possible path to the GND pad |
| Analog traces | ≤ 10 mm, no vias, no crossings with SW or USB |
| Group | 6 channels on the left/bottom-left, matching pads 4–7, 12, 17 |
| Guard | GND pour between adjacent analog traces |
| `3V3_A` | from Q1 through FB1, with C13/C14 right at the first connector |

The module pads for the analog groups are physically adjacent, so the bus is a straight
fan-out — do not "improve" it by spreading the channels around the board.

## Digital inputs

Switch lines are DC and slow; 0.2 mm is plenty. Keep the 100 nF debounce cap at the
module pin. All four are on consecutive pads (19–22): route them as a single bundle.

## USB

- D+/D−: ≤ 15 mm, matched within 2 mm, no stubs, ground pour underneath.
- USBLC6 between connector and MCU, as close to the connector as possible.
- 5.1 kΩ CC resistors within 5 mm of the connector.
- Shell to GND with several vias.
- USB-C sits at the bottom edge, near pads 13/14 (IO19/IO20) — that is why those pins
  were chosen.

## Module and antenna

- **`-E`:** no keep-out needed, but keep the pigtail clear of the battery and away from
  the module. Strain-relieve at the U.FL.
- **`-I`:** the 6.3 mm of board past the `-1U` position is the antenna area. Rule area:
  no copper, no vias, no footprints, all layers. 15 mm clear in 3D.
- Battery must never sit under the antenna — put the pack under the sticks instead.
- EPAD: 9 vias (3 × 3), 0.3/0.6, into the ground pour.

## Silkscreen and assembly

- Pin 1 marker on U1 plus a corner triangle.
- Label each connector (`L STICK`, `R STICK`, `POT1`, `POT2`, `SW1`, `SW2`) and the
  `3V3_A`/`GND` pin 1 of every input header — hand-wiring mistakes are the most common
  bring-up failure.
- `[ ] I   [ ] E` checkbox on the back, so one board can serve both variants.
- Fiducials: 3 × 1 mm.

## DRC checklist

- [ ] 0 errors, 0 unconnected.
- [ ] Buck input loop and SW node satisfy the rules above; FB from the output cap.
- [ ] Analog pins: 1 kΩ at the pin, 100 nF at the pin, no vias.
- [ ] Antenna keep-out verified on all layers (`-I`).
- [ ] IO3, IO45, IO46 unconnected; IO26–37 untouched.
- [ ] USB pair length-matched, no stubs.
- [ ] Gerbers rendered and eyeballed; CPL rotation checked for U1 (0° or 180°).
