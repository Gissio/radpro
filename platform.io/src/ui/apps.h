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

typedef enum
{
    APP_RADIATION,
    APP_HISTORY,
#if defined(EMFMETER)
    APP_EMF_METER,
#endif
    APP_CLOUD_CHAMBER,
    APP_RANDOM_GENERATOR,
#if defined(GAME)
    APP_GAME,
#endif
    APP_STATISTICS,
    APP_SETTINGS,

    APP_NUM,
} App;

void resetApps(void);

void selectApp(App app);

void showAppsMenu(void);

#endif
