/*
 * Rad Pro
 * UI menu
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(UI_MENU_H)
#define UI_MENU_H

#include <stdint.h>

#include "../system/cmath.h"
#include "../system/cstring.h"
#include "../system/settings.h"
#include "../ui/view.h"

#define MENU_OPTION_STRING_SIZE 64

#if defined(DISPLAY_128X64)
#define MENU_LINE_HEIGHT 14
#elif defined(DISPLAY_320X240)
#define MENU_LINE_HEIGHT 48
#elif defined(DISPLAY_240X320)
#define MENU_LINE_HEIGHT 45
#endif

#define MENUSTYLE_CHECKED (1 << 0)
#define MENUSTYLE_SUBMENU (1 << 1)
#define MENUSTYLE_NUM 2

typedef uint16_t menu_size_t;

typedef uint32_t MenuStyle;

// *menuStyle comes checked for the current setting, or as submenu if the menu
// has no setting
typedef const char *OnMenuGetOption(menu_size_t index, MenuStyle *menuStyle);
typedef void OnMenuSelect(menu_size_t index);

typedef struct
{
    menu_size_t startIndex;
    menu_size_t selectedIndex;
} MenuState;

typedef enum
{
    MENUTYPE_CUSTOM,
    MENUTYPE_STRINGS,
    MENUTYPE_SUBMENUS,
    MENUTYPE_TOGGLES,
    MENUTYPE_VIEWS,
} MenuType;

typedef struct
{
    cstring title;
    uint32_t settingOffset; // 0: no setting (opens a menu)
} MenuToggle;

typedef struct
{
    cstring title;
    ShowView *showView;
} MenuView;

typedef struct Menu
{
    const char *title;
    MenuState *state;

    union
    {
        OnMenuGetOption *onGetOption;
        cstring *strings;
        const struct Menu *const *submenus;
        const MenuToggle *toggles;
        const MenuView *views;
    };
    uint32_t itemCount : 15;
    uint32_t type : 3;

    // Setting the menu selects (size 0: none, the options open something)
    uint32_t settingOffset : 8;
    uint32_t settingSize : 4;
    uint32_t settingReadOnly : 1; // onSelect() changes the setting
    uint32_t hasOnBack : 1;

    OnMenuSelect *onSelect; // Optional, after changing the setting

    // Where back goes to
    union
    {
        const struct Menu *parent;
        ShowView *onBack;
    };
} Menu;

// Options of a menu: from a function, a table of strings, a table of submenus
// (shown with their titles), a table of on/off settings, or a table of views
#define MENU_CUSTOM(function, count) \
    .onGetOption = function, .itemCount = count, .type = MENUTYPE_CUSTOM
#define MENU_STRINGS(table) \
    .strings = table, .itemCount = ARRAY_SIZE(table), .type = MENUTYPE_STRINGS
#define MENU_SUBMENUS(table) \
    .submenus = table, .itemCount = ARRAY_SIZE(table), .type = MENUTYPE_SUBMENUS
#define MENU_TOGGLES(table) \
    .toggles = table, .itemCount = ARRAY_SIZE(table), .type = MENUTYPE_TOGGLES
#define MENU_VIEWS(table) \
    .views = table, .itemCount = ARRAY_SIZE(table), .type = MENUTYPE_VIEWS

#define MENU_ONBACK(function) \
    .onBack = function, .hasOnBack = true

#define MENU_SETTING(name) \
    .settingOffset = SETTING_OFFSET(name), .settingSize = SETTING_SIZE(name)

// A message with a title. Back returns to the last menu, or calls onBack().
// Select calls onSelect(), or does the same as back.
typedef struct
{
    cstring title;
    cstring message;

    ShowView *onSelect;
    ShowView *onBack;
} Notification;

extern char menuOption[MENU_OPTION_STRING_SIZE];

void selectMenuItem(const Menu *menu, menu_size_t index);

// Selects the current setting (or the first item), also in all submenus
void resetMenu(const Menu *menu);

void showMenu(const Menu *menu);

void showNotification(const Notification *notification);

#endif
