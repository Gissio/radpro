# GQ GMC-800 Hardware Reference

Technical notes for developers. To install Rad Pro, see the [installation guide](install.md).

## Overview

| Component | Details |
| --- | --- |
| MCU | GD32F303RC (256 KB flash) |
| Versions | GMC-800 (revision Re1.xx), GMC-800V2 (revision Re2.xx) |
| Display | 240×320 color LCD, ST7789, SPI (panel FPC-3260019-A1, frame 78 × 55 mm, screen 72 × 50 mm) |
| Keys | 4: Up, Down, Back, Power |
| HV supply | Timer PWM |
| Battery | Built-in, LTH7R charger (U3) |
| Communication | GMC-800: USART1 through a CH340 (U5); GMC-800V2: USB |
| External flash | W25Q16JV (U6), not used by Rad Pro |
| Other | KT148A voice chip (U7), pulse sound enable, pulse and alert LED enables, vibration motor |

The GMC-800V2 keeps a USB mass-storage bootloader in the first 20 KB of flash; Rad Pro starts at 0x08005000.

## MCU Pinout

| Pin | Mode | Signal | Notes |
| --- | --- | --- | --- |
| PA0 | Output | EXTFLASH_CS | Not used by Rad Pro |
| PA1 | Input, pull-up | TUBE_DET | |
| PA2 | Output | VOICE_TX | |
| PA3 | Input, pull-up | VOICE_BUSY | |
| PA4 | Output | DISPLAY_CSX | |
| PA5 | AF (SPI1) | DISPLAY_SCL | |
| PA6 | AF (SPI1) | SPI_MISO | Not used by Rad Pro |
| PA7 | AF (SPI1) | DISPLAY_SDA | |
| PA9 | AF (USART1) | USART_TX | GMC-800 |
| PA10 | Input (USART1) | USART_RX | GMC-800 |
| PA11 | USB | USB_DM | GMC-800V2 |
| PA12 | USB | USB_DP | GMC-800V2 |
| PA13 | SWD | SWDIO | |
| PA14 | SWD | SWCLK | |
| PB0 | AF (TIM3_CH3) | DISPLAY_BACKLIGHT | |
| PB1 | Input, pull-up / output high | PULSE_SOUND_EN | Input pull-up: enabled; output high: disabled |
| PB3 | Output | PULSE_LED_EN | |
| PB4 | Output | ALERT_LED_EN | |
| PB5 | Output | VIBRATOR | |
| PB6 | Output | VOICE_PROG | |
| PB8 | AF (TIM4_CH3) | TUBE_HV | |
| PB10 | Input, pull-up | KEY_RIGHT | Power key |
| PB11 | Output | DISPLAY_DCX | |
| PB12 | Input, pull-up | PWR_CHRG | Active low |
| PB13 | Input, pull-up | KEY_DOWN | |
| PB14 | Input, pull-up | KEY_UP | |
| PB15 | Input, pull-up | KEY_LEFT | Back key |
| PC0 | Floating / output low | SYSTEM_RESET_EN | Lets the CH340 RTS line reset the MCU |
| PC1 | Input | PWR_USB | |
| PC3 | Output | PWR_EN | Active low |
| PC4 | Analog (ADC_IN14) | PWR_BAT | Divider 1/2 |
| PC6 | Output | DISPLAY_RESX | |
| PC7 | AF | ? | Unknown |
| PC8 | AF | ? | Unknown |
| PC9 | AF | ? | Unknown |
| PD2 | Floating / output high | SYSTEM_BOOT0 | Lets the CH340 DTR line select the bootloader |

## Connectors

### CH340 (U5, GMC-800 only)

| CH340 pin | Signal |
| --- | --- |
| RTS | /USART_RESET_EN (MCU reset) |
| DTR | /USART_BOOT0 (MCU BOOT0) |

## Integrated Circuits

| Ref. | Part | Function |
| --- | --- | --- |
| U1 | – | Quad op-amp |
| U2 | – | 3.3 V LDO |
| U3 | LTH7R | Battery charger |
| U5 | CH340 | USB to serial (GMC-800 only) |
| U6 | W25Q16JV | 2 MB SPI flash |
| U7 | KT148A | Voice chip |

## Display

ST7789 controller, 240×320 pixels, SPI. Panel FPC-3260019-A1 (marked 2502HT).

### Initialization Sequence (stock firmware)

```text
                                              ; RESX high, wait 1 ms; low, wait 10 ms; high, wait 120 ms
                                              ; CSX low
11                                            ; SLPOUT: Sleep out
36 60                                         ; MADCTL: Memory access control
3A 55                                         ; COLMOD: 16 bit/pixel
B2 0C 0C 00 33 33                             ; PORCTRL: Porch setting (default)
B7 35                                         ; GCTRL: Gate control (default)
BB 28                                         ; VCOMS: 1.1 V
C0 2C                                         ; LCMCTRL: LCM control (default)
C2 01 FF                                      ; VDVVRHEN: VDV and VRH command enable (default)
C3 0B                                         ; VRHS: VRH set (default)
C4 20                                         ; VDVS: VDV set (default)
C6 0F                                         ; FRCTRL2: Frame rate control (default)
D0 A4 A1                                      ; PWCTRL1: AVDD 6.8 V, AVCL −4.8 V, VDDS 2.3 V
E0 D0 01 08 0F 11 2A 36 55 44 3A 0B 06 11 20  ; PVGAMCTRL: Positive voltage gamma control
E1 D0 02 07 0A 0B 18 34 43 4A 2B 1B 1C 22 1F  ; NVGAMCTRL: Negative voltage gamma control
29                                            ; DISPON: Display on
21                                            ; INVON: Display inversion on
B7 74                                         ; GCTRL: VGH 14.97 V, VGL −9.6 V
BB 1F                                         ; VCOMS: 0.875 V (default 0.9 V)
36 00                                         ; MADCTL: Memory access control
                                              ; wait 120 ms
                                              ; CSX high
```
