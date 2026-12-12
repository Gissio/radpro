/*
 * Rad Pro
 * FM33 flash
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../peripherals/flash.h"

#define FIRMWARE_PAYLOAD_SIZE (FIRMWARE_SIZE - 0x4)
#define FIRMWARE_CRC (*(uint32_t *)(FIRMWARE_BASE + FIRMWARE_PAYLOAD_SIZE))

#define CRC_POLYNOMIAL 0x04C11DB7U

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#if FLASH_WORD_SIZE != 4
#error "Unsupported FLASH_WORD_SIZE"
#endif

__asm__(".pushsection .comment\n"
        ".string \"FLASH_BASE: " TOSTRING(FLASH_BASE_) "\"\n"
        ".string \"FLASH_SIZE: " TOSTRING(FLASH_SIZE_) "\"\n"
        ".string \"FIRMWARE_BASE: " TOSTRING(FIRMWARE_BASE) "\"\n"
        ".string \"FIRMWARE_SIZE: " TOSTRING(FIRMWARE_SIZE) "\"\n"
        ".string \"STATES_BASE: " TOSTRING(STATES_BASE) "\"\n"
        ".string \"STATES_SIZE: " TOSTRING(STATES_SIZE) "\"\n"
        ".string \"DATALOG_BASE: " TOSTRING(DATALOG_BASE) "\"\n"
        ".string \"DATALOG_SIZE: " TOSTRING(DATALOG_SIZE) "\"\n"
        ".popsection\n");

void initFlash(void)
{
    set_bits(RCC->PCLKCR2, RCC_PCLKCR2_FLASH);
    set_bits(RCC->OPCCR2, RCC_OPCCR2_FLASHCKE);
}

bool verifyFlash(void)
{
    // CRC-32/MPEG-2 over 32-bit words, as the STM32 CRC unit (see sign.py)
    uint32_t crc = 0xffffffff;

    for (uint32_t i = 0; i < FIRMWARE_PAYLOAD_SIZE; i += 4)
    {
        crc ^= *(uint32_t *)(FIRMWARE_BASE + i);

        for (uint32_t j = 0; j < 32; j++)
            crc = (crc & 0x80000000) ? (crc << 1) ^ CRC_POLYNOMIAL : (crc << 1);
    }

    return (crc == FIRMWARE_CRC);
}

const uint8_t *readFlash(uint32_t address, uint32_t count)
{
    (void)count;

    return (uint8_t *)address;
}

// Starts an erase or program operation: the caller writes the erase request
// or the data word next
static void startFlashOperation(uint32_t request, uint32_t key1, uint32_t key2)
{
    FLASH->ISR = FLASH_ISR_ERRORS | FLASH_ISR_PRD | FLASH_ISR_ERD;
    FLASH->EPCR = request;
    FLASH->KEY = key1;
    FLASH->KEY = key2;
}

static bool finishFlashOperation(uint32_t doneFlag)
{
    // The CPU stalls while it fetches from flash during the operation, so
    // this loop runs once the operation is done
    while (!get_bits(FLASH->ISR, doneFlag | FLASH_ISR_ERRORS))
        ;

    // A pulse interrupt that was held off has just run with a late
    // timestamp: skip that interval for the dead-time measurement
    skipTubePulseInterval();

    // Restore write protection: exactly one write (another invalid key
    // write would lock the flash controller until reset)
    FLASH->KEY = 0;

    return !get_bits(FLASH->ISR, FLASH_ISR_ERRORS);
}

bool writeFlash(uint32_t address, const uint8_t *data, uint32_t count)
{
    // No retries: a failed word is no longer erased, so reprogramming
    // it would fail as well
    for (uint32_t i = 0; i < count; i += FLASH_WORD_SIZE)
    {
        uint32_t value = __UNALIGNED_UINT32_READ(data + i);

        startFlashOperation(FLASH_EPCR_PREQ, FLASH_KEY_PROGRAM1, FLASH_KEY_PROGRAM2);
        *(__IO uint32_t *)(address + i) = value;

        if (!finishFlashOperation(FLASH_ISR_PRD))
            return false;
    }

    return true;
}

bool eraseFlash(uint32_t address)
{
    // Try twice
    for (uint32_t i = 0; i < 2; i++)
    {
        // ERTYPE = 00: page erase
        startFlashOperation(FLASH_EPCR_EREQ, FLASH_KEY_ERASE1, FLASH_KEY_ERASE2);
        *(__IO uint32_t *)address = FLASH_ERASE_DATA;

        if (finishFlashOperation(FLASH_ISR_ERD))
            return true;
    }

    return false;
}

#endif
