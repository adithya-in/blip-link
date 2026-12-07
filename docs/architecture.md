# Architecture

One board, two roles. The TX samples sticks and streams; the RX decodes and logs.

```
   ┌────────────────────────────────────────────────────────────┐
   │ BLIP PAD (TX)                                              │
   │                                                            │
   │  boot → GPIO, rail OFF → blip_init → ADC init              │
   │       → rail ON (IO21 low) → 10 ms settle                  │
   │       → peer from NVS, else 20 s pairing window            │
   │       → loop @ 50 Hz:                                      │
   │            sample 4 axes (×4 avg) + 2 pots                 │
   │            read 4 buttons, battery every 10th frame        │
   │            changed?  → send (no ACK)                       │
   │            idle?     → send at 2 Hz                        │
   │            frame%50  → send with ACK + LED                 │
   └───────────────────────────┬────────────────────────────────┘
                               │ ESP-NOW, 10-byte payload
                               ▼
   ┌────────────────────────────────────────────────────────────┐
   │ BLIP RX                                                    │
   │  decode → log → green LED while packets arrive (<300 ms)   │
   │  heartbeat every 10 s: packet count + RSSI                 │
   └────────────────────────────────────────────────────────────┘
```

## Payload

`blip_pad_state_t` (10 bytes, `components/blip/include/blip_pad.h`):

| Field | Bytes | Notes |
|---|---|---|
| ver | 1 | 1 |
| axis[6] | 6 | −127…127, order LX, LY, RX, RY, P1, P2 |
| buttons | 1 | bit0 SW1, bit1 SW2, bit2 stick L, bit3 stick R |
| vbat_mv | 2 | pack millivolts |

The link layer wraps this in the 16-byte BLIP header (see `protocol.md`), so a stream
frame is 26 bytes on air. At 50 Hz that is 1.3 kB/s — nothing, even in LR mode
(512 kbps).

## Why ACK only on keyframes

A 90 ms ACK wait at 50 Hz would cap the stream at ~11 Hz. So stream frames are
fire-and-forget (ESP-NOW is reliable enough at this rate and the next frame supersedes
the lost one), and one frame per second is ACK'd. That keyframe is the link-health
signal: green pulse good, red pulse means the pad is out of range.

## Power

| Block | Current | Notes |
|---|---|---|
| S3 idle, radio on | ~40 mA | |
| S3 streaming @50 Hz | ~100–150 mA avg | TX bursts are short |
| Six 10 kΩ pots | 2 mA | **only** when the rail is on |
| Buck quiescent | ~0.2 mA | |
| **Total, streaming** | **≈ 150 mA @ 3.3 V** | ≈ 65 mA from a 7.4 V pack |

A 1000 mAh 2S pack gives roughly **12–14 hours** of streaming. The rail-off trick
matters more than it looks: without it, 2 mA of pot current would be 30 % of the
idle budget.

## Buck

`TPS562201`: 4.5–17 V in, 3.32 V out (100 k / 30.1 k), 2 A. At 8.4 V → 3.3 V and
150 mA it is ~88 % efficient, i.e. ~0.07 W of heat instead of an LDO's ~0.75 W.

Duty cycle at the worst case (6.0 V pack, full load): 55 %. Fine at 580 kHz with a
4.7 µH inductor.

## Deliberately not implemented

| Feature | Why not |
|---|---|
| Deep sleep | A stick move can't wake the chip; a session device should just run |
| On-board 2S charger | Balance charging + 8.4 V CV is a separate, safety-critical design |
| ADS1115 | The S3's 12-bit ADC with deadzone is plenty for sticks |
| Encryption | Next hardening step; see `protocol.md` § Security |
