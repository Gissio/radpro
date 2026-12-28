/*
 * Rad Pro
 * UI apps
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <assert.h>

#include "../extras/cloudchamber.h"
#include "../extras/game.h"
#include "../extras/rng.h"
#include "../measurements/history.h"
#include "../measurements/intervals.h"
#include "../measurements/measurements.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../system/statistics.h"
#include "../ui/apps.h"
#include "../ui/menu.h"

static const ViewOption appsMenuOptions[] = {
    {STRING_HISTORY, showHistoryView},
#if defined(EMFMETER)
    {STRING_EMF_METER, showEMFMeterView},
#endif
#if defined(APP_CLOUDCHAMBER)
    {STRING_CLOUD_CHAMBER, showCloudChamberView},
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

static const char *onAppsMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = MENUSTYLE_SUBMENU;

    return getString(appsMenuOptions[index].title);
}

static void onAppsMenuSelect(menu_size_t index)
{
    appsMenuOptions[index].showView();
}

static MenuState appsMenuState;

static const Menu appsMenu = {
    STRING_APP_NAME,
    &appsMenuState,
    ARRAY_SIZE(appsMenuOptions),
    onAppsMenuGetOption,
    onAppsMenuSelect,
    showRadiationView,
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
