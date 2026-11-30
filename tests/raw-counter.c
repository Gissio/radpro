/*
 * Rad Pro raw-counter host regression test
 *
 * License: MIT
 */

#include <assert.h>
#include <mcu-renderer.h>
#include <stdio.h>
#include <stdlib.h>

#include "ca32/h240_display.h"
#include "measurements/average.h"
#include "measurements/cumulative.h"
#include "measurements/datalog.h"
#include "measurements/history.h"
#include "measurements/instantaneous.h"
#include "measurements/pulses.h"
#include "peripherals/adc.h"
#include "peripherals/display.h"
#include "peripherals/flash.h"
#include "peripherals/keyboard.h"
#include "peripherals/tube.h"
#include "system/events.h"
#include "system/power.h"
#include "system/settings.h"
#include "ui/draw.h"
#include "ui/history.h"
#include FONT_LARGE

static OnViewEvent *activeView;
static const Menu *activeMenu;
static bool flashValid = true;
static bool panelHealthy;
static bool hvEnabled;
static bool usbPowered;
static float batteryVoltage = 3.8F;
static bool batteryReadFailsOnce;
static bool centerDown;
static unsigned batteryStops;
static unsigned blankDraws;
static unsigned batteryDraws;
static unsigned int integrityChecks;
static bool running;
static const char *expectedUnit;
static const char *expectedSecondaryUnit;
static MeasurementStyle expectedStyle = MEASUREMENTSTYLE_NORMAL;
static const char *expectedAlert;
static uint8_t capturedHistory[HISTORY_BIN_NUM];
static unsigned int historyColumns;

void __real_drawHistory(float scale, const char *unitString, uint32_t timeTicksNum,
                        const char *periodLabel, const uint8_t *logValues,
                        uint32_t warningValue, uint32_t alarmValue);
void __wrap_drawHistory(float scale, const char *unitString, uint32_t timeTicksNum,
                        const char *periodLabel, const uint8_t *logValues,
                        uint32_t warningValue, uint32_t alarmValue);

volatile uint32_t tubePulseCount = UINT32_MAX - 2;
char menuOption[MENU_OPTION_STRING_SIZE];

static void sampleTicks(uint32_t ticks, uint32_t count)
{
    tubePulseCount += count;
    for (uint32_t tick = 0; tick < ticks; tick++)
    {
        currentTick++;
        onTick();
    }
}

static void sampleSecond(uint32_t count)
{
    sampleTicks(SYSTICK_FREQUENCY, count);
}

static const Menu *selectOption(const Menu *menu, const char *name)
{
    assert(menu);
    for (menu_size_t index = 0; index < menu->itemCount; index++)
    {
        MenuStyle style = 0;
        if (strcmp(menu->onGetOption(index, &style), name) == 0)
        {
            menu->onSelect(index);
            return activeMenu;
        }
    }

    abort();
}

static void ignoreRectangle(mr_t *renderer, const mr_rectangle_t *rectangle)
{
    (void)renderer;
    (void)rectangle;
}

static void captureGlyphColumns(mr_t *renderer, uint8_t *pixels, uint32_t pitch, mr_rectangle_t *rectangle)
{
    bool *columns = renderer->display;
    for (int y = 0; y < rectangle->height; y++)
        for (int x = 0; x < rectangle->width; x++)
            columns[rectangle->x + x] |= pixels[y * pitch + x] != 0;
}

static void assertRenderedValue(const char *value)
{
    bool columns[DISPLAY_WIDTH] = {0};
    uint8_t buffer[H240_DISPLAY_TEXTBUFFER_SIZE] = {0};
    mr_t renderer = {
        .display = columns,
        .buffer = buffer,
        .buffer_size = sizeof(buffer),
        .font = font_large,
        .draw_string_callback = mr_draw_string_textbuffer,
        .draw_textbuffer_callback = captureGlyphColumns,
        .draw_rectangle_callback = ignoreRectangle,
    };
    const uint8_t *utf8 = (const uint8_t *)value;
    assert(mr_draw_utf8_text(&renderer, utf8,
                             &(mr_rectangle_t){0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT}, &(mr_point_t){0, 0}));

    // The numeric font leaves blank columns between adjacent glyphs.
    size_t glyphs = columns[0];
    for (size_t x = 1; x < DISPLAY_WIDTH; x++)
        glyphs += columns[x] && !columns[x - 1];

    size_t expectedGlyphs = 0;
    for (const uint8_t *c = utf8; *c; c++)
        expectedGlyphs += (*c & 0xc0) != 0x80;
    if (glyphs != expectedGlyphs)
    {
        fprintf(stderr, "Expected %zu glyphs for %s, drew %zu\n", expectedGlyphs, value, glyphs);
        abort();
    }
}

