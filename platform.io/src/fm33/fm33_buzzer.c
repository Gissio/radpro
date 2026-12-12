/*
 * Rad Pro
 * FM33 buzzer
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#if defined(BUZZER)

#include "../fm33/device.h"
#include "../peripherals/buzzer.h"

void initBuzzer(void)
{
    // Timer: PWM mode 1 on channel 1, off (CCR1 = 0) before the pin is
    // switched to the timer
    set_bits(RCC->PCLKCR4, RCC_PCLKCR4_GPTIM0);

    BUZZER_TIMER->PSC = BUZZER_TIMER_PRESCALER - 1;
    BUZZER_TIMER->ARR = BUZZER_TIMER_PERIOD - 1;
    BUZZER_TIMER->CCR1 = 0;
    BUZZER_TIMER->CCMR1 = TIM_CCMR1_OC1M_PWM1 | TIM_CCMR1_OC1PE;
    BUZZER_TIMER->CCER = TIM_CCER_CC1E;
    BUZZER_TIMER->EGR = TIM_EGR_UG;
    BUZZER_TIMER->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;

    // GPIO: GPTIM0_CH1 is the second digital function
    gpio_setup_digital(BUZZER_PORT, BUZZER_PIN, true);
}

void setBuzzer(bool value)
{
    BUZZER_TIMER->CCR1 = value ? (BUZZER_TIMER_PERIOD / 2) : 0;
}

#endif

#endif
