# UNI-T UT334A Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md).

The hardware was mapped by decompiling and emulating the stock firmware and confirming the findings on the bench, during the port in [MazenGomaa/radpro-ut334a](https://github.com/MazenGomaa/radpro-ut334a) (folder `ut334a/docs/` holds the full evidence trail).

## Overview

| Component | Details |
| --- | --- |
| MCU | Fudan FM33LC043N (Cortex-M0, 64 MHz, 256 KB flash, 24 KB RAM, QFN-32, 3.0 V) |
| Display | 240×320 color LCD, ST7789-compatible, SPI, separate supply switch |
| Keys | 3: Left, OK/Power, Right |
| Geiger tube | HH614 |
| HV supply | LM3478 boost converter + diode multiplier (~400 V), switched on and off by the MCU (no PWM) |
| Pulse detection | Internal comparator COMP2 (PA8 against 0.6 V) |
| Battery | Built-in Li-ion, 4057-class charger (status pins not connected to the MCU) |
| Communication | None stock (USB-C only charges); UART5 on PD0/PD1 with a [serial mod](install.md#add-a-serial-connection) |
| Other | Speaker (8002A amplifier), bi-color LED, 32.768 kHz crystal |

"Off" is MCU deep sleep with RAM and RTC kept: there is no power latch. Stock firmware keeps settings in RAM only and never writes flash.

## MCU Pinout

QFN-32 pin numbers follow the datasheet (pin 1 = PD8, counter-clockwise).

| Pin | QFN | Mode | Signal | Notes |
| --- | --- | --- | --- | --- |
| PA8 | 6 | Analog (COMP2_INP1) | TUBE_DET | Pulses rise from ~0.05 V to ~2.1 V |
| PA9 | 7 | Input | PWR_USB | Divider from USB 5 V; wakes the MCU from deep sleep |
| PA10 | 8 | Input, pull-up | KEY_OK | OK/Power key, active low |
| PA13 | 3 | – | – | No tracks |
| PA14 | 4 | – | – | No tracks |
| PA15 | 5 | Input, pull-up | KEY_LEFT | Active low |
| PB2 | 9 | AF (ATIM_CH1N) | DISPLAY_BACKLIGHT | Lit while high |
| PB3 | 10 | Output | DISPLAY_CSX | |
| PB8 | 11 | Output | DISPLAY_DCX | |
| PB9 | 12 | AF (SPI1_SCK) | DISPLAY_SCL | |
| PB10 | 13 | AF (GPTIM0_CH1) | BUZZER | Through a coupling capacitor and 20 kΩ to the 8002A amplifier |
| PB11 | 14 | AF (SPI1_MOSI) | DISPLAY_SDA | |
| PB13 | 15 | Output | DISPLAY_RESX | |
| PB14 | 16 | Output | DISPLAY_POWER | Active low (P-MOSFET from VBAT) |
| PC2 | 17 | Output | LED, side B | High (PC3 low): alert color |
| PC3 | 18 | Output | LED, side A | High (PC2 low): green, pulse and charging |
| PC4 | 19 | Output | PWR_HVBATT | Switches VBAT onto the HV converter supply and the battery divider |
| PC5 | 20 | Output | TUBE_HV | HV converter run (high) / shutdown (low) |
| PC8 | 21 | Analog (ADC_IN9) | PWR_BAT | Divider 0.55 on HVbatt, valid only while PC4 is high |
| PC9 | 22 | – | – | Hard-wired to GND: never drive high |
| PC10 | 23 | – | – | Free |
| PD0 | 30 | AF (UART5_RX) | USART_RX | Free on stock boards |
| PD1 | 31 | AF (UART5_TX) | USART_TX | Free on stock boards |
| PD7 | 32 | SWD | SWCLK | Stock firmware turns it into an output |
| PD8 | 1 | SWD | SWDIO | Stock firmware turns it into an output |
| PD9 | 24 | Analog | XT32KO | 32.768 kHz crystal |
| PD10 | 25 | Analog | XT32KI | 32.768 kHz crystal |
| PD11 | 29 | Input, pull-up | KEY_RIGHT | Active low |
| NRST | 2 | – | NRST | SWD pad 1 |

## Connectors

### SWD (5 pads, left of the MCU)

Pin 1 is the square pad.

| Pin | Signal | Notes |
| --- | --- | --- |
| 1 | NRST (QFN 2) | Hold low by hand to connect while the stock firmware runs |
| 2 | SWDIO (PD8, QFN 1) | |
| 3 | SWCLK (PD7, QFN 32) | |
| 4 | VDD (3.0 V) | Do not connect the programmer's 3.3 V |
| 5 | GND | |

The ST-LINK's RST line does not reset this board.

### Internal USB-Serial Mod

A CH340G (12 MHz crystal) can be fitted inside the device, powered from USB 5 V:

* USB-C D+/D− → CH340G UD+/UD− (one D pair only: data works with the plug in one orientation)
* PD1 (TX) → 1 kΩ → CH340G RXD
* CH340G TXD → 1 kΩ → PD0 (RX), and 1 kΩ from PD0 to GND (5 V logic divided to ~2.5 V)
* Extra GND wire between the MCU and the CH340G

Only PB12 is 5 V tolerant on this MCU, so any 5 V or 3.3 V logic must go through a series resistor or divider.

## Integrated Circuits

| Part | Function |
| --- | --- |
| FM33LC043N | MCU |
| LM3478 (SOIC-8) | HV boost controller (1.5 mH inductor, 6-diode multiplier) |
| 4057 (6-pin) | Li-ion charger |
| 8002A | Audio amplifier (shutdown pin tied to GND) |

## Display

ST7789-compatible controller, 240×320 pixels, SPI1 (8-bit commands; 16-bit frames for addresses and pixels). No column or row offset.

The panel ignores COLMOD while in sleep: send it after SLPOUT and the 120 ms wait, or it stays in 18-bit mode.

### Initialization Sequence (stock firmware)

```text
                                              ; PC4 high, DCX low, CSX high, DISPLAY_POWER on, wait 1 ms
                                              ; CSX low, wait 1 ms; RESX low, wait 1 ms; RESX high; CSX high, wait 1 ms
11                                            ; SLPOUT: Sleep out
                                              ; wait 120 ms
36 00                                         ; MADCTL: Memory access control
3A 05                                         ; COLMOD: 16 bit/pixel
38                                            ; IDMOFF: Idle mode off
3C                                            ; (sent without data)
51 00                                         ; WRDISBV: Display brightness
E7 00                                         ; SPI2EN
B2 0C 0C 00 33 33                             ; PORCTRL: Porch setting
B7 35                                         ; GCTRL: Gate control
BB 32                                         ; VCOMS
C2 01                                         ; VDVVRHEN: VDV and VRH command enable
C3 15                                         ; VRHS: VRH set
C4 20                                         ; VDVS: VDV set
C6 0F                                         ; FRCTRL2: Frame rate control
D0 A4 A1                                      ; PWCTRL1: Power control 1
E0 D0 08 0E 09 09 05 31 33 48 17 14 15 31 34  ; PVGAMCTRL: Positive voltage gamma control
E1 D0 08 0E 09 09 15 31 33 48 17 14 15 31 34  ; NVGAMCTRL: Negative voltage gamma control
21                                            ; INVON: Display inversion on
29                                            ; DISPON: Display on
```

## GM Pulse Detection

* COMP2 compares PA8 with VREF/2 (0.6 V), with the digital filter on.

## HV Supply

PC4 switches the battery onto the HVbatt rail; PC5 runs (high) or shuts down (low) the LM3478 through its FA/SD pin. The stock firmware regulates nothing: it runs the converter in bursts of 4.9 ms every 24.4 ms, plus one after every pulse. Rad Pro does the same (5 ms every 24 ms, plus 2–3 ms after each pulse). The HV measured ~314 V with a 10 MΩ meter (~425 V unloaded, estimated).

## Power and Battery

* Battery voltage: `V = ADC × 3000 × VREF_CAL / (VREF × 4095) / 0.55`, with VREF_CAL read from 0x1FFFFB08. Checked against a meter at 4.03 V and 3.51 V (within 4 mV).
* Charging is detected from voltage only: USB present and the battery below 4.1 V.
* Low battery: power off below 3.35 V.
* The option bytes do not allow freezing the watchdog in deep sleep, so Rad Pro wakes every second on the RTC to serve it (off current 3–8 µA).

## Known Issues

* **Mains hum:** while the device is plugged into a laptop that is running on its charger, touching the device or holding a hand near the tube produces 50 Hz false pulses (hundreds to thousands of cpm). Most are 460–1000 µs wide, but some look like real pulses (126–202 µs), so firmware cannot filter them out.
* **Pulse width:** the comparator sees real pulses above threshold for 140–187 µs, while the scope shows about 45–50 µs. The cause is not yet known.

## Debugging

* OpenOCD's `cortex_m` target rejects the core (CPUID 0x410CC300): use a `mem_ap` target (memory access only).
* While the core is held in reset, flash, RAM and the information area read as 0.
* Debug registers are reset only by power-on reset, not by NRST.
* Flash controller: set the program request before every word, and close it with a single KEY write. A second KEY write of 0 locks the controller until power-on reset or NRST.