void updateView(void)
{
    if (running)
        return;
    running = true;

    // The real boot path must initialize a view even if panel setup failed.
    assert(activeView && !isPoweredOn() && !hvEnabled);
    assert(integrityChecks == 0);
    sampleSecond(0);
    updateEvents();
    assert(batteryStops == 1);
    powerOn();
    assert(!isPoweredOn() && !hvEnabled);

    panelHealthy = true;
    powerOn();
    assert(isPoweredOn());
    assert(integrityChecks == 1);
    assert(!hvEnabled);
    assert(settings.doseUnits == DOSE_UNITS_CPS);
    assert(settings.secondaryDoseUnits == DOSE_UNITS_CPM);
    assert(settings.loggingMode == DATALOG_LOGGINGMODE_OFF);
    assert(!isAlertEnabled());

    assertRenderedValue("4");
    assertRenderedValue("14");
    assertRenderedValue("80");
    assertRenderedValue("81");
    assertRenderedValue("1140");
    assertRenderedValue("9999");
    assertRenderedValue("1.4");
    assertRenderedValue("1" STRING_ELLIPSIS);

    uint8_t graph[HISTORY_BIN_NUM] = {0};
    __wrap_drawHistory(60, STRING_CPM, 10, STRING_HISTORY_10_MINUTES, graph, 0, 0);
    memset(graph, HISTORY_NO_DATA, sizeof(graph));
    __wrap_drawHistory(60, STRING_CPM, 10, STRING_HISTORY_10_MINUTES, graph, 0, 0);
    graph[0] = 1;
    graph[2] = 0;
    graph[HISTORY_BIN_NUM - 1] = HISTORY_NO_DATA - 1;
    __wrap_drawHistory(60, STRING_CPM, 10, STRING_HISTORY_10_MINUTES, graph, 0, 0);

    // Pulse input is ignored until the measurement view is active.
    sampleSecond(1);
    updateEvents();
    assert(hvEnabled);
    assert(getCumulativeDosePulseCount() == 0);

    // The hardware counter wraps in the first measured second. Simulate a busy
    // main loop by publishing the second sample before processing either one.
    sampleSecond(4);
    sampleSecond(2);
    updateEvents();
    assert(getCumulativeDosePulseCount() == 6);
    assert(getCumulativeDose()->time == 2);
    assert(getInstantaneousRate() == 2.0F);
    assert(getAverageRate() == 3.0F);

    expectedUnit = STRING_CPS;
    expectedSecondaryUnit = STRING_CPM;
    activeView(EVENT_DRAW);
    assert(!expectedUnit && !expectedSecondaryUnit);

    sampleSecond(0);
    updateEvents();
    assert(getInstantaneousRate() == 0.0F);
    assert(getAverageRate() == 2.0F);
    assert(getCumulativeDosePulseCount() == 6);
    expectedUnit = STRING_CPS;
    expectedSecondaryUnit = STRING_CPM;
    activeView(EVENT_DRAW);
    assert(!expectedUnit && !expectedSecondaryUnit);

    activeView(EVENT_KEY_DOWN);
    expectedUnit = STRING_CPS;
    activeView(EVENT_DRAW);
    assert(!expectedUnit);

    activeView(EVENT_KEY_DOWN);
    expectedUnit = STRING_COUNTS;
    activeView(EVENT_DRAW);
    assert(!expectedUnit);

    // Verify that isolated events survive the empty seconds between them.
    for (uint32_t second = 0; second < 60; second++)
    {
        uint32_t count = second % 10 == 0;
        sampleSecond(count);
        updateEvents();
        assert(getInstantaneousRate() == (float)count);
    }
    assert(getCumulativeDosePulseCount() == 12);
    assert(getCumulativeDose()->time == 63);

    char rateValue[32] = "";
    char rateUnit[32] = "";
    buildValueString(rateValue, rateUnit, getAverageRate(), &pulseUnits[DOSE_UNITS_CPS].rate, 0);
    assert(strcmp(rateValue, "0.190") == 0);
    assert(strcmp(rateUnit, STRING_CPS) == 0);
    assertRenderedValue(rateValue);
    rateValue[0] = '\0';
    rateUnit[0] = '\0';
    buildValueString(rateValue, rateUnit, getAverageRate(), &pulseUnits[DOSE_UNITS_CPM].rate, 0);
    assert(strcmp(rateValue, "11.43") == 0);
    assert(strcmp(rateUnit, STRING_CPM) == 0);
    assertRenderedValue(rateValue);

    activeView(EVENT_KEY_SELECT);
    for (menu_size_t index = 0; index < activeMenu->itemCount; index++)
    {
        MenuStyle style = 0;
        const char *item = activeMenu->onGetOption(index, &style);
        assert(strcmp(item, STRING_ALERTS) != 0);
        assert(strcmp(item, STRING_GEIGER_TUBE) != 0);
        assert(strcmp(item, STRING_DATALOG) != 0);
        assert(strcmp(item, STRING_POWER) != 0);
    }
    const Menu *settingsMenu = activeMenu;
    const Menu *measurementsMenu = selectOption(settingsMenu, STRING_MEASUREMENTS);
    const Menu *unitsMenu = selectOption(measurementsMenu, STRING_RATE);
    assert(unitsMenu->itemCount == 2);
    selectOption(unitsMenu, STRING_CPM);
    assert(settings.doseUnits == DOSE_UNITS_CPM && settings.secondaryDoseUnits == DOSE_UNITS_CPS);

    const Menu *instantaneous = selectOption(measurementsMenu, STRING_INSTANTANEOUS);
    const char *windows[] = {STRING_10_SECONDS, STRING_30_SECONDS, STRING_1_MINUTE};
    const uint32_t windowSeconds[] = {10, 30, 60};
    for (unsigned int i = 0; i < sizeof(windows) / sizeof(windows[0]); i++)
    {
        selectOption(instantaneous, windows[i]);
        assert(getRawInstantaneousWindow() == windowSeconds[i]);
        for (uint32_t second = 0; second < windowSeconds[i]; second++)
            sampleSecond(second == 0 ? windowSeconds[i] : 0);
        updateEvents();
        assert(getInstantaneousRate() == 1.0F);
        sampleSecond(0);
        updateEvents();
        assert(getInstantaneousRate() == 0.0F);
    }

    const Menu *average = selectOption(measurementsMenu, STRING_AVERAGE);
    selectOption(average, STRING_1_SECOND);
    uint32_t before = getCumulativeDosePulseCount();
    sampleSecond(5);
    sampleSecond(7);
    updateEvents();
    assert(getAverageRate() == 5.0F);
    assert(getCumulativeDosePulseCount() == before + 12);

    activeView(EVENT_KEY_UP);
    expectedUnit = STRING_CPM;
    expectedStyle = MEASUREMENTSTYLE_DONE;
    expectedAlert = STRING_ALERT_DONE;
    activeView(EVENT_DRAW);
    assert(!expectedUnit && !expectedAlert);

    // Restart late in a sample. The short fragment is still counted globally.
    before = getCumulativeDosePulseCount();
    sampleTicks(9 * SYSTICK_FREQUENCY / 10, 9);
    activeView(EVENT_KEY_RESET);
    sampleTicks(SYSTICK_FREQUENCY / 10, 11);
    updateEvents();
    assert(getAverageRate() == 0);
    expectedStyle = MEASUREMENTSTYLE_NORMAL;
    expectedUnit = STRING_CPM;
    activeView(EVENT_DRAW);
    assert(!expectedUnit);

    sampleSecond(2);
    updateEvents();
    assert(getAverageRate() == 2.0F);
    assert(getCumulativeDosePulseCount() == before + 22);
    expectedStyle = MEASUREMENTSTYLE_DONE;

    selectOption(average, STRING_50_CONFIDENCE);
    sampleSecond(0);
    updateEvents();
    assert(getAverageRate() == 0);
    sampleSecond(25);
    updateEvents();
    assert(getAverageRate() == 12.5F);
    sampleSecond(8);
    updateEvents();
    assert(getAverageRate() == 12.5F);
    expectedUnit = STRING_CPM;
    expectedAlert = STRING_ALERT_DONE;
    activeView(EVENT_DRAW);
    assert(!expectedUnit && !expectedAlert);
    expectedStyle = MEASUREMENTSTYLE_NORMAL;

    activeView(EVENT_KEY_RESET);
    assert(getAverageRate() == 0);
    sampleSecond(25);
    updateEvents();
    assert(getAverageRate() == 25.0F);

    selectOption(average, STRING_5_MINUTES);
    for (unsigned int session = 1; session <= 2; session++)
    {
        activeView(EVENT_KEY_RESET);
        for (uint32_t second = 0; second < 300; second++)
        {
            sampleSecond(session);
            if (second % 10 == 9)
                updateEvents();
        }
        assert(getAverageRate() == (float)session);
        sampleSecond(3);
        updateEvents();
        assert(getAverageRate() == (float)session);
    }

    // The history view uses the true elapsed bins, including zero-rate bins.
    activeView(EVENT_KEY_DOWN);
    activeView(EVENT_KEY_DOWN);
    clearHistory();
    sampleSecond(1);
    sampleSecond(0);
    sampleSecond(0);
    sampleSecond(0);
    updateEvents();
    activeView(EVENT_DRAW);
    assert(capturedHistory[HISTORY_BIN_NUM - 3] == HISTORY_NO_DATA);
    assert(capturedHistory[HISTORY_BIN_NUM - 2] > 0 &&
           capturedHistory[HISTORY_BIN_NUM - 2] < HISTORY_NO_DATA);
    assert(capturedHistory[HISTORY_BIN_NUM - 1] == 0);

    // An overrun loses individual timestamps and still keeps the true total.
    before = getCumulativeDosePulseCount();
    for (uint32_t second = 0; second < 68; second++)
        sampleSecond(1);
    updateEvents();
    assert(getCumulativeDosePulseCount() == before + 68);
    assert(getInstantaneousRate() == 1.0F);
    activeView(EVENT_DRAW);
    assert(capturedHistory[HISTORY_BIN_NUM - 34] == HISTORY_NO_DATA);
    assert(capturedHistory[HISTORY_BIN_NUM - 1] > 0 &&
           capturedHistory[HISTORY_BIN_NUM - 1] < HISTORY_NO_DATA);

    const Menu *pulsesMenu = selectOption(settingsMenu, STRING_PULSES);
    const Menu *indicationMenu = selectOption(pulsesMenu, STRING_INDICATION);
    selectOption(indicationMenu, STRING_DISPLAY_FLASH);
    assert(settings.pulseDisplayFlash);

    // A transfer fault while measuring powers down and blocks a later wake.
    panelHealthy = false;
    sampleSecond(0);
    updateEvents();
    assert(!isPoweredOn() && !isMeasurementsEnabled() && !hvEnabled);
    powerOn();
    assert(!isPoweredOn() && !hvEnabled);
    stopDatalog();
    saveSettings();

    initSettings();
    assert(!settings.pulseDisplayFlash);

    // A healthy panel can enter splash, then fail before the enabling heartbeat.
    panelHealthy = true;
    powerOn();
    assert(isPoweredOn() && !hvEnabled && integrityChecks == 2);
    panelHealthy = false;
    sampleSecond(0);
    updateEvents();
    assert(!isPoweredOn() && !isMeasurementsEnabled() && !hvEnabled);

    panelHealthy = true;
    flashValid = false;
    powerOn();
    assert(integrityChecks == 3);
    sampleSecond(0);
    updateEvents();
    sampleSecond(0);
    updateEvents();
    assert(!isMeasurementsEnabled() && !hvEnabled);

    // Use the real H240 keyboard timer. Holding through shutdown must produce
    // one power event, and USB must keep an already-off device in charge mode.
    centerDown = true;
    sampleSecond(0);
    assert(getKeyboardEvent() == EVENT_KEY_POWER);
    requestBacklightTrigger();
    powerOff();
    assert(!isBacklightTriggerRequested());
    unsigned stopsBeforeRelease = batteryStops;
    sampleSecond(0);
    updateEvents();
    assert(getKeyboardEvent() == EVENT_NONE && batteryStops == stopsBeforeRelease);
    activeView(EVENT_DRAW);
    assert(blankDraws == 1 && batteryDraws == 0);
    usbPowered = true;
    centerDown = false;
    sampleSecond(0);
    updateEvents();
    assert(getKeyboardEvent() == EVENT_NONE && batteryStops == stopsBeforeRelease);
    assert(!isPoweredOn() && !hvEnabled && isBacklightTriggerRequested());
    activeView(EVENT_DRAW);
    assert(batteryDraws == 1);
    for (unsigned second = 0; second < 5; ++second)
    {
        sampleSecond(0);
        updateEvents();
    }
    usbPowered = false;
    batteryVoltage = 3.45F;
    sampleSecond(0);
    updateEvents();
    assert(batteryStops == stopsBeforeRelease + 1);

    // A short press in standby shows the battery indicator. Let its timer
    // finish before sleeping again. A fresh long press can start measurement.
    centerDown = true;
    sampleTicks(SYSTICK_FREQUENCY / 4, 0);
    centerDown = false;
    sampleTicks(SYSTICK_FREQUENCY / 4, 0);
    assert(getKeyboardEvent() == EVENT_KEY_TOGGLEBACKLIGHT);
    assert(getBatteryLevel() == 0);
    batteryVoltage = 3.9F;
    activeView(EVENT_KEY_TOGGLEBACKLIGHT);
    activeView(EVENT_DRAW);
    assert(batteryDraws == 2 && getBatteryLevel() == 3);
    for (unsigned second = 0; second < 4; ++second)
    {
        sampleSecond(0);
        updateEvents();
    }
    assert(batteryStops == stopsBeforeRelease + 1);
    sampleSecond(0);
    updateEvents();
    assert(batteryStops == stopsBeforeRelease + 2);
    centerDown = true;
    sampleSecond(0);
    assert(getKeyboardEvent() == EVENT_KEY_POWER);
    flashValid = true;
    powerOn();
    assert(isPoweredOn() && !hvEnabled);
    sampleSecond(0);
    updateEvents();
    assert(hvEnabled && getKeyboardEvent() == EVENT_NONE);

    batteryReadFailsOnce = true;
    updatePowerState();
    assert(isPoweredOn() && hvEnabled && getBatteryLevel() == 3);

    batteryVoltage = 0.0F;
    updatePowerState();
    assert(!isPoweredOn() && !hvEnabled && getBatteryLevel() == 3);

    batteryVoltage = 2.9F;
    powerOn();
    updatePowerState();
    assert(!isPoweredOn() && !hvEnabled && getBatteryLevel() == 0);

    exit(0);
}

