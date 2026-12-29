/*
 * Rad Pro
 * STM32 loader
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

#if !defined(STM32_LOADER_H)
#define STM32_LOADER_H

#include <stdint.h>

// Start of the loaders of devices with USB. The installer changes the last two
// values, as it includes a single loader.
typedef struct
{
    uint32_t *sp;
    void (*onReset)(void);
    uint32_t flashSize;
    char deviceName[32];
} LoaderHeader;

#endif
