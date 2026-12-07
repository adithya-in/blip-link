# Hardware

One board, two BOMs, two firmware roles.

| File | What it is |
|---|---|
| [`netlist.md`](netlist.md) | **Authoritative** net-by-net connection list |
| [`BOM-blip-I.csv`](BOM-blip-I.csv) | `WROOM-1` PCB-antenna variant |
| [`BOM-blip-E.csv`](BOM-blip-E.csv) | `WROOM-1U` external-antenna variant |
| [`layout-rules.md`](layout-rules.md) | stackup, buck layout, analog grouping, keep-out |
| [`pinmap.csv`](pinmap.csv) | machine-readable pin map (CI-checked) |

## Variants

| | BLIP·I | BLIP·E |
|---|---|---|
| Module | `ESP32-S3-WROOM-1-N4R8` | `ESP32-S3-WROOM-1U-N4R8` |
| Body | 18 × 25.5 mm | 18 × 19.2 mm |
| Antenna | PCB trace | U.FL + 2 dBi dipole |
| Board | 38 × 55 | 38 × 55 (same PCB) |

Lay out for the `-1` land pattern (the longer one). The `-1U` mounts on the same pads
and leaves 6.3 mm of copper-free board at the antenna end — which is exactly the
keep-out the `-I` variant needs. One Gerber set, two BOMs, no respin.

## Board concept

- S3 module at the top edge; sticks either side; pots and test pads in the middle;
  buck and connectors on the bottom half; USB-C at the bottom edge next to pads 13/14.
- 2S pack sits under the sticks, never under the module antenna.
- 4 × M2 holes, 1 mm corner radius.

## Status: rev B

| Deliverable | State |
|---|---|
| Pin map, netlist, BOMs, layout rules | ✅ complete (this directory) |
| KiCad schematic | 🚧 to draw from `netlist.md` |
| KiCad layout | 🚧 to draw from `layout-rules.md` |
| Gerbers / drill / CPL | 🚧 |
| 3D model / enclosure | 🚧 see `../enclosure/` |

The design is specified to the point where the schematic is transcription: every net,
every refdes, every fit option. The layout is the remaining engineering work — the buck
loop and the `-I` antenna keep-out need human judgement, not a rule follower.

### Suggested KiCad setup

1. KiCad 8.0, project at `hardware/kicad/blip-pad/blip-pad.kicad_pro`.
2. Module footprint from Espressif's official library (`ESP32-S3-WROOM-1` / `-1U`);
   verify pad numbering against the datasheet (pads 1–40 + EPAD).
3. Draw the schematic from `netlist.md`, net names identical.
4. Rule area over the antenna region: no copper, no vias, no footprints, all layers.
5. DRC with `layout-rules.md`, then `kicad-cli pcb export gerbers` and `export pos`.
6. Tag `hw-rev-b` and attach the fab outputs.

### Fab outputs for a release

```
hardware/fab/blip-rev-b-gerbers.zip
hardware/fab/blip-rev-b-drill.zip
hardware/fab/blip-I-cpl.csv
hardware/fab/blip-I-bom.csv
hardware/fab/blip-E-cpl.csv
hardware/fab/blip-E-bom.csv
```

The CPL/BOM pair per variant differs only in U1 and the antenna line.
