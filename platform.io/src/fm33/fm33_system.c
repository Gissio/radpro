/*
 * Rad Pro
 * FM33 system
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../system/cstring.h"
#include "../system/system.h"

void getDeviceId(char *s)
{
    *s = '\0';
    for (uint32_t i = 0; i < 4 * 3; i++)
        strcatUInt8Hex(s, ((const uint8_t *)UID_BASE)[i]);
}

#endif
