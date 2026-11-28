/* Rad Pro H240 battery STOP and wake sources. License: MIT */

#if defined(CA32) && defined(H240)

#include <stdint.h>

#include "ca32_gpio.h"
#include "h240_display.h"
#include "../peripherals/led.h"
#include "../peripherals/vibrator.h"
#include "../system/power.h"
#include "../system/system.h"

#ifndef H240_POWER_REG32
#define H240_POWER_REG32(address) (*(volatile uint32_t *)(uintptr_t)(address))

static uint32_t maskInterrupts(void)
{
    uint32_t mask;
    __asm__ volatile("mrs %0, primask\n\tcpsid i" : "=r"(mask) : : "memory");
    return mask;
}

static void restoreInterrupts(uint32_t mask)
{
    __asm__ volatile("dsb\n\tmsr primask, %0\n\tisb" : : "r"(mask) : "memory");
}

static void waitForWake(void)
{
    __asm__ volatile("dsb\n\twfi\n\tisb" ::: "memory");
}
#endif

#define RCC_APB1ENR H240_POWER_REG32(0x4002101cU)
#define RCC_PWR_ENABLE (1U << 28)
#define PWR_CR H240_POWER_REG32(0x40000c00U)
#define PWR_MODE_MASK 3U
#define EXTI_PORT4 H240_POWER_REG32(0x4001000cU)
#define EXTI_PORT15 H240_POWER_REG32(0x40010014U)
#define EXTI_IMR H240_POWER_REG32(0x40010400U)
#define EXTI_RTSR H240_POWER_REG32(0x40010408U)
#define EXTI_FTSR H240_POWER_REG32(0x4001040cU)
#define EXTI_PR H240_POWER_REG32(0x40010414U)
#define USB_LINE (1U << 4)
#define CENTER_LINE (1U << 15)
#define WAKE_LINES (USB_LINE | CENTER_LINE)
#define WAKE_IRQ (1U << 7)

#define SYSTICK_CTRL H240_POWER_REG32(0xe000e010U)
#define NVIC_ISER H240_POWER_REG32(0xe000e100U)
#define NVIC_ICER H240_POWER_REG32(0xe000e180U)
#define NVIC_ICPR H240_POWER_REG32(0xe000e280U)
#define SCB_ICSR H240_POWER_REG32(0xe000ed04U)
#define SCB_SCR H240_POWER_REG32(0xe000ed10U)
#define PENDSTCLR (1U << 25)
#define SLEEPDEEP (1U << 2)

void h240SleepOnBattery(void)
{
    h240SuspendDisplay();

    uint32_t interruptMask = maskInterrupts();
    uint32_t tickControl = SYSTICK_CTRL;
    SYSTICK_CTRL = 0;
    SCB_ICSR = PENDSTCLR;
#if defined(VIBRATOR)
    setVibrator(false);
#endif
#if defined(PULSE_LED)
    setPulseLED(false);
#endif

    // PB4 normally measures VBUS through the ADC. PB15 is already pulled up.
    ca32GpioInput(CA32_GPIO_B, 4, CA32_GPIO_PULL_DOWN);
    EXTI_PORT4 = (EXTI_PORT4 & ~0xfU) | 1U;
    EXTI_PORT15 = (EXTI_PORT15 & ~(0xfU << 12)) | (1U << 12);
    EXTI_PR = WAKE_LINES;
    NVIC_ICPR = WAKE_IRQ;
    EXTI_RTSR = (EXTI_RTSR & ~CENTER_LINE) | USB_LINE;
    EXTI_FTSR = (EXTI_FTSR & ~USB_LINE) | CENTER_LINE;
    EXTI_IMR |= WAKE_LINES;
    NVIC_ISER = WAKE_IRQ;

    uint32_t powerClock = RCC_APB1ENR & RCC_PWR_ENABLE;
    RCC_APB1ENR |= RCC_PWR_ENABLE;
    PWR_CR &= ~PWR_MODE_MASK;
    // Sample both levels after arming. A later edge pends IRQ7 and releases
    // WFI even with PRIMASK set. Consume it here before unmasking interrupts.
    if (ca32GpioRead(CA32_GPIO_B, 15) && !ca32GpioRead(CA32_GPIO_B, 4))
    {
        SCB_SCR |= SLEEPDEEP;
        waitForWake();
        SCB_SCR &= ~SLEEPDEEP;
    }

    NVIC_ICER = WAKE_IRQ;
    EXTI_IMR &= ~WAKE_LINES;
    EXTI_RTSR &= ~USB_LINE;
    EXTI_FTSR &= ~CENTER_LINE;
    EXTI_PR = WAKE_LINES;
    NVIC_ICPR = WAKE_IRQ;
    RCC_APB1ENR = (RCC_APB1ENR & ~RCC_PWR_ENABLE) | powerClock;
    initSystem();
    ca32GpioAnalog(CA32_GPIO_B, 4, 5);
    SYSTICK_CTRL = tickControl;
    restoreInterrupts(interruptMask);

    h240ResumeDisplay();
}

#endif
