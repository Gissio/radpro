/*
 * Rad Pro
 * Display
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../peripherals/display.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../ui/menu.h"

// Display contrast level menu

#if defined(DISPLAY_MONOCHROME)

static const char *onDisplayContrastMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    strcpy(menuOption, getString(STRING_CONTRAST_LEVEL));
    strcatChar(menuOption, ' ');
    strcatUInt32(menuOption, index + 1, 0);

    return menuOption;
}

static void onDisplayContrastMenuSelect(menu_size_t index)
{
    updateDisplayContrast();
}

static MenuState displayContrastMenuState;

static const Menu displayContrastMenu = {
    .title = STRING_CONTRAST,
    .state = &displayContrastMenuState,
    MENU_CUSTOM(onDisplayContrastMenuGetOption, DISPLAY_CONTRAST_NUM),
    MENU_SETTING(displayContrast),
    .onSelect = onDisplayContrastMenuSelect,
    .onBack = showDisplayMenu,
};

#endif

// Display theme menu

#if defined(DISPLAY_COLOR)

static cstring displayThemeMenuOptions[] = {
    STRING_THEME_DAY,
    STRING_THEME_DUSK,
    STRING_THEME_NIGHT,
};

static MenuState displayThemeMenuState;

static const Menu displayThemeMenu = {
    .title = STRING_THEME,
    .state = &displayThemeMenuState,
    MENU_STRINGS(displayThemeMenuOptions),
    MENU_SETTING(displayTheme),
    .onBack = showDisplayMenu,
};

#endif

// Display brightness level menu

static cstring displayBrightnessMenuOptions[] = {
    STRING_VERY_LOW,
    STRING_LOW,
    STRING_MEDIUM,
    STRING_HIGH,
};

static MenuState displayBrightnessMenuState;

static const Menu displayBrightnessMenu = {
    .title = STRING_BRIGHTNESS,
    .state = &displayBrightnessMenuState,
    MENU_STRINGS(displayBrightnessMenuOptions),
    MENU_SETTING(displayBrightness),
    .onBack = showDisplayMenu,
};

// Display sleep menu

static cstring displaySleepMenuOptions[] = {
#if defined(DISPLAY_MONOCHROME)
    STRING_ALWAYS_OFF,
#endif
    STRING_10_SECONDS,
    STRING_30_SECONDS,
    STRING_1_MINUTE,
    STRING_2_MINUTES,
    STRING_5_MINUTES,
    STRING_ALWAYS_ON,
};

static MenuState displaySleepMenuState;

static const Menu displaySleepMenu = {
    .title = STRING_SLEEP,
    .state = &displaySleepMenuState,
    MENU_STRINGS(displaySleepMenuOptions),
    MENU_SETTING(displaySleep),
    .onBack = showDisplayMenu,
};

// Display menu

static const Menu *const displayMenuOptions[] = {
#if defined(DISPLAY_COLOR)
    &displayThemeMenu,
#endif
    &displayBrightnessMenu,
#if defined(DISPLAY_MONOCHROME)
    &displayContrastMenu,
#endif
    &displaySleepMenu,
};

static MenuState displayMenuState;

const Menu displayMenu = {
    .title = STRING_DISPLAY,
    .state = &displayMenuState,
    MENU_SUBMENUS(displayMenuOptions),
    .onBack = showSettingsMenu,
};

void showDisplayMenu(void)
{
    showMenu(&displayMenu);
}
