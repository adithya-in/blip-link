# Bring-up checklist

Tick boxes, write failures down. The buck and the gated analog rail are where first
boards die.

## A. Before power

- [ ] Visual: module pin 1 orientation, no bridges on the 1.27 mm pads.
- [ ] 3V3 to GND is not a short (hundreds of kΩ or more).
- [ ] VBAT_F to GND is not a short.
- [ ] D+/D− not shorted to each other or to GND.
- [ ] Buck: L1 installed, SW node not shorted to GND, feedback divider values correct
      (100 k / 30.1 k).
- [ ] `-I` variant: no copper under the module antenna area.

## B. First power — bench supply, 8.4 V, 300 mA limit

Do **not** connect a LiPo for the first power-up.

- [ ] Current with no firmware: <20 mA (buck + LEDs), nothing hot.
- [ ] 3V3 = 3.32 V ± 0.05 V.
- [ ] `3V3_A` = **0 V** at boot (rail is gated — this is the test that catches a
      mis-wired Q1).
- [ ] EN = 3.3 V; press RESET → EN drops and returns.
- [ ] IO0 = 3.3 V (not in download mode); IO45 and IO46 low.
- [ ] No audible/thermal issue on the buck at 8.4 V; SW node should look like a square
      wave, not ringing past 10 V.

## C. USB

- [ ] Plug USB-C into a computer: a serial port appears.
- [ ] `idf.py -p <port> flash monitor` works; the app boots.
- [ ] With USB only (no battery supply) the board still runs — that proves D1.
- [ ] If no port: D+/D− swapped, CC resistors missing, or the ESD part mis-wired.

## D. Analog front end

- [ ] After boot, `3V3_A` = 3.3 V (IO21 pulled low by firmware).
- [ ] Each axis rests near 0 with the stick centred; full deflection reaches ±127.
- [ ] Pot wipers sweep 0.0 V → 3.3 V (measure at the connector).
- [ ] No axis jitters more than ±2 counts at rest; if it does, check the 100 nF and the
      ferrite.
- [ ] Battery reading matches a multimeter ×1.0 (divider is 3.128:1) within 0.1 V.

## E. Radio and pairing

- [ ] Both boards report the same channel.
- [ ] Hold switch 1 on both at boot → both print `paired with ...`.
- [ ] Pad streams: RX prints `PAD seq=... rssi=... lx=...` lines.
- [ ] Green LED on the pad pulses once per second (keyframe ACK'd).
- [ ] Unplug the RX: pad LED goes red on the next keyframe within ~2 s.
- [ ] RSSI at 1 m: −35…−50 dBm.

## F. Battery operation

- [ ] With a charged 2S pack, the board boots and streams.
- [ ] 3V3 stays above 3.15 V during TX bursts at 8.4 V, 7.4 V and 6.6 V input.
- [ ] Pack voltage reads correctly at all three levels.
- [ ] Current draw while streaming: ≈ 60–80 mA from the pack.
- [ ] Balance lead (J3) is wired straight through and does not touch the circuit.

## Common failures

| Symptom | Check first |
|---|---|
| 3V3 dead | buck EN divider, L1 orientation, feedback resistor values |
| 3V3 = 8.4 V | high-side FET shorted / wrong pinout on U2 |
| Boot loop | 3V3 sag at boot; add output capacitance |
| No serial port | USB D+/D− swapped, CC resistors, USBLC6 pinout |
| Axis stuck at 0 or 4095 | `3V3_A` off (IO21 not driven), or wiper not connected |
| Axis noisy | 100 nF missing, rail not filtered, pot value too high |
| Works on USB, browns out on battery | buck dropout at low pack voltage; add bulk capacitance |
| Pairs but no packets | channel or LR mismatch |
