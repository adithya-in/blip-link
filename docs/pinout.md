# Pin map — rev B (`ESP32-S3-WROOM-1U-N4R8`)

Pins are chosen by **physical position** on the module, not just by function: analog
inputs occupy one continuous run, all digital inputs the next, then outputs. Follow
the module counter-clockwise from the top-left corner and the board almost routes
itself.

```
                 ┌──────────────────────┐
   IO4   pin  4 ─┤ ●                    ├─ 39  IO1        (free)
   IO5   pin  5 ─┤                      ├─ 38  IO2        (free)
   IO6   pin  6 ─┤      ESP32-S3        ├─ 37  IO43  UART TX
   IO7   pin  7 ─┤      WROOM-1U        ├─ 36  IO44  UART RX
   IO8   pin 12 ─┤                      ├─ 33  IO40  (free)
   IO9   pin 17 ─┤                      ├─ 28  IO35  PSRAM
   IO10  pin 18 ─┤                      ├─ 27  IO0   BOOT
   IO11  pin 19 ─┤                      ├─ 26  IO45  strap
   IO12  pin 20 ─┤                      ├─ 25  IO48  LED ERR
   IO13  pin 21 ─┤                      ├─ 24  IO47  LED STAT
   IO14  pin 22 ─┤                      ├─ 23  IO21  RAIL EN
   IO19  pin 13 ─┤                      ├─ 16  IO46  strap
   IO20  pin 14 ─┤                      ├─ 15  IO3   strap
                 └──────────────────────┘
                    pins 1-3, 8-11 above,  28-42 right side
```

## Analog inputs — pins 4, 5, 6, 7, 12, 17, 18

| Signal | GPIO | Pin | ADC | Connector |
|---|---|---|---|---|
| Left stick X | **IO4** | 4 | ADC1_CH3 | J4-3 |
| Left stick Y | **IO5** | 5 | ADC1_CH4 | J4-4 |
| Right stick X | **IO6** | 6 | ADC1_CH5 | J5-3 |
| Right stick Y | **IO7** | 7 | ADC1_CH6 | J5-4 |
| Pot 1 | **IO8** | 12 | ADC1_CH7 | J6-2 |
| Pot 2 | **IO9** | 17 | ADC1_CH8 | J7-2 |
| Battery sense | **IO10** | 18 | ADC1_CH9 | R12/R13 |

Pins 4–7 are four consecutive pads on the left edge: two stick connectors, four
1 kΩ/100 nF filters, one short bus. Pins 12, 17, 18 continue the run around the
bottom-left corner for the pots and the 2S divider.

ADC1 only — ADC2 (IO11–IO20) is unavailable while Wi-Fi/ESP-NOW is running, and
IO3 (ADC1_CH2) is a strapping pin.

## Digital inputs — pins 19, 20, 21, 22

| Signal | GPIO | Pin | Connector |
|---|---|---|---|
| Switch 1 | **IO11** | 19 | J8 → GND, 100 kΩ pull-up |
| Switch 2 | **IO12** | 20 | J9 → GND, 100 kΩ pull-up |
| Left stick button | **IO13** | 21 | J4-5 |
| Right stick button | **IO14** | 22 | J5-5 |

Four consecutive pads. All RTC-capable, so any of them can wake the chip later.

## Outputs and buses

| Signal | GPIO | Pin | Note |
|---|---|---|---|
| Analog rail enable | **IO21** | 23 | Q1 gate, active low |
| Status LED (green) | **IO47** | 24 | 470 Ω |
| Error LED (red) | **IO48** | 25 | 470 Ω |
| UART0 TX / RX | **IO43 / IO44** | 37 / 36 | TP3 / TP4 |
| USB D− / D+ | **IO19 / IO20** | 13 / 14 | USB-C, bottom-left |
| BOOT | **IO0** | 27 | 10 kΩ pull-up + button |
| RESET | **EN** | 3 | 10 kΩ + 1 µF + button |

## Pins you must not use

| Pin | Why |
|---|---|
| IO3 (15) | strapping — JTAG source, floating at reset |
| IO45 (26) | strapping — VDD_SPI, must stay low for 3.3 V flash |
| IO46 (16) | strapping — boot mode, must not be pulled high |
| IO26–IO32 | SPI0/1 flash bus |
| IO33–IO37 | 8 MB octal PSRAM on the `R8` part |
| IO1, IO2 | free, but on the far corner — keep them as spares |
| IO15–IO18 | free spares (ADC2: digital only) |
| IO38–IO42 | free spares (digital only) |

## Connectors

| Ref | Pinout |
|---|---|
| J4, J5 (stick, 1×5) | 1 `3V3_A` · 2 `GND` · 3 X · 4 Y · 5 stick button |
| J6, J7 (pot, 1×3) | 1 `3V3_A` · 2 wiper · 3 `GND` |
| J8, J9 (switch, 1×2) | 1 signal · 2 `GND` |
| J2 | XT30, 2S pack main |
| J3 | JST-XH 3-pin, 2S balance lead (pass-through) |

## Wiring the inputs

### Potentiometer (3 terminals)

```
   J6 / J7                          pot
   1  3V3_A  ────────────────────  end A  (outer)
   2  wiper  ────────────────────  centre terminal
   3  GND    ────────────────────  end B  (outer)
```

- Outer terminals = track ends, centre = wiper. With a DMM: constant ~10 kΩ across the
  outer pair, 0 → 10 kΩ from wiper to each end as you turn.
- Clockwise direction backwards? Swap pins 1 and 3.
- **Always feed it from `3V3_A`, never `3V3`** — the gated rail is what keeps the wiper
  out of the ADC's forbidden 1.4–2.0 V window during boot.
- A pot used as a 2-terminal variable resistor will leave the ADC pin floating. Use all
  three wires.

### Toggle switch (SPDT, 3 tabs)

```
   J8 / J9                          toggle
   1  signal  ───────────────────  COM (common)
   2  GND     ───────────────────  NO  (normally open)
                                   NC  (unused)
```

- Identify COM with a continuity beeper: it connects to either of the other tabs
  depending on the lever.
- Lever toward NO → input at GND → firmware sees `0` (active). Toward NC → 100 kΩ
  pull-up → `1`.
- To invert, move the GND wire from NO to NC instead of touching firmware.
- Leave the third tab open. Do not wire it to 3V3 — the pull-up is already fitted.
- An **illuminated** toggle often has a lamp pin rather than a second contact. Check the
  datasheet; the lamp goes to 3V3 through a resistor, never to the input header.

## Analog rail

`3V3` → FB1 ferrite → **Q1 (AO3401A)** → `3V3_A` → C13 10 µF + C14 100 nF → J4–J7.

R10 (100 kΩ) holds Q1's gate at 3V3, so the pot rail is **off at boot**. That is
deliberate: the S3 requires ADC pins to be ≤1.4 V or ≥2.0 V for the first 5 ms after
power-up, and a centred stick sits at ~1.65 V. Firmware drives IO21 low after ADC
init to switch the rail on. It also removes the 2 mA idle draw of six 10 kΩ pots.

## LED truth table

| Pattern | Meaning |
|---|---|
| Green 30 ms, once per second | keyframe ACK'd (link healthy) |
| Red 100 ms, once | keyframe not ACK'd (no peer / out of range) |
| Red 3× at boot | pairing window open |
| Green 3× at boot | paired, peer stored |
