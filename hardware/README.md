# Hardware

One board, two BOMs, two firmware images.

| File | What it is |
|---|---|
| [`netlist.md`](netlist.md) | **Authoritative** net-by-net connection list |
| [`BOM-blip-I.csv`](BOM-blip-I.csv) | PCB-antenna variant |
| [`BOM-blip-E.csv`](BOM-blip-E.csv) | U.FL / external-antenna variant |
| [`layout-rules.md`](layout-rules.md) | stackup, widths, keep-out, placement |
| [`pinmap.csv`](pinmap.csv) | machine-readable pin map (checked in CI) |

## Board concept

```
        ┌─────────────────────────────┐  ← antenna end
        │   U1  ESP32-C3-MINI-1(U)    │
        │   ┌───────────────────┐     │
        │   │  keep-out (I only)│     │
        │   └───────────────────┘     │
        │                             │
        │  [LED] [LED]      [SW1]     │
        │                             │
        │  TP  TP  TP  TP             │
        │                             │
        │   ┌──────────────┐          │
        │   │  USB-C  J1   │          │
        └───┴──────────────┴──────────┘  ← USB end
```

- 22 × 40 mm, 2-layer, 1.6 mm FR4, 1 oz copper.
- Module at the top edge, antenna facing away from the USB connector.
- 4 × M2 mounting holes (2.2 mm drill, 4 mm keep-out) — none inside the antenna
  keep-out.
- Silkscreen: `BLIP TX` / `BLIP RX` is set by firmware, so print
  **`BLIP·I`** or **`BLIP·E`** and a role checkbox instead.

## Variant strategy

Lay out the **`-1` land pattern** (13.2 × 16.6 mm body, with the antenna keep-out rule
area). The `-1U` is the same 53 pads, 4.1 mm shorter, so it mounts on the same pads and
leaves 4.1 mm of clear board past the module. Consequences:

- One PCB, one Gerber set, one stencil.
- `-E` gets its cable relief for free in the space the `-1` antenna would occupy.
- The keep-out is harmless for `-E` (it is just unused copper-free area).
- Do **not** mirror the module footprint between variants.

## Status: rev A

| Deliverable | State |
|---|---|
| Netlist, BOM, pin map, layout rules | ✅ complete (this directory) |
| KiCad schematic (`blip-board.kicad_sch`) | 🚧 to draw from `netlist.md` |
| KiCad layout (`blip-board.kicad_pcb`) | 🚧 to draw from `layout-rules.md` |
| Gerbers, drill, CPL | 🚧 generated from the layout |
| 3D model / enclosure | 🚧 see `../enclosure/` |

The design is specified to the point where the schematic is transcription, not
invention: every net, every reference designator, every fit option is listed. The
layout is the remaining engineering work, and it needs KiCad open in front of a human
(or a KiCad-capable agent) because the antenna keep-out is a judgement call, not a rule.

### Suggested KiCad setup

1. KiCad 8.0, new project `hardware/kicad/blip-board/blip-board.kicad_pro`.
2. Symbols/footprints: Espressif's official KiCad library (`ESP32-C3-MINI-1` and
   `ESP32-C3-MINI-1U`) — import from the module product page, or use the SnapEDA
   footprint, and verify the pad numbering against the datasheet (Figure 11-1).
3. Draw the schematic directly from `netlist.md`; name nets identically so the layout
   and the docs stay in sync.
4. Add a board-level rule area over the antenna region that forbids copper **and**
   footprints, on all layers.
5. DRC with the rules in `layout-rules.md`, then `kicad-cli pcb export gerbers` and
   `kicad-cli pcb export pos` for the CPL.
6. Commit the project *and* the fab outputs (`fab/`), and tag `hw-rev-a`.

### Fab outputs to attach to a release

```
hardware/fab/blip-rev-a-gerbers.zip
hardware/fab/blip-rev-a-drill.zip
hardware/fab/blip-I-cpl.csv
hardware/fab/blip-I-bom.csv
hardware/fab/blip-E-cpl.csv
hardware/fab/blip-E-bom.csv
```

The CPL/BOM pair per variant is what JLCPCB/PCBWay want for assembly; the only
difference between the two is the module and the antenna line.
