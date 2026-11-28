/*
 * Rad Pro
 * Instantaneous rate
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../measurements/instantaneous.h"
#include "../peripherals/tube.h"
#include "../peripherals/voice.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/settings.h"
#include "../ui/measurements.h"
#include "../ui/menu.h"
#include "../ui/system.h"

#define INSTANTANEOUS_RATE_PERIODS_NUM 60
#define INSTANTANEOUS_RATE_PULSE_COUNT_MIN 19 // For 50% confidence interval

#define INSTANTANEOUS_RATE_CONFIDENCE_THRESHOLD 0.75F

typedef enum
{
    INSTANTANEOUS_TAB_BAR,
    INSTANTANEOUS_TAB_MAX,
    INSTANTANEOUS_TAB_RATE,
    INSTANTANEOUS_TAB_CUMULATIVE,

    INSTANTANEOUS_TAB_NUM,

    INSTANTANEOUS_TAB_ALERT = INSTANTANEOUS_TAB_NUM,
} InstantaneousTab;

static void clearInstantaneousRate(void);

#if !defined(RADPRO_RAW_COUNTER)
static const uint8_t instantaneousMinTimes[] = {0, 5, 60, 30, 10};
#endif

static struct
{
#if !defined(RADPRO_RAW_COUNTER)
    PulsePeriod periods[INSTANTANEOUS_RATE_PERIODS_NUM];
    uint32_t periodsLength;
#endif

    Rate rate;

    float compensationFactor;

    float maxValue;

    AlertLevel alertLevel;
} instantaneous;

static InstantaneousTab instantaneousTab;

void resetInstantaneousRate(void)
{
#if defined(RADPRO_RAW_COUNTER)
    instantaneousTab = INSTANTANEOUS_TAB_RATE;
    selectMenuItem(&instantaneousMenu,
                   settings.instantaneousAveraging >= INSTANTANEOUSAVERAGING_60_SECONDS
                       ? settings.instantaneousAveraging - 1 : 0);
#else
    instantaneousTab = INSTANTANEOUS_TAB_BAR;
    selectMenuItem(&instantaneousMenu, settings.instantaneousAveraging);
#endif
    clearInstantaneousRate();
}

static void clearInstantaneousRate(void)
{
    memset(&instantaneous, 0, sizeof(instantaneous));

    if (instantaneousTab == INSTANTANEOUS_TAB_ALERT)
        instantaneousTab = INSTANTANEOUS_TAB_BAR;
}

#if !defined(RADPRO_RAW_COUNTER)
static bool isTimedAveraging(void)
{
    return (settings.instantaneousAveraging >= INSTANTANEOUSAVERAGING_60_SECONDS);
}

static void applyDeadTimeCompensation(void)
{
    if (!settings.tubeDeadTimeCompensation)
    {
        instantaneous.compensationFactor = 1.0F;

        return;
    }

    float tau = getTubeDeadTimeCompensation();
    float denominator = 1.0F - instantaneous.rate.value * tau;

    if (denominator < 0.1F)
        denominator = 0.1F;

    instantaneous.compensationFactor = 1.0F / denominator;
    instantaneous.rate.value *= instantaneous.compensationFactor;
}

static void updateInstantaneousRateAlerts(void)
{
    AlertLevel alertLevel = ALERTLEVEL_NONE;
    float rateSievertsPerHour = pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale * instantaneous.rate.value;

    if (isInstantaneousRateConfidenceGood())
    {
        if (settings.rateAlarm && (rateSievertsPerHour >= rateAlerts[settings.rateAlarm]))
            alertLevel = ALERTLEVEL_ALARM;
        else if (settings.rateWarning && (rateSievertsPerHour >= rateAlerts[settings.rateWarning]))
            alertLevel = ALERTLEVEL_WARNING;
    }

    AlertLevel previousAlertLevel = instantaneous.alertLevel;
    instantaneous.alertLevel = alertLevel;

    bool alertTriggered = (alertLevel > previousAlertLevel);
    if (alertTriggered)
        setAlertPending(true);
}

#endif

static void updateInstantaneousRateTab(void)
{
    if (isTubeFaultAlertTriggered())
        instantaneousTab = INSTANTANEOUS_TAB_ALERT;
    else if (instantaneousTab == INSTANTANEOUS_TAB_ALERT)
    {
        if (!getTubeFaultAlertLevel())
            instantaneousTab = INSTANTANEOUS_TAB_BAR;
    }
}

void updateInstantaneousRate(uint32_t periodTick, PulsePeriod *period)
{
#if defined(RADPRO_RAW_COUNTER)
    (void)periodTick;
    instantaneous.rate.value = (float)period->pulseCount / period->seconds;
    instantaneous.rate.confidence = period->pulseCount ? getConfidenceInterval(period->pulseCount) : 0;
#else
    // Enqueue period
    if (period->pulseCount)
    {
        for (uint32_t i = (INSTANTANEOUS_RATE_PERIODS_NUM - 1); i > 0; i--)
            instantaneous.periods[i] = instantaneous.periods[i - 1];
        instantaneous.periods[0] = *period;
        if (instantaneous.periodsLength < INSTANTANEOUS_RATE_PERIODS_NUM)
            instantaneous.periodsLength++;
    }

    // Instantaneous rate
    PulsePeriod averagingPeriod = {0, 0, 0};

    uint32_t minTime = instantaneousMinTimes[settings.instantaneousAveraging];
    uint32_t minPulseCount =
        (settings.instantaneousAveraging <= INSTANTANEOUSAVERAGING_ADAPTIVEPRECISION) ? INSTANTANEOUS_RATE_PULSE_COUNT_MIN : 0;

    instantaneous.rate.time = 0;

    for (uint32_t i = 0; i < instantaneous.periodsLength; i++)
    {
        uint32_t time = ((periodTick - instantaneous.periods[i].firstTick) / SYSTICK_FREQUENCY) + 1;

        bool timeSatisfied = (time > minTime);
        bool pulseSatisfied = (averagingPeriod.pulseCount > minPulseCount);
        if (timeSatisfied && pulseSatisfied)
            break;

        averagingPeriod.firstTick = instantaneous.periods[i].firstTick;
        if (!averagingPeriod.pulseCount)
            averagingPeriod.lastTick = instantaneous.periods[i].lastTick;
        averagingPeriod.pulseCount += instantaneous.periods[i].pulseCount;

        instantaneous.rate.time = time;
    }

    calculateRate(&instantaneous.rate, &averagingPeriod);

    applyDeadTimeCompensation();

    updatePulseThresholdExceeded();
#endif

    // Max value
    if (isInstantaneousRateConfidenceGood() &&
        (instantaneous.rate.value > instantaneous.maxValue))
        instantaneous.maxValue = instantaneous.rate.value;

#if !defined(RADPRO_RAW_COUNTER)
    updateInstantaneousRateAlerts();
#endif

    updateInstantaneousRateTab();
}

float getInstantaneousRate(void)
{
    return instantaneous.rate.value;
}

float getDeadTimeCompensationFactor(void)
{
    return instantaneous.compensationFactor;
}

bool isInstantaneousRateConfidenceGood(void)
{
#if defined(RADPRO_RAW_COUNTER)
    return true;
#else
    return isTimedAveraging() ||
           ((instantaneous.rate.confidence > 0.0F) && (instantaneous.rate.confidence < INSTANTANEOUS_RATE_CONFIDENCE_THRESHOLD));
#endif
}

AlertLevel getInstantaneousRateAlertLevel(void)
{
    return instantaneous.alertLevel;
}

// Instantaneous rate view

static void advanceInstantaneousRateTab(void)
{
    uint32_t tabNum = getTubeFaultAlertLevel() ? (INSTANTANEOUS_TAB_NUM + 1) : INSTANTANEOUS_TAB_NUM;

    instantaneousTab++;
    if (instantaneousTab >= tabNum)
        instantaneousTab = INSTANTANEOUS_TAB_BAR;
}

static MeasurementStyle getInstantaneousRateMeasurementStyle(void)
{
    if (instantaneous.alertLevel == ALERTLEVEL_ALARM)
        return MEASUREMENTSTYLE_ALARM;
    else if (instantaneous.alertLevel == ALERTLEVEL_WARNING)
        return MEASUREMENTSTYLE_WARNING;
    else
        return MEASUREMENTSTYLE_NORMAL;
}

static void drawInstantaneousRateValue(void)
{
    drawPulseMeasurementValue(getString(STRING_INSTANTANEOUS), instantaneous.rate.value, false, instantaneous.rate.confidence, getInstantaneousRateMeasurementStyle());
}

static void drawInstantaneousRateTab(void)
{
    char valueString[32];
    char unitString[32];
    strclr(valueString);
    strcpy(unitString, " ");
    const char *keyString = NULL;

    switch (instantaneousTab)
    {
    case INSTANTANEOUS_TAB_MAX:
        buildPulseValueString(valueString, unitString, instantaneous.maxValue, settings.doseUnits, false);

        keyString = getString(STRING_MAX);

        break;

    case INSTANTANEOUS_TAB_RATE:
        buildPulseValueString(valueString, unitString, instantaneous.rate.value, settings.secondaryDoseUnits, false);

        keyString = getString(STRING_RATE);

        break;

    case INSTANTANEOUS_TAB_CUMULATIVE:
        buildPulseValueString(valueString, unitString, getCumulativeDosePulseCount(), settings.doseUnits, true);

        keyString = getString(STRING_CUMULATIVE);

        break;

    default:
        break;
    }

    drawMeasurementInfo(keyString, valueString, unitString, getInstantaneousRateMeasurementStyle());
}

static void drawInstantaneousRateView(void)
{
    drawInstantaneousRateValue();

    if (instantaneousTab == INSTANTANEOUS_TAB_BAR)
    {
        float scale = pulseUnits[settings.doseUnits].rate.scale;
#if defined(RADPRO_RAW_COUNTER)
        drawMeasurementBar(instantaneous.rate.value * scale, doseUnitsBarMinExponent[settings.doseUnits], 0, 0);
#else
        float microSievertPerHourScale = scale / pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale;

        drawMeasurementBar(instantaneous.rate.value * scale,
                           doseUnitsBarMinExponent[settings.doseUnits],
                           rateAlerts[settings.rateWarning] * microSievertPerHourScale,
                           rateAlerts[settings.rateAlarm] * microSievertPerHourScale);
#endif
    }
    else if (instantaneousTab != INSTANTANEOUS_TAB_ALERT)
        drawInstantaneousRateTab();
    else
        drawMeasurementAlert(getString(STRING_ALERT_FAULT));
}

void onInstantaneousRateViewEvent(ViewEvent event)
{
    if (onMeasurementViewEvent(event))
        return;

    switch (event)
    {
    case EVENT_KEY_BACK:
        advanceInstantaneousRateTab();

        requestViewUpdate();

        break;

    case EVENT_KEY_RESET:
        triggerVibration();

        clearInstantaneousRate();

        requestViewUpdate();

        break;

#if defined(VOICE)
    case EVENT_KEY_PLAY:
        playVoiceInstantaneousRate();

        break;
#endif

    case EVENT_DRAW:
        drawInstantaneousRateView();

        break;

    default:
        break;
    }
}

// Instantaneous menu

#if defined(RADPRO_RAW_COUNTER)
uint32_t getRawInstantaneousWindow(void)
{
    switch (settings.instantaneousAveraging)
    {
    case INSTANTANEOUSAVERAGING_60_SECONDS:
        return 60;
    case INSTANTANEOUSAVERAGING_30_SECONDS:
        return 30;
    case INSTANTANEOUSAVERAGING_10_SECONDS:
        return 10;
    default:
        return 1;
    }
}
#endif

static cstring instantaneousMenuOptions[] = {
#if defined(RADPRO_RAW_COUNTER)
    STRING_1_SECOND,
#else
    STRING_ADAPTIVE_FAST,
    STRING_ADAPTIVE_PRECISION,
#endif
    STRING_1_MINUTE,
    STRING_30_SECONDS,
    STRING_10_SECONDS,
};

static const char *onInstantaneousMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
#if defined(RADPRO_RAW_COUNTER)
    *menuStyle = (index ? index + 1 : 0) == settings.instantaneousAveraging;
#else
    *menuStyle = (index == settings.instantaneousAveraging);
#endif

    return getString(instantaneousMenuOptions[index]);
}

static void onInstantaneousMenuSelect(menu_size_t index)
{
#if defined(RADPRO_RAW_COUNTER)
    settings.instantaneousAveraging = index ? index + 1 : 0;
#else
    settings.instantaneousAveraging = index;
#endif
}

static MenuState instantaneousMenuState;

const Menu instantaneousMenu = {
    STRING_INSTANTANEOUS,
    &instantaneousMenuState,
    ARRAY_SIZE(instantaneousMenuOptions),
    onInstantaneousMenuGetOption,
    onInstantaneousMenuSelect,
    showMeasurementsMenu,
};
