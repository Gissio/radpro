/*
 * Rad Pro
 * Statistics
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <stddef.h>

#include "../apps/statistics.h"
#include "../system/settings.h"
#include "../ui/apps.h"
#include "../ui/statistics.h"
#include "../ui/view.h"

// Statistics view

static void onStatisticsViewEvent(ViewEvent event)
{
    switch (event)
    {
    case EVENT_KEY_SELECT:
    case EVENT_KEY_BACK:
    case EVENT_KEY_RESET:
        showAppsMenu();

        break;

    case EVENT_DRAW:
        drawStatistics();

        break;

    default:
        break;
    }
}

void showStatisticsView(void)
{
    showView(onStatisticsViewEvent);
}
