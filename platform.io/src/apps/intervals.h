/*
 * Rad Pro
 * Pulse intervals
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(INTERVALS_H)
#define INTERVALS_H

#include <stdbool.h>
#include <stdint.h>

void resetIntervals(void);

void startIntervals(void);

// Called from the pulse interrupt, with the time since the previous pulse in
// µs (invalid if the 16-bit pulse timer wrapped, after a flash operation, or
// after setTubeHVEnabled())
void onPulseInterval(uint32_t interval, bool isValid);

void showIntervalsView(void);

#if defined(KEYBOARD_3_KEYS)
bool isIntervalsViewShown(void);
#endif

#endif
