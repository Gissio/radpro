# FNIRSI GC-01/JOY-IT JT-RAD01 Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md). Schematics: [schematics.pdf](schematics.pdf).

## Overview

| Component | Details |
| --- | --- |
| MCU | CH32F103R8T6 (WCH, 64 KB flash) or APM32F103RBT6 (Geehy, 128 KB flash) |
| Boards | "GC01", "GC01 V0.2" (marked below the tube) |
| Display | 320×240 color LCD, ST7789V, 16-bit parallel |
| Keys | 5: Up, Down, Left, Right/Settings, OK/Power |
| HV supply | Timer PWM |
| Battery | Built-in, charger status on PA4 |
| Communication | USB (USB mass-storage bootloader stock; Rad Pro uses USB serial) |
| Other | Buzzer, vibration motor, pulse LED |

The stock bootloader occupies the first 16 KB of flash; Rad Pro starts at 0x08004000. Stock firmware and bootloader images are in the [firmware](firmware) folder.

## MCU Pinout

| Pin | Mode | Signal | Notes |
| --- | --- | --- | --- |
| PA0 | Analog | PWR_BAT | Divider 1/2 |
| PA1 | Input, pull-up | KEY_OK | Power key |
| PA2 | Output | PWR_EN | |
| PA3 | AF (TIM2_CH4) | TUBE_HV | |
| PA4 | Input, pull-up | PWR_CHRG | |
| PA8 | AF (TIM1_CH1) | BUZZER | |
| PA9 | Output | VIBRATOR | |
| PA10 | AF (TIM1_CH3) | DISPLAY_BACKLIGHT | |
| PA11 | USB | USB_DM | |
| PA12 | USB | USB_DP | |
| PA13 | AF | SWDIO | |
| PA14 | AF | SWCLK | |
| PA15 | Output | PULSE_LED | |
| PB0–PB15 | Output | DISPLAY_D0–DISPLAY_D15 | |
| PC0 | Input, pull-up | KEY_UP | |
| PC1 | Input, pull-up | KEY_RIGHT | |
| PC2 | Input, pull-up | KEY_DOWN | |
| PC3 | Input, pull-up | KEY_LEFT | |
| PC5 | Output | DISPLAY_RESX | |
| PC6 | Output | DISPLAY_RDX | |
| PC7 | Output | DISPLAY_WRX | |
| PC8 | Output | DISPLAY_DCX | |
| PC9 | Output | DISPLAY_CSX | |
| PC10 | Input, pull-up | TUBE_DET | |

## Connectors

### SWD (JP1, 4 pads)

Next to the button cell, on the back side of the board, from right to left. Pin 1 is the square pad.

| Pin | Board "GC01" (unlabeled pads) | Board "GC01 V0.2" (labeled pads) |
| --- | --- | --- |
| 1 | GND | +3V3 |
| 2 | SWCLK (PA14) | GND |
| 3 | SWDIO (PA13) | SWDIO (PA13) |
| 4 | +3V3 | SWCLK (PA14) |

### Display (40 pins)

| Pin | Signal | Pin | Signal |
| --- | --- | --- | --- |
| 1 | X− (touch) | 21 | D4 |
| 2 | Y− (touch) | 22 | D5 |
| 3 | X+ (touch) | 23 | D6 |
| 4 | Y+ (touch) | 24 | D7 |
| 5 | GND | 25 | D8 |
| 6 | IOVCC (1.8 V/2.8 V) | 26 | D9 |
| 7 | VCI (2.8 V) | 27 | D10 |
| 8 | FMARK | 28 | D11 |
| 9 | CSX | 29 | D12 |
| 10 | DCX | 30 | D13 |
| 11 | WRX | 31 | D14 |
| 12 | RDX | 32 | D15 |
| 13 | SPI SDI/SDA | 33 | LED-A |
| 14 | SPI SDO | 34 | LED-K1 |
| 15 | RESX | 35 | LED-K2 |
| 16 | GND | 36 | LED-K3 |
| 17 | D0 | 37 | GND |
| 18 | D1 | 38 | IM0 |
| 19 | D2 | 39 | IM1 |
| 20 | D3 | 40 | IM2 |

## Display

ST7789V controller, 240×320 pixels (used as 320×240 landscape), 16-bit parallel bus.

### Initialization Sequence (stock firmware)

```text
                                              ; RESX high, wait 10 ms; low, wait 20 ms; high, wait 20 ms
11                                            ; SLPOUT: Sleep out
                                              ; wait 120 ms
36 00                                         ; MADCTL: Memory access control
3A 05                                         ; COLMOD: 16 bit/pixel (should be 0x55)
B2 0C 0C 00 33 33                             ; PORCTRL: Porch setting (default)
B7 35                                         ; GCTRL: Gate control (default)
BB 28                                         ; VCOMS: 1.1 V (default 0.9 V)
C0 2C                                         ; LCMCTRL: LCM control (default)
C2 01                                         ; VDVVRHEN: VDV and VRH command enable (default)
C3 0B                                         ; VRHS: VRH set (default)
C4 20                                         ; VDVS: VDV set (default)
C6 0F                                         ; FRCTRL2: Frame rate control (default)
D0 A4 A1                                      ; PWCTRL1: AVDD 6.8 V, AVCL −4.8 V, VDDS 2.3 V
E0 D0 01 08 0F 11 2A 36 55 44 3A 0B 06 11 20  ; PVGAMCTRL: Positive voltage gamma control
E1 D0 02 07 0A 0B 18 34 43 4A 2B 1B 1C 22 1F  ; NVGAMCTRL: Negative voltage gamma control
29                                            ; DISPON: Display on
2C                                            ; RAMWR: Memory write
```

### Window Setup (stock firmware)

```text
36 A0                                         ; MADCTL: landscape
2A 00 00 01 3F                                ; CASET: columns 0–319
2B 00 00 00 EF                                ; RASET: rows 0–239
```
