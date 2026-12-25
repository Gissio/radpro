/*
 * Rad Pro
 * Buzzer
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(BUZZER_H)
#define BUZZER_H

#include <stdbool.h>
#include <stdint.h>

void initBuzzer(void);

void setBuzzerVolume(uint8_t volume);
void setBuzzer(bool value);

// Plays one tick of the Anomaly pulse sound (remaining: ticks left to play)
#define BUZZER_ANOMALY_TICKS 24
void playBuzzerAnomaly(uint32_t remaining);

void onBuzzerTick(void);

#endif
