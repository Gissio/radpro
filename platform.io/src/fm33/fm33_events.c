/*
 * Rad Pro
 * FM33 events
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../system/events.h"
#include "../system/power.h"

// The power key must be up this long before deep sleep: otherwise the long
// press that powered off, or its release bounce, wakes the device at once
#define POWER_KEY_RELEASE_TICKS 50

static bool powerOffRequested;

void initEvents(void)
{
    // SysTick
    NVIC_SetPriority(SysTick_IRQn, 2);
    SysTick->LOAD = AHB_FREQUENCY / SYSTICK_FREQUENCY - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;

    // IWDT: the first service starts it; the timeout can only be changed
    // right after a service
    iwdt_reload();
    modify_bits(IWDT->CR, IWDT_CR_OVP_Msk, IWDT_CR_OVP_1S);
}

void SysTick_Handler(void)
{
    currentTick++;

    onTick();

    onTubeHVTick();
}

void reloadWatchdog(void)
{
    iwdt_reload();
}

void setPowerEnabled(bool value)
{
    powerOffRequested = !value;
}

void sleep(uint32_t value)
{
    static uint32_t powerKeyDownTick;

    uint32_t targetTick = currentTick + value;
    bool waiting;

    do
    {
        iwdt_reload();

        if (!gpio_get(KEY_OK_PORT, KEY_OK_PIN))
            powerKeyDownTick = currentTick;

        // Powered off: deep sleep until the power key or USB wakes the
        // device. With USB, the device stays awake to show the battery
        // indicator.
        if (powerOffRequested && !isUSBPowered() &&
            ((currentTick - powerKeyDownTick) >= POWER_KEY_RELEASE_TICKS))
            enterDeepSleep();

        // Check and sleep with IRQs masked, so a tick arriving between the
        // check and WFI is not missed (WFI still wakes on pending IRQs)
        __disable_irq();

        waiting = (int32_t)(currentTick - targetTick) < 0;
        if (waiting)
            __WFI();

        __enable_irq();
    } while (waiting);
}

#endif
