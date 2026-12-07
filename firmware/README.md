# Firmware

Two ESP-IDF 5.2 projects sharing one component, both built for `esp32s3`.

```
components/blip/        link layer: framing, CRC, ACK/retry, dedupe, pairing, NVS
components/blip/.../blip_pad.h   the 10-byte pad payload (shared by tx and rx)
apps/tx/                read 6 ADC channels + 4 buttons, stream at 50 Hz
apps/rx/                decode, log, link LED
```

## Build

```bash
. $IDF_PATH/export.sh

cd apps/tx
idf.py set-target esp32s3
idf.py build flash monitor
```

Repeat in `apps/rx`. `set-target` regenerates `sdkconfig` from `sdkconfig.defaults`,
so `sdkconfig` stays out of git.

## Configuration

`idf.py menuconfig` → **BLIP link**:

| Option | Default | Notes |
|---|---|---|
| `BLIP_CHANNEL` | 1 | both ends must match |
| `BLIP_LONG_RANGE` | y | 802.11 LR PHY |
| `BLIP_ACK_TIMEOUT_MS` | 90 | per attempt |
| `BLIP_TX_RETRIES` | 3 | keyframes only |

## TX behaviour

1. Boot: GPIOs up, analog rail **off** (`IO21` high), peer loaded from NVS.
2. ADC1 init, then rail on (`IO21` low), 10 ms settle.
3. If unpaired (or SW1 held 2.5 s at boot): 20 s pairing window.
4. Stream: sample 6 axes ×4, 4 buttons, battery every 10th frame.
   - state changed → send immediately (≈50 Hz)
   - idle → 2 Hz keepalive
   - every 50th frame → ACK'd keyframe (green/red LED)
5. No sleep. The pad is a session device; use the power switch.

## RX behaviour

Decode `blip_pad_state_t`, log one line per packet, keep the green LED lit while
packets arrive (300 ms timeout). Heartbeat every 10 s.

Log line:

```
I (4310) blip-rx: PAD seq=212 rssi=-61 lx=12 ly=-3 rx=0 ry=0 p1=-127 p2=127 btn=0x01 batt=7.94V
```

## Notes

- **ADC2 is unusable** with Wi-Fi on. Every analog input is on ADC1 (IO4–IO10).
- **Analog rail gating is required**, not cosmetic: the S3 wants ADC pins ≤1.4 V or
  ≥2.0 V during the first 5 ms after power-up, and a centred stick is ~1.65 V.
- **`blip` is unchanged** from the C3 version; only the app layer knows about sticks.
- **GPIO33–37 are PSRAM** on the `R8` module, and GPIO26–32 are flash. The pin map
  avoids all of them.
- **Deep sleep is not implemented.** Adding it means using an RTC-capable button
  (IO11–IO14 all are) and re-initialising the ADC + rail on wake.
