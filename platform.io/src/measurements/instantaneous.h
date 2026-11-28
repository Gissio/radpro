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

void updateInstantaneousRate(uint32_t periodTick, PulsePeriod *period);

float getDeadTimeCompensationFactor(void);

float getInstantaneousRate(void);
#if defined(RADPRO_RAW_COUNTER)
uint32_t getRawInstantaneousWindow(void);
#endif

bool isInstantaneousRateConfidenceGood(void);

AlertLevel getInstantaneousRateAlertLevel(void);

void onInstantaneousRateViewEvent(ViewEvent event);

#endif
