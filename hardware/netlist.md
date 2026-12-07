# Netlist (rev B) — authoritative connection list

`ESP32-S3-WROOM-1U-N4R8`, 2S LiPo, buck to 3.3 V, 6 analog + 4 digital inputs.

- **Fit**: `All` · `Opt` = optional · `DNP` = footprint only · `I` / `E` = antenna variant.
- Module pads are identified by **name and pin number** (pin numbers from the
  ESP32-S3-WROOM-1 datasheet, Table 3-1).
- `I` uses `ESP32-S3-WROOM-1-N4R8` (PCB antenna); `E` uses `...-1U-N4R8` (U.FL).

## 1. 2S input and buck

Battery 6.0–8.4 V → fuse → `VBAT_F` → TPS562201. USB 5 V is diode-OR'd into the same
node so the board runs on the bench with no pack.

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| VBAT | `J2.+` | `F1.1` | All | XT30, pin 1 = + |
| GND | `J2.−` | `GND` | All | |
| VBAT_F | `F1.2` | `U2.VIN`, `R12.1`, `C1.1` | All | 3 A fuse |
| VBUS | `J1.VBUS` | `D1.A`, `C12.1`, `D2.5` | All | 5 V from host, ESD clamp rail |
| VBAT_F | `D1.K` | `U2.VIN` | All | SS14: USB powers the board with no battery; a 2S pack always wins |
| SW | `U2.SW` | `L1.1`, `C6.1` | All | keep this node tiny |
| +3V3 | `L1.2` | `U2.FB`, `R3.1`, `C3.1`, `C4.1`, `C5.1` | All | buck output node |
| FB | `U2.FB` | `R3.2`, `R4.1`, `C26.1` | All | 0.768 × (1 + 100k/30.1k) = 3.32 V |
| GND | `R4.2`, `C26.2`, `U2.GND`, `C1.2`, `C2.2`, `C3.2`, `C4.2`, `C5.2` | `GND` | All | |
| EN_BUCK | `U2.EN` | `R5.1` | All | |
| VBAT_F | `R5.2` | — | All | 100 kΩ pull-up, buck always enabled |
| BST | `U2.VBST` | `C6.2` | All | 100 nF bootstrap, pin 6 |
| VBAT_F | `C2.1` | `U2.VIN` | All | 100 nF at VIN, right at the pin |
| GND | `C2.2` | `GND` | All | |

Buck pin order (SOT-23-6 DDC): 1 GND, 2 SW, 3 VIN, 4 FB, 5 EN, 6 VBST.

## 2. 3.3 V distribution

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| +3V3 | `L1.2` | `C7.1`, `C8.1`, `C9.1`, `C10.1`, `U1.3V3` (pin 2) | All | 22 µF + 10 µF + 100 nF + 1 µF at the module |
| GND | `C7.2`–`C10.2`, `U1.GND` (1, 40, 41) | `GND` | All | EPAD soldered, 9 vias |
| +3V3 | `FB1.1` | — | All | ferrite 600 Ω @ 100 MHz, 1 A |
| 3V3_F | `FB1.2` | `Q1.S`, `R10.1` | All | Q1 source |
| 3V3_A | `Q1.D` | `C13.1`, `C14.1`, `J4.1`, `J5.1`, `J6.1`, `J7.1` | All | switched pot rail |
| GND | `C13.2`, `C14.2`, `J4.2`, `J5.2`, `J6.3`, `J7.3` | `GND` | All | |
| RAIL_EN | `Q1.G` | `R10.2`, `R11.1` | All | R10 100 kΩ to 3V3 = off at boot |
| RAIL_EN | `R11.2` | `U1.IO21` (pin 23) | All | 10 kΩ series; drive low to enable |

## 3. MCU, reset, boot

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| EN | `U1.EN` (3) | `R1.2`, `C11.1`, `SW1.2` | All | |
| +3V3 | `R1.1` | — | All | 10 kΩ |
| GND | `C11.2`, `SW1.1` | `GND` | All | |
| BOOT | `U1.IO0` (27) | `R2.2`, `SW2.2` | All | |
| +3V3 | `R2.1` | — | All | 10 kΩ, recommended by Espressif |
| GND | `SW2.1` | `GND` | All | |

## 4. USB-C

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| CC1 | `J1.CC1` | `R6.1` | All | |
| CC2 | `J1.CC2` | `R7.1` | All | |
| GND | `R6.2`, `R7.2` | `GND` | All | 5.1 kΩ each; without them a USB-C host gives no 5 V |
| USB_DP_B | `J1.D+` | `D2.1` | All | |
| USB_DP_M | `D2.6` | `R8.1` | All | |
| USB_DM_B | `J1.D−` | `D2.3` | All | |
| USB_DM_M | `D2.4` | `R9.1` | All | |
| USB_DP | `R8.2` | `U1.IO20` (14) | All | 0 Ω |
| USB_DM | `R9.2` | `U1.IO19` (13) | All | 0 Ω |
| GND | `D2.2`, `J1.GND`, `J1.SHIELD` | `GND` | All | |
| VBUS | `D2.5` | see §1 | All | |
| GND | `C12.2` | `GND` | All | 4.7 µF on VBUS |

