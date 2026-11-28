/*
 * Rad Pro
 * Flash memory
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(FLASH_H)
#define FLASH_H

#include <stdbool.h>
#include <stdint.h>

#if defined(H240)
#define FLASH_BASE_ 0x08000000U
#define FLASH_SIZE_ 0x20000U
#define FIRMWARE_BASE FLASH_BASE_
#define FIRMWARE_SIZE 0x18000U
#define FLASH_PAGE_SIZE 0x1000U
#define FLASH_WORD_SIZE 4U
#endif

#define FLASH_END_ (FLASH_BASE_ + FLASH_SIZE_)

#define getFlashPageBase(value) (value & (~(FLASH_PAGE_SIZE - 1)))
#define getFlashPageNumber(value) (value / FLASH_PAGE_SIZE)
#define getFlashPageOffset(value) (value & (FLASH_PAGE_SIZE - 1))

#define STATES_BASE (FIRMWARE_BASE + FIRMWARE_SIZE)
#define STATES_SIZE FLASH_PAGE_SIZE
#define STATES_END (STATES_BASE + STATES_SIZE)

#define DATALOG_BASE STATES_END
#if defined(GC03)
#define DATALOG_SIZE (FLASH_END_ - DATALOG_BASE - FLASH_PAGE_SIZE)
#else
#define DATALOG_SIZE (FLASH_END_ - DATALOG_BASE)
#endif
#define DATALOG_END (DATALOG_BASE + DATALOG_SIZE)

void initFlash(void);

bool verifyFlash(void);

// The returned pointer may point to a shared buffer (CH32F2): it is only
// valid until the next readFlash() call, and count must not cross a page.
const uint8_t *readFlash(uint32_t source, uint32_t count);
bool writeFlash(uint32_t dest, const uint8_t *source, uint32_t count);
bool eraseFlash(uint32_t dest);

#endif
