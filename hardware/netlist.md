# Netlist (rev A) — authoritative connection list

Pin names, not pad numbers, on purpose: a schematic must be drawn against your
library's symbols, and a wrong pad number is worse than no pad number.

- **Fit**: `All` = every variant · `Opt` = battery/USB-only option · `DNP` = footprint
  only · `I` / `E` = antenna variant.
- Module pad references: `U1.3V3`, `U1.GND`, `U1.EN`, `U1.IOx`, `U1.RXD0` (= IO20),
  `U1.TXD0` (= IO21), `U1.EPAD`.
- `ESP32-C3-MINI-1` / `-1U` have 53 pads; pads 1, 2, 11, 14, 36–53 and the EPAD are GND.

## 1. USB-C input and ESD

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| VBUS | `J1.VBUS` | `D1.A`, `C4.1`, `D2.5` | All | 5 V from host; D2 pin 5 is the ESD clamp rail. Charger taps VBUS in §5 |
| GND | `J1.GND`, `J1.SHIELD` | `GND` | All | shield bonded to GND, 0 Ω or direct |
| CC1 | `J1.CC1` | `R1.1` | All | |
| CC2 | `J1.CC2` | `R2.1` | All | |
| GND | `R1.2`, `R2.2` | `GND` | All | 5.1 kΩ sink signature; without these a USB-C host will not supply 5 V |
| USB_DP_B | `J1.D+` | `D2.1` | All | |
| USB_DP_M | `D2.6` | `U1.IO19` | All | native USB D+ |
| USB_DM_B | `J1.D−` | `D2.3` | All | |
| USB_DM_M | `D2.4` | `U1.IO18` | All | native USB D− |
| GND | `D2.2` | `GND` | All | |
| +5V | `D1.K` | `U2.VIN`, `U2.EN`, `C1.1` | All | SS14 OR-ing diode; 4.7 V at the LDO |

## 2. 3.3 V regulator

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| +5V | `U2.VIN`, `U2.EN` | see above | All | EN tied high: always on |
| GND | `U2.GND`, `C1.2`, `C2.2`, `C3.2` | `GND` | All | |
| +3V3 | `U2.VOUT` | `C2.1`, `C3.1`, `U1.3V3`, `C6.1`, `C7.1`, `R8.1`, `R9.1` | All | 10 µF + 100 nF at the LDO, 10 µF + 100 nF at the module; Q1 drain joins here when fitted (§5) |

## 3. MCU and reset

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| +3V3 | `U1.3V3` | see above | All | pad 3 |
| GND | `U1.GND`, `U1.EPAD` | `GND` | All | EPAD: 3×3 thermal via array |
| EN | `U1.EN` | `R8.2`, `C8.1`, `SW1.2` | All | 10 kΩ pull-up, 1 µF RC, reset button to GND |
| GND | `C8.2`, `SW1.1` | `GND` | All | |
| BOOT | `U1.IO9` | `SW2.2` | All | button to GND; internal pull-up at reset |
| GND | `SW2.1` | `GND` | All | |

## 4. User button and LEDs

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| BTN | `U1.IO3` | `SW3.2`, `R9.2` | All | RTC GPIO; 100 kΩ pull-up (keeps sleep current sane) |
| GND | `SW3.1` | `GND` | All | |
| LED_OK | `U1.IO10` | `R10.1` | All | active high |
| — | `R10.2` | `D4.A` | All | 470 Ω |
| GND | `D4.K` | `GND` | All | green |
| LED_ERR | `U1.IO6` | `R11.1` | All | active high |
| — | `R11.2` | `D5.A` | All | 470 Ω |
| GND | `D5.K` | `GND` | All | red |

## 5. Battery option

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| VBUS | `U3.VDD` | see above | Opt | charger input, before D1 |
| GND | `U3.VSS`, `C4.2` | `GND` | Opt | |
| PROG | `U3.PROG` | `R3.1` | Opt | R3 = 2 kΩ → I ≈ 1000 V / R = 500 mA |
| GND | `R3.2` | `GND` | Opt | |
| VBAT | `U3.VBAT`, `J2.1`, `Q1.S`, `R6.1` | — | Opt | J2 = JST-PH, pin 1 = + |
| GND | `J2.2` | `GND` | Opt | |
| CHG_STAT | `U3.STAT` | `D3.K` | Opt | open-drain, low while charging |
| — | `D3.A` | `R4.2` | Opt | R4 = 1 kΩ from VBUS |
| +3V3 | `Q1.D` | see above | Opt | power path: Q1 on when VBUS absent |
| VBUS | `Q1.G`, `R5.1` | see above | Opt | gate high = battery disconnected; **check the FET pinout** |
| GND | `R5.2` | `GND` | Opt | 100 kΩ gate pull-down |
| VBAT_SENSE | `R6.2`, `R7.1`, `C5.1`, `U1.IO0` | — | Opt | 1 MΩ / 1 MΩ → 2.1 V at 4.2 V |
| GND | `R7.2`, `C5.2` | `GND` | Opt | ADC1_CH0, `ADC_ATTEN_DB_11` |

**Power-path truth table**

| VBUS | Q1 | LDO input | Battery |
|---|---|---|---|
| 5 V | off (Vgs ≈ +0.8 V) | 4.7 V via D1 | charging, isolated |
| 0 V | on (Vgs ≈ −4.2 V) | VBAT − I·Rds | discharging |

## 6. Test pads and spare IO

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| +3V3 | `TP1` | `+3V3` | All | |
| GND | `TP2` | `GND` | All | |
| UART_TX | `TP3`, `U1.TXD0` | — | All | IO21, console mirror, 115200 |
| UART_RX | `TP4`, `U1.RXD0` | — | All | IO20 |
| STRAP2 | `TP5`, `U1.IO2` | — | All | **no loads** — must be high at boot |
| STRAP8 | `TP6`, `U1.IO8` | — | All | **no loads** — must be high at boot |
| VBAT_SENSE | `TP7` | `U1.IO0` | All | |
| SPARE | `TP8`, `U1.IO7` | — | All | |
| I2C_SDA | `U1.IO4` | `R12.1` | DNP | 4.7 kΩ pull-up to +3V3 |
| I2C_SCL | `U1.IO5` | `R13.1` | DNP | 4.7 kΩ pull-up to +3V3 |
| +3V3 | `R12.2`, `R13.2` | `+3V3` | DNP | |

## 7. Antenna variant

| Net | From | To | Fit | Notes |
|---|---|---|---|---|
| — | `ANT1` | `U1` U.FL (on module) | E | 2.4 GHz 2 dBi dipole, IPEX MHF1, 10 cm |
| — | `J3` | panel | E | optional SMA bulkhead; shell to GND, short wide connection |

No RF trace exists on the board in either variant — the module contains the matching
network. That is the point of using a module instead of a bare chip.

## 8. Unused pins

`U1.IO1` is left unconnected (test pad optional). All `NC` pads are unconnected. Do not
add copper or components near the module antenna end of the `-I` variant — see
[`docs/antenna-guide.md`](../docs/antenna-guide.md).
