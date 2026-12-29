/*
 * Rad Pro
 * UI apps
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <assert.h>

#include "../apps/cloudchamber.h"
#include "../apps/game.h"
#include "../apps/intervals.h"
#include "../apps/rng.h"
#include "../apps/statistics.h"
#include "../measurements/history.h"
#include "../measurements/measurements.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../ui/apps.h"
#include "../ui/menu.h"

static const MenuView appsMenuOptions[] = {
    {STRING_HISTORY, showHistoryView},
#if defined(APP_CLOUDCHAMBER)
    {STRING_CLOUD_CHAMBER, showCloudChamberView},
#endif
#if defined(EMFMETER)
    {STRING_EMF_METER, showEMFMeterView},
#endif
#if defined(APP_RNG)
    {STRING_RANDOM_GENERATOR, showRNGMenu},
#endif
#if defined(APP_CHESS)
    {STRING_GAME, showGameMenu},
#endif
#if defined(APP_INTERVALS)
    {STRING_INTERVALS, showIntervalsView},
#endif
    {STRING_STATISTICS, showStatisticsView},
    {STRING_SETTINGS, showSettingsMenu},
};

static_assert(ARRAY_SIZE(appsMenuOptions) == APPS_MENU_NUM,
              "appsMenuOptions must match App");

static MenuState appsMenuState;

const Menu appsMenu = {
    .title = STRING_APP_NAME,
    .state = &appsMenuState,
    MENU_VIEWS(appsMenuOptions),
    MENU_ONBACK(showRadiationView),
};

void resetApps(void)
{
    selectApp(APPS_MENU_HISTORY);
}

void selectApp(App app)
{
    selectMenuItem(&appsMenu, app);
}

void showAppsMenu(void)
{
    showMenu(&appsMenu);
}

void onAppEvent(ViewEvent event)
{
#if defined(KEYBOARD_2_KEYS) || defined(KEYBOARD_3_KEYS)
    // There is no Back key
    if (event == EVENT_KEY_SELECT)
        event = EVENT_KEY_BACK;
#endif

    if (event == EVENT_KEY_BACK)
        showAppsMenu();
}
