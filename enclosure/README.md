# Enclosure

Not printed yet — rev A defines the interfaces so a case can be modelled once the PCB
is laid out. Dimensions below are the contract; do not change them without changing the
board.

## Board outline

| Item | Value |
|---|---|
| PCB | 22 × 40 × 1.6 mm, 1 mm corner radius |
| Mounting | 4 × M2, 2.2 mm holes, 4.5 mm pad keep-out |
| Internal height needed | 6 mm (USB-C shell + module + tact switches) |

## Cut-outs

| Feature | Position | Size |
|---|---|---|
| USB-C | bottom edge, centred | 9.2 × 3.6 mm, 0.5 mm chamfer |
| Button | front face, 12 mm from USB end | ⌀ 3.5 mm |
| LEDs | front face, above the button | 2 × ⌀ 2 mm light pipes, 4 mm apart |
| SMA bulkhead (`-E` only) | top edge, centred | ⌀ 6.5 mm + flats, 8 mm panel thickness max |
| Antenna window (`-I` only) | top face, over the module antenna | see below |

## Antenna rules for the `-I` case

- Wall thickness over the antenna: **≤ 2 mm**, and only plastic (ABS, PLA, PETG, PC).
- **No** metal, no screws, no magnets, no carbon-filled filament, no metallic paint,
  no copper tape, no battery within **15 mm** of the module antenna.
- Do not put a screw boss or a rib in front of the antenna; a solid rib is a dielectric
  lens and will shift the resonance.
- Best option: leave the antenna end open (`-I` module overhangs the board edge, so a
  slot in the case is enough) or use a 1.5 mm window.

## For the `-E` case

- The antenna is outside the case on a bulkhead; the case can be metal.
- Keep the pigtail's U.FL end strain-relieved: a small internal clip 5 mm from the
  connector prevents the cable from peeling the connector off the module.
- Seal the SMA hole with a washer; a loose bulkhead is a flaky ground.

## Print settings (suggested)

| | |
|---|---|
| Material | PETG or ABS (UV/heat), PLA for indoor prototypes |
| Layer | 0.2 mm |
| Walls | 3 perimeters |
| Infill | 20 % |
| Fit | 0.2 mm clearance on the PCB slot, 0.3 mm on the button |

## Status

- [ ] `blip-case-bottom.step`
- [ ] `blip-case-top.step`
- [ ] `blip-case.3mf` (print profile)
- [ ] test print with the real PCB, check USB-C plug retention and button feel