// Hardware and drawing seams. Storage and transport deliberately have no
// implementations, so any reachable call becomes a link error.
void initGPIO(void) {}
void initSystem(void) {}
void initPower(bool value) { (void)value; }
void initEvents(void) {}
void initFlash(void) {}
void initADC(void) {}
void initTube(void) {}
void initRTC(void) {}
void resetRTC(void) {}
void initKeyboardHardware(void) {}
void initDisplay(void) {}
bool h240DisplayHealthy(void) { return panelHealthy; }
void initView(void) {}
void resetDisplay(void) {}
void resetRNG(void) {}
void updateRNG(void) {}
void sleep(uint32_t value) { (void)value; }
void clearResetFlags(void) {}
bool wasResetByWatchdog(void) { return false; }
bool verifyFlash(void) { integrityChecks++; return flashValid; }
void setPowerEnabled(bool value) { (void)value; }
bool isUSBPowered(void) { return usbPowered; }
void h240SleepOnBattery(void)
{
    assert(!usbPowered && !isPowerKeyDown() && !isPoweredOn());
    assert(!isMeasurementsEnabled() && !hvEnabled);
    ++batteryStops;
}
float readBatteryVoltage(void)
{
    if (batteryReadFailsOnce)
    {
        batteryReadFailsOnce = false;
        return 0.0F;
    }

    return batteryVoltage;
}
uint32_t readKeyboardKeys(void)
{
    return centerDown ? 1U << KEY_OK : 0;
}
bool isLockModeEnabled(void) { return false; }
void setBacklight(bool value) { (void)value; }
bool isDisplayEnabled(void) { return false; }
bool readTubeDet(void) { return false; }
void setTubeHVEnabled(bool value)
{
    assert(!value || panelHealthy);
    hvEnabled = value;
}
void showRNGMenu(void) {}
void showDisplayMenu(void) {}
void requestViewUpdate(void) {}

