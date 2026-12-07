# Enclosure

Not modelled yet. These are the interfaces the case must respect.

## Board

| Item | Value |
|---|---|
| PCB | 38 × 55 × 1.6 mm, 1 mm corner radius |
| Mounting | 4 × M2, 2.2 mm holes |
| Internal height | 10 mm (sticks sit ~8 mm proud) |

## Cut-outs

| Feature | Position | Size |
|---|---|---|
| USB-C | bottom edge, centred | 9.2 × 3.6 mm |
| Sticks | top face, 20 mm apart | ⌀ 24 mm wells, 8 mm depth |
| Pots | top face, lower left | ⌀ 7 mm knobs |
| Switches | top face, lower right | ⌀ 6 mm |
| SMA bulkhead (`-E`) | top edge | ⌀ 6.5 mm, 8 mm max panel |
| Antenna window (`-I`) | top face over the module | plastic only, ≤ 2 mm |

## Antenna rules (`-I`)

- Plastic only near the antenna: ABS, PLA, PETG, PC. No metal, no carbon filament, no
  metallic paint, no screws or magnets within 15 mm.
- Best: leave the antenna end open (the module overhangs the board edge) or a 1.5 mm
  window.
- Never place the battery above the module's antenna end.

## `-E`

Chassis can be metal. Bond the SMA shell to board GND. Strain-relieve the pigtail 5 mm
from the U.FL so it cannot peel the connector off the module.

## Print settings (suggested)

| | |
|---|---|
| Material | PETG (or ABS), PLA for prototypes |
| Layer | 0.2 mm |
| Walls | 3 perimeters |
| Infill | 20 % |
| Fit | 0.2 mm PCB slot, 0.3 mm around switches |

## Status

- [ ] `blip-pad-case-bottom.step`
- [ ] `blip-pad-case-top.step`
- [ ] `blip-pad.3mf`
- [ ] test print against the real PCB: USB retention, stick travel, switch feel
