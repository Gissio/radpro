/*
 * Rad Pro
 * FM33 display backlight
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../peripherals/display.h"
#include "../system/settings.h"

#define BACKLIGHT_ONTIME(duty) ((uint16_t)((duty) * DISPLAY_BACKLIGHT_TIMER_PERIOD))

// PWM on-time for off, then gamma-corrected brightness levels:
// [0.25, 0.5, 0.75, 1] ^ 2.2
static const uint16_t backlightOnTime[] = {
    BACKLIGHT_ONTIME(0.0F),
    BACKLIGHT_ONTIME(0.0473661F),
    BACKLIGHT_ONTIME(0.2176376F),
    BACKLIGHT_ONTIME(0.5310492F),
    BACKLIGHT_ONTIME(1.0F),
};

void initBacklight(void)
{
    // Timer: APB clock, PWM mode 1 on the complementary output of channel 1
    // (with only CC1NE set, OC1N follows OC1REF without inversion), off
    // (CCR1 = 0) before the pin is switched to the timer
    set_bits(RCC->PCLKCR4, RCC_PCLKCR4_ATIM);
    modify_bits(RCC->OPCCR1, RCC_OPCCR1_ATCKS_Msk | RCC_OPCCR1_ATCKE, RCC_OPCCR1_ATCKE);

    DISPLAY_BACKLIGHT_TIMER->PSC = DISPLAY_BACKLIGHT_TIMER_PRESCALER - 1;
    DISPLAY_BACKLIGHT_TIMER->ARR = DISPLAY_BACKLIGHT_TIMER_PERIOD - 1;
    DISPLAY_BACKLIGHT_TIMER->CCR1 = 0;
    DISPLAY_BACKLIGHT_TIMER->CCMR1 = TIM_CCMR1_OC1M_PWM1 | TIM_CCMR1_OC1PE;
    DISPLAY_BACKLIGHT_TIMER->CCER = TIM_CCER_CC1NE;
    DISPLAY_BACKLIGHT_TIMER->BDTR = TIM_BDTR_MOE;
    DISPLAY_BACKLIGHT_TIMER->EGR = TIM_EGR_UG;
    DISPLAY_BACKLIGHT_TIMER->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;

    // GPIO: ATIM_CH1N is the second digital function
    gpio_setup_digital(DISPLAY_BACKLIGHT_PORT, DISPLAY_BACKLIGHT_PIN, true);
}

void setBacklight(bool value)
{
    // A single register write: safe from any context
    DISPLAY_BACKLIGHT_TIMER->CCR1 = backlightOnTime[value ? (settings.displayBrightness + 1) : 0];
}

#endif
