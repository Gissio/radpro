/*
 * Rad Pro
 * FM33 real-time clock
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * The RTC runs on LSCLK: the 32.768 kHz crystal (XTLF) once it oscillates,
 * otherwise the internal LPOSC. The RTC is not reset by a system reset;
 * XTLF and LSCLK are. Waking from deep sleep resets the MCU, so LSCLK is
 * switched to XTLF on power-on and again before each deep sleep.
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../peripherals/rtc.h"
#include "../system/events.h"

#define RTC_XTLF_STARTUP_TIMEOUT 2000 // [ms]

// Marks the RTC as set (the backup registers survive system resets)
#define RTC_MAGIC 0x52545331U

#define RTC_TIME_2000 946684800U  // 2000-01-01 00:00:00 UTC
#define RTC_TIME_2100 4102444800U // 2100-01-01 00:00:00 UTC

typedef struct
{
    uint32_t second;
    uint32_t minute;
    uint32_t hour;
    uint32_t day;
    uint32_t month;
    uint32_t year;
} RTCRegisters;

// Cleared by a system reset, like LSCLKSEL
static bool lsclkSwitchTried;

static uint32_t encodeBCD(uint32_t value)
{
    return ((value / 10) << 4) | (value % 10);
}

static uint32_t decodeBCD(uint32_t value)
{
    return 10 * ((value >> 4) & 0xf) + (value & 0xf);
}

static void readRTCRegisters(RTCRegisters *registers)
{
    registers->second = RTC->BCDSEC;
    registers->minute = RTC->BCDMIN;
    registers->hour = RTC->BCDHOUR;
    registers->day = RTC->BCDDAY;
    registers->month = RTC->BCDMONTH;
    registers->year = RTC->BCDYEAR;
}

static bool isRTCRegistersEqual(const RTCRegisters *a, const RTCRegisters *b)
{
    return (a->second == b->second) &&
           (a->minute == b->minute) &&
           (a->hour == b->hour) &&
           (a->day == b->day) &&
           (a->month == b->month) &&
           (a->year == b->year);
}

// The RTC counts asynchronously: a read is valid if a second read matches
static void getRTCRegisters(RTCRegisters *registers)
{
    RTCRegisters check;

    readRTCRegisters(registers);
    while (true)
    {
        readRTCRegisters(&check);
        if (isRTCRegistersEqual(registers, &check))
            return;

        *registers = check;
    }
}

static void setRTCRegisters(const RTCRegisters *registers, uint32_t weekday)
{
    RTCRegisters check;

    // Writing the seconds clears the sub-second counter, which leaves about
    // one second for the other registers. Verify, as the manual advises.
    for (uint32_t i = 0; i < 3; i++)
    {
        RTC->WER = RTC_WER_KEY;
        RTC->BCDSEC = registers->second;
        RTC->BCDMIN = registers->minute;
        RTC->BCDHOUR = registers->hour;
        RTC->BCDDAY = registers->day;
        RTC->BCDWEEK = weekday;
        RTC->BCDMONTH = registers->month;
        RTC->BCDYEAR = registers->year;
        RTC->WER = 0;

        readRTCRegisters(&check);
        if (isRTCRegistersEqual(registers, &check))
            return;
    }
}

void switchLSCLKToXTLF(void)
{
    // Once per boot: XTLF was started by initSystem()
    if (lsclkSwitchTried)
        return;

    lsclkSwitchTried = true;

    // Switch LSCLK to XTLF once it oscillates (LFDETO = 1). Without it,
    // LSCLK stays on LPOSC; LSCATS falls back to LPOSC should XTLF stop
    // later. Waits without sleep(), which may enter deep sleep.
    uint32_t startTick = currentTick;
    while ((currentTick - startTick) < RTC_XTLF_STARTUP_TIMEOUT)
    {
        iwdt_reload();

        if (get_bits(FDET->ISR, FDET_ISR_LFDETO))
        {
            clear_bits(RCC->SYSCLKCR, RCC_SYSCLKCR_LSCATS);
            RCC->LSCLKSEL = RCC_LSCLKSEL_XTLF;
            set_bits(RCC->SYSCLKCR, RCC_SYSCLKCR_LSCATS);

            return;
        }

        __WFI();
    }
}

void initRTC(void)
{
    switchLSCLKToXTLF();

    // Power-on reset: start at 2000-01-01 00:00:00
    if (RTC->BKR0 != RTC_MAGIC)
    {
        RTCRegisters registers = {
            .second = 0x00,
            .minute = 0x00,
            .hour = 0x00,
            .day = 0x01,
            .month = 0x01,
            .year = 0x00,
        };
        setRTCRegisters(&registers, 6);

        RTC->BKR0 = RTC_MAGIC;
    }
}

bool setDeviceTime(uint32_t value)
{
    // Hardware stores a two-digit year (2000-01-01 ... 2099-12-31)
    if ((value - RTC_TIME_2000) >= (RTC_TIME_2100 - RTC_TIME_2000))
        return false;

    RTCDateTime dateTime;
    getDateTimeFromTime(value, &dateTime);

    RTCRegisters registers = {
        .second = encodeBCD(dateTime.second),
        .minute = encodeBCD(dateTime.minute),
        .hour = encodeBCD(dateTime.hour),
        .day = encodeBCD(dateTime.day),
        .month = encodeBCD(dateTime.month),
        .year = encodeBCD(dateTime.year - 2000),
    };

    // Weekday: 0 = Sunday ... 6 = Saturday; 1970-01-01 was a Thursday
    setRTCRegisters(&registers, (value / 86400 + 4) % 7);

    return true;
}

uint32_t getDeviceTime(void)
{
    RTCRegisters registers;
    getRTCRegisters(&registers);

    RTCDateTime dateTime = {
        .year = (uint16_t)(2000 + decodeBCD(registers.year)),
        .month = (uint8_t)decodeBCD(registers.month),
        .day = (uint8_t)decodeBCD(registers.day),
        .hour = (uint8_t)decodeBCD(registers.hour),
        .minute = (uint8_t)decodeBCD(registers.minute),
        .second = (uint8_t)decodeBCD(registers.second),
    };

    return getTimeFromDateTime(&dateTime);
}

uint32_t getDeviceTimeFast(void)
{
    // Changes every second
    return (RTC->BCDMIN << 8) | RTC->BCDSEC;
}

#endif
