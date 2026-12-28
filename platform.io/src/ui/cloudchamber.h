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

#include <stdint.h>

#define CLOUDCHAMBER_PHASE_NUM 4

void clearCloudChamber(void);

// Draws trackNum tracks. If phase < CLOUDCHAMBER_PHASE_NUM, turns off instead
// the pixels of that phase. Returns the seed for the next tracks.
uint32_t drawCloudChamberTracks(uint32_t seed, uint32_t trackNum, uint32_t phase);

#endif
