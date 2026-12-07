# Architecture

BLIP is two roles on one piece of hardware. The only thing that differs between a TX
and an RX is which firmware image is flashed.

```
                    ┌──────────────────────────────────────────┐
                    │              BLIP TX                     │
                    │                                          │
  button (IO3) ────▶│ boot → init radio → load peer (NVS)      │
                    │      → [pair if needed]                  │
                    │      → send EVENT (ACK, 4 attempts)      │
                    │      → LED green/red                     │
                    │      → deep sleep, wake on IO3 low       │
                    └──────────────────┬───────────────────────┘
                                       │ ESP-NOW unicast
                                       │ 16 B header + ≤200 B payload
                                       ▼
                    ┌──────────────────────────────────────────┐
                    │              BLIP RX                     │
                    │                                          │
                    │ init radio → load peer → pair if needed  │
                    │ on frame: verify CRC → dedupe → ACK      │
                    │           → callback: LED + UART log     │
                    │ heartbeat every 10 s: counters + RSSI    │
                    └──────────────────────────────────────────┘
```

## Firmware layers

```
apps/tx, apps/rx          role logic: pins, LEDs, sleep, logging
      │
components/blip           link layer
      │                   ├─ framing + CRC-16
      │                   ├─ ACK, retry with backoff, dedupe
      │                   ├─ pairing (broadcast request → unicast ack)
      │                   ├─ peer MAC in NVS
      │                   └─ RSSI, counters
      │
ESP-IDF                   esp_now, esp_wifi (802.11 LR PHY), nvs, esp_timer
```

### TX state machine

| State | Entry | Exit |
|---|---|---|
| `BOOT` | power-on or GPIO wake | configure pins, `blip_init()` |
| `PAIR` | no peer in NVS **or** button held ≥ 2.5 s | peer stored, or 20 s timeout → `ERROR` |
| `SEND` | peer available | ACK received → `OK`; retries exhausted → `ERROR` |
| `OK` | ACK | green LED ×3 → `SLEEP` |
| `ERROR` | timeout / no peer | red LED ×5–8 → `SLEEP` (stays awake to allow re-pair) |
| `SLEEP` | done | `esp_deep_sleep_start()`, wake on IO3 low |

Deep sleep is deliberately the default: a button press is an event, and the board
should be invisible between events. Set `TX_DEEP_SLEEP 0` in `apps/tx/main/main.c`
for bench testing (the board then idles instead of sleeping).

### RX state machine

`BOOT → PAIR (if unpaired) → LISTEN` forever. The RX never sleeps: it must hear the
packet. Its power budget is dominated by the 802.11 receive window, not the CPU.

## Timing budget (typical, LR off)

| Step | Time |
|---|---|
| Deep-sleep wake + GPIO config | ~1 ms |
| `esp_wifi_init` + `esp_now_init` | 60–120 ms |
| NVS read of peer MAC | ~2 ms |
| Frame TX → RX callback | 2–5 ms |
| ACK → TX event group | 2–5 ms |
| LED feedback | 120 ms |
| **Press → RX LED** | **≈ 70–140 ms** (dominated by radio init) |

If you need faster reaction, replace deep sleep with light sleep + modem sleep, at the
cost of ~0.5 mA idle.

## Power budget

| Block | Idle (TX asleep) | Active |
|---|---|---|
| ESP32-C3 deep sleep | 5 µA | — |
| AP2112 LDO quiescent | 55 µA | 55 µA |
| Button pull-up (100 kΩ) | 33 µA | 0 µA (pressed) |
| LEDs | 0 | 1–2 mA each |
| Wi-Fi TX burst (peak) | — | ~330 mA @ 3.3 V |
| **Total** | **≈ 95 µA** | **≈ 100 mA avg over ~150 ms** |

A 500 mAh LiPo therefore lasts roughly **7 months** between presses, or ~1 000 presses
if each press costs ~150 ms at 100 mA.

## Why ESP-NOW and not Wi-Fi/BLE

- No association, no DHCP, no AP — two boards and a button.
- ~2 ms latency, 250 B (v1) / 1470 B (v2) frames, ACK-able at the link layer.
- LR PHY gives ~4 dB more sensitivity, i.e. 2–2.5× the range of 802.11b, at
  512/256 kbps — plenty for events.
- Deep sleep is cheap and the wake path is short.

BLE would need connection intervals (≥7.5 ms) and a central/peripheral role split;
Wi-Fi would need infrastructure. ESP-NOW is the smallest thing that works.