## 5. Analog front end (×6)

Identical per channel. One row per signal.

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| STICK_LX | `R14.1` | `C15.1`, `U1.IO4` (4) | All | |
| — | `R14.2` | `J4.3` | All | 1 kΩ series at the module end |
| GND | `C15.2` | `GND` | All | 100 nF to GND at the pin |
| STICK_LY | `R15.1` | `C16.1`, `U1.IO5` (5) | All | |
| — | `R15.2` | `J4.4` | All | |
| GND | `C16.2` | `GND` | All | |
| STICK_RX | `R16.1` | `C17.1`, `U1.IO6` (6) | All | |
| — | `R16.2` | `J5.3` | All | |
| GND | `C17.2` | `GND` | All | |
| STICK_RY | `R17.1` | `C18.1`, `U1.IO7` (7) | All | |
| — | `R17.2` | `J5.4` | All | |
| GND | `C18.2` | `GND` | All | |
| POT1 | `R18.1` | `C19.1`, `U1.IO8` (12) | All | |
| — | `R18.2` | `J6.2` | All | |
| GND | `C19.2` | `GND` | All | |
| POT2 | `R19.1` | `C20.1`, `U1.IO9` (17) | All | |
| — | `R19.2` | `J7.2` | All | |
| GND | `C20.2` | `GND` | All | |

Pots and sticks are powered from `3V3_A` (see §2): wiper sweeps 0–3.3 V. The ADC's
12 dB range ends at ~2.9 V, so the top ~12 % of travel flattens — full deflection is
still reached, which is all a gamepad needs.

## 6. Digital inputs

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| SW1 | `U1.IO11` (19) | `R20.1`, `C22.1`, `J8.1` | All | |
| +3V3 | `R20.2` | — | All | 100 kΩ |
| GND | `C22.2`, `J8.2` | `GND` | All | |
| SW2 | `U1.IO12` (20) | `R21.1`, `C23.1`, `J9.1` | All | |
| +3V3 | `R21.2` | — | All | 100 kΩ |
| GND | `C23.2`, `J9.2` | `GND` | All | |
| STICK_L_SW | `U1.IO13` (21) | `R22.1`, `C24.1`, `J4.5` | All | optional |
| +3V3 | `R22.2` | — | All | 100 kΩ |
| GND | `C24.2` | `GND` | All | |
| STICK_R_SW | `U1.IO14` (22) | `R23.1`, `C25.1`, `J5.5` | All | optional |
| +3V3 | `R23.2` | — | All | 100 kΩ |
| GND | `C25.2` | `GND` | All | |

## 7. Battery sense (2S)

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| VBAT_F | `R12.1` | see §1 | All | 1 MΩ top |
| VBAT_SENSE | `R12.2`, `R13.1`, `C21.1`, `U1.IO10` (18) | — | All | 8.4 V → 2.69 V |
| GND | `R13.2`, `C21.2` | `GND` | All | 470 kΩ bottom, 5.7 µA drain |

`VBAT = Vadc × 3.128`. Alarm at 6.8 V (3.4 V/cell), cut off at 6.4 V (3.2 V/cell).

## 8. LEDs, test pads, antenna

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| LED_STAT | `U1.IO47` (24) | `R24.1` | All | |
| — | `R24.2` | `D3.A` | All | D3 green |
| GND | `D3.K` | `GND` | All | |
| LED_ERR | `U1.IO48` (25) | `R25.1` | All | |
| — | `R25.2` | `D4.A` | All | D4 red |
| GND | `D4.K` | `GND` | All | |
| +3V3 | `TP1` | — | All | |
| GND | `TP2` | — | All | |
| UART_TX | `TP3`, `U1.TXD0` (37) | — | All | IO43 |
| UART_RX | `TP4`, `U1.RXD0` (36) | — | All | IO44 |
| BOOT | `TP5` | `U1.IO0` | All | |
| VBAT_SENSE | `TP6` | `U1.IO10` | All | |
| — | `ANT1` | `U1` U.FL (on module) | E | 2.4 GHz 2 dBi dipole, IPEX MHF1 10 cm |
| GND | `J10` shell | `GND` | E | SMA bulkhead, short wide connection |

## 9. Unused / reserved

`IO1`, `IO2` (pin 39, 38), `IO15`–`IO18`, `IO38`–`IO42` are free spares. `IO3`,
`IO45`, `IO46` are strapping pins — **no connections**. `IO26`–`IO32` are the flash
bus and `IO33`–`IO37` belong to the octal PSRAM on the `R8` module — **never route
them**.

## 10. Power summary

| Rail | Source | Load |
|---|---|---|
| VBAT_F | 2S pack 6.0–8.4 V, 3 A fuse | buck input, charger lead |
| +3V3 | TPS562201, 2 A | S3 (≈500 mA TX peak), LEDs |
| 3V3_A | Q1, gated by IO21 | 6 pots ≈ 2 mA |
| VBUS | USB-C 5 V | diode-OR into the buck, ESD clamp |

Charging is **external**: the 2S balance lead goes to J3 and to a balance charger.
There is no on-board charger — see `../docs/bom.md`.
