/*
 * Rad Pro
 * FM33 device definitions
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(FM33_DEVICE_H)
#define FM33_DEVICE_H

#if defined(UT334A)
#include "ut334a.h"
#endif

// Platform-internal interfaces

// Runs the HV converter bursts (fm33_tube.c), called on every tick
void onTubeHVTick(void);

// Invalidates the next pulse interval, delayed by a flash operation
void skipTubePulseInterval(void);

// Sleeps until the power key or USB wakes the device, then resets it
void enterDeepSleep(void);

// Switches LSCLK (the RTC clock) to the crystal, once per boot (fm33_rtc.c)
void switchLSCLKToXTLF(void);

#endif
