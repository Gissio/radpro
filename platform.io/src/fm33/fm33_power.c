/*
 * Rad Pro
 * FM33 power
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * The MCU is always powered by the battery: powering off means deep sleep.
 * The power key or USB wakes the MCU, which then resets, so the firmware
 * boots as on devices with a power switch.
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../system/power.h"

void initPower(bool value)
{
    // The power-off request (setPowerEnabled) is separate from PWR_EN, which
    // stays on while awake
    (void)value;

    gpio_set(PWR_EN_PORT, PWR_EN_PIN);
    gpio_setup_output(PWR_EN_PORT, PWR_EN_PIN);

    gpio_setup_input(PWR_USB_PORT, PWR_USB_PIN, false);
}

bool isUSBPowered(void)
{
    return gpio_get(PWR_USB_PORT, PWR_USB_PIN);
}

bool isBatteryCharging(void)
{
    static bool charging;

    if (!isUSBPowered())
        charging = false;
    else
    {
        float threshold = PWR_CHRG_VOLTAGE;
        if (charging)
            threshold += PWR_CHRG_HYSTERESIS;

        charging = (getBatteryVoltage() < threshold);
    }

    return charging;
}

bool wasResetByWatchdog(void)
{
    return get_bits(RCC->RSTFR, RCC_RSTFR_IWDTN);
}

void clearResetFlags(void)
{
    // Write 1 to clear
    RCC->RSTFR = RCC->RSTFR;
}

static void setupOutputLow(GPIO_Type *port, uint32_t pin)
{
    gpio_clear(port, pin);
    gpio_setup_output(port, pin);
}

void enterDeepSleep(void)
{
    // The RTC keeps time on LSCLK while off; the last reset put it on LPOSC
    switchLSCLKToXTLF();

    __disable_irq();

    SysTick->CTRL = 0;
    NVIC->ICER[0] = 0xffffffff;

    // Tube: HV converter, comparator and its reference buffer off
    gpio_clear(TUBE_HV_PORT, TUBE_HV_PIN);
    clear_bits(TUBE_DET_COMP->CR, COMP_CR_CMPEN);
    set_bits(OPA1->CR, OPA_CR_BUFENB);

    // HV converter supply and battery divider off
    gpio_clear(PWR_EN_PORT, PWR_EN_PIN);

    // ADC reference buffer off (initADC() turns it on after the reset).
    // VREF1p2 itself stays on: the BOR power-down reset needs it.
    clear_bits(VREF->BUFCR, VREF_BUFCR_VREFBUFFER_EN);

    // Backlight, buzzer, LEDs off
    setupOutputLow(DISPLAY_BACKLIGHT_PORT, DISPLAY_BACKLIGHT_PIN);
    setupOutputLow(BUZZER_PORT, BUZZER_PIN);
    setupOutputLow(PULSE_LED_PORT, PULSE_LED_PIN);
    setupOutputLow(ALERT_LED_PORT, ALERT_LED_PIN);

    // Display supply off; its inputs low, so they do not back-power it
    gpio_set(DISPLAY_PWR_PORT, DISPLAY_PWR_PIN);
    setupOutputLow(DISPLAY_RESX_PORT, DISPLAY_RESX_PIN);
    setupOutputLow(DISPLAY_CSX_PORT, DISPLAY_CSX_PIN);
    setupOutputLow(DISPLAY_DCX_PORT, DISPLAY_DCX_PIN);
    setupOutputLow(DISPLAY_SCL_PORT, DISPLAY_SCL_PIN);
    setupOutputLow(DISPLAY_SDA_PORT, DISPLAY_SDA_PIN);

    // UART pins high-impedance
    gpio_setup_analog(UART_RX_PORT, UART_RX_PIN);
    gpio_setup_analog(UART_TX_PORT, UART_TX_PIN);

    // System clock: RCHF (deep sleep stops the PLL, and wakes up on RCHF)
    modify_bits(RCC->SYSCLKCR, RCC_SYSCLKCR_SYSCLKSEL_Msk, 0);
    clear_bits(RCC->PLLCR, RCC_PLLCR_EN);

    // Wake up on the power key: WKUP falling edge (WKISEL routes it to
    // WKUP_IRQn instead of the NMI)
    gpio_setup_input(KEY_OK_PORT, KEY_OK_PIN, true);
    GPIO->PINWKEN = GPIO_PINWKEN_WKISEL |
                    (1U << (GPIO_PINWKEN_EN_Pos + KEY_OK_WKUP));

    // Wake up on USB: EXTI rising edge (sampled with LSCLK in deep sleep,
    // SLP_ENEXTI is set by default)
    gpio_setup_input(PWR_USB_PORT, PWR_USB_PIN, false);
    GPIO->EXTIEDS = 0xffffffff;
    modify_bits(GPIO->EXTISEL,
                GPIO_EXTISEL_ASEL_Msk(PWR_USB_EXTI_LINE),
                PWR_USB_EXTI_SEL << GPIO_EXTISEL_ASEL_Pos(PWR_USB_EXTI_LINE));
    set_bits(RCC->OPCCR1, RCC_OPCCR1_EXTICKE);
    modify_bits(GPIO->EXTIEDS,
                GPIO_EXTIEDS_Msk(PWR_USB_EXTI_LINE),
                GPIO_EXTIEDS_RISING << GPIO_EXTIEDS_Pos(PWR_USB_EXTI_LINE));

    // The IWDT keeps running: wake up every second to service it, with a
    // longer timeout as margin
    iwdt_reload();
    modify_bits(IWDT->CR, IWDT_CR_OVP_Msk, IWDT_CR_OVP_4S);
    RTC->IER = RTC_IER_SEC_IE;

    // Wake-up sources are taken with PRIMASK set: no handler runs
    NVIC_EnableIRQ(WKUP_IRQn);
    NVIC_EnableIRQ(GPIO_IRQn);
    NVIC_EnableIRQ(RTC_IRQn);

    // DeepSleep (the Cortex SLEEPDEEP bit must stay clear), waking up on RCHF
    PMU->CR = PMU_CR_PMOD_SLEEP | PMU_CR_SLPDP;

    while (true)
    {
        iwdt_reload();

        RTC->ISR = RTC_ISR_SEC_IF;
        GPIO->EXTIISR = 1U << PWR_USB_EXTI_LINE;
        PMU->WKFR = PMU_WKFR_Msk;
        NVIC->ICPR[0] = 0xffffffff;

        if (!gpio_get(KEY_OK_PORT, KEY_OK_PIN) ||
            gpio_get(PWR_USB_PORT, PWR_USB_PIN))
            break;

        __WFI();
    }

    NVIC_SystemReset();
}

#endif
