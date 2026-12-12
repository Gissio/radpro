# FNIRSI GC-03 Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md).

## Overview

| Component | Details |
| --- | --- |
| MCU | CH32F203RC (256 KB flash) |
| Display | 240×320 color LCD, ST7789V, SPI |
| Keys | Rotary knob with push button, OK, Back, Power |
| HV supply | Timer PWM |
| Battery | Built-in, divider 1/2 on PC0 |
| Communication | USB |
| EMF meter | Electric field (PC2) and magnetic field (PC3) sensors |
| Other | Buzzer, vibration motor, pulse LED, alert LED, status LED |

The stock bootloader occupies the first 24 KB of flash; Rad Pro starts at 0x08006000. Stock firmware images and their release notes are in the [firmware](firmware) folder.

## MCU Pinout

| Pin | Mode | Signal | Notes |
| --- | --- | --- | --- |
| PA2 | AF (TIM5_CH3) | TUBE_HV | |
| PA3 | Input, pull-up | TUBE_DET | |
| PA5 | AF (SPI1) | DISPLAY_SCL | |
| PA6 | AF (SPI1) | SPI_MISO | Not used by Rad Pro |
| PA7 | AF (SPI1) | DISPLAY_SDA | |
| PA9 | Input, pull-up | KEY_POWER | |
| PA10 | Output | PWR_EN | |
| PA11 | USB | USB_DM | |
| PA12 | USB | USB_DP | |
| PB0 | Output | DISPLAY_CSX | |
| PB1 | Output | VIBRATOR | |
| PB5 | Input, pull-up | KNOB_A | |
| PB6 | Input, pull-up | KNOB_BUTTON | |
| PB7 | Input, pull-up | KNOB_B | |
| PB8 | Input, pull-up | KEY_RIGHT | OK key |
| PB9 | Input, pull-up | KEY_LEFT | Back key |
| PB10 | AF (USART3) | USART_TX | Not used by Rad Pro |
| PB11 | Input (USART3) | USART_RX | Not used by Rad Pro |
| PB12 | Output | – | Driven low by the stock firmware |
| PB13 | AF (TIM1_CH1N) | DISPLAY_BACKLIGHT | |
| PB14 | Output | PULSE_LED | Active low |
| PB15 | Output | ALERT_LED | Active low |
| PC0 | Analog (ADC_IN10) | PWR_BAT | Divider 1/2 |
| PC2 | Analog (ADC_IN12) | ELECTRIC_FIELD | |
| PC3 | Analog (ADC_IN13) | MAGNETIC_FIELD | |
| PC4 | Output | DISPLAY_DCX | |
| PC5 | Output | DISPLAY_RESX | |
| PC6 | Input, pull-up | PWR_USB | Active low |
| PC7 | Input, pull-up | PWR_CHRG | Active low |
| PC8 | Output | STATUS_LED | Active low |
| PC11 | AF (TIM10_CH4) | BUZZER | |

## Connectors

### SWD (6 pads)

Pin 1 is the square pad.

| Pin | Signal |
| --- | --- |
| 1 | +3V3 |
| 2 | GND |
| 3 | SWDIO (PA13) |
| 4 | SWCLK (PA14) |
| 5 | USART_TX (PB10) |
| 6 | USART_RX (PB11) |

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

ST7789V controller, 240×320 pixels, SPI. The stock firmware sends data as 16-bit words (MSB first), so some commands carry a trailing padding byte.

### Initialization Sequence (stock firmware)

```text
                                                 ; RESX high, wait 120 ms; low, wait 50 ms; high, wait 50 ms
11                                               ; SLPOUT: Sleep out
29                                               ; DISPON: Display on
                                                 ; wait 120 ms
36 00 00                                         ; MADCTL: Memory access control
3A 05 00                                         ; COLMOD: 16 bit/pixel
B2 0C 0C 00 00 33 33                             ; PORCTRL: Porch setting (default)
B7 35 00                                         ; GCTRL: Gate control (default)
BB 28 00                                         ; VCOMS: 1.1 V (default 0.9 V)
C0 2C 00                                         ; LCMCTRL: LCM control (default)
C2 01 00                                         ; VDVVRHEN: VDV and VRH command enable (default)
C3 0B 00                                         ; VRHS: VRH set (default)
C4 20 00                                         ; VDVS: VDV set (default)
C6 0F 00                                         ; FRCTRL2: Frame rate control (default)
D0 A4 A1                                         ; PWCTRL1: AVDD 6.8 V, AVCL −4.8 V, VDDS 2.3 V
E0 D0 01 08 0F 11 2A 36 55 44 3A 0B 06 11 20     ; PVGAMCTRL: Positive voltage gamma control
E1 D0 02 07 0A 0B 18 34 43 4A 2B 1B 1C 22 1F     ; NVGAMCTRL: Negative voltage gamma control
29                                               ; DISPON: Display on
2C                                               ; RAMWR: Memory write
                                                 ; set rotation 0, clear 240×320, wait 200 ms
```
