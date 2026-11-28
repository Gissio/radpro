/* Rad Pro H240 internal flash. License: MIT */

#if defined(CA32) && defined(H240)

#include "../peripherals/flash.h"

extern const uint8_t __image_start;
extern const uint32_t __image_crc;

#if defined(H240_STANDBY_FLASH_WRITE)
#include <stddef.h>

#include "../measurements/measurements.h"

static bool imageVerified;
#endif

void initFlash(void)
{
    // Leave the flash controller in its reset state.
}

bool verifyFlash(void)
{
    uint32_t crc = UINT32_MAX;
    uintptr_t end = (uintptr_t)&__image_crc;
    for (uintptr_t address = (uintptr_t)&__image_start; address < end; ++address)
    {
        crc ^= *(const volatile uint8_t *)address;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc & 1U) ? (crc >> 1) ^ 0xedb88320U : crc >> 1;
    }

    bool valid = ~crc == *(const volatile uint32_t *)end;
#if defined(H240_STANDBY_FLASH_WRITE)
    imageVerified = valid;
#endif
    return valid;
}

const uint8_t *readFlash(uint32_t address, uint32_t count)
{
    (void)count;
    return (const uint8_t *)(uintptr_t)address;
}

#if defined(H240_STANDBY_FLASH_WRITE)

// Factory 64 MHz programming profile used by the SWD installer in tools/h240.
#define REG32(address) (*(volatile uint32_t *)(uintptr_t)(address))
#define RCC_CR REG32(0x40021000U)
#define RCC_CFGR REG32(0x40021004U)
#define RCC_AHBENR REG32(0x40021014U)
#define RCC_APB1ENR REG32(0x4002101cU)
#define FLASH_ANALOG_TIMING REG32(0x40021450U)
#define FCI_AR REG32(0x40020400U)
#define FCI_KEY REG32(0x40020404U)
#define FCI_SR REG32(0x4002040cU)
#define FCI_CR REG32(0x40020410U)
#define FCI_BUSY 0x01U
#define FCI_ERRORS 0x0aU
#define FCI_CLEAR_FLAGS 0x2aU
#define FCI_PROGRAM 0x01U
#define FCI_ERASE 0x02U
#define FCI_START 0x40U
#define FCI_LOCK 0x400U
#define FCI_STANDBY_LOCKED 0x1c00U
#define FCI_PROGRAMMING_IDLE 0x1900U
#define FCI_WRITE_TIMEOUT 0x200000U

#define RAM_FUNCTION __attribute__((section(".ramfunc"), noinline))

static bool standbyReady(void)
{
    return imageVerified && !isMeasurementsEnabled() &&
           (REG32(0x4002203cU) & 0xffffU) == 0x4302U &&
           !((REG32(0x400220c0U) | REG32(0x400220d0U)) & 0x8000U) &&
           (RCC_APB1ENR & ~0x18000000U) == 2U &&
           !(RCC_AHBENR & 1U) && !(REG32(0x40000400U) & 1U) &&
           (REG32(0x40013008U) & 0x82U) == 2U &&
           RCC_CR == 0x00008083U && RCC_CFGR == 0 &&
           FLASH_ANALOG_TIMING == 0 && FCI_SR == 0 && FCI_CR == FCI_STANDBY_LOCKED;
}

static RAM_FUNCTION bool waitFlashComplete(void)
{
    bool completed = true;
    for (uint32_t timeout = FCI_WRITE_TIMEOUT; FCI_SR & FCI_BUSY;)
    {
        if (timeout)
            --timeout;
        else
            completed = false; // Remain in SRAM until it is safe to fetch instructions from flash.
    }
    return completed && !(FCI_SR & FCI_ERRORS);
}

static RAM_FUNCTION bool writeWords(uint32_t address, const uint8_t *data, uint32_t count)
{
    for (uint32_t offset = 0; offset < count; offset += FLASH_WORD_SIZE)
    {
        uint32_t value = (uint32_t)data[offset] | ((uint32_t)data[offset + 1] << 8) |
                         ((uint32_t)data[offset + 2] << 16) | ((uint32_t)data[offset + 3] << 24);
        if (REG32(address + offset) != UINT32_MAX)
            return false;
        if (value == UINT32_MAX)
            continue;

        FCI_CR = FCI_PROGRAMMING_IDLE | FCI_PROGRAM;
        if (FCI_CR != (FCI_PROGRAMMING_IDLE | FCI_PROGRAM))
            return false;

        REG32(address + offset) = value;
        bool wrote = waitFlashComplete();
        FCI_CR = FCI_PROGRAMMING_IDLE;
        if (!wrote || FCI_CR != FCI_PROGRAMMING_IDLE || REG32(address + offset) != value)
            return false;
    }
    return true;
}

