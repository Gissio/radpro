/*
 * Rad Pro
 * STM32 restart
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

// Restarts the firmware, from the bootloader and the loader. The interrupts are
// disabled.

#if !defined(STM32_RESTART_H)
#define STM32_RESTART_H

#include "../stm32/device.h"

static __attribute__((noreturn)) void restart(void)
{
#if defined(USB_INTERFACE)
    // After a reset, the manufacturer's bootloader stays active while a host is
    // connected: start the firmware directly.
    SysTick->CTRL = 0;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;

    // Reset all peripherals but the GPIO ports, which keep the power on
    const uint32_t gpioReset = RCC_APB2RSTR_AFIORST | RCC_APB2RSTR_IOPARST | RCC_APB2RSTR_IOPBRST |
                               RCC_APB2RSTR_IOPCRST | RCC_APB2RSTR_IOPDRST | RCC_APB2RSTR_IOPERST;
    RCC->APB1RSTR = 0xffffffff;
    RCC->APB2RSTR = ~gpioReset;
    RCC->APB1RSTR = 0;
    RCC->APB2RSTR = 0;
    RCC->APB1ENR = 0;

    for (uint32_t i = 0; i < 8; i++)
    {
        NVIC->ICER[i] = 0xffffffff;
        NVIC->ICPR[i] = 0xffffffff;
    }

    iwdg_reload();

    const VectorTable *firmware = (const VectorTable *)FIRMWARE_BASE;
    __asm__ volatile("msr msp, %0\n"
                     "cpsie i\n"
                     "bx %1\n"
                     : : "r"(firmware->sp), "r"(firmware->onReset));
#endif

    // Let the watchdog reset the device: the firmware then powers on by itself
    while (true)
        ;
}

#endif
