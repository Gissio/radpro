/*
 * Rad Pro
 * Pulses
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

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
#if defined(RADPRO_RAW_COUNTER)
#define RAW_PULSE_SAMPLES 64
#define RAW_PULSE_SAMPLE_MASK (RAW_PULSE_SAMPLES - 1)
#endif

static const Menu pulsesMenu;
static const Menu pulsesIndicationMenu;
#if !defined(RADPRO_RAW_COUNTER)
static const Menu pulsesThresholdMenu;
#endif

static const char *buildRateAlertMenuOption(menu_size_t index);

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

const int8_t doseUnitsMinMetricPrefix[] = {-2, -2, 0, 0};

const int8_t doseUnitsBarMinExponent[] = {-8, -6, 0, -2};

PulseUnits pulseUnits[] = {
    {{STRING_SVH, (60 * 1E-6F)},
     {STRING_SV, (60 * 1E-6F / 3600)}},
    {{STRING_REMH, (60 * 1E-4F)},
     {STRING_REM, (60 * 1E-4F / 3600)}},
    {{STRING_CPM, 60},
     {STRING_EMPTY, 1}},
    {{STRING_CPS, 1},
     {STRING_EMPTY, 1}},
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
#if defined(RADPRO_RAW_COUNTER)
    volatile uint32_t rawSamples[RAW_PULSE_SAMPLES];
    volatile uint32_t sampledTime;
    volatile uint32_t sampleTick;
    Dose reportedDose;
    uint32_t averageSkipSeconds;
    uint32_t rawWindowSeconds;
#else
    uint32_t heartbeatPulseCount;

    // updatePulses
    uint32_t previousHeartbeatPulseCount;
    uint32_t lossOfCountTimer;
#endif
    bool previousTubeShorted;
    AlertLevel faultAlertLevel;
    bool faultAlertTriggered;

#if !defined(RADPRO_RAW_COUNTER)
    float deadTimeCompensationRemainder;
#endif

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
    pulses.tubeDose = tubeDose;
#if defined(RADPRO_RAW_COUNTER)
    pulses.rawSamples[0] = tubeDose.pulseCount;
    pulses.reportedDose.pulseCount = tubeDose.pulseCount;
#else
    pulses.heartbeatPulseCount = pulseCount;
    pulses.previousHeartbeatPulseCount = pulseCount;
#endif

    updateDoseUnits();

    resetInstantaneousRate();
    resetAverageRate();
    resetCumulativeDose();
    resetHistory();

    selectMenuItem(&pulsesMenu, 0);
    selectMenuItem(&pulsesIndicationMenu, 0);
#if defined(RADPRO_RAW_COUNTER)
    selectMenuItem(&doseUnitsMenu, settings.doseUnits - DOSE_UNITS_CPM);
#else
    selectMenuItem(&pulsesThresholdMenu, settings.pulseThreshold);

    selectMenuItem(&rateWarningMenu, settings.rateWarning);
    selectMenuItem(&doseWarningMenu, settings.doseWarning);
    selectMenuItem(&rateAlarmMenu, settings.rateAlarm);
    selectMenuItem(&doseAlarmMenu, settings.doseAlarm);

    selectMenuItem(&doseUnitsMenu, settings.doseUnits);
    selectMenuItem(&secondaryDoseUnitsMenu, settings.secondaryDoseUnits);
#endif
}

void updateDoseUnits(void)
{
#if defined(RADPRO_RAW_COUNTER)
    pulses.indicationFactor = PULSE_INDICATION_FACTOR_UNIT;
    pulses.rateOverThreshold = true;
#else
    float sensitivity = getTubeSensitivity();

    pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale = (60.0F * 1E-6F) / sensitivity;
    pulseUnits[DOSE_UNITS_SIEVERTS].dose.scale = (60.0F * 1E-6F / 3600.0F) / sensitivity;
    pulseUnits[DOSE_UNITS_REM].rate.scale = (60.0F * 1E-4F) / sensitivity;
    pulseUnits[DOSE_UNITS_REM].dose.scale = (60.0F * 1E-4F / 3600.0F) / sensitivity;

    if (sensitivity < PULSE_INDICATION_SENSITIVITY_MAX)
        pulses.indicationFactor = PULSE_INDICATION_FACTOR_UNIT;
    else
        pulses.indicationFactor = (PULSE_INDICATION_FACTOR_UNIT * PULSE_INDICATION_SENSITIVITY_MAX) / sensitivity;
#endif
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
#if !defined(RADPRO_RAW_COUNTER)
    float rateSievertsPerHour = pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale * getInstantaneousRate();

    pulses.rateOverThreshold = settings.pulseThreshold ? rateSievertsPerHour >= rateAlerts[settings.pulseThreshold] : true;
#endif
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

#if defined(RADPRO_RAW_COUNTER)
    if (!isMeasurementsEnabled())
        return;

#endif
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
#if defined(RADPRO_RAW_COUNTER)
    pulses.sampleTick = currentTick;
#endif
    if (!isMeasurementsEnabled())
        return;

    // Tube dose
    pulses.tubeDose.time += 1;

#if defined(RADPRO_RAW_COUNTER)
    uint32_t time = pulses.sampledTime + 1;
    pulses.rawSamples[time & RAW_PULSE_SAMPLE_MASK] = pulses.tubeDose.pulseCount;
    pulses.sampledTime = time;
#else
    // Pulse count snapshot (the main thread derives each second's count)
    pulses.heartbeatPulseCount = pulses.previousTubePulseCount;
#endif
}

#if defined(RADPRO_RAW_COUNTER)
void resetRawAverageWindow(void)
{
    uint32_t time;
    bool betweenSamples;
    do
    {
        time = pulses.sampledTime;
        uint32_t sampleTick = pulses.sampleTick;
        betweenSamples = isMeasurementsEnabled() && currentTick != sampleTick;
    } while (time != pulses.sampledTime);

    // A new acquisition starts at the first complete sample boundary.
    pulses.averageSkipSeconds = addClamped(time - pulses.reportedDose.time, betweenSamples);
}

static bool readRawPulseSample(uint32_t time, uint32_t *pulseCount)
{
    *pulseCount = pulses.rawSamples[time & RAW_PULSE_SAMPLE_MASK];
    return pulses.sampledTime - time < RAW_PULSE_SAMPLES;
}

static void updateRawPulseIntervals(Dose before, Dose after)
{
    while (before.time != after.time)
    {
        uint32_t elapsed = after.time - before.time;
        uint32_t seconds = elapsed < RAW_PULSE_SAMPLES ? 1 : elapsed - RAW_PULSE_SAMPLE_MASK;
        uint32_t nextCount;
        if (!readRawPulseSample(before.time + seconds, &nextCount))
        {
            seconds = elapsed;
            nextCount = after.pulseCount;
        }

        // shortcut: older samples retain exact totals, with a gap in the chart when per-second timing has expired.
        PulsePeriod period = {.seconds = seconds, .pulseCount = nextCount - before.pulseCount};
        if (pulses.averageSkipSeconds)
            pulses.averageSkipSeconds -= MIN(pulses.averageSkipSeconds, seconds);
        else
            updateAverageRate(&period);
        updateRawHistory(&period);
        before.time += seconds;
        before.pulseCount = nextCount;
    }
}

static void updateRawInstantaneousRate(Dose latest, PulsePeriod period)
{
    pulses.rawWindowSeconds = MIN(RAW_PULSE_SAMPLE_MASK, addClamped(pulses.rawWindowSeconds, period.seconds));
    uint32_t seconds = MIN(pulses.rawWindowSeconds, getRawInstantaneousWindow());
    uint32_t previousCount;
    if (readRawPulseSample(latest.time - seconds, &previousCount))
    {
        period.seconds = seconds;
        period.pulseCount = latest.pulseCount - previousCount;
    }
    updateInstantaneousRate(&period);
}
#endif

void updatePulses(void)
{
#if defined(RADPRO_RAW_COUNTER)
    // Keep all counts even when the main loop skips a heartbeat.
    Dose sample;
    do
    {
        sample.time = pulses.sampledTime;
        sample.pulseCount = pulses.rawSamples[sample.time & RAW_PULSE_SAMPLE_MASK];
    } while (sample.time != pulses.sampledTime);

    PulsePeriod period = {
        .seconds = sample.time - pulses.reportedDose.time,
        .pulseCount = sample.pulseCount - pulses.reportedDose.pulseCount,
    };
    if (!period.seconds)
        return;
    uint32_t pulseCount = period.pulseCount;
#else
    // Pulses in the last second (a missed heartbeat adds its pulses here)
    uint32_t heartbeatPulseCount = pulses.heartbeatPulseCount;
    uint32_t pulseCount = heartbeatPulseCount - pulses.previousHeartbeatPulseCount;
    pulses.previousHeartbeatPulseCount = heartbeatPulseCount;
#endif

    // Fault alert
    AlertLevel faultAlertLevel = ALERTLEVEL_NONE;
#if !defined(RADPRO_RAW_COUNTER)
    if (pulseCount)
        pulses.lossOfCountTimer = 0;
    else
        pulses.lossOfCountTimer++;
    if (pulses.lossOfCountTimer >= getLossOfCountTime())
        faultAlertLevel = ALERTLEVEL_ALARM;
#endif

    bool tubeShorted = (!pulseCount && readTubeDet());
    if (pulses.previousTubeShorted && tubeShorted)
        faultAlertLevel = ALERTLEVEL_ALARM;
    pulses.previousTubeShorted = tubeShorted;

    pulses.faultAlertTriggered = (faultAlertLevel > pulses.faultAlertLevel);
    pulses.faultAlertLevel = faultAlertLevel;
    if (pulses.faultAlertTriggered)
        setAlertPending(true);

    // Instantaneous rate
#if defined(RADPRO_RAW_COUNTER)
    updateRawInstantaneousRate(sample, period);
    updateRawPulseIntervals(pulses.reportedDose, sample);
    pulses.reportedDose = sample;
    updateCumulativeDose(&period);
#else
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
#endif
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

enum
{
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    PULSEINDICATION_MENU_SOUND,
#endif
#if defined(VIBRATOR)
    PULSEINDICATION_MENU_VIBRATION,
#endif
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    PULSEINDICATION_MENU_PULSE_LED,
#endif
    PULSEINDICATION_MENU_DISPLAY_FLASH,
};

static cstring pulsesIndicationMenuOptions[] = {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    STRING_SOUND,
#endif
#if defined(VIBRATOR)
    STRING_VIBRATION,
#endif
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    STRING_PULSE_LED,
#endif
    STRING_DISPLAY_FLASH,
};

static const char *onPulsesIndicationMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    switch (index)
    {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    case PULSEINDICATION_MENU_SOUND:
        *menuStyle = settings.pulseSound;

        break;
#endif

#if defined(VIBRATOR)
    case PULSEINDICATION_MENU_VIBRATION:
        *menuStyle = settings.pulseVibration;

        break;
#endif

#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    case PULSEINDICATION_MENU_PULSE_LED:
        *menuStyle = settings.pulseLED;

        break;
#endif

    case PULSEINDICATION_MENU_DISPLAY_FLASH:
        *menuStyle = settings.pulseDisplayFlash;

        break;
    }

    return getString(pulsesIndicationMenuOptions[index]);
}

static void onPulsesIndicationMenuSelect(menu_size_t index)
{
    switch (index)
    {
#if defined(BUZZER) || defined(PULSESOUND_ENABLE)
    case PULSEINDICATION_MENU_SOUND:
        settings.pulseSound = !settings.pulseSound;

#if defined(PULSESOUND_ENABLE)
        updatePulseSoundEnable();
#endif

        break;
#endif

#if defined(VIBRATOR)
    case PULSEINDICATION_MENU_VIBRATION:
        settings.pulseVibration = !settings.pulseVibration;

        break;
#endif

#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    case PULSEINDICATION_MENU_PULSE_LED:
        settings.pulseLED = !settings.pulseLED;

        updateLED();

        break;
#endif

    case PULSEINDICATION_MENU_DISPLAY_FLASH:
        settings.pulseDisplayFlash = !settings.pulseDisplayFlash;

        break;
    }
}

static MenuState pulsesIndicationMenuState;

static const Menu pulsesIndicationMenu = {
    STRING_INDICATION,
    &pulsesIndicationMenuState,
    ARRAY_SIZE(pulsesIndicationMenuOptions),
    onPulsesIndicationMenuGetOption,
    onPulsesIndicationMenuSelect,
    showPulsesMenu,
};

// Pulses threshold menu

#if !defined(RADPRO_RAW_COUNTER)
static const char *onPulsesThresholdMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.pulseThreshold);

    return buildRateAlertMenuOption(index);
}

static void onPulsesThresholdMenuSelect(menu_size_t index)
{
    settings.pulseThreshold = index;

    updatePulseThresholdExceeded();
#if defined(PULSESOUND_ENABLE)
    updatePulseSoundEnable();
#endif
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    updateLED();
#endif
}

static MenuState pulsesThresholdMenuState;

static const Menu pulsesThresholdMenu = {
    STRING_THRESHOLD,
    &pulsesThresholdMenuState,
    ARRAY_SIZE(rateAlerts),
    onPulsesThresholdMenuGetOption,
    onPulsesThresholdMenuSelect,
    showPulsesMenu,
};
#endif

// Pulses menu

static const MenuOption pulsesMenuOptions[] = {
    {STRING_INDICATION, &pulsesIndicationMenu},
#if !defined(RADPRO_RAW_COUNTER)
    {STRING_THRESHOLD, &pulsesThresholdMenu},
#endif
};

static const char *onPulsesMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = MENUSTYLE_SUBMENU;

    return getString(pulsesMenuOptions[index].title);
}

static void onPulsesMenuSelect(menu_size_t index)
{
    showMenu(pulsesMenuOptions[index].menu);
}

static MenuState pulsesMenuState;

static const Menu pulsesMenu = {
    STRING_PULSES,
    &pulsesMenuState,
    ARRAY_SIZE(pulsesMenuOptions),
    onPulsesMenuGetOption,
    onPulsesMenuSelect,
    showSettingsMenu,
};

void showPulsesMenu(void)
{
    showMenu(&pulsesMenu);
}

// Alerts

static const char *buildPulseAlertMenuOption(menu_size_t index, const float *alerts, bool isDose)
{
    // Alerts are stored in Sv/h and Sv
    float value = alerts[index] / getPulseUnit(DOSE_UNITS_SIEVERTS, isDose)->scale;

    return buildAlertMenuOption(index, value, getPulseUnit(settings.doseUnits, isDose), doseUnitsMinMetricPrefix[settings.doseUnits]);
}

static const char *buildRateAlertMenuOption(menu_size_t index)
{
    return buildPulseAlertMenuOption(index, rateAlerts, false);
}

static const char *buildDoseAlertMenuOption(menu_size_t index)
{
    return buildPulseAlertMenuOption(index, doseAlerts, true);
}

// Rate warning menu

static const char *onRateWarningMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.rateWarning);

    return buildRateAlertMenuOption(index);
}

static void onRateWarningMenuSelect(menu_size_t index)
{
    settings.rateWarning = index;
}

static MenuState rateWarningMenuState;

const Menu rateWarningMenu = {
    STRING_RATE_WARNING,
    &rateWarningMenuState,
    ARRAY_SIZE(rateAlerts),
    onRateWarningMenuGetOption,
    onRateWarningMenuSelect,
    showAlertsMenu,
};

// Rate alarm menu

static const char *onRateAlarmMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.rateAlarm);

    return buildRateAlertMenuOption(index);
}

static void onRateAlarmMenuSelect(menu_size_t index)
{
    settings.rateAlarm = index;
}

static MenuState rateAlarmMenuState;

const Menu rateAlarmMenu = {
    STRING_RATE_ALARM,
    &rateAlarmMenuState,
    ARRAY_SIZE(rateAlerts),
    onRateAlarmMenuGetOption,
    onRateAlarmMenuSelect,
    showAlertsMenu,
};

// Dose warning menu

static const char *onDoseWarningMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.doseWarning);

    return buildDoseAlertMenuOption(index);
}

static void onDoseWarningMenuSelect(menu_size_t index)
{
    settings.doseWarning = index;
}

static MenuState doseWarningMenuState;

const Menu doseWarningMenu = {
    STRING_DOSE_WARNING,
    &doseWarningMenuState,
    ARRAY_SIZE(doseAlerts),
    onDoseWarningMenuGetOption,
    onDoseWarningMenuSelect,
    showAlertsMenu,
};

// Dose alarm menu

static const char *onDoseAlarmMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.doseAlarm);

    return buildDoseAlertMenuOption(index);
}

static void onDoseAlarmMenuSelect(menu_size_t index)
{
    settings.doseAlarm = index;
}

static MenuState doseAlarmMenuState;

const Menu doseAlarmMenu = {
    STRING_DOSE_ALARM,
    &doseAlarmMenuState,
    ARRAY_SIZE(doseAlerts),
    onDoseAlarmMenuGetOption,
    onDoseAlarmMenuSelect,
    showAlertsMenu,
};

// Dose units menu

static cstring doseUnitsMenuOptions[] = {
#if !defined(RADPRO_RAW_COUNTER)
    STRING_SIEVERT,
    STRING_REM,
#endif
    STRING_CPM,
    STRING_CPS,
};

static const char *onDoseUnitsMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
#if defined(RADPRO_RAW_COUNTER)
    *menuStyle = (index + DOSE_UNITS_CPM == settings.doseUnits);
#else
    *menuStyle = (index == settings.doseUnits);
#endif
    return getString(doseUnitsMenuOptions[index]);
}

static void onDoseUnitsMenuSelect(menu_size_t index)
{
#if defined(RADPRO_RAW_COUNTER)
    settings.doseUnits = index ? DOSE_UNITS_CPS : DOSE_UNITS_CPM;
    settings.secondaryDoseUnits = index ? DOSE_UNITS_CPM : DOSE_UNITS_CPS;
#else
    settings.doseUnits = index;
#endif
}

static MenuState doseUnitsMenuState;

const Menu doseUnitsMenu = {
#if defined(RADPRO_RAW_COUNTER)
    STRING_RATE,
#else
    STRING_DOSE_UNITS,
#endif
    &doseUnitsMenuState,
    ARRAY_SIZE(doseUnitsMenuOptions),
    onDoseUnitsMenuGetOption,
    onDoseUnitsMenuSelect,
    showMeasurementsMenu,
};

// Secondary dose units menu

#if !defined(RADPRO_RAW_COUNTER)
static const char *onSecondaryDoseUnitsMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = (index == settings.secondaryDoseUnits);

    return getString(doseUnitsMenuOptions[index]);
}

static void onSecondaryDoseUnitsMenuSelect(menu_size_t index)
{
    settings.secondaryDoseUnits = index;
}

static MenuState secondaryUnitsMenuState;

const Menu secondaryDoseUnitsMenu = {
    STRING_SECONDARY_DOSE_UNITS,
    &secondaryUnitsMenuState,
    ARRAY_SIZE(doseUnitsMenuOptions),
    onSecondaryDoseUnitsMenuGetOption,
    onSecondaryDoseUnitsMenuSelect,
    showMeasurementsMenu,
};
#endif
