# FS2011/YT-203B Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md).

## Overview

| Component | Details |
| --- | --- |
| MCU | STM32F051C8, GD32F150C8 or GD32F103C8 (64 KB flash), depending on the board |
| Display | 128×64 monochrome LCD, ST7567, 8-bit parallel |
| Keys | 5: Up, Down, Menu/OK, Play/Pause, Power |
| Geiger tube | J305, J321, J613, HH614 or M4011, depending on the board |
| HV supply | Timer PWM, Zener-limited to 440 V |
| Battery | Removable |
| Communication | None stock; USART2 on PA2/PA3 with a [USB-to-serial mod](install.md#add-usb-connectivity) |
| Other | Buzzer, vibration motor output |

## MCU Pinout

| Pin | Mode | Signal | Notes |
| --- | --- | --- | --- |
| PA1 | Input | TUBE_DET2 | Not used by Rad Pro |
| PA2 | AF (USART2); input with pull-up between responses | USART_TX | Driving it all the time would power the USB-to-serial converter after unplugging USB |
| PA3 | AF (USART2), pull-down | USART_RX | High while the USB-to-serial mod is connected |
| PA4 | Analog | PWR_BAT | |
| PA5 | Input, pull-up | PWR_CHRG | Not used by Rad Pro |
| PA6 | Input, pull-up | TUBE_DET | |
| PA7 | Input, pull-up | KEY_UP | |
| PA8 | Output | DISPLAY_D0 | |
| PA9 | Output | DISPLAY_D1 | |
| PA10 | Output | DISPLAY_D2 | |
| PA11 | Output | DISPLAY_D3 | |
| PA12 | Output | DISPLAY_D4 | |
| PA13 | SWD | SWDIO | |
| PA14 | SWD | SWCLK | |
| PA15 | Output | DISPLAY_D7 | |
| PB0 | Input, pull-up | KEY_DOWN | |
| PB1 | Input, pull-up | KEY_MENUOK | |
| PB2 | Input, pull-up | KEY_PLAYPAUSE | |
| PB3 | AF (TIM2_CH2) | DISPLAY_BACKLIGHT | |
| PB4 | AF (TIM3_CH1) | TUBE_HV | |
| PB5 | Output | BUZZER | |
| PB6 | Output | VIBRATOR | |
| PB8 | Output | DISPLAY_D5 | GD32F103 only |
| PB9 | Output | DISPLAY_D6 | GD32F103 only |
| PB10 | Output | PWR_EN | |
| PB11 | Input, pull-up | KEY_POWER | |
| PB12 | Output | DISPLAY_RSTB | |
| PB13 | Output | DISPLAY_A0 | |
| PB14 | Output | DISPLAY_RW | |
| PB15 | Output | DISPLAY_E | |
| PF6 | Output | DISPLAY_D5 | STM32F051 and GD32F150 only |
| PF7 | Output | DISPLAY_D6 | STM32F051 and GD32F150 only |

## Connectors

### SWD (XS1, 4 pads)

From top to bottom:

| Pin | Signal |
| --- | --- |
| 1 | GND |
| 2 | SWCLK (PA14) |
| 3 | SWDIO (PA13) |
| 4 | +3V3 |

### Keyboard (6 pins)

From left to right, on the PCB, viewed from the side opposite the display:

| Pin | Signal |
| --- | --- |
| 1 | GND |
| 2 | KEY_UP (PA7) |
| 3 | KEY_DOWN (PB0) |
| 4 | KEY_PLAYPAUSE (PB2) |
| 5 | KEY_MENUOK (PB1) |
| 6 | KEY_POWER (PB11, via D13 and PROG) |

### Display (22 pins)

From left to right, on the PCB, viewed from the side opposite the display:

| Pin | Signal | Notes |
| --- | --- | --- |
| 1 | +3V3 | |
| 2 | +3V3 | |
| 3 | – | Not connected (?) |
| 4 | – | Not connected (?) |
| 5 | GND | |
| 6 | – | Not connected (?) |
| 7 | +3V3 | |
| 8 | DISPLAY_D7 | PA15 |
| 9 | DISPLAY_D6 | PF7 (STM32F051, GD32F150), PB9 (GD32F103) |
| 10 | DISPLAY_D5 | PF6 (STM32F051, GD32F150), PB8 (GD32F103) |
| 11 | DISPLAY_D4 | PA12 |
| 12 | DISPLAY_D3 | PA11 |
| 13 | DISPLAY_D2 | PA10 |
| 14 | DISPLAY_D1 | PA9 |
| 15 | DISPLAY_D0 | PA8 |
| 16 | DISPLAY_E | PB15 |
| 17 | DISPLAY_RW | PB14 |
| 18 | DISPLAY_A0 | PB13 |
| 19 | DISPLAY_BLK | PB3 (backlight cathode) |
| 20 | DISPLAY_BLA | +3V3 (backlight anode) |
| 21 | DISPLAY_RSTB | PB12 |
| 22 | GND | |

## Display

ST7567 controller, 128×64 pixels, 8-bit parallel bus.

### Initialization Sequence (stock firmware)

```text
E2          ; Software reset
AE          ; Display off
40          ; Display start line: 0
A0          ; SEG direction: normal
C8          ; COM direction: reverse
A6          ; Display: normal (not inverted)
A2          ; Bias: 1/9
2C          ; Power control: booster on
            ; wait 50 ms
2E          ; Power control: booster + regulator on
            ; wait 50 ms
2F          ; Power control: booster + regulator + follower on
            ; wait 50 ms
23          ; Regulation resistor ratio: 3
81 24       ; Contrast: 0x24
AE          ; Display off
A5          ; All points on
```
