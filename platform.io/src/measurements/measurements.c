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

#include "../measurements/average.h"
#include "../measurements/cumulative.h"
#include "../measurements/electricfield.h"
#include "../measurements/instantaneous.h"
#include "../measurements/intervals.h"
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

static const Menu alertsMenu;
static const Menu alertIndicationMenu;

static const Menu measurementsMenu;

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
    MEASUREMENT_VIEW(drawCumulativeDoseView, advanceCumulativeDoseTab, showCumulativeDoseClearAlertView, playVoiceCumulativeDose),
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

    selectMenuItem(&alertsMenu, 0);
    selectMenuItem(&alertIndicationMenu, 0);

    selectMenuItem(&measurementsMenu, 0);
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

    setTubeHVEnabled(value);
#if defined(APP_INTERVALS)
    startIntervals();
#endif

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

void onMeasurementAppEvent(ViewEvent event)
{
    switch (event)
    {
    case EVENT_KEY_BACK:
        measurements.soundIconActive = false;

        showAppsMenu();

        break;

    case EVENT_KEY_TOGGLEPULSESOUND:
        measurements.soundIconActive = true;

        settings.pulseSound = !settings.pulseSound;

#if defined(PULSESOUND_ENABLE)
        updatePulseSoundEnable();
#endif

        triggerVibration();

        break;

    default:
        break;
    }
}

static void onMeasurementViewEvent(ViewEvent event)
{
    MeasurementApp app = measurements.app;
    uint32_t firstView = measurementAppViews[app];
    uint32_t viewIndex = measurements.viewIndex[app];
    const MeasurementViewHandlers *view = &measurementViews[firstView + viewIndex];

    // Radiation is the home screen, with nothing to go back to: Select opens
    // the app list, and Back does what Select does in the other apps
    if (app == MEASUREMENTS_APP_RADIATION)
    {
        if (event == EVENT_KEY_SELECT)
            event = EVENT_KEY_BACK;
        else if (event == EVENT_KEY_BACK)
            event = EVENT_KEY_SELECT;
    }

    switch (event)
    {
    case EVENT_KEY_SELECT:
        view->onSelect();

        requestViewUpdate();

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
        onMeasurementAppEvent(event);

        break;
    }
}

// Alert indication menu

enum
{
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    ALERTINDICATION_MENU_SOUND,
#endif
#if defined(VOICE)
    ALERTINDICATION_MENU_VOICE,
#endif
#if defined(VIBRATOR)
    ALERTINDICATION_MENU_VIBRATION,
#endif
#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
    ALERTINDICATION_MENU_PULSELED,
#endif
    ALERTINDICATION_MENU_DISPLAYFLASH,
};

static cstring alertIndicationMenuOptions[] = {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    STRING_SOUND,
#endif
#if defined(VOICE)
    STRING_VOICE,
#endif
#if defined(VIBRATOR)
    STRING_VIBRATION,
#endif
#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
    STRING_PULSE_LED,
#endif
    STRING_DISPLAY_FLASH,
};

static const char *onAlertIndicationMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    switch (index)
    {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    case ALERTINDICATION_MENU_SOUND:
        *menuStyle = settings.alertSound;

        break;
#endif

#if defined(VOICE)
    case ALERTINDICATION_MENU_VOICE:
        *menuStyle = settings.alertVoice;

        break;
#endif

#if defined(VIBRATOR)
    case ALERTINDICATION_MENU_VIBRATION:
        *menuStyle = settings.alertVibration;

        break;
#endif

#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
    case ALERTINDICATION_MENU_PULSELED:
        *menuStyle = settings.alertPulseLED;

        break;
#endif

    case ALERTINDICATION_MENU_DISPLAYFLASH:
        *menuStyle = settings.alertDisplayFlash;

        break;
    }

    return getString(alertIndicationMenuOptions[index]);
}

