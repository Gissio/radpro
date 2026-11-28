/*
 * Rad Pro
 * Instantaneous rate
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(INSTANTANEOUS_H)
#define INSTANTANEOUS_H

#include <stdbool.h>

#include "../measurements/cumulative.h"
#include "../measurements/pulses.h"
#include "../ui/menu.h"
#include "../ui/view.h"

extern const Menu instantaneousMenu;

void resetInstantaneousRate(void);

#if defined(RADPRO_RAW_COUNTER)
void updateInstantaneousRate(const PulsePeriod *period);
uint32_t getRawInstantaneousWindow(void);
#else
void updateInstantaneousRate(uint32_t pulseCount);
#endif


float getInstantaneousRate(void);

bool isInstantaneousRateConfidenceGood(void);

AlertLevel getInstantaneousRateAlertLevel(void);

void clearInstantaneousRate(void);
void advanceInstantaneousRateTab(void);
void drawInstantaneousRateView(void);

#endif
