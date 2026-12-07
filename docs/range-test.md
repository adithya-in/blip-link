# Range test

Goal: turn "it works" into numbers you can compare across antenna variants, channels
and firmware settings.

## What the RX prints

Every valid frame produces one line on the console (USB-Serial-JTAG, 115200 8N1 on the
UART pads):

```
I (9012) blip-rx: EVENT seq=42 rssi=-71 len=5 payload="press"
```

The machine-readable part is `seq=`, `rssi=` and `len=`. The heartbeat line every 10 s
also contains `rssi=` and counters:

```
I (19012) blip-rx: alive tx=0 rx=42 rssi=-71
```

## Procedure

1. Flash `apps/tx` and `apps/rx`. Pair them at 1 m.
2. Put the TX in a fixed spot at 1 m height, antenna vertical, away from metal.
3. Walk the RX away in 10 m steps, keeping line of sight.
4. At each step, press TX **20 times**; count green (ACK'd) vs red (failed) blinks.
5. Record the RX's `rssi=` values (last packet of the step is fine) and the success
   count.
6. Repeat with `BLIP_LONG_RANGE` off, then with the other antenna variant.

Do not test while holding both boards; your body absorbs 2.4 GHz. Put them on wooden
or plastic stands.

## Record sheet

| Distance | Variant | LR | TX attempts | ACK'd | RSSI (dBm) | Notes |
|---|---|---|---|---|---|---|
| 10 m | I | on | 20 | | | |
| 50 m | I | on | 20 | | | |
| 100 m | I | on | 20 | | | |
| 200 m | I | on | 20 | | | |
| 10 m | E | on | 20 | | | |
| 100 m | E | on | 20 | | | |
| 500 m | E | on | 20 | | | |

Copy this table into a PR when you have real numbers; it is the most valuable file in
the repo.

## Automated capture

```bash
# macOS/Linux: capture the RX console to a file
idf.py -C firmware/apps/rx monitor | tee range.log
# in another terminal, or after the walk:
python3 tools/range_plot.py range.log --csv range.csv
```

The tool prints a summary (count, min/median/max RSSI, packet-loss estimate from `seq`
gaps) and writes a CSV of `uptime_s,seq,rssi`. If `matplotlib` is installed it also
writes `range.png`.

Sample output:

```
frames: 412   rssi: min -88  median -71  max -42
seq range: 1..418  (6 missing)
wrote range.csv
```

`seq` gaps include frames lost *and* TX deep-sleep restarts (seq resets to 1), so treat
the gap count as an upper bound on loss.

## Interpreting results

| Symptom | Likely cause |
|---|---|
| 1 m RSSI worse than −60 dBm | antenna keep-out violated, or module antenna under a battery/metal |
| RSSI fine, ACKs fail | channel mismatch, or the RX is not running the same LR setting |
| Range halves when you rotate 90° | cross-polarisation — align the antennas |
| Range collapses near a wall | 2.4 GHz attenuation; try a different channel |
| Works on USB, fails on battery | rail sag during TX burst; scope the 3.3 V rail |
| ACKs fail only on the `-E` variant | pigtail damaged, SMA not grounded, or antenna is not 2.4 GHz |

## Comparing variants fairly

- Same channel, same LR setting, same orientation, same height, same day.
- Do not compare a test through a window with one through a wall.
- Log the weather: humidity and foliage matter at these frequencies.
