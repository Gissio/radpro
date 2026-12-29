# Bosean FS-600/FS-1000 Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md).

## Overview

| Component | Details |
| --- | --- |
| MCU | STM32G070CB (128 KB flash) |
| Boards | KL7.820.403A, KL7.820.403D |
| Display | 128×64 monochrome LCD, ST7567, SPI (bit-banged) |
| Keys | FS-600: 5 (Up, Down, Left/Back, Right/Enter, OK/Power); FS-1000: 2 (Mode, Set) |
| HV supply | Timer PWM, Zener-limited to 440 V |
| Battery | Removable |
| Communication | USART1 (PB6/PB7) |
| Other | Buzzer, pulse LED (board KL7.820.403D only) |

## MCU Pinout

| Pin | Mode | Signal | Notes |
| --- | --- | --- | --- |
| PA0 | Output | PULSE_LED | Active low; board KL7.820.403D only |
| PA2 | Input, pull-up | TUBE_DET | |
| PA4 | AF4 (TIM14_CH1) | TUBE_HV | |
| PA6 | Analog | PWR_BAT | Divider 2/3 |
| PA8 | Input, pull-down | KEY_DOWN | |
| PA9 | Input | KEY_UP | |
| PA10 | Output | BUZZER | Active low; board KL7.820.403A |
| PA11 | Output | PWR_EN | Keeps the power on, also when powered from USB |
| PA13 | AF0 | SWDIO | |
| PA14 | AF0 | SWCLK | |
| PB0 | AF1 (TIM3_CH3) | DISPLAY_BACKLIGHT | |
| PB1 | Output | DISPLAY_CSB | |
| PB2 | Output | DISPLAY_RSTB | |
| PB6 | AF0 (USART1) | USART_TX | |
| PB7 | AF0 (USART1) | USART_RX | |
| PB9 | Input | PWR_USB | |
| PB10 | Output | DISPLAY_A0 | |
| PB11 | Output | DISPLAY_SCLK | |
| PB12 | Output | DISPLAY_SDA | |
| PB15 | Input | KEY_OK | Power key |
| PC6 | Input | KEY_RIGHT | Enter key |
| PC7 | Input | KEY_LEFT | Back key |
| PD0 | Output | BUZZER2 | Board KL7.820.403D |

## Connectors

### SWD (4 pads)

From left to right, on the PCB, viewed from the side opposite the LCD:

| Pin | Signal |
| --- | --- |
| 1 | +3V3 |
| 2 | SWDIO |
| 3 | SWCLK |
| 4 | GND |

### Keyboard (8 pins)

From left to right, on the PCB, viewed from the side opposite the LCD:

| Pin | FS-600 | FS-1000 |
| --- | --- | --- |
| 1 | +3V3 | +3V3 |
| 2 | Not connected | Not connected |
| 3 | KEY_BACK | KEY_MODE |
| 4 | KEY_ENTER | Not connected |
| 5 | KEY_UP | Not connected |
| 6 | KEY_DOWN | Not connected |
| 7 | KEY_POWER | KEY_POWER |
| 8 | KEY_POWER_GND | KEY_POWER_GND |

### LCD (20 pins)

From left to right, on the PCB, viewed from the side opposite the LCD:

| Pin | Signal |
| --- | --- |
| 1 | DISPLAY_CSB |
| 2 | DISPLAY_RSTB |
| 3 | DISPLAY_A0 |
| 4 | DISPLAY_SCLK |
| 5 | DISPLAY_SDA |
| 6 | To C31 |
| 7 | GND |
| 8 | To C26 |
| 9 | To C27-A |
| 10 | To C27-B/C28-A |
| 11 | To C28-B |
| 12 | To C29-A |
| 13 | To C29-B |
| 14 | To C33 |
| 15 | To C34 |
| 16 | To C35 |
| 17 | To C36 |
| 18 | To C37 |
| 19 | Not connected |
| 20 | GND |

## Display

ST7567 controller, 128×64 pixels, SPI.

### Initialization Sequence (stock firmware)

```text
            ; EN low, wait 20 ms; EN high, wait 20 ms
E2          ; Software reset
A4          ; All points: normal display
E6          ; Display: normal (as transcribed; the ST7567 command for this is A6)
A2          ; Bias: 1/9
F8 00       ; Booster: 4×
A0          ; SEG direction: normal
C8          ; COM direction: reverse
2C          ; Power control: booster on
2E          ; Power control: booster + regulator on
2F          ; Power control: booster + regulator + follower on
24          ; Regulation resistor ratio: 4
81 20       ; Contrast: 0x20
40          ; Display start line: 0
AE          ; Display off
```