void showView(OnViewEvent *onViewEvent) { activeView = onViewEvent; }
void updateViewHeartbeat(void) { activeView(EVENT_HEARTBEAT); }
void showMenu(const Menu *menu) { activeMenu = menu; }
void selectMenuItem(const Menu *menu, menu_size_t index)
{
    menu->state->selectedIndex = index;
}

void __wrap_drawSplash(const char *message) { (void)message; }
void __wrap_drawTitleBar(const char *title) { (void)title; }
const uint8_t font_small[] = {0};
void setFont(const uint8_t *font) { assert(font == font_small); }
void setFillColor(ColorIndex color) { (void)color; }
void drawRectangle(const mr_rectangle_t *rectangle)
{
    assert(rectangle->width == DISPLAY_WIDTH && rectangle->height == DISPLAY_HEIGHT);
    ++blankDraws;
}
void setupBatteryIcon(char *text) { strcpy(text, "3"); }
void drawCenteredText(const char *text, const mr_rectangle_t *rectangle, const mr_point_t *offset)
{
    (void)rectangle;
    (void)offset;
    assert(strcmp(text, "3") == 0);
    ++batteryDraws;
}
void drawMeasurementAlert(const char *message)
{
    assert(expectedAlert && strcmp(message, expectedAlert) == 0);
    expectedAlert = NULL;
}
void __wrap_drawHistory(float scale, const char *unitString, uint32_t timeTicksNum,
                        const char *periodLabel, const uint8_t *logValues,
                        uint32_t warningValue, uint32_t alarmValue)
{
    assert(scale == 60 && strcmp(unitString, STRING_CPM) == 0);
    assert(timeTicksNum == 10 && strcmp(periodLabel, STRING_HISTORY_10_MINUTES) == 0);
    assert(warningValue == 0 && alarmValue == 0);
    memcpy(capturedHistory, logValues, sizeof(capturedHistory));

    historyColumns = 0;
    __real_drawHistory(scale, unitString, timeTicksNum, periodLabel, logValues, warningValue, alarmValue);
    assert(historyColumns == CONTENT_WIDTH);
}

