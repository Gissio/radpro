/*
 * Rad Pro
 * STM32 power
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(STM32)

#include "../system/events.h"
#include "../system/power.h"
#include "../stm32/device.h"

// pull: FLOATING, PULLUP or PULLDOWN
#if defined(STM32F0) || defined(STM32G0) || defined(STM32L4)
#define setupOutput(port, pin) \
    gpio_setup_output(port, pin, GPIO_OUTPUTTYPE_PUSHPULL, GPIO_OUTPUTSPEED_2MHZ, GPIO_PULL_FLOATING)
#define setupInput(port, pin, pull) \
    gpio_setup_input(port, pin, GPIO_PULL_##pull)
#elif defined(STM32F1)
#define setupOutput(port, pin) \
    gpio_setup(port, pin, GPIO_MODE_OUTPUT_2MHZ_PUSHPULL)
#define setupInput(port, pin, pull) \
    gpio_setup(port, pin, GPIO_MODE_INPUT_##pull)
#else
#error "Unsupported STM32 family"
#endif

void initPower(bool value)
{
    setPowerEnabled(value);
    setupOutput(PWR_EN_PORT, PWR_EN_PIN);

#if defined(PWR_VCC_PORT)
    gpio_set(PWR_VCC_PORT, PWR_VCC_PIN);
    setupOutput(PWR_VCC_PORT, PWR_VCC_PIN);
#endif

#if defined(PWR_USB_PORT)
#if defined(PWR_USB_PULLUP)
    setupInput(PWR_USB_PORT, PWR_USB_PIN, PULLUP);
#else
    setupInput(PWR_USB_PORT, PWR_USB_PIN, FLOATING);
#endif
#endif

#if defined(PWR_USB_USART)
    setupInput(USART_RX_PORT, USART_RX_PIN, PULLDOWN);
#endif

#if defined(PWR_CHRG_PORT)
    // With PWR_CHRG_CHANNEL, the pin is sampled by the ADC but must stay in
    // input mode: analog mode would disconnect the pull-up, which creates
    // the intermediate (battery-powered) level
#if defined(PWR_CHRG_PULLUP)
    setupInput(PWR_CHRG_PORT, PWR_CHRG_PIN, PULLUP);
#else
    setupInput(PWR_CHRG_PORT, PWR_CHRG_PIN, FLOATING);
#endif
#endif
}

void setPowerEnabled(bool value)
{
#if defined(PWR_EN_ACTIVE_LOW)
    value = !value;
#endif
    gpio_modify(PWR_EN_PORT, PWR_EN_PIN, value);
}

#if defined(PWR_USB_USART)

// The RX line is high while the serial adapter is connected, except for short
// times while it sends data: ignore changes that do not last. Connecting is
// faster, as it must fit between the requests of a host that keeps trying, and
// immediate at startup.
//
// The USB-to-serial mod powers the device like the batteries do, so batteries
// also power the adapter: with them, the line stays high after unplugging USB.
#define USB_CONNECT_TICKS ((uint32_t)(0.05 * SYSTICK_FREQUENCY))
#define USB_DISCONNECT_TICKS ((uint32_t)(1.0 * SYSTICK_FREQUENCY))

bool isUSBPowered(void)
{
    static bool usbPowered;
    static uint32_t steadyTick = -USB_CONNECT_TICKS;

    if (gpio_get(USART_RX_PORT, USART_RX_PIN) == usbPowered)
        steadyTick = currentTick;
    else if ((currentTick - steadyTick) >= (usbPowered ? USB_DISCONNECT_TICKS : USB_CONNECT_TICKS))
        usbPowered = !usbPowered;

    return usbPowered;
}

#elif !defined(PWR_CHRG_CHANNEL)

bool isUSBPowered(void)
{
    bool value = isBatteryCharging();
#if defined(PWR_USB_PORT)
#if defined(PWR_USB_ACTIVE_LOW)
    value |= !gpio_get(PWR_USB_PORT, PWR_USB_PIN);
#else
    value |= gpio_get(PWR_USB_PORT, PWR_USB_PIN);
#endif
#endif
    return value;
}

#endif

#if !defined(PWR_CHRG_CHANNEL)

bool isBatteryCharging(void)
{
#if defined(PWR_CHRG_PORT)
#if defined(PWR_CHRG_ACTIVE_LOW)
    return !gpio_get(PWR_CHRG_PORT, PWR_CHRG_PIN);
#else
    return gpio_get(PWR_CHRG_PORT, PWR_CHRG_PIN);
#endif
#else
    return false;
#endif
}

#endif

bool wasResetByWatchdog(void)
{
    return get_bits(RCC->CSR, RCC_CSR_IWDGRSTF);
}

void clearResetFlags(void)
{
    set_bits(RCC->CSR, RCC_CSR_RMVF);
}

#endif
