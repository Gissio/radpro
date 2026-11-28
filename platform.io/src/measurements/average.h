/*
 * Rad Pro
 * Average rate
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(AVERAGE_H)
#define AVERAGE_H

#include "../measurements/pulses.h"
#include "../ui/menu.h"
#include "../ui/view.h"

extern const Menu averageMenu;

void resetAverageRate(void);

#if defined(RADPRO_RAW_COUNTER)
void updateAverageRate(const PulsePeriod *period);
#else
void updateAverageRate(uint32_t pulseCount);
#endif

float getAverageRate(void);

void clearAverageRate(void);
void advanceAverageRateTab(void);
void drawAverageRateView(void);

#endif