static void onAlertIndicationMenuSelect(menu_size_t index)
{
    switch (index)
    {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    case ALERTINDICATION_MENU_SOUND:
        settings.alertSound = !settings.alertSound;

        break;
#endif

#if defined(VOICE)
    case ALERTINDICATION_MENU_VOICE:
        settings.alertVoice = !settings.alertVoice;

        break;
#endif

#if defined(VIBRATOR)
    case ALERTINDICATION_MENU_VIBRATION:
        settings.alertVibration = !settings.alertVibration;

        break;
#endif

#if defined(PULSE_LED) || defined(ALERT_LED) || defined(PULSE_LED_EN) || defined(ALERT_LED_EN)
    case ALERTINDICATION_MENU_PULSELED:
        settings.alertPulseLED = !settings.alertPulseLED;

        updateLED();

        break;
#endif

    case ALERTINDICATION_MENU_DISPLAYFLASH:
        settings.alertDisplayFlash = !settings.alertDisplayFlash;

        break;
    }
}

static MenuState alertIndicationMenuState;

static const Menu alertIndicationMenu = {
    STRING_INDICATION,
    &alertIndicationMenuState,
    ARRAY_SIZE(alertIndicationMenuOptions),
    onAlertIndicationMenuGetOption,
    onAlertIndicationMenuSelect,
    showAlertsMenu,
};

// Alerts menu

static const MenuOption alertsMenuOptions[] = {
    {STRING_INDICATION, &alertIndicationMenu},
    {STRING_RATE_WARNING, &rateWarningMenu},
    {STRING_RATE_ALARM, &rateAlarmMenu},
    {STRING_DOSE_WARNING, &doseWarningMenu},
    {STRING_DOSE_ALARM, &doseAlarmMenu},
#if defined(EMFMETER)
    {STRING_ELECTRIC_FIELD_ALARM, &electricFieldAlarmMenu},
    {STRING_MAGNETIC_FIELD_ALARM, &magneticFieldAlarmMenu},
#endif
};

static const char *onAlertsMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = MENUSTYLE_SUBMENU;

    return getString(alertsMenuOptions[index].title);
}

static void onAlertsMenuSelect(menu_size_t index)
{
    showMenu(alertsMenuOptions[index].menu);
}

static MenuState alertsMenuState;

static const Menu alertsMenu = {
    STRING_ALERTS,
    &alertsMenuState,
    ARRAY_SIZE(alertsMenuOptions),
    onAlertsMenuGetOption,
    onAlertsMenuSelect,
    showSettingsMenu,
};

void showAlertsMenu(void)
{
    showMenu(&alertsMenu);
}

// Measurements menu

static const MenuOption measurementsMenuOptions[] = {
    {STRING_SOURCE_COMPENSATION, &sourceCompensationMenu},
    {STRING_DOSE_UNITS, &doseUnitsMenu},
    {STRING_SECONDARY_DOSE_UNITS, &secondaryDoseUnitsMenu},
#if defined(EMFMETER)
    {STRING_MAGNETIC_FIELD_UNITS, &magneticFieldUnitsMenu},
#endif
    {STRING_INSTANTANEOUS, &instantaneousMenu},
    {STRING_AVERAGE, &averageMenu},
};

static const char *onMeasurementsMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = MENUSTYLE_SUBMENU;

    return getString(measurementsMenuOptions[index].title);
}

static void onMeasurementsMenuSelect(menu_size_t index)
{
    showMenu(measurementsMenuOptions[index].menu);
}

static MenuState measurementsMenuState;

static const Menu measurementsMenu = {
    STRING_MEASUREMENTS,
    &measurementsMenuState,
    ARRAY_SIZE(measurementsMenuOptions),
    onMeasurementsMenuGetOption,
    onMeasurementsMenuSelect,
    showSettingsMenu,
};

void showMeasurementsMenu(void)
{
    showMenu(&measurementsMenu);
}
