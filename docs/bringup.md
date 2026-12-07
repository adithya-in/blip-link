# Bring-up checklist

Print this, tick boxes, write the failures down. Most "dead board" reports are one of
the first five lines.

## A. Before power

- [ ] Visual: module pin 1 orientation matches the silkscreen; no solder bridges on the
      0.4 mm pads (use a microscope, not vibes).
- [ ] Continuity: 3V3 to GND is **not** a short (a few hundred kΩ or more).
- [ ] Continuity: VBUS to GND is not a short.
- [ ] Continuity: D+ / D− do not touch each other or GND.
- [ ] Continuity: IO3 to GND reads open with the button released.
- [ ] Straps: IO2 and IO8 are not loaded (measure > 100 kΩ to GND).
- [ ] `-I` variant: no copper under the antenna area, module flush with the edge.
- [ ] `-E` variant: pigtail clicked in, SMA shell bonded to board GND.

## B. First power (bench supply, 5 V, 100 mA limit)

- [ ] Current at 5 V with no firmware: 1–10 mA (LDO + LEDs), no heat.
- [ ] TP_3V3 = 3.30 V ± 0.05 V.
- [ ] EN = 3.3 V; press RESET → EN drops to 0 V and returns.
- [ ] IO9 = 3.3 V (not in download mode); IO2 and IO8 high.
- [ ] If battery fitted: charging current ≈ 500 mA with a depleted cell, 0 mA when full.

## C. USB enumeration

- [ ] Plug USB-C into a computer: a new serial port appears
      (`/dev/cu.usbmodem*` on macOS, `ls /dev/ttyACM*` on Linux).
- [ ] `idf.py -p <port> flash monitor` reaches the bootloader; the app starts.
- [ ] Console prints `blip-tx` / `blip-rx` banner with the MAC.
- [ ] If no port appears: check D+/D− swap, the 5.1 kΩ CC resistors, and the ESD part.

## D. Radio

- [ ] Both boards report the same channel.
- [ ] Pair at 1 m: hold the button on both at boot; both print `paired with ...`.
- [ ] Press TX: RX prints `EVENT ... payload="press"` and blinks green.
- [ ] TX LED is green (ACK'd), not red.
- [ ] RSSI at 1 m is −35…−50 dBm. Worse than −60 → antenna/layout problem.
- [ ] Remove USB from both, run on battery: same behaviour, 3V3 never dips below 3.0 V
      during a TX burst (scope it, 10 µs/div).

## E. Power and sleep

- [ ] TX asleep: total current ≈ 95 µA (5 µA MCU + LDO + 100 kΩ pull-up).
- [ ] Button press wakes TX, sends, sleeps again within ~1 s.
- [ ] Hold button 3 s at boot on both boards → re-pairs (old peer is replaced).
- [ ] Battery voltage reported on IO0 matches a multimeter (± 0.1 V after calibration).

## F. Range

- [ ] 10 m, LOS, LR on: 20/20 ACKs.
- [ ] 100 m, LOS, LR on: ≥ 19/20 ACKs.
- [ ] Channels 1, 6 and 11 tried; pick the quietest for the final build.
- [ ] Record real numbers in a PR using the table in `range-test.md`.

## Common failures

| Symptom | Check first |
|---|---|
| No serial port | USB-C is power-only / CC resistors missing / D+ D− swapped |
| Boot loop, `invalid header` | flash size config, or module is an `-A` (ExpressLink) part |
| Won't boot at all | IO2 or IO8 loaded low at reset |
| Pairs, never ACKs | channel or LR setting mismatch |
| ACKs at 1 m, dies at 5 m | antenna keep-out violation, or battery under the antenna |
| Brownout on battery | rail sag; add bulk capacitance, check Q1 orientation |
| Deep sleep won't wake | IO3 must be an RTC GPIO and pulled up externally |
