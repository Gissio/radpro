/*
 * Rad Pro
 * History
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(HISTORY_H)
#define HISTORY_H

#include "../measurements/pulses.h"
#include "../ui/view.h"

void resetHistory(void);

void clearHistory(void);

#if defined(RADPRO_RAW_COUNTER)
void updateRawHistory(const PulsePeriod *period);
#else
void loadHistory(void);
void updateHistory(void);
#endif

void advanceHistoryTab(void);
void drawHistoryView(void);

#endif
