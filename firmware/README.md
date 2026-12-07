# Firmware

Two ESP-IDF 5.2 projects sharing one component.

```
components/blip/   link layer: framing, CRC, ACK/retry, dedupe, pairing, NVS
apps/tx/           button → send → deep sleep
apps/rx/           receive → LED → UART log
```

## Build

```bash
. $IDF_PATH/export.sh          # or use the ESP-IDF terminal

cd apps/tx
idf.py set-target esp32c3
idf.py build flash monitor
```

Repeat in `apps/rx`. Both projects pick up `components/` via `EXTRA_COMPONENT_DIRS`,
so a change to `blip.c` rebuilds both.

`idf.py set-target` regenerates `sdkconfig` from `sdkconfig.defaults`, which is why
`sdkconfig` is git-ignored: the defaults are the source of truth.

## Configuration

`idf.py menuconfig` → **BLIP link**:

| Option | Default | Notes |
|---|---|---|
| `BLIP_CHANNEL` | 1 | both ends must match |
| `BLIP_LONG_RANGE` | y | 802.11 LR PHY, both ends must match |
| `BLIP_ACK_TIMEOUT_MS` | 90 | per attempt |
| `BLIP_TX_RETRIES` | 3 | after the first attempt |

Board-level defaults live in each app's `sdkconfig.defaults`: 4 MB flash, single-app
partition table, console on the native USB-Serial-JTAG, 1 kHz tick.

## TX behaviour

1. Cold boot: configure GPIOs, optional 2.5 s long-press → forget peer + pair.
2. Load peer MAC from NVS; if missing, open a 20 s pairing window.
3. Send `EVENT` with the payload `press` (or `boot` on a cold boot), ACK required.
4. Green blink ×3 on ACK, red ×5 on failure, red ×8 if never paired.
5. `esp_wifi_stop()` → GPIO deep sleep on IO3 low.

Set `TX_DEEP_SLEEP 0` in `apps/tx/main/main.c` to keep the board awake while testing
with a serial monitor — deep sleep drops the USB connection, and you will lose the log.

## RX behaviour

1. Load peer; if missing (or button held at boot), open a 30 s pairing window.
2. Listen. On a valid `EVENT`: log one line and blink green for 80 ms.
3. Heartbeat every 10 s: `alive tx=0 rx=42 rssi=-71`.

The callback only sets a flag; the LED is driven from `app_main` so the Wi-Fi task is
never blocked by a delay.

## Adding a message type

1. Add a value to `blip_msg_t` (do not renumber existing ones).
2. Send it with `blip_send_peer(BLIP_MSG_X, buf, len, true)`.
3. Handle it in the RX callback; unknown types are logged, not dropped.

Payloads are opaque bytes, 0–200. Keep them `#pragma pack`ed or use explicit
little-endian serialisation if they cross firmware versions.

## Notes and gotchas

- **Deep sleep kills USB.** That is normal; the board is meant to run on a battery.
  For bench work either set `TX_DEEP_SLEEP 0` or use the UART test pads with a USB-UART
  adapter.
- **Channel mismatch is silent.** ESP-NOW will happily transmit on the wrong channel
  and never receive an ACK. Check `LISTENING`/`up, ch N` on both boards.
- **One peer per board.** `components/blip` stores a single peer MAC. Multi-peer is a
  small change (`esp_now_add_peer` already supports 20) but not needed for a link.
- **No encryption.** See `docs/protocol.md` § Security before using this for anything
  that matters.
- **ESP-IDF version.** Written against 5.2 (CI uses the `espressif/idf:v5.2.2` image).
  The ESP-NOW callback signatures changed in 5.0; 4.x will not compile.
