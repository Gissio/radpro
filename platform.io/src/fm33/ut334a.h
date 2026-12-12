/*
 * Rad Pro
 * UNI-T UT334A definitions
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(UT334A_H)
#define UT334A_H

#include "fm33-ext.h"

// RCHF 8 MHz -> PLL 64 MHz
#define SYSCLK_FREQUENCY 64000000
#define AHB_FREQUENCY SYSCLK_FREQUENCY
#define APB_FREQUENCY SYSCLK_FREQUENCY
#define RCHF_FREQUENCY 8000000

// PC4 powers the tube's HV supply and the battery voltage divider
#define PWR_EN_PORT GPIOC
#define PWR_EN_PIN 4
#define PWR_BAT_PORT GPIOC
#define PWR_BAT_PIN 8
#define PWR_BAT_CHANNEL 9
#define PWR_BAT_SCALE_FACTOR (1.0F / 0.55F)
#define PWR_USB_PORT GPIOA
#define PWR_USB_PIN 9
// PA9 is EXTI[2] (PA8-PA11)
#define PWR_USB_EXTI_LINE 2
#define PWR_USB_EXTI_SEL 1
// The charger has no status output: charging is inferred from the
// battery voltage
#define PWR_CHRG_VOLTAGE 4.1F
#define PWR_CHRG_HYSTERESIS 0.05F

#define TUBE_HV_PORT GPIOC
#define TUBE_HV_PIN 5
// HV converter run time: 5 of every 24 ticks, and 3 ticks after each pulse
#define TUBE_HV_PERIOD_TICKS 24
#define TUBE_HV_BURST_TICKS 5
#define TUBE_HV_PULSE_TICKS 3
// COMP2 positive input 1
#define TUBE_DET_PORT GPIOA
#define TUBE_DET_PIN 8
#define TUBE_DET_COMP COMP2
#define TUBE_DET_TIMER BSTIM32

#define KEY_LEFT_PORT GPIOA
#define KEY_LEFT_PIN 15
#define KEY_RIGHT_PORT GPIOD
#define KEY_RIGHT_PIN 11
#define KEY_OK_PORT GPIOA
#define KEY_OK_PIN 10
// PA10 is WKUP1
#define KEY_OK_WKUP 1

#define DISPLAY_RESX_PORT GPIOB
#define DISPLAY_RESX_PIN 13
#define DISPLAY_CSX_PORT GPIOB
#define DISPLAY_CSX_PIN 3
#define DISPLAY_DCX_PORT GPIOB
#define DISPLAY_DCX_PIN 8
#define DISPLAY_SCL_PORT GPIOB
#define DISPLAY_SCL_PIN 9
#define DISPLAY_SDA_PORT GPIOB
#define DISPLAY_SDA_PIN 11
#define DISPLAY_SPI SPI1
#define DISPLAY_PWR_PORT GPIOB
#define DISPLAY_PWR_PIN 14
// ATIM_CH1N (second digital function of PB2); stock frequency
#define DISPLAY_BACKLIGHT_PORT GPIOB
#define DISPLAY_BACKLIGHT_PIN 2
#define DISPLAY_BACKLIGHT_TIMER ATIM
#define DISPLAY_BACKLIGHT_TIMER_PRESCALER 2
#define DISPLAY_BACKLIGHT_TIMER_PERIOD 10000

// GPTIM0_CH1 (second digital function of PB10); stock frequency
#define BUZZER_PORT GPIOB
#define BUZZER_PIN 10
#define BUZZER_TIMER GPTIM0
#define BUZZER_TIMER_PRESCALER 3
#define BUZZER_TIMER_PERIOD 13400

#define PULSE_LED_PORT GPIOC
#define PULSE_LED_PIN 3
#define ALERT_LED_PORT GPIOC
#define ALERT_LED_PIN 2

#define UART_INTERFACE UART5
#define UART_RX_PORT GPIOD
#define UART_RX_PIN 0
#define UART_TX_PORT GPIOD
#define UART_TX_PIN 1
#define UART_IRQ UART5_IRQn
#define UART_IRQ_HANDLER UART5_IRQHandler

#define XTLF_IN_PORT GPIOD
#define XTLF_IN_PIN 9
#define XTLF_OUT_PORT GPIOD
#define XTLF_OUT_PIN 10

// PC9 is tied to ground: never drive it high

#endif