void drawImage(const mr_rectangle_t *rectangle, const mr_color_t *pixels)
{
    const int graphLeft = (CONTENT_WIDTH - HISTORY_BIN_NUM - TICKS_SPACING - TICKS_LONG) / 2;
    assert(rectangle->x == CONTENT_LEFT + (int)historyColumns++);
    assert(rectangle->y == CONTENT_TOP + FONT_SMALL_LINE_HEIGHT);
    assert(rectangle->width == 1);
    assert(rectangle->height == CONTENT_HEIGHT - 2 * FONT_SMALL_LINE_HEIGHT);

    bool trace = false;
    for (int y = 0; y < rectangle->height; y++)
    {
        assert(pixels[y] > 0 && pixels[y] <= COLOR_INSTRUMENT_ENHANCED_TERTIARY_ALARM + 1);
        trace |= pixels[y] >= COLOR_INSTRUMENT_ENHANCED_SECONDARY + 1;
    }

    int bin = rectangle->x - CONTENT_LEFT - graphLeft;
    if (bin < 0 || bin >= HISTORY_BIN_NUM || capturedHistory[bin] == HISTORY_NO_DATA)
        assert(!trace);
    else if (capturedHistory[bin])
        assert(trace);
    else if (bin == 0 || !capturedHistory[bin - 1] || capturedHistory[bin - 1] == HISTORY_NO_DATA)
        assert(!trace);
}

