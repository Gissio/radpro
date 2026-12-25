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

static const Menu displayMenu;
#if defined(DISPLAY_MONOCHROME)
static const Menu displayContrastMenu;
#elif defined(DISPLAY_COLOR)
static const Menu displayThemeMenu;
static const Menu displayPanelColorMenu;
#endif
static const Menu displayBrightnessMenu;
static const Menu displaySleepMenu;
#if defined(FONT_SMALL_MINI)
static const Menu displayFontSizeMenu;
#endif

void resetDisplay(void)
{
    selectMenuItem(&displayMenu, 0);
#if defined(DISPLAY_MONOCHROME)
    selectMenuItem(&displayContrastMenu, settings.displayContrast);
#elif defined(DISPLAY_COLOR)
    selectMenuItem(&displayThemeMenu, settings.displayTheme);
    selectMenuItem(&displayPanelColorMenu, settings.displayPanelColor);
#endif
    selectMenuItem(&displaySleepMenu, settings.displaySleep);
    selectMenuItem(&displayBrightnessMenu, settings.displayBrightness);
#if defined(FONT_SMALL_MINI)
    selectMenuItem(&displayFontSizeMenu, settings.displayFontSize);
#endif
}

// Display contrast level menu

#if defined(DISPLAY_MONOCHROME)

static const char *onDisplayContrastMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.displayContrast);

    strcpy(menuOption, getString(STRING_CONTRAST_LEVEL));
    strcatChar(menuOption, ' ');
    strcatUInt32(menuOption, index + 1, 0);

    return menuOption;
}

static void onDisplayContrastMenuSelect(menu_size_t index)
{
    settings.displayContrast = index;

    updateDisplayContrast();
}

static MenuState displayContrastMenuState;

static const Menu displayContrastMenu = {
    STRING_CONTRAST,
    &displayContrastMenuState,
    DISPLAY_CONTRAST_NUM,
    onDisplayContrastMenuGetOption,
    onDisplayContrastMenuSelect,
    showDisplayMenu,
};

#endif

// Display theme menu

#if defined(DISPLAY_COLOR)

static cstring displayThemeMenuOptions[] = {
    STRING_THEME_DAY,
    STRING_THEME_DUSK,
    STRING_THEME_NIGHT,
};

static const char *onDisplayThemeMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.displayTheme);

    return getString(displayThemeMenuOptions[index]);
}

static void onDisplayThemeMenuSelect(menu_size_t index)
{
    settings.displayTheme = index;

    requestViewUpdate();
}

static MenuState displayThemeMenuState;

static const Menu displayThemeMenu = {
    STRING_THEME,
    &displayThemeMenuState,
    ARRAY_SIZE(displayThemeMenuOptions),
    onDisplayThemeMenuGetOption,
    onDisplayThemeMenuSelect,
    showDisplayMenu,
};

// Display panel color menu

#if !defined(STRING_PANEL_COLOR)
#define STRING_PANEL_COLOR "Panel color"
#define STRING_PANEL_COLOR_DEFAULT "Default"
#define STRING_PANEL_COLOR_BLUE "Blue"
#define STRING_PANEL_COLOR_CYAN "Cyan"
#define STRING_PANEL_COLOR_GREEN "Green"
#define STRING_PANEL_COLOR_LIME "Lime"
#define STRING_PANEL_COLOR_PURPLE "Purple"
#define STRING_PANEL_COLOR_PINK "Pink"
#define STRING_PANEL_COLOR_GRAY "Gray"
#endif

static cstring displayPanelColorMenuOptions[] = {
    STRING_PANEL_COLOR_DEFAULT,
    STRING_PANEL_COLOR_BLUE,
    STRING_PANEL_COLOR_CYAN,
    STRING_PANEL_COLOR_GREEN,
    STRING_PANEL_COLOR_LIME,
    STRING_PANEL_COLOR_PURPLE,
    STRING_PANEL_COLOR_PINK,
    STRING_PANEL_COLOR_GRAY,
};

static const char *onDisplayPanelColorMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.displayPanelColor);

    return getString(displayPanelColorMenuOptions[index]);
}

static void onDisplayPanelColorMenuSelect(menu_size_t index)
{
    settings.displayPanelColor = index;

    requestViewUpdate();
}

