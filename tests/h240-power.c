/* Register-level regression for the H240 battery STOP sequence. License: MIT */

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

static struct
{
    uint32_t address;
    uint32_t value;
} registers[16];

static uint32_t *reg32(uint32_t address)
{
    for (unsigned i = 0; i < sizeof(registers) / sizeof(registers[0]); ++i)
        if (!registers[i].address || registers[i].address == address)
        {
            registers[i].address = address;
            return &registers[i].value;
        }
    assert(0);
    return 0;
}

#define H240_POWER_REG32(address) (*reg32(address))
static uint32_t maskInterrupts(void);
static void restoreInterrupts(uint32_t mask);
static void waitForWake(void);
#include "../platform.io/src/ca32/h240_power.c"

static bool irqMasked, displayAsleep, clockRestored, usbDigital;
static bool centerHeld, usbPresent;
static unsigned waitCount;

void h240SuspendDisplay(void)
{
    assert(!irqMasked && !displayAsleep);
    displayAsleep = true;
}

static uint32_t maskInterrupts(void)
{
    assert(displayAsleep);
    irqMasked = true;
    return 0;
}

void ca32GpioInput(unsigned port, unsigned pin, CA32GpioPull pull)
{
    assert(irqMasked && port == CA32_GPIO_B && pin == 4 && pull == (1U << 6));
    usbDigital = true;
}

bool ca32GpioRead(unsigned port, unsigned pin)
{
    assert(usbDigital && port == CA32_GPIO_B && (pin == 4 || pin == 15));
    assert(EXTI_IMR == ((1U << 4) | (1U << 15) | 2U));
    assert(NVIC_ISER == (1U << 7));
    return pin == 4 ? usbPresent : !centerHeld;
}

static void waitForWake(void)
{
    assert(irqMasked && displayAsleep && !usbPresent && !centerHeld);
    assert(SCB_SCR == 4 && !SYSTICK_CTRL && SCB_ICSR == (1U << 25));
    assert(EXTI_PORT4 == 0xabc1 && EXTI_PORT15 == 0x1abc);
    assert(EXTI_RTSR == ((1U << 4) | 2U));
    assert(EXTI_FTSR == ((1U << 15) | 2U));
    assert(EXTI_PR == ((1U << 4) | (1U << 15)) && NVIC_ICPR == (1U << 7));
    assert(PWR_CR == 0x100 && (RCC_APB1ENR & RCC_PWR_ENABLE));
    ++waitCount;
}

void initSystem(void)
{
    assert(irqMasked && !SCB_SCR);
    clockRestored = true;
}

void ca32GpioAnalog(unsigned port, unsigned pin, unsigned function)
{
    assert(port == CA32_GPIO_B && pin == 4 && function == 5 && clockRestored);
    usbDigital = false;
}

static void restoreInterrupts(uint32_t mask)
{
    assert(!mask && !usbDigital && clockRestored && SYSTICK_CTRL == 7);
    assert(NVIC_ICER == (1U << 7) && NVIC_ICPR == (1U << 7));
    assert(EXTI_IMR == 2 && EXTI_RTSR == 2 && EXTI_FTSR == 2);
    irqMasked = false;
}

void h240ResumeDisplay(void)
{
    assert(!irqMasked && displayAsleep && clockRestored);
    displayAsleep = false;
    clockRestored = false;
}

int main(void)
{
    EXTI_PORT4 = 0xabcf;
    EXTI_PORT15 = 0xfabc;
    EXTI_IMR = EXTI_RTSR = EXTI_FTSR = 2;
    PWR_CR = 0x103;
    RCC_APB1ENR = 2;
    SYSTICK_CTRL = 7;
    h240SleepOnBattery();
    assert(waitCount == 1 && RCC_APB1ENR == 2);

    // An already-active level has no new edge to deliver.
    centerHeld = true;
    h240SleepOnBattery();
    assert(waitCount == 1);
    centerHeld = false;
    usbPresent = true;
    RCC_APB1ENR |= RCC_PWR_ENABLE;
    h240SleepOnBattery();
    assert(waitCount == 1 && RCC_APB1ENR == (RCC_PWR_ENABLE | 2));
    usbPresent = false;
    h240SleepOnBattery();
    assert(waitCount == 2);
    return 0;
}