mr_color_t getFillColor(ColorIndex color) { return color + 1; }
void fillImageBuffer(mr_color_t *imageBuffer, int32_t start, int32_t end, ColorIndex colorIndex)
{
    for (int32_t i = start; i < end; i++)
        imageBuffer[i] = getFillColor(colorIndex);
}
void setStrokeColor(ColorIndex color) { (void)color; }
void drawText(const char *text, const mr_rectangle_t *rectangle, const mr_point_t *offset)
{
    (void)text;
    (void)rectangle;
    (void)offset;
}
void drawRightAlignedText(const char *text, const mr_rectangle_t *rectangle, const mr_point_t *offset)
{
    drawText(text, rectangle, offset);
}
void drawMeasurementBar(float value, int32_t minExponent, float warning, float alarm)
{
    (void)value;
    (void)minExponent;
    assert(warning == 0 && alarm == 0);
}
void drawMeasurementValue(const char *value, const char *unit, float confidence, MeasurementStyle style)
{
    (void)confidence;
    assert(style == expectedStyle);
    assert(expectedUnit && strstr(unit, expectedUnit));
    expectedUnit = NULL;
    assertRenderedValue(value);
}
void drawMeasurementInfo(const char *key, const char *value, const char *unit, MeasurementStyle style)
{
    (void)key;
    (void)value;
    assert(style == expectedStyle);
    if (expectedSecondaryUnit)
    {
        assert(strstr(unit, expectedSecondaryUnit));
        expectedSecondaryUnit = NULL;
    }
}
