# Layout rules (rev A)

Numbers are minimums. If DRC disagrees with this file, fix one of them deliberately.

## Stackup and board

| Item | Value |
|---|---|
| Layers | 2 (F.Cu, B.Cu) |
| Thickness | 1.6 mm |
| Copper | 1 oz (35 µm) |
| Finish | HASL lead-free (ENIG only if fine-pitch assembly struggles) |
| Outline | 22 × 40 mm, 1 mm corner radius |
| Mounting | 4 × M2, 2.2 mm drill, 4.5 mm pad keep-out |
| Silkscreen | variant (`BLIP·I` / `BLIP·E`) and pin-1 marker on U1 |

## Clearances

| Rule | Value |
|---|---|
| Min trace / space | 0.15 / 0.15 mm (use 0.2/0.2 where possible) |
| Min via | 0.3 mm drill / 0.6 mm pad |
| Min drill | 0.3 mm |
| Copper to board edge | 0.3 mm |
| Copper to hole | 0.4 mm |
| Qty of vias on U1 EPAD | 9 (3 × 3), 0.3/0.6, tented |

## Power

| Net | Width | Notes |
|---|---|---|
| VBUS / +5V | 0.5 mm | 500 mA charger + 100 mA load |
| VBAT | 0.5 mm | 500 mA charge current |
| +3V3 | 0.6 mm | 330 mA TX burst; keep the loop LDO → C2 → U1 short |
| GND | pour both layers + stitching | stitch every 5 mm, and around the module |

Bulk capacitance placement, in this order of importance:

1. 10 µF + 100 nF within 3 mm of `U1.3V3` (pads 3 and adjacent GND).
2. 10 µF + 100 nF at `U2.VOUT`.
3. 4.7 µF at `U3.VDD`/`J1.VBUS`.
4. 1 µF at `U2.VIN`.

## USB

- D+/D− as a pair, ≤ 15 mm long, matched within 2 mm, no stubs, no vias if possible.
- Ground pour under the pair on B.Cu.
- USBLC6 between the connector and the MCU, as close to the connector as possible.
- CC resistors (5.1 kΩ) within 5 mm of the connector, one per CC pin, each to GND.
- Shell/shield: direct to GND with multiple vias, or 1 MΩ ∥ 1 nF if you expect ground
  loops with a chassis. Direct is fine for a plastic case.
- **Verify the receptacle pinout.** 16-pin USB-C parts are not pin-compatible across
  manufacturers.

## Module placement (`-I` critical)

| Rule | Value |
|---|---|
| Module position | top edge, antenna end flush or overhanging ≤ 2 mm |
| Copper under antenna area | **none**, any layer |
| Components under antenna area | **none**, including on the back side |
| Vias under antenna area | **none** |
| Clear space in 3D from antenna | ≥ 15 mm, including enclosure, battery, screws |
| Ground under module body | solid pour, stitched |
| Distance, antenna to USB shell | ≥ 10 mm preferred |
| Distance, antenna to LiPo | ≥ 15 mm, never under it |

Implement the keep-out as a **rule area** that sets `no copper fill`, `no tracks`,
`no vias` and `no footprints` for all layers — not as a polygon you hope nobody edits.
DRC then fails loudly when someone drops a via in it.

For `-E`: the same board, module `-1U`, no keep-out needed, but keep the pigtail
clear of the battery and route it away from the module.

## Thermal

- U1 EPAD: 9 vias, connected to the ground pour on both layers.
- U2/U3: no special treatment; SOT-23-5 with 0.3 mm copper is enough at these currents.
- Q1 (when fitted): 0.5 mm drain/source traces, small copper pour on the drain.

## Silkscreen and assembly

- Pin 1 dot next to U1 pad 1, plus a corner triangle.
- Reference designators on the top side only, 0.8 mm text, readable after assembly.
- Fiducials: 3 × 1 mm, two on the top side diagonal, one bottom (for double-sided
  assembly; not needed if you only assemble the top).
- Mark the variant with a checkbox: `[ ] I   [ ] E` printed on the back — cheaper than
  two silkscreen versions.

## DRC checklist before ordering

- [ ] 0 DRC errors, 0 unconnected items.
- [ ] Antenna keep-out verified on **all** layers (F.Cu, B.Cu, and any fill).
- [ ] All GND pads connected to the pour (check the report, don't trust the ratsnest).
- [ ] `U1` pad 1 orientation matches the datasheet drawing.
- [ ] USB-C pin numbering checked against the exact MPN datasheet.
- [ ] Board outline closed, no zero-width lines, 1 mm radius.
- [ ] Gerber + drill rendered in a viewer (KiCad's own gerber viewer or Gerbv) and
      visually inspected: silkscreen not over pads, no text on the antenna area.
- [ ] CPL origin set to the board origin, rotation checked for the module (0° or 180°
      depending on your library).
