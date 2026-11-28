#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

static uint32_t rcc;
static uint32_t pwrControl;
static uint32_t pwrStatus;
static uint16_t rtc[8];
static unsigned oscillatorPins;
static bool oscillatorReady;

static uint32_t *reg32(uint32_t address)
{
    switch (address)
    {
    case 0x4002101cU:
        return &rcc;
    case 0x40000c00U:
        return &pwrControl;
    case 0x40000c08U:
        return &pwrStatus;
    default:
        assert(0);
        return 0;
    }
}

#define CA32_RTC_REG16(address) rtc[((address) - 0x40002800U) / 4U]
#define CA32_RTC_REG32(address) (*reg32(address))

#include "../platform.io/src/ca32/ca32_rtc.c"

volatile uint32_t currentTick;

void syncTick(void)
{
    ++currentTick;
    if (oscillatorReady && (pwrControl & (1U << 8)))
    {
        pwrStatus |= PWR_LSE_READY;
        RTC_CRL |= RTC_WRITE_READY;
        if ((pwrStatus & (1U << 15)) && RTC_PRLH == 0 && RTC_PRLL == RTC_PRESCALER)
            RTC_CRL |= RTC_SYNCHRONIZED;
    }
}

void ca32GpioAnalog(unsigned port, unsigned pin, unsigned function)
{
    assert(port == CA32_GPIO_A && (pin == 6 || pin == 7) && function == 5);
    oscillatorPins |= 1U << pin;
}

int main(void)
{
    assert(getDeviceTime() == 0);
    initRTC();
    assert(!rtcEnabled && currentTick == RTC_LSE_TIMEOUT_TICKS);
    assert(pwrControl == 0);
    assert(!setDeviceTime(RTC_MINIMUM_TIME));

    oscillatorReady = true;
    RTC_PRLL = 8192;
    RTC_CNTL = 123;
    initRTC();
    assert(rtcEnabled && rcc == RCC_RTC_PWR_ENABLE && oscillatorPins == (3U << 6));
    assert((PWR_CSR & (1U << 15)) && pwrControl == 0);
    assert(RTC_PRLL == RTC_PRESCALER && RTC_CNTL == 123);
    assert(getDeviceTime() == 0);
    assert(!setDeviceTime(RTC_MINIMUM_TIME - 1U));
    assert(setDeviceTime(RTC_MINIMUM_TIME));
    assert(getDeviceTimeFast() == RTC_MINIMUM_TIME);

    rtcEnabled = false;
    assert(RTC_CNTH != 0);
    // The H240 reports zero for PRLL even while its counter advances at 1 Hz.
    RTC_PRLL = 0;
    initRTC();
    assert(rtcEnabled && getDeviceTime() == RTC_MINIMUM_TIME);

    pwrStatus = 0;
    assert(getDeviceTime() == 0);
    initRTC();
    assert(rtcEnabled && getDeviceTime() == RTC_MINIMUM_TIME);
    return 0;
}
