/*
 * Rad Pro
 * FM33 LED
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../peripherals/led.h"

#if defined(PULSE_LED)

void initPulseLED(void)
{
    gpio_setup_output(PULSE_LED_PORT, PULSE_LED_PIN);
}

void setPulseLED(bool value)
{
    gpio_modify(PULSE_LED_PORT, PULSE_LED_PIN, value);
}

#endif

#if defined(ALERT_LED)

void initAlertLED(void)
{
    gpio_setup_output(ALERT_LED_PORT, ALERT_LED_PIN);
}

void setAlertLED(bool value)
{
    gpio_modify(ALERT_LED_PORT, ALERT_LED_PIN, value);
}

#endif

#endif
