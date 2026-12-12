# Bosean FS-5000 Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md).

## Overview

| Component | Details |
| --- | --- |
| MCU | STM32L431RC (256 KB flash) |
| Display | 240×320 color LCD, ST7789-compatible (panel FPC-H24C159-01W), 8-bit parallel |
| Keys | 3: Left, OK/Power, Right |
| HV supply | Switched on and off by PB7 (no PWM control) |
| Battery | Built-in, charger status on PA8 |
| Communication | USART1 (PA9/PA10) |
| External flash | SPI2 (PB12–PB15), not used by Rad Pro |
| Other | Buzzer, vibration motor, pulse LED, alert LED |

## MCU Pinout

| Pin | Mode | Signal | Notes |
| --- | --- | --- | --- |
| PA0–PA7 | Output | DISPLAY_D0–DISPLAY_D7 | |
| PA8 | Input | PWR_CHRG | Active low |
| PA9 | AF7 (USART1) | USART_TX | |
| PA10 | AF7 (USART1) | USART_RX | |
| PA12 | Output | DISPLAY_POWER | |
| PA13 | AF0 | SWDIO | |
| PA14 | AF0 | SWCLK | |
| PA15 | Output | PULSE_LED | |
| PB0 | Output | DISPLAY_RESX | |
| PB1 | Output | DISPLAY_CSX | |
| PB2 | Output | DISPLAY_DCX | |
| PB3 | Output | ALERT_LED | |
| PB5 | Output | PWR_EN | |
| PB6 | Input, pull-up | TUBE_DET | |
| PB7 | Output | TUBE_HV | |
| PB10 | AF1 (TIM2_CH3) | DISPLAY_BACKLIGHT | |
| PB11 | Output | BUZZER | |
| PB12 | Output | FLASH_CS | Not used by Rad Pro |
| PB13 | AF5 (SPI2) | FLASH_SCK | Not used by Rad Pro |
| PB14 | AF5 (SPI2) | FLASH_MISO | Not used by Rad Pro |
| PB15 | AF5 (SPI2) | FLASH_MOSI | Not used by Rad Pro |
| PC0 | Analog (ADC1_IN1) | PWR_BAT | Divider 1/4 |
| PC1 | Input | PWR_USB | |
| PC4 | Output | DISPLAY_WRX | |
| PC5 | Output | DISPLAY_RDX | |
| PC6 | Output | PWR_VCC | |
| PC7 | Input, pull-down | PWR_STDBY | Not used by Rad Pro |
| PC8 | Input | KEY_OK | Power key |
| PC9 | Output | VIBRATOR | |
| PC12 | Input, pull-up | KEY_RIGHT | |
| PD2 | Input, pull-up | KEY_LEFT | |

## Connectors

### SWD (4 pads)

From top to bottom, on the PCB, viewed from the display side:

| Pin | Signal |
| --- | --- |
| 1 | +3V3 |
| 2 | SWDIO |
| 3 | SWCLK |
| 4 | GND |

### Display (32 pins)

From left to right, on the PCB, viewed from the display side. Pins not listed are not yet identified.

| Pin | Signal |
| --- | --- |
| 1 | GND |
| 17–24 | DISPLAY_D0–DISPLAY_D7 |
| 25 | DISPLAY_WRX |
| 26 | DISPLAY_RDX |
| 27 | DISPLAY_RESX |
| 28 | DISPLAY_CSX |
| 29 | DISPLAY_DCX |
| 32 | GND |

## Display

ST7789-compatible controller, panel FPC-H24C159-01W, 240×320 pixels, 8-bit parallel bus.

### Initialization Sequence (stock firmware, excerpt)

```text
3A 06                                         ; COLMOD (should be 0x55)
BB 2B                                         ; VCOMS (default 0x20)
C3 11                                         ; VRHS (default 0x0B)
D0 A4 A1                                      ; PWCTRL1 (default A4 81)
E0 D0 00 05 0E 15 0D 37 43 47 09 15 12 16 19  ; PVGAMCTRL
E1 D0 00 05 0D 0C 06 2D 44 40 0E 1C 18 16 19  ; NVGAMCTRL
```
