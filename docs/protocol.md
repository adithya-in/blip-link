# BLIP link protocol v1

A thin, boring, debuggable layer on top of ESP-NOW. ESP-NOW already gives us
addressing, FCS and (optionally) encryption; BLIP adds framing, acknowledgement,
retry and dedupe so the application can say "did it arrive?".

## Frame

Little-endian, 16-byte header followed by 0–200 bytes of payload
(total ≤ 216 bytes, comfortably inside ESP-NOW v1's 250-byte limit and v2's 1470).

| Offset | Size | Field | Notes |
|---|---|---|---|
| 0 | 2 | magic | ASCII `BL` (0x42 0x4C) |
| 2 | 1 | version | `1` |
| 3 | 1 | type | see table |
| 4 | 4 | seq | per-sender counter, wraps |
| 8 | 4 | uptime_ms | `esp_timer_get_time() / 1000`, 32-bit wrap |
| 12 | 1 | flags | bit 0 = `ACK_REQ`, bit 1 = `RETRY` |
| 13 | 1 | len | payload length, 0–200 |
| 14 | 2 | crc16 | CRC-16/CCITT-FALSE over bytes 0–13 **then** the payload |
| 16 | n | payload | opaque to the link layer |

CRC parameters: poly `0x1021`, init `0xFFFF`, no reflection, xorout `0x0000`.
(ESP-NOW also has an 802.11 FCS; the app CRC catches framing bugs during bring-up
and documents intent. It is not a security feature.)

## Message types

| Value | Name | Payload | Direction |
|---|---|---|---|
| 1 | `PAIR_REQ` | 6-byte node id | broadcast |
| 2 | `PAIR_ACK` | 6-byte node id | unicast reply |
| 3 | `EVENT` | app-defined | unicast, ACK requested |
| 4 | `ACK` | empty | unicast reply |
| 5 | `BEACON` | empty or app data | broadcast, no ACK |

`EVENT` is the only message the demo apps use; the rest is link plumbing. Payloads
are app-defined, up to 200 bytes. The pad sends a 10-byte `blip_pad_state_t`
(6 axes, buttons, pack voltage) — see `firmware/components/blip/include/blip_pad.h`.

## Pairing

```
   TX (unpaired)                                    RX (unpaired)
        │                                                │
        │  PAIR_REQ (broadcast, node id)                 │  window open
        ├───────────────────────────────────────────────▶│
        │                                                │  save TX MAC → NVS
        │◀──────────────  PAIR_ACK (unicast, node id) ───┤
        │  save RX MAC → NVS                             │
        │                                                │
        ▼ both paired                                    ▼
```

- Both roles run the **same** `blip_pair()`: each broadcasts `PAIR_REQ` every ~400 ms
  and replies to requests it hears. If both are in the window, both pair in one round.
- The window is only open while `blip_pair()` is running (20 s on TX, 30 s on RX), so a
  stray board cannot pair itself to you later.
- The peer MAC is written to NVS namespace `blip`, key `peer`. Erase it with
  `blip_peer_clear()` (or `idf.py erase-flash`).
- No secret is exchanged. Pairing is identity, not authentication.

## Acknowledgement and retry

1. Sender assigns `seq = ++counter`, sets `ACK_REQ`, sends.
2. Any receiver of a unicast frame with `ACK_REQ` queues an `ACK` with the same `seq`
   (queued to a worker task, never sent from the Wi-Fi callback).
3. Sender waits `CONFIG_BLIP_ACK_TIMEOUT_MS` (default 90 ms) for an `ACK` with a
   matching `seq`.
4. On timeout: retry with `RETRY` set, up to `CONFIG_BLIP_TX_RETRIES` (default 3).
5. Broadcast frames are never ACK'd.

Because the same `seq` is reused on retries, the receiver dedupes on `(src, seq)`:
it still sends the ACK, but delivers the payload to the app only once. That makes
retries idempotent.

## Timing

| Parameter | Default | Kconfig |
|---|---|---|
| Channel | 1 | `BLIP_CHANNEL` |
| ACK timeout | 90 ms | `BLIP_ACK_TIMEOUT_MS` |
| Retries | 3 | `BLIP_TX_RETRIES` |
| 802.11 LR PHY | on | `BLIP_LONG_RANGE` |

Expected success rate at 100 m, line of sight, LR on: > 99 % after retries. At the
edge of range the retry counter is your range indicator — log `blip_tx_count()` vs
the number of presses.

## Security (read this)

**v1 is unencrypted.** Anyone with an ESP32 and the right code can inject `EVENT`
frames or impersonate a peer. Use it for lights, bells, telemetry, toys.

To harden:

1. `esp_now_set_pmk()` with a 16-byte primary master key.
2. Set `peer.encrypt = true` and a 16-byte LMK (per peer) in `add_peer()`.
3. Store both in NVS, provision them out-of-band (USB serial command, not over the air).
4. Then add replay protection (monotonic counter per peer, not just dedupe).

Tracked in the roadmap; deliberately not in v1 so the first bring-up has fewer
moving parts.
