/*
 * Rad Pro
 * UI cloud chamber
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(UI_CLOUDCHAMBER_H)
#define UI_CLOUDCHAMBER_H

#include <stdbool.h>
#include <stdint.h>

// Every pixel belongs to a phase
#define CLOUDCHAMBER_PHASE_NUM 4
#define CLOUDCHAMBER_PHASE_ALL ((1 << CLOUDCHAMBER_PHASE_NUM) - 1)

// Call this before drawing. On color displays, the pixels are then drawn only
// once until the next call: the first tracks have priority.
void startCloudChamberUpdate(void);

void clearCloudChamber(void);

// Turns on or off the pixels of trackNum tracks whose phase is in phaseMask. The
// seed must not be zero.
void drawCloudChamberTracks(uint32_t seed, uint32_t trackNum, uint32_t phaseMask, bool on);

#endif
