# Range test

## What the RX prints

```
I (4310) blip-rx: PAD seq=212 rssi=-61 lx=12 ly=-3 rx=0 ry=0 p1=-127 p2=127 btn=0x01 batt=7.94V
I (14310) blip-rx: alive rx=620 rssi=-61
```

The parseable fields are `seq=`, `rssi=` and the axis values. The heartbeat carries
`rssi=` only.

## Important: `seq` is per-send, not per-press

The pad streams continuously, so `seq` advances at 50 Hz while you move and 2 Hz when
idle. Packet loss is therefore `seq` gaps **within a run**, not the total range.

## Procedure

1. Flash `apps/tx` to the pad, `apps/rx` to the receiver. Pair at 1 m.
2. Pad on a stand at 1 m, antennas vertical, away from metal and your body.
3. Walk the RX away in 10 m steps, keeping line of sight.
4. At each step: move the left stick in a circle for 10 s, then hold still for 5 s.
5. Record the median `rssi`, and the pad's LED behaviour over 20 keyframes
   (green = ACK'd).
6. Repeat with `BLIP_LONG_RANGE` off, and with the other antenna variant.

Do not hold either board during the test; a hand absorbs 2.4 GHz.

## Record sheet

| Distance | Variant | LR | Keyframes ACK'd / 20 | RSSI (dBm) | Notes |
|---|---|---|---|---|---|
| 10 m | E | on | | | |
| 50 m | E | on | | | |
| 100 m | E | on | | | |
| 200 m | E | on | | | |
| 500 m | E | on | | | |

## Automated capture

```bash
idf.py -C firmware/apps/rx monitor | tee range.log
python3 tools/range_plot.py range.log --csv range.csv
```

The tool reports count, min/median/max RSSI, and in-run `seq` gaps, and writes a CSV of
`uptime_s,seq,rssi`.

## Interpreting results

| Symptom | Likely cause |
|---|---|
| RSSI worse than −60 dBm at 1 m | antenna keep-out violated, or the pigtail is damaged |
| RSSI fine, keyframes fail | channel mismatch, or only one end has LR enabled |
| Range halves when rotated 90° | cross-polarisation — align the antennas |
| Stream is choppy at close range | 3V3 sag during TX, or the pot rail is browning out the ADC |
| Works on USB, fails on battery | buck dropout; scope VBAT_F during a burst |

## Comparing variants fairly

Same channel, same LR setting, same height and orientation, same day. Log the weather;
humidity and foliage matter at 2.4 GHz.
