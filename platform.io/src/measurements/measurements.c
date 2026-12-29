/*
 * Rad Pro
 * Measurements
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <assert.h>
#include <float.h>

#include "../apps/intervals.h"
#include "../measurements/average.h"
#include "../measurements/cumulative.h"
#include "../measurements/electricfield.h"
#include "../measurements/instantaneous.h"
#include "../measurements/magneticfield.h"
#include "../peripherals/display.h"
#include "../peripherals/keyboard.h"
#include "../peripherals/led.h"
#include "../peripherals/pulsesoundenable.h"
#include "../peripherals/tube.h"
#include "../peripherals/voice.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/settings.h"
#include "../ui/menu.h"
#include "../ui/system.h"

typedef enum
{
    MEASUREMENTS_VIEW_INSTANTANEOUS_RATE,
    MEASUREMENTS_VIEW_AVERAGE_RATE,
    MEASUREMENTS_VIEW_CUMULATIVE_DOSE,
#if defined(EMFMETER)
    MEASUREMENTS_VIEW_ELECTRIC_FIELD,
    MEASUREMENTS_VIEW_MAGNETIC_FIELD,
#endif

    MEASUREMENTS_VIEW_NUM,
} MeasurementView;

typedef enum
{
    MEASUREMENTS_APP_RADIATION,
#if defined(EMFMETER)
    MEASUREMENTS_APP_EMF_METER,
#endif

    MEASUREMENTS_APP_NUM,
} MeasurementApp;

static struct
{
    bool enabled;

    MeasurementApp app;
    uint32_t viewIndex[MEASUREMENTS_APP_NUM]; // Relative to the app's first view

    AlertLevel alertLevel;
    bool alertPending;
    bool alertFlashing;
    bool soundIconActive;
} measurements;

// Measurements

typedef void MeasurementViewHandler(void);

typedef struct
{
    MeasurementViewHandler *onDraw;
    MeasurementViewHandler *onSelect; // Advance tab
    MeasurementViewHandler *onReset;  // Clear measurement (optional)
#if defined(VOICE)
    MeasurementViewHandler *onPlay; // Optional
#endif
} MeasurementViewHandlers;

#if defined(VOICE)
#define MEASUREMENT_VIEW(onDraw, onSelect, onReset, onPlay) {onDraw, onSelect, onReset, onPlay}
#else
#define MEASUREMENT_VIEW(onDraw, onSelect, onReset, onPlay) {onDraw, onSelect, onReset}
#endif

static const MeasurementViewHandlers measurementViews[] = {
    MEASUREMENT_VIEW(drawInstantaneousRateView, advanceInstantaneousRateTab, clearInstantaneousRate, playVoiceInstantaneousRate),
    MEASUREMENT_VIEW(drawAverageRateView, advanceAverageRateTab, clearAverageRate, playVoiceAverageRate),
    MEASUREMENT_VIEW(drawCumulativeDoseView, advanceCumulativeDoseTab, showCumulativeDoseClearNotification, playVoiceCumulativeDose),
#if defined(EMFMETER)
    MEASUREMENT_VIEW(drawElectricFieldView, advanceElectricFieldTab, clearElectricField, NULL),
    MEASUREMENT_VIEW(drawMagneticFieldView, advanceMagneticFieldTab, clearMagneticField, NULL),
#endif
};

static_assert(ARRAY_SIZE(measurementViews) == MEASUREMENTS_VIEW_NUM,
              "measurementViews must match MeasurementView");

// First view of each app, followed by the end of the last one
static const uint8_t measurementAppViews[] = {
    MEASUREMENTS_VIEW_INSTANTANEOUS_RATE,
#if defined(EMFMETER)
    MEASUREMENTS_VIEW_ELECTRIC_FIELD,
#endif
    MEASUREMENTS_VIEW_NUM,
};

static_assert(ARRAY_SIZE(measurementAppViews) == (MEASUREMENTS_APP_NUM + 1),
              "measurementAppViews must match MeasurementApp");

static void setMeasurementViewSelect(MeasurementApp app, MeasurementView index);

void resetMeasurements(void)
{
    measurements.app = MEASUREMENTS_APP_RADIATION;
    memset(measurements.viewIndex, 0, sizeof(measurements.viewIndex));

    resetPulses();

#if defined(EMFMETER)
    resetElectricField();
    resetMagneticField();
#endif
}

static void updateMeasurementsDevices(void)
{
    // Sound control
#if defined(PULSESOUND_ENABLE)
    updatePulseSoundEnable();
#endif

    // LED
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    updateLED();
#endif
}

void setMeasurementsEnabled(bool value)
{
    measurements.enabled = value;

#if defined(APP_INTERVALS)
    startIntervals();
#endif
    setTubeHVEnabled(value);

    updateMeasurementsDevices();

#if defined(VOICE)
    if (!value)
        stopVoice();
#endif
}

bool isMeasurementsEnabled(void)
{
    return measurements.enabled;
}

static AlertLevel getMaxAlertLevel(AlertLevel a, AlertLevel b)
{
    return (b > a) ? b : a;
}

void updateMeasurements(void)
{
    if (!measurements.enabled)
        return;

    // Measurements
    updatePulses();
#if defined(EMFMETER)
    updateElectricField();
    updateMagneticField();
#endif

    // Alerts
    AlertLevel alertLevel = getTubeFaultAlertLevel();
    alertLevel = getMaxAlertLevel(alertLevel, getInstantaneousRateAlertLevel());
    alertLevel = getMaxAlertLevel(alertLevel, getCumulativeDoseAlertLevel());
#if defined(EMFMETER)
    alertLevel = getMaxAlertLevel(alertLevel, getElectricFieldAlertLevel());
    alertLevel = getMaxAlertLevel(alertLevel, getMagneticFieldAlertLevel());
#endif

    if (alertLevel)
    {
        if (measurements.alertPending)
            triggerAlert(alertLevel == ALERTLEVEL_ALARM);

        bool alertTriggered = (alertLevel && !measurements.alertLevel);
        measurements.alertFlashing = alertTriggered ? true : !measurements.alertFlashing;
    }
    else
    {
        measurements.alertPending = false;

        measurements.alertFlashing = false;
    }

    measurements.alertLevel = alertLevel;

    updateMeasurementsDevices();

    // Set view
    if (!isDisplayEnabled() && measurements.alertPending)
    {
        if (getInstantaneousRateAlertLevel())
            setMeasurementViewSelect(MEASUREMENTS_APP_RADIATION, MEASUREMENTS_VIEW_INSTANTANEOUS_RATE);
        else if (getCumulativeDoseAlertLevel())
            setMeasurementViewSelect(MEASUREMENTS_APP_RADIATION, MEASUREMENTS_VIEW_CUMULATIVE_DOSE);
#if defined(EMFMETER)
        else if (getElectricFieldAlertLevel())
            setMeasurementViewSelect(MEASUREMENTS_APP_EMF_METER, MEASUREMENTS_VIEW_ELECTRIC_FIELD);
        else if (getMagneticFieldAlertLevel())
            setMeasurementViewSelect(MEASUREMENTS_APP_EMF_METER, MEASUREMENTS_VIEW_MAGNETIC_FIELD);
#endif
    }
}

bool isAlertEnabled(void)
{
    return (settings.rateAlarm ||
            settings.doseAlarm ||
            settings.rateWarning ||
            settings.doseWarning
#if defined(EMFMETER)
            ||
            settings.electricFieldAlarm ||
            settings.magneticFieldAlarm
#endif
    );
}

AlertLevel getAlertLevel(void)
{
    return measurements.alertLevel;
}

void setAlertPending(bool value)
{
    measurements.alertPending = value;
}

bool isAlertPending(void)
{
    return measurements.alertPending;
}

bool isAlertFlashing(void)
{
    return measurements.alertFlashing;
}

bool isSoundIconActive(void)
{
    return measurements.soundIconActive;
}

// Alerts common

static_assert(((int)MEASUREMENTSTYLE_NORMAL == (int)ALERTLEVEL_NONE) &&
                  ((int)MEASUREMENTSTYLE_WARNING == (int)ALERTLEVEL_WARNING) &&
                  ((int)MEASUREMENTSTYLE_ALARM == (int)ALERTLEVEL_ALARM),
              "MeasurementStyle must mirror AlertLevel");

AlertLevel getMeasurementAlertLevel(float value, const float *alerts, uint32_t warningIndex, uint32_t alarmIndex)
{
    if (alarmIndex && (value >= alerts[alarmIndex]))
        return ALERTLEVEL_ALARM;

    if (warningIndex && (value >= alerts[warningIndex]))
        return ALERTLEVEL_WARNING;

    return ALERTLEVEL_NONE;
}

void updateMeasurementAlertLevel(AlertLevel *alertLevel, AlertLevel value)
{
    if (value > *alertLevel)
        setAlertPending(true);

    *alertLevel = value;
}

#if defined(EMFMETER)

void updateFieldAlertLevel(AlertLevel *alertLevel, float value, const float *alerts, uint32_t alarmIndex)
{
    // Alerts start at the threshold. Hysteresis: they end once the value
    // falls below threshold / FIELD_ALERT_HYSTERESIS.
    if (*alertLevel)
        value *= FIELD_ALERT_HYSTERESIS;

    updateMeasurementAlertLevel(alertLevel, getMeasurementAlertLevel(value, alerts, 0, alarmIndex));
}

float calculateFieldStrength(const uint16_t *samples, const FieldSensor *sensor)
{
    // RMS of the half-wave above the offset (samples below the offset
    // count as zero)
    uint32_t squaredSum = 0;
    for (uint32_t i = 0; i < FIELD_SAMPLE_NUM; i++)
    {
        int32_t value = (int32_t)samples[i] - sensor->offset;
        if (value > 0)
            squaredSum = addClamped(squaredSum, (uint32_t)(value * value));
    }

    float rmsValue = sqrtf((float)squaredSum / FIELD_SAMPLE_NUM);

    return sensor->linearScale * rmsValue + sensor->quadraticScale * rmsValue * rmsValue;
}

#endif

MeasurementStyle getAlertMeasurementStyle(AlertLevel alertLevel)
{
    return (MeasurementStyle)alertLevel;
}

// Measurement tabs common

uint32_t getNextMeasurementTab(uint32_t tab, uint32_t tabNum)
{
    tab++;

    return (tab < tabNum) ? tab : 0;
}

uint32_t getAdjacentMeasurementTab(uint32_t tab, uint32_t tabNum, ViewEvent event)
{
    if (event == EVENT_KEY_UP)
        return (tab ? tab : tabNum) - 1;

    return getNextMeasurementTab(tab, tabNum);
}

uint32_t updateMeasurementAlertTab(uint32_t tab, uint32_t alertTab, bool alertTriggered, bool alertActive)
{
    if (alertTriggered)
        return alertTab;

    if ((tab == alertTab) && !alertActive)
        return 0;

    return tab;
}

// Measurement views common

void buildValueString(char *valueString, char *unitString, float value, const Unit *unit, int32_t minMetricPrefixIndex)
{
    if (!unit->name[0] && (value < 10000.0F))
    {
        uint32_t intValue = (uint32_t)value;

        strcatUInt32(valueString, intValue, 0);
        strcpy(unitString, " ");
        if (intValue == 1)
            strcat(unitString, getString(STRING_COUNT));
        else
            strcat(unitString, getString(STRING_COUNTS));
    }
    else
    {
        strcatMetricValue(valueString, unitString, value * unit->scale, minMetricPrefixIndex);

        strcat(unitString, unit->name[0] ? unit->name : getString(STRING_COUNTS));
    }
}

void drawMeasurementValueWithUnit(const char *title, float value, const Unit *unit, int32_t minMetricPrefixIndex, float confidence, MeasurementStyle style)
{
    char valueString[32];
    char unitString[32];
    strclr(valueString);
    strclr(unitString);
    buildValueString(valueString, unitString, value, unit, minMetricPrefixIndex);

    drawTitleBar(title);
    drawMeasurementValue(valueString, unitString, confidence, style);
}

void drawMeasurementInfoValue(const char *keyString, float value, const Unit *unit, int32_t minMetricPrefixIndex, MeasurementStyle style)
{
    char valueString[32];
    char unitString[32];
    strclr(valueString);
    strcpy(unitString, " ");
    buildValueString(valueString, unitString, value, unit, minMetricPrefixIndex);

    drawMeasurementInfo(keyString, valueString, unitString, style);
}

#if defined(EMFMETER)
void drawMeasurementInfoRowValue(uint32_t row, const char *keyString, float value, const Unit *unit, int32_t minMetricPrefixIndex, AlertLevel alertLevel)
{
    char valueString[32];
    char unitString[32];
    strclr(valueString);
    strcpy(unitString, " ");
    buildValueString(valueString, unitString, value, unit, minMetricPrefixIndex);

    drawMeasurementInfoRow(row, keyString, valueString, unitString, getAlertMeasurementStyle(alertLevel));
}
#endif

void drawMeasurementInfoTime(const char *keyString, uint32_t time, MeasurementStyle style)
{
    char valueString[32];
    strclr(valueString);
    strcatTime(valueString, time);

    drawMeasurementInfo(keyString, valueString, " ", style);
}

const char *buildAlertMenuOption(menu_size_t index, float value, const Unit *unit, int32_t minMetricPrefixIndex)
{
    if (index == 0)
        return getString(STRING_OFF);

    char unitString[32];
    strclr(menuOption);
    strcpy(unitString, " ");
    buildValueString(menuOption, unitString, value, unit, minMetricPrefixIndex);
    strcat(menuOption, unitString);

    return menuOption;
}

static void setMeasurementViewSelect(MeasurementApp app, MeasurementView index)
{
    measurements.app = app;
    measurements.viewIndex[app] = index - measurementAppViews[app];

#if defined(EMFMETER)
    // Opened by an alert, not from the app list
    if (app == MEASUREMENTS_APP_EMF_METER)
        selectApp(APPS_MENU_EMFMETER);
#endif

    setMeasurementView();
}

static void onMeasurementViewEvent(ViewEvent event);

void setMeasurementView(void)
{
    setKeyboardMode(KEYBOARD_MODE_MEASUREMENT);

    showView(onMeasurementViewEvent);
}

void showRadiationView(void)
{
    measurements.app = MEASUREMENTS_APP_RADIATION;

    setMeasurementView();
}

#if defined(EMFMETER)
void showEMFMeterView(void)
{
    measurements.app = MEASUREMENTS_APP_EMF_METER;

    setMeasurementView();
}
#endif

#if !defined(KEYBOARD_5_KEYS)
bool isHomeScreen(void)
{
    return isViewShown(onMeasurementViewEvent) &&
           (measurements.app == MEASUREMENTS_APP_RADIATION);
}
#endif

static void onMeasurementViewEvent(ViewEvent event)
{
    MeasurementApp app = measurements.app;
    uint32_t firstView = measurementAppViews[app];
    uint32_t viewIndex = measurements.viewIndex[app];
    const MeasurementViewHandlers *view = &measurementViews[firstView + viewIndex];

    // Radiation is the home screen, with nothing to go back to: Select opens
    // the app list, and Back does what Select does in the other apps. With
    // fewer than 5 keys, Up goes through the views and Down does what Select does
    // in the other apps; Back does nothing with 2 and 3 keys, where it is a hold,
    // and turns the display off with 4 keys (see updateView()).
    if (app == MEASUREMENTS_APP_RADIATION)
    {
        if (event == EVENT_KEY_SELECT)
            event = EVENT_KEY_BACK;
#if !defined(KEYBOARD_5_KEYS)
        else if (event == EVENT_KEY_UP)
            event = EVENT_KEY_DOWN;
        else if (event == EVENT_KEY_DOWN)
            event = EVENT_KEY_SELECT;
        else if (event == EVENT_KEY_BACK)
            return;
#else
        else if (event == EVENT_KEY_BACK)
            event = EVENT_KEY_SELECT;
#endif
    }

    switch (event)
    {
    case EVENT_KEY_SELECT:
        view->onSelect();

        requestViewUpdate();

        break;

    case EVENT_KEY_BACK:
        measurements.soundIconActive = false;

        showAppsMenu();

        break;

    case EVENT_KEY_UP:
    case EVENT_KEY_DOWN:
        measurements.viewIndex[app] = getAdjacentMeasurementTab(viewIndex, measurementAppViews[app + 1] - firstView, event);

        requestViewUpdate();

        break;

    case EVENT_KEY_RESET:
        triggerVibration();

        view->onReset();

        requestViewUpdate();

        break;

    case EVENT_KEY_TOGGLEPULSESOUND:
#if defined(EMFMETER)
        // Only in the home screen
        if (app != MEASUREMENTS_APP_RADIATION)
            break;
#endif

        measurements.soundIconActive = true;

        settings.pulseSound = !settings.pulseSound;

#if defined(PULSESOUND_ENABLE)
        updatePulseSoundEnable();
#endif

        triggerVibration();

        break;

#if defined(VOICE)
    case EVENT_KEY_PLAY:
        if (view->onPlay)
            view->onPlay();

        break;
#endif

    case EVENT_DRAW:
        view->onDraw();

        break;

    default:
        break;
    }
}

// Alert indication menu

static const MenuToggle alertIndicationMenuOptions[] = {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    {STRING_SOUND, SETTING_OFFSET(alertSound)},
#endif
#if defined(VOICE)
    {STRING_VOICE, SETTING_OFFSET(alertVoice)},
#endif
#if defined(VIBRATOR)
    {STRING_VIBRATION, SETTING_OFFSET(alertVibration)},
#endif
#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
    {STRING_PULSE_LED, SETTING_OFFSET(alertPulseLED)},
#endif
    {STRING_DISPLAY_FLASH, SETTING_OFFSET(alertDisplayFlash)},
};

#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
static void onAlertIndicationMenuSelect(menu_size_t index)
{
    updateLED();
}
#endif

static MenuState alertIndicationMenuState;

static const Menu alertIndicationMenu = {
    .title = STRING_INDICATION,
    .state = &alertIndicationMenuState,
    MENU_TOGGLES(alertIndicationMenuOptions),
#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
    .onSelect = onAlertIndicationMenuSelect,
#endif
    .parent = &alertsMenu,
};

// Alerts menu

static const Menu *const alertsMenuOptions[] = {
    &alertIndicationMenu,
    &rateWarningMenu,
    &rateAlarmMenu,
    &doseWarningMenu,
    &doseAlarmMenu,
#if defined(EMFMETER)
    &electricFieldAlarmMenu,
    &magneticFieldAlarmMenu,
#endif
};

static MenuState alertsMenuState;

const Menu alertsMenu = {
    .title = STRING_ALERTS,
    .state = &alertsMenuState,
    MENU_SUBMENUS(alertsMenuOptions),
    .parent = &settingsMenu,
};

// Measurements menu

static const Menu *const measurementsMenuOptions[] = {
    &sourceCompensationMenu,
    &doseUnitsMenu,
    &secondaryDoseUnitsMenu,
#if defined(EMFMETER)
    &magneticFieldUnitsMenu,
#endif
    &instantaneousMenu,
    &averageMenu,
};

static MenuState measurementsMenuState;

const Menu measurementsMenu = {
    .title = STRING_MEASUREMENTS,
    .state = &measurementsMenuState,
    MENU_SUBMENUS(measurementsMenuOptions),
    .parent = &settingsMenu,
};
