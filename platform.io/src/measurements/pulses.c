/*
 * Rad Pro
 * Pulses
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../apps/intervals.h"
#include "../measurements/average.h"
#include "../measurements/cumulative.h"
#include "../measurements/history.h"
#include "../measurements/instantaneous.h"
#include "../peripherals/led.h"
#include "../peripherals/pulsesoundenable.h"
#include "../peripherals/tube.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/settings.h"
#include "../ui/measurements.h"
#include "../ui/system.h"

#define PULSE_INDICATION_SENSITIVITY_MAX 600.0F
#define PULSE_INDICATION_FACTOR_UNIT 0x10000
#define PULSE_INDICATION_FACTOR_MASK (PULSE_INDICATION_FACTOR_UNIT - 1)


static const char *onRateAlertMenuGetOption(menu_size_t index, MenuStyle *menuStyle);

const float rateAlerts[] = {
    0,
    0.5E-6F,
    1E-6F,
    2E-6F,
    5E-6F,
    10E-6F,
    20E-6F,
    50E-6F,
    100E-6F,
    200E-6F,
    500E-6F,
    1E-3F,
    2E-3F,
    5E-3F,
    10E-3F,
    20E-3F,
};

const float doseAlerts[] = {
    0,
    2E-6F,
    5E-6F,
    10E-6F,
    20E-6F,
    50E-6F,
    100E-6F,
    200E-6F,
    500E-6F,
    1E-3F,
    2E-3F,
    5E-3F,
    10E-3F,
    20E-3F,
    50E-3F,
    100E-3F,
};

const int8_t doseUnitsMinMetricPrefix[] = {-2, -2, -2, 0, 0, 0};

const int8_t doseUnitsBarMinExponent[] = {-8, -6, -6, 0, -2, -1};

PulseUnits pulseUnits[] = {
    {{STRING_SVH, (60 * 1E-6F)},
     {STRING_SV, (60 * 1E-6F / 3600)}},
    {{STRING_REMH, (60 * 1E-4F)},
     {STRING_REM, (60 * 1E-4F / 3600)}},
    {{STRING_RH, (60 * 1E-4F)},
     {STRING_R, (60 * 1E-4F / 3600)}},
    {{STRING_CPM, 60},
     {STRING_EMPTY, 1}},
    {{STRING_CPS, 1},
     {STRING_EMPTY, 1}},
    {{STRING_BG, (60 * 1E-6F / 0.1E-6F)},
     {STRING_BGD, (60 * 1E-6F / 3600 / 2.4E-6F)}},
};

static const Unit *getPulseUnit(uint32_t doseUnits, bool isDose)
{
    PulseUnits *units = &pulseUnits[doseUnits];

    return isDose ? &units->dose : &units->rate;
}

void drawPulseMeasurementValue(const char *title, float value, bool isDose, float confidence, MeasurementStyle style)
{
    drawMeasurementValueWithUnit(title, value, getPulseUnit(settings.doseUnits, isDose), doseUnitsMinMetricPrefix[settings.doseUnits], confidence, style);
}

void drawPulseMeasurementInfo(const char *keyString, float value, uint32_t doseUnits, bool isDose, MeasurementStyle style)
{
    drawMeasurementInfoValue(keyString, value, getPulseUnit(doseUnits, isDose), doseUnitsMinMetricPrefix[doseUnits], style);
}

static struct
{
    // onPulseTick
    uint32_t previousTubePulseCount;

    Dose tubeDose;

    uint32_t indicationFactor;
    uint32_t indicationRemainder;

    bool rateOverThreshold;

    // onPulsesHeartbeat
    uint32_t heartbeatPulseCount;

    // updatePulses
    uint32_t previousHeartbeatPulseCount;
    uint32_t lossOfCountTimer;
    bool previousTubeShorted;
    AlertLevel faultAlertLevel;
    bool faultAlertTriggered;

    float deadTimeCompensationRemainder;

    // Selected menu
    menu_size_t alertsMenuIndex;
} pulses;

void resetPulses(void)
{
    syncTick();

    Dose tubeDose = pulses.tubeDose;
    memset(&pulses, 0, sizeof(pulses));
    uint32_t pulseCount = tubePulseCount;
    pulses.previousTubePulseCount = pulseCount;
    pulses.heartbeatPulseCount = pulseCount;
    pulses.previousHeartbeatPulseCount = pulseCount;
    pulses.tubeDose = tubeDose;

    updateDoseUnits();

    resetInstantaneousRate();
    resetAverageRate();
    resetCumulativeDose();
    resetHistory();
#if defined(APP_INTERVALS)
    resetIntervals();
#endif
}

void updateDoseUnits(void)
{
    float sensitivity = getTubeSensitivity();

    pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale = (60.0F * 1E-6F) / sensitivity;
    pulseUnits[DOSE_UNITS_SIEVERTS].dose.scale = (60.0F * 1E-6F / 3600.0F) / sensitivity;
    pulseUnits[DOSE_UNITS_REM].rate.scale = (60.0F * 1E-4F) / sensitivity;
    pulseUnits[DOSE_UNITS_REM].dose.scale = (60.0F * 1E-4F / 3600.0F) / sensitivity;
    // 1 R = 0.01 Sv, as on Soviet-era dosimeters (1 µSv/h = 100 µR/h)
    pulseUnits[DOSE_UNITS_ROENTGEN].rate.scale = pulseUnits[DOSE_UNITS_REM].rate.scale;
    pulseUnits[DOSE_UNITS_ROENTGEN].dose.scale = pulseUnits[DOSE_UNITS_REM].dose.scale;
    // 1 BG = 0.10 µSv/h, 1 BGd = 2.4 µSv (one day at 1 BG)
    pulseUnits[DOSE_UNITS_BACKGROUND].rate.scale = (60.0F * 1E-6F / 0.1E-6F) / sensitivity;
    pulseUnits[DOSE_UNITS_BACKGROUND].dose.scale = (60.0F * 1E-6F / 3600.0F / 2.4E-6F) / sensitivity;

    if (sensitivity < PULSE_INDICATION_SENSITIVITY_MAX)
        pulses.indicationFactor = PULSE_INDICATION_FACTOR_UNIT;
    else
        pulses.indicationFactor = (PULSE_INDICATION_FACTOR_UNIT * PULSE_INDICATION_SENSITIVITY_MAX) / sensitivity;
}

void calculateRate(Rate *rate, uint32_t pulseCount, uint32_t time)
{
    float value = 0;
    float confidence = 0;
    if (pulseCount)
    {
        value = (float)pulseCount / time;
        confidence = getConfidenceInterval(pulseCount);
    }
    rate->value = value;
    rate->confidence = confidence;
}

NOINLINE float getDeadTimeCompensationFactor(float rate)
{
    // Non-paralyzable model, capped at 10 (1 when compensation is off)
    float denominator = 1.0F - rate * getTubeDeadTimeCompensation();
    if (denominator < 0.1F)
        denominator = 0.1F;

    return 1.0F / denominator;
}

float getRateFactor(void)
{
    return pulseUnits[settings.doseUnits].rate.scale;
}

float getDoseFactor(void)
{
    return pulseUnits[settings.doseUnits].dose.scale;
}

void updatePulseThresholdExceeded(void)
{
    float rateSievertsPerHour = pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale * getInstantaneousRate();

    pulses.rateOverThreshold = settings.pulseThreshold ? rateSievertsPerHour >= rateAlerts[settings.pulseThreshold] : true;
}

bool isPulseThresholdExceeded(void)
{
    return pulses.rateOverThreshold;
}

void onPulseTick(void)
{
    // Measurement
#if defined(SIMULATOR)
    onTubeTick();
#endif

    uint32_t currentPulseCount = tubePulseCount;
    uint32_t pulseCount = currentPulseCount - pulses.previousTubePulseCount;
    pulses.previousTubePulseCount = currentPulseCount;

    // Tube dose
    pulses.tubeDose.pulseCount += pulseCount;

    // Pulse indication
    if (pulseCount && isMeasurementsEnabled())
    {
        pulses.indicationRemainder += pulseCount * pulses.indicationFactor;
        if (pulses.indicationRemainder >= PULSE_INDICATION_FACTOR_UNIT)
        {
            pulses.indicationRemainder &= PULSE_INDICATION_FACTOR_MASK;

            if (pulses.rateOverThreshold)
                indicatePulse();
        }
    }
}

void onPulsesHeartbeat(void)
{
    if (!isMeasurementsEnabled())
        return;

    // Tube dose
    pulses.tubeDose.time += 1;

    // Pulse count snapshot (the main thread derives each second's count)
    pulses.heartbeatPulseCount = pulses.previousTubePulseCount;
}

void updatePulses(void)
{
    // Pulses in the last second (a missed heartbeat adds its pulses here)
    uint32_t heartbeatPulseCount = pulses.heartbeatPulseCount;
    uint32_t pulseCount = heartbeatPulseCount - pulses.previousHeartbeatPulseCount;
    pulses.previousHeartbeatPulseCount = heartbeatPulseCount;

    // Fault alert
    AlertLevel faultAlertLevel = ALERTLEVEL_NONE;
    if (pulseCount)
        pulses.lossOfCountTimer = 0;
    else
        pulses.lossOfCountTimer++;
    if (pulses.lossOfCountTimer >= getLossOfCountTime())
        faultAlertLevel = ALERTLEVEL_ALARM;

    bool tubeShorted = (!pulseCount && readTubeDet());
    if (pulses.previousTubeShorted && tubeShorted)
        faultAlertLevel = ALERTLEVEL_ALARM;
    pulses.previousTubeShorted = tubeShorted;

    pulses.faultAlertTriggered = (faultAlertLevel > pulses.faultAlertLevel);
    pulses.faultAlertLevel = faultAlertLevel;
    if (pulses.faultAlertTriggered)
        setAlertPending(true);

    // Instantaneous rate
    updateInstantaneousRate(pulseCount);

    // Dead-time compensation from this second's own pulse count (exact in
    // every averaging mode; see tests/measurement-sim). When compensation is
    // off, the factor is exactly 1 and the count passes through unchanged.
    pulses.deadTimeCompensationRemainder += getDeadTimeCompensationFactor(pulseCount) * pulseCount;
    pulseCount = (uint32_t)pulses.deadTimeCompensationRemainder;
    pulses.deadTimeCompensationRemainder -= pulseCount;

    // Average rate, cumulative dose, history
    updateAverageRate(pulseCount);
    updateCumulativeDose(pulseCount);
    updateHistory();
}

Dose *getTubeDose(void)
{
    return &pulses.tubeDose;
}

void setTubeTime(uint32_t value)
{
    syncTick();

    pulses.tubeDose.time = value;
}

uint32_t getTubeTime(void)
{
    return pulses.tubeDose.time;
}

void setTubePulseCount(uint32_t value)
{
    syncTick();

    pulses.tubeDose.pulseCount = value;
}

uint32_t getTubePulseCount(void)
{
    return pulses.tubeDose.pulseCount;
}

// Fewer than the tube pulses with a high sensitivity, like the pulse indication
uint32_t getIndicatedPulseCount(void)
{
    return ((uint64_t)pulses.tubeDose.pulseCount * pulses.indicationFactor) / PULSE_INDICATION_FACTOR_UNIT;
}

float getTubeDeadTime(void)
{
    float value = tubeDeadTime * (1.0F / PULSE_MEASUREMENT_FREQUENCY);

    return value;
}

AlertLevel getTubeFaultAlertLevel(void)
{
    return pulses.faultAlertLevel;
}

bool isTubeFaultAlertTriggered(void)
{
    return pulses.faultAlertTriggered;
}

// Pulses indication menu

static const MenuToggle pulsesIndicationMenuOptions[] = {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    {STRING_SOUND, SETTING_OFFSET(pulseSound)},
#endif
#if defined(VIBRATOR)
    {STRING_VIBRATION, SETTING_OFFSET(pulseVibration)},
#endif
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    {STRING_PULSE_LED, SETTING_OFFSET(pulseLED)},
#endif
    {STRING_DISPLAY_FLASH, SETTING_OFFSET(pulseDisplayFlash)},
};

// Also for the threshold menu
static void onPulsesSubmenuSelect(menu_size_t index)
{
    updatePulseThresholdExceeded();
#if defined(PULSESOUND_ENABLE)
    updatePulseSoundEnable();
#endif
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    updateLED();
#endif
}

static MenuState pulsesIndicationMenuState;

static const Menu pulsesIndicationMenu = {
    .title = STRING_INDICATION,
    .state = &pulsesIndicationMenuState,
    MENU_TOGGLES(pulsesIndicationMenuOptions),
    .onSelect = onPulsesSubmenuSelect,
    .parent = &pulsesMenu,
};

// Pulses threshold menu

static MenuState pulsesThresholdMenuState;

static const Menu pulsesThresholdMenu = {
    .title = STRING_THRESHOLD,
    .state = &pulsesThresholdMenuState,
    MENU_CUSTOM(onRateAlertMenuGetOption, ARRAY_SIZE(rateAlerts)),
    MENU_SETTING(pulseThreshold),
    .onSelect = onPulsesSubmenuSelect,
    .parent = &pulsesMenu,
};

// Pulses menu

static const Menu *const pulsesMenuOptions[] = {
    &pulsesIndicationMenu,
    &pulsesThresholdMenu,
};

static MenuState pulsesMenuState;

const Menu pulsesMenu = {
    .title = STRING_PULSES,
    .state = &pulsesMenuState,
    MENU_SUBMENUS(pulsesMenuOptions),
    .parent = &settingsMenu,
};

// Alerts

static const char *buildPulseAlertMenuOption(menu_size_t index, const float *alerts, bool isDose)
{
    // Alerts are stored in Sv/h and Sv
    float value = alerts[index] / getPulseUnit(DOSE_UNITS_SIEVERTS, isDose)->scale;

    return buildAlertMenuOption(index, value, getPulseUnit(settings.doseUnits, isDose), doseUnitsMinMetricPrefix[settings.doseUnits]);
}

static const char *onRateAlertMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    return buildPulseAlertMenuOption(index, rateAlerts, false);
}

static const char *onDoseAlertMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    return buildPulseAlertMenuOption(index, doseAlerts, true);
}

// Rate warning menu

static MenuState rateWarningMenuState;

const Menu rateWarningMenu = {
    .title = STRING_RATE_WARNING,
    .state = &rateWarningMenuState,
    MENU_CUSTOM(onRateAlertMenuGetOption, ARRAY_SIZE(rateAlerts)),
    MENU_SETTING(rateWarning),
    .parent = &alertsMenu,
};

// Rate alarm menu

static MenuState rateAlarmMenuState;

const Menu rateAlarmMenu = {
    .title = STRING_RATE_ALARM,
    .state = &rateAlarmMenuState,
    MENU_CUSTOM(onRateAlertMenuGetOption, ARRAY_SIZE(rateAlerts)),
    MENU_SETTING(rateAlarm),
    .parent = &alertsMenu,
};

// Dose warning menu

static MenuState doseWarningMenuState;

const Menu doseWarningMenu = {
    .title = STRING_DOSE_WARNING,
    .state = &doseWarningMenuState,
    MENU_CUSTOM(onDoseAlertMenuGetOption, ARRAY_SIZE(doseAlerts)),
    MENU_SETTING(doseWarning),
    .parent = &alertsMenu,
};

// Dose alarm menu

static MenuState doseAlarmMenuState;

const Menu doseAlarmMenu = {
    .title = STRING_DOSE_ALARM,
    .state = &doseAlarmMenuState,
    MENU_CUSTOM(onDoseAlertMenuGetOption, ARRAY_SIZE(doseAlerts)),
    MENU_SETTING(doseAlarm),
    .parent = &alertsMenu,
};

// Dose units menu

static cstring doseUnitsMenuOptions[] = {
    STRING_SIEVERT,
    STRING_REM,
    STRING_ROENTGEN,
    STRING_CPM,
    STRING_CPS,
    STRING_BACKGROUND_RADIATION,
};

static MenuState doseUnitsMenuState;

const Menu doseUnitsMenu = {
    .title = STRING_DOSE_UNITS,
    .state = &doseUnitsMenuState,
    MENU_STRINGS(doseUnitsMenuOptions),
    MENU_SETTING(doseUnits),
    .parent = &measurementsMenu,
};

// Secondary dose units menu

static MenuState secondaryUnitsMenuState;

const Menu secondaryDoseUnitsMenu = {
    .title = STRING_SECONDARY_DOSE_UNITS,
    .state = &secondaryUnitsMenuState,
    MENU_STRINGS(doseUnitsMenuOptions),
    MENU_SETTING(secondaryDoseUnits),
    .parent = &measurementsMenu,
};