static MenuState displayPanelColorMenuState;

static const Menu displayPanelColorMenu = {
    STRING_PANEL_COLOR,
    &displayPanelColorMenuState,
    ARRAY_SIZE(displayPanelColorMenuOptions),
    onDisplayPanelColorMenuGetOption,
    onDisplayPanelColorMenuSelect,
    showDisplayMenu,
};

#endif

// Display brightness level menu

static cstring displayBrightnessMenuOptions[] = {
    STRING_VERY_LOW,
    STRING_LOW,
    STRING_MEDIUM,
    STRING_HIGH,
};

static const char *onDisplayBrightnessMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.displayBrightness);

    return getString(displayBrightnessMenuOptions[index]);
}

static void onDisplayBrightnessMenuSelect(menu_size_t index)
{
    settings.displayBrightness = index;
}

static MenuState displayBrightnessMenuState;

static const Menu displayBrightnessMenu = {
    STRING_BRIGHTNESS,
    &displayBrightnessMenuState,
    ARRAY_SIZE(displayBrightnessMenuOptions),
    onDisplayBrightnessMenuGetOption,
    onDisplayBrightnessMenuSelect,
    showDisplayMenu,
};

// Display font size menu

#if defined(FONT_SMALL_MINI)

#if !defined(STRING_FONT_SIZE)
#define STRING_FONT_SIZE "Font size"
#define STRING_FONT_SIZE_NORMAL "Normal"
#define STRING_FONT_SIZE_SMALL "Small"
#define STRING_FONT_SIZE_TINY "Tiny"
#endif

static cstring displayFontSizeMenuOptions[] = {
    STRING_FONT_SIZE_NORMAL,
    STRING_FONT_SIZE_SMALL,
    STRING_FONT_SIZE_TINY,
};

static const char *onDisplayFontSizeMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.displayFontSize);

    return getString(displayFontSizeMenuOptions[index]);
}

static void onDisplayFontSizeMenuSelect(menu_size_t index)
{
    settings.displayFontSize = index;

    requestViewUpdate();
}

static MenuState displayFontSizeMenuState;

static const Menu displayFontSizeMenu = {
    STRING_FONT_SIZE,
    &displayFontSizeMenuState,
    ARRAY_SIZE(displayFontSizeMenuOptions),
    onDisplayFontSizeMenuGetOption,
    onDisplayFontSizeMenuSelect,
    showDisplayMenu,
};

#endif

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

static const char *onDisplaySleepMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.displaySleep);

    return getString(displaySleepMenuOptions[index]);
}

static void onDisplaySleepMenuSelect(menu_size_t index)
{
    settings.displaySleep = index;
}

static MenuState displaySleepMenuState;

static const Menu displaySleepMenu = {
    STRING_SLEEP,
    &displaySleepMenuState,
    ARRAY_SIZE(displaySleepMenuOptions),
    onDisplaySleepMenuGetOption,
    onDisplaySleepMenuSelect,
    showDisplayMenu,
};

// Display menu

static const MenuOption displayMenuOptions[] = {
#if defined(DISPLAY_COLOR)
    {STRING_THEME, &displayThemeMenu},
    {STRING_PANEL_COLOR, &displayPanelColorMenu},
#endif
    {STRING_BRIGHTNESS, &displayBrightnessMenu},
#if defined(FONT_SMALL_MINI)
    {STRING_FONT_SIZE, &displayFontSizeMenu},
#endif
#if defined(DISPLAY_MONOCHROME)
    {STRING_CONTRAST, &displayContrastMenu},
#endif
    {STRING_SLEEP, &displaySleepMenu},
};

static const char *onDisplayMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = MENUSTYLE_SUBMENU;

    return getString(displayMenuOptions[index].title);
}

static void onDisplayMenuSelect(menu_size_t index)
{
    showMenu(displayMenuOptions[index].menu);
}

static MenuState displayMenuState;

static const Menu displayMenu = {
    STRING_DISPLAY,
    &displayMenuState,
    ARRAY_SIZE(displayMenuOptions),
    onDisplayMenuGetOption,
    onDisplayMenuSelect,
    showSettingsMenu,
};

void showDisplayMenu(void)
{
    showMenu(&displayMenu);
}
