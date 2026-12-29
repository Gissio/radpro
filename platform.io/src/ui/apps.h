/*
 * Rad Pro
 * UI apps
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(UI_APPS_H)
#define UI_APPS_H

#include "../ui/menu.h"

typedef enum
{
    APPS_MENU_HISTORY,
#if defined(APP_CLOUDCHAMBER)
    APPS_MENU_CLOUDCHAMBER,
#endif
#if defined(EMFMETER)
    APPS_MENU_EMFMETER,
#endif
#if defined(APP_RNG)
    APPS_MENU_RNG,
#endif
#if defined(APP_CHESS)
    APPS_MENU_CHESS,
#endif
#if defined(APP_INTERVALS)
    APPS_MENU_INTERVALS,
#endif
    APPS_MENU_STATISTICS,
    APPS_MENU_SETTINGS,

    APPS_MENU_NUM,
} App;

void resetApps(void);

extern const Menu appsMenu;

void selectApp(App app);

void showAppsMenu(void);

// Key events shared by the apps: Back returns to the app list, and so does
// Select if there is no Back key
void onAppEvent(ViewEvent event);

#endif
