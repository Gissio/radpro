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
#include "../measurements/measurements.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../system/statistics.h"
#include "../ui/apps.h"
#include "../ui/menu.h"

static const ViewOption appsMenuOptions[] = {
    {STRING_RADIATION, showRadiationView},
    {STRING_HISTORY, showHistoryView},
#if defined(EMFMETER)
    {STRING_EMF_METER, showEMFMeterView},
#endif
    {STRING_CLOUD_CHAMBER, showCloudChamberView},
    {STRING_RANDOM_GENERATOR, showRNGMenu},
#if defined(GAME)
    {STRING_GAME, showGameMenu},
#endif
    {STRING_STATISTICS, showStatisticsView},
    {STRING_SETTINGS, showSettingsMenu},
};

static_assert(ARRAY_SIZE(appsMenuOptions) == APP_NUM,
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
    NULL,
};

void resetApps(void)
{
    selectApp(APP_RADIATION);
}

void selectApp(App app)
{
    selectMenuItem(&appsMenu, app);
}

void showAppsMenu(void)
{
    showMenu(&appsMenu);
}
