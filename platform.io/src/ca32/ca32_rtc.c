/* Rad Pro CA32 real-time clock. License: MIT */

#if defined(CA32) && defined(H240)

#include "ca32_gpio.h"
#include "../peripherals/rtc.h"
#include "../system/events.h"

#ifndef CA32_RTC_REG16
#define CA32_RTC_REG16(address) (*(volatile uint16_t *)(uintptr_t)(address))
#define CA32_RTC_REG32(address) (*(volatile uint32_t *)(uintptr_t)(address))
#endif

// CA32F01XX section 2.16 and the H240 factory RTC accessors at 0x08004a50–0x08004c68.
#define RCC_APB1ENR CA32_RTC_REG32(0x4002101cU)
#define PWR_CR CA32_RTC_REG32(0x40000c00U)
#define PWR_CSR CA32_RTC_REG32(0x40000c08U)
#define RTC_CRL CA32_RTC_REG16(0x40002804U)
#define RTC_PRLH CA32_RTC_REG16(0x40002808U)
#define RTC_PRLL CA32_RTC_REG16(0x4000280cU)
#define RTC_CNTH CA32_RTC_REG16(0x40002818U)
#define RTC_CNTL CA32_RTC_REG16(0x4000281cU)

#define RCC_RTC_PWR_ENABLE (3U << 27)
#define PWR_BACKUP_WRITE (1U << 8)
#define PWR_LSE_ENABLE (1U << 0)
#define PWR_LSE_READY (1U << 1)
#define PWR_RTC_ENABLE (1U << 8)
#define PWR_RTC_CLOCK_ENABLE (1U << 15)
#define PWR_RTC_RUNNING (PWR_LSE_READY | PWR_RTC_CLOCK_ENABLE)
#define RTC_SYNCHRONIZED (1U << 3)
#define RTC_CONFIG (1U << 4)
#define RTC_WRITE_READY (1U << 5)
#define RTC_PRESCALER 32767U
#define RTC_LSE_TIMEOUT_TICKS (2U * SYSTICK_FREQUENCY)
#define RTC_SYNC_TIMEOUT_TICKS (SYSTICK_FREQUENCY / 20U)

// One extra UTC day accommodates the earliest local date and time zones.
#define RTC_MINIMUM_TIME 1735603200U // 2024-12-31 UTC
#define RTC_MAXIMUM_TIME 4102531200U // 2100-01-02 UTC (exclusive)

static bool rtcEnabled;

static bool waitRTC(uint16_t flag)
{
    uint32_t start = currentTick;
    while (!(RTC_CRL & flag))
    {
        if (currentTick - start >= RTC_SYNC_TIMEOUT_TICKS)
            return false;
        syncTick();
    }
    return true;
}

void initRTC(void)
{
    if (rtcEnabled && (PWR_CSR & PWR_RTC_RUNNING) == PWR_RTC_RUNNING)
        return;

    rtcEnabled = false;
    RCC_APB1ENR |= RCC_RTC_PWR_ENABLE;
    PWR_CR |= PWR_BACKUP_WRITE;
    ca32GpioAnalog(CA32_GPIO_A, 6, 5);
    ca32GpioAnalog(CA32_GPIO_A, 7, 5);
    PWR_CSR |= PWR_LSE_ENABLE;

    uint32_t start = currentTick;
    while (!(PWR_CSR & PWR_LSE_READY))
    {
        if (currentTick - start >= RTC_LSE_TIMEOUT_TICKS)
            goto lockBackup;
        syncTick();
    }

    PWR_CSR |= PWR_RTC_ENABLE;
    if (waitRTC(RTC_WRITE_READY))
    {
        // Prescaler readback is zero on the H240 even while the counter runs at 1 Hz.
        RTC_CRL |= RTC_CONFIG;
        RTC_PRLH = 0;
        RTC_PRLL = RTC_PRESCALER;
        RTC_CRL &= (uint16_t)~RTC_CONFIG;

        // The factory starts the prescaled clock at 0x08004ab2 before requesting synchronization.
        PWR_CSR |= PWR_RTC_CLOCK_ENABLE;
        RTC_CRL &= (uint16_t)~RTC_SYNCHRONIZED;
        rtcEnabled = waitRTC(RTC_SYNCHRONIZED) && waitRTC(RTC_WRITE_READY);
    }

lockBackup:
    PWR_CR &= ~PWR_BACKUP_WRITE;
}

static bool validRTCTime(uint32_t value)
{
    return value >= RTC_MINIMUM_TIME && value < RTC_MAXIMUM_TIME;
}

bool setDeviceTime(uint32_t value)
{
    if (!rtcEnabled || (PWR_CSR & PWR_RTC_RUNNING) != PWR_RTC_RUNNING ||
        !validRTCTime(value) || !waitRTC(RTC_WRITE_READY))
        return false;

    PWR_CR |= PWR_BACKUP_WRITE;
    RTC_CRL |= RTC_CONFIG;
    RTC_CNTH = value >> 16;
    RTC_CNTL = value & 0xffffU;
    RTC_CRL &= (uint16_t)~RTC_CONFIG;
    bool written = waitRTC(RTC_WRITE_READY);
    PWR_CR &= ~PWR_BACKUP_WRITE;
    return written;
}

uint32_t getDeviceTime(void)
{
    if (!rtcEnabled || (PWR_CSR & PWR_RTC_RUNNING) != PWR_RTC_RUNNING)
        return 0;

    uint32_t high = RTC_CNTH;
    uint32_t low = RTC_CNTL;
    uint32_t currentHigh = RTC_CNTH;
    if (high != currentHigh)
        low = RTC_CNTL;

    uint32_t value = (currentHigh << 16) | low;
    return validRTCTime(value) ? value : 0;
}

uint32_t getDeviceTimeFast(void)
{
    return getDeviceTime();
}

#endif
