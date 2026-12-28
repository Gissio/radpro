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

#include <stdint.h>

#include "../ui/view.h"

void resetHistory(void);

void clearHistory(void);

void loadHistory(void);

void updateHistory(void);

uint8_t getHistoryLogValue(float value);

void showHistoryView(void);

#endif