static RAM_FUNCTION bool erasePage(uint32_t address)
{
    FCI_CR = FCI_PROGRAMMING_IDLE | FCI_ERASE;
    if (FCI_CR != (FCI_PROGRAMMING_IDLE | FCI_ERASE))
        return false;
    FCI_AR = address;
    FCI_CR = FCI_PROGRAMMING_IDLE | FCI_ERASE | FCI_START;
    bool erased = waitFlashComplete();
    FCI_CR = FCI_PROGRAMMING_IDLE;
    if (!erased || FCI_CR != FCI_PROGRAMMING_IDLE)
        return false;

    for (uint32_t offset = 0; offset < FLASH_PAGE_SIZE; offset += FLASH_WORD_SIZE)
        if (REG32(address + offset) != UINT32_MAX)
            return false;
    return true;
}

static bool prepareProgrammingClock(uint32_t apb1)
{
    RCC_APB1ENR = apb1 | 0x10000000U;
    FLASH_ANALOG_TIMING = 6;
    FCI_CR = FCI_PROGRAMMING_IDLE | FCI_LOCK;
    if (RCC_APB1ENR != (apb1 | 0x10000000U) || FLASH_ANALOG_TIMING != 6 ||
        FCI_CR != (FCI_PROGRAMMING_IDLE | FCI_LOCK))
        return false;

    RCC_CFGR = 0x00180000U;
    RCC_CR = 0x01008083U;
    for (uint32_t timeout = 100000U; RCC_CR != 0x03008083U; --timeout)
        if (!timeout)
            return false;

    RCC_CFGR = 0x00180002U;
    for (uint32_t timeout = 100000U; RCC_CFGR != 0x0018000aU; --timeout)
        if (!timeout)
            return false;
    return true;
}

static void restoreStandbyClock(uint32_t apb1)
{
    RCC_CFGR = 0x00180000U;
    while (RCC_CFGR & 0xcU)
        ; // The converter is off. Do not resume with incorrect timer clocks.
    RCC_CFGR = 0;
    RCC_CR = 0x00008083U;
    FCI_CR = FCI_STANDBY_LOCKED;
    FLASH_ANALOG_TIMING = 0;
    RCC_APB1ENR = apb1;
}

static bool modifyFlash(uint32_t address, const uint8_t *data, uint32_t count)
{
    if (!standbyReady())
        return false;

    uint32_t interruptMask;
    __asm__ volatile("mrs %0, primask\n cpsid i" : "=r"(interruptMask) :: "memory");
    uint32_t apb1 = RCC_APB1ENR;
    bool success = prepareProgrammingClock(apb1);
    if (success)
    {
        FCI_KEY = 0x123455aaU;
        FCI_KEY = 0x56786699U;
        success = FCI_CR == FCI_PROGRAMMING_IDLE && FCI_SR == 0;
        if (success)
            success = data ? writeWords(address, data, count) : erasePage(address);
        FCI_SR = FCI_CLEAR_FLAGS;
        FCI_CR = FCI_PROGRAMMING_IDLE | FCI_LOCK;
        success = success && FCI_SR == 0 && FCI_CR == (FCI_PROGRAMMING_IDLE | FCI_LOCK);
    }
    restoreStandbyClock(apb1);
    success = success && FCI_CR == FCI_STANDBY_LOCKED;
    __asm__ volatile("msr primask, %0" :: "r"(interruptMask) : "memory");
    return success;
}

bool writeFlash(uint32_t address, const uint8_t *data, uint32_t count)
{
    if (address < STATES_BASE || address >= STATES_END || !data || !count ||
        (address % FLASH_WORD_SIZE) || (count % FLASH_WORD_SIZE) || count > STATES_END - address)
        return false;
    return modifyFlash(address, data, count);
}

bool eraseFlash(uint32_t address)
{
    return address == STATES_BASE && modifyFlash(address, NULL, 0);
}

#endif

#endif
