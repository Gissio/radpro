/*
 * Rad Pro
 * UI menu
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <stdio.h>
#include <stdint.h>

#include "../peripherals/keyboard.h"
#include "../ui/draw.h"
#include "../ui/menu.h"
#include "../ui/system.h"

#define MENU_LINE_NUM (CONTENT_HEIGHT / MENU_LINE_HEIGHT)

// Scroll bar (OpenBridge overlay scroll bar): occupies the right padding of
// the menu rows. Color displays: the row background shows around it and, with
// blended colors, through it. Monochrome displays: a thumb in the last column.

#if defined(DISPLAY_MONOCHROME)
#define SCROLLBAR_WIDTH 1
#define SCROLLBAR_PADDING 0
#elif defined(DISPLAY_125PPI)
#define SCROLLBAR_WIDTH 4
#define SCROLLBAR_PADDING 2
#else
#define SCROLLBAR_WIDTH 4
#define SCROLLBAR_PADDING 4
#endif

#define SCROLLBAR_SIZE (SCROLLBAR_WIDTH + SCROLLBAR_PADDING)
#define SCROLLBAR_LEFT (CONTENT_RIGHT - SCROLLBAR_SIZE)
#define SCROLLBAR_TOP (CONTENT_TOP + SCROLLBAR_PADDING)
#define SCROLLBAR_HEIGHT (CONTENT_HEIGHT - 2 * SCROLLBAR_PADDING)

// The space below the last row is not drawn by the rows
static_assert((CONTENT_HEIGHT % MENU_LINE_HEIGHT) <= SCROLLBAR_PADDING,
              "Scroll bar must end within the menu rows");

char menuOption[MENU_OPTION_STRING_SIZE];

static const Menu *currentMenu;

static const Notification *currentNotification;

void selectMenuItem(const Menu *menu, menu_size_t index)
{
    MenuState *menuState = menu->state;

    // Selected item at the top, unless that scrolls past the last page
    menu_size_t startIndex = 0;
    if (index >= MENU_LINE_NUM)
    {
        startIndex = menu->itemCount - MENU_LINE_NUM;
        if (index < startIndex)
            startIndex = index;
    }

    menuState->startIndex = startIndex;
    menuState->selectedIndex = index;
}

static uint32_t getMenuSetting(const Menu *menu)
{
    return getSetting(menu->settingOffset, menu->settingSize);
}

void resetMenu(const Menu *menu)
{
    selectMenuItem(menu, getMenuSetting(menu));

    if (menu->type == MENUTYPE_SUBMENUS)
    {
        for (uint32_t i = 0; i < menu->itemCount; i++)
            resetMenu(menu->submenus[i]);
    }
}

static const char *getMenuOption(const Menu *menu, menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = menu->settingSize
                     ? (index == getMenuSetting(menu))
                     : MENUSTYLE_SUBMENU;

    switch (menu->type)
    {
    case MENUTYPE_STRINGS:
        return getString(menu->strings[index]);

    case MENUTYPE_SUBMENUS:
        return getString(menu->submenus[index]->title);

    case MENUTYPE_TOGGLES:
    {
        const MenuToggle *toggle = &menu->toggles[index];
        if (toggle->settingOffset)
            *menuStyle = getSetting(toggle->settingOffset, 1);

        return getString(toggle->title);
    }

    case MENUTYPE_VIEWS:
        return getString(menu->views[index].title);

    default:
        return menu->onGetOption(index, menuStyle);
    }
}

static void selectMenuOption(const Menu *menu, menu_size_t index)
{
    if (menu->type == MENUTYPE_SUBMENUS)
        showMenu(menu->submenus[index]);
    else if (menu->type == MENUTYPE_VIEWS)
        menu->views[index].showView();
    else if (menu->type == MENUTYPE_TOGGLES)
    {
        uint32_t settingOffset = menu->toggles[index].settingOffset;
        if (settingOffset)
            setSetting(settingOffset, 1, !getSetting(settingOffset, 1));
    }
    else if (menu->settingSize && !menu->settingReadOnly)
        setSetting(menu->settingOffset, menu->settingSize, index);

    if (menu->onSelect)
        menu->onSelect(index);
}

static void drawMenu(void)
{
    drawTitleBar(currentMenu->title);

    MenuState *menuState = currentMenu->state;

    menu_size_t startIndex = menuState->startIndex;
    menu_size_t selectedIndex = menuState->selectedIndex;

    // Scroll bar: only when the menu scrolls (thumbHeight is 0 otherwise).
    // Unsigned, so the signed division is not linked, and a range check is
    // one comparison.
    uint32_t itemCount = currentMenu->itemCount;
    uint32_t thumbTop = 0;
    uint32_t thumbHeight = 0;
    if (itemCount > MENU_LINE_NUM)
    {
        thumbTop = SCROLLBAR_TOP + startIndex * SCROLLBAR_HEIGHT / itemCount;
        thumbHeight = SCROLLBAR_TOP + (startIndex + MENU_LINE_NUM) * SCROLLBAR_HEIGHT / itemCount - thumbTop;
    }

    mr_rectangle_t rectangle;
    rectangle.y = CONTENT_TOP;

    for (menu_size_t i = 0; i < MENU_LINE_NUM; i++)
    {
        menu_size_t index = startIndex + i;

        if (index >= itemCount)
            break;

        MenuStyle menuStyle;
        const char *menuItem = getMenuOption(currentMenu, index, &menuStyle);
        bool selected = (index == selectedIndex);

        ColorIndex backgroundColor = selected ? COLOR_AMPLIFIED_ENABLED_BACKGROUND : COLOR_CONTAINER_GLOBAL;

        // The scroll bar takes the place of the first icon's right padding
        int16_t padding = PADDING_RIGHT - SCROLLBAR_SIZE;

        rectangle.x = SCROLLBAR_LEFT;
        rectangle.height = MENU_LINE_HEIGHT;
        setFont(font_symbols);
        setFillColor(backgroundColor);

        // Submenu
        if (menuStyle & MENUSTYLE_SUBMENU)
        {
            setStrokeColor(COLOR_ELEMENT_NEUTRAL);
            drawRowRight("=", &rectangle, padding);
            padding = PADDING_RIGHT;
        }

        // Checked
        if (menuStyle & MENUSTYLE_CHECKED)
        {
            setStrokeColor(COLOR_INSTRUMENT_ENHANCED_SECONDARY);
            drawRowRight(">", &rectangle, padding);
        }

        // Text
#if defined(DISPLAY_MONOCHROME)
        setFont(font_medium);
#elif defined(DISPLAY_COLOR)
        setFont(font_small);
#endif
        setStrokeColor(selected ? COLOR_ON_AMPLIFIED_ACTIVE : COLOR_ON_FLAT_ACTIVE);
        drawRowLeft(menuItem, &rectangle);

#if defined(DISPLAY_MONOCHROME)
        rectangle.y += MENU_LINE_HEIGHT;
#elif defined(DISPLAY_COLOR)
        // Scroll bar, line by line down to the next row: drawn once, so the
        // display does not flash
        mr_color_t line[SCROLLBAR_SIZE];
        fillImageBuffer(line, SCROLLBAR_WIDTH, SCROLLBAR_SIZE, backgroundColor);

        rectangle.x = SCROLLBAR_LEFT;
        rectangle.width = SCROLLBAR_SIZE;
        rectangle.height = 1;
        for (uint32_t j = 0; j < MENU_LINE_HEIGHT; j++)
        {
            uint32_t y = rectangle.y;
            ColorIndex barColor = backgroundColor;
            if ((y - thumbTop) < thumbHeight)
                barColor = COLOR_SCROLLBAR_THUMB + 2 * selected;
            else if (thumbHeight && ((y - SCROLLBAR_TOP) < SCROLLBAR_HEIGHT))
                barColor = COLOR_SCROLLBAR_TRACK + 2 * selected;

            fillImageBuffer(line, 0, SCROLLBAR_WIDTH, barColor);
            drawImage(&rectangle, line);

            rectangle.y++;
        }
#endif
    }

    // Bottom space
    rectangle.x = CONTENT_LEFT;
    rectangle.width = CONTENT_WIDTH;
    rectangle.height = CONTENT_BOTTOM - rectangle.y;
    setFillColor(COLOR_CONTAINER_GLOBAL);
    drawRectangle(&rectangle);

#if defined(DISPLAY_MONOCHROME)
    // Scroll bar, drawn over its cleared column: the framebuffer does not flash
    rectangle.x = SCROLLBAR_LEFT;
    rectangle.y = CONTENT_TOP;
    rectangle.width = SCROLLBAR_WIDTH;
    rectangle.height = CONTENT_HEIGHT;
    drawRectangle(&rectangle);

    rectangle.y = thumbTop;
    rectangle.height = thumbHeight;
    setFillColor(COLOR_AMPLIFIED_ENABLED_BACKGROUND);
    drawRectangle(&rectangle);
#endif
}

static void onMenuViewEvent(ViewEvent event)
{
    const Menu *menu = currentMenu;
    MenuState *menuState = menu->state;
    menu_size_t itemCount = menu->itemCount;
    menu_size_t index = menuState->selectedIndex;

    // Empty menu: no item to select or navigate to
    if ((event >= EVENT_KEY_SELECT) &&
        (event <= EVENT_KEY_DOWN) &&
        !itemCount)
        return;

    switch (event)
    {
    case EVENT_KEY_BACK:
    case EVENT_KEY_RESET:
        if (menu->hasOnBack)
            menu->onBack();
        else
            showMenu(menu->parent);

        break;

    case EVENT_KEY_SELECT:
        selectMenuOption(menu, index);

        requestViewUpdate();

        break;

    case EVENT_KEY_UP:
    case EVENT_KEY_DOWN:
        // Wrap around at either end
        if (event == EVENT_KEY_UP)
            index = (index ? index : itemCount) - 1;
        else if (++index >= itemCount)
            index = 0;

        menuState->selectedIndex = index;

        // Scroll the selected item into view
        if (index < menuState->startIndex)
            menuState->startIndex = index;
        else if (index >= (menuState->startIndex + MENU_LINE_NUM))
            menuState->startIndex = index - (MENU_LINE_NUM - 1);

        requestViewUpdate();

        break;

    case EVENT_DRAW:
        drawMenu();

        break;

    default:
        break;
    }
}

void showMenu(const Menu *menu)
{
    currentMenu = menu;

    setKeyboardMode(KEYBOARD_MODE_MENU);

    showView(onMenuViewEvent);
}

static void onNotificationEvent(ViewEvent event)
{
    const Notification *notification = currentNotification;

    switch (event)
    {
    case EVENT_KEY_SELECT:
        if (notification->onSelect)
        {
            notification->onSelect();

            break;
        }

        // Fall through

    case EVENT_KEY_BACK:
    case EVENT_KEY_RESET:
        if (notification->onBack)
            notification->onBack();
        else
            showMenu(currentMenu);

        break;

    case EVENT_DRAW:
        drawNotification(getString(notification->title), getString(notification->message));

        break;

    default:
        break;
    }
}

void showNotification(const Notification *notification)
{
    currentNotification = notification;

    setKeyboardMode(KEYBOARD_MODE_MENU);

    showView(onNotificationEvent);
}
