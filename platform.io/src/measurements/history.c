/*
 * Rad Pro
 * History
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <limits.h>

#include "../measurements/datalog.h"
#include "../measurements/history.h"
#include "../measurements/instantaneous.h"
#include "../peripherals/rtc.h"
#include "../peripherals/voice.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/settings.h"
#include "../system/system.h"
#include "../ui/history.h"
#include "../ui/system.h"

uint8_t getHistoryLogValue(float value)
{
    if (value < HISTORY_VALUE_MIN)
        return 0;

    uint32_t logValue = (int32_t)((HISTORY_DECADE * LOG10E) * logf(value / HISTORY_VALUE_MIN));

#if defined(RADPRO_RAW_COUNTER)
    return MIN(logValue, HISTORY_NO_DATA - 1);
#else
    if (logValue > UCHAR_MAX)
        logValue = UCHAR_MAX;

    return logValue;
#endif
}

#if defined(RADPRO_RAW_COUNTER)
static struct
{
    uint32_t timeInterval;
    uint32_t cumulativePulseCount;
    uint8_t logValues[HISTORY_BIN_NUM];
    bool gap;
} liveHistory;

void resetHistory(void)
{
    clearHistory();
}

void clearHistory(void)
{
    memset(&liveHistory, 0, sizeof(liveHistory));
    memset(liveHistory.logValues, HISTORY_NO_DATA, sizeof(liveHistory.logValues));
}

static void appendLiveHistory(uint32_t bins, uint8_t value)
{
    bins = MIN(bins, HISTORY_BIN_NUM);
    memmove(liveHistory.logValues, liveHistory.logValues + bins, HISTORY_BIN_NUM - bins);
    memset(liveHistory.logValues + HISTORY_BIN_NUM - bins, value, bins);
}

void updateRawHistory(const PulsePeriod *period)
{
    const uint32_t binSeconds = 10 * 60 / (HISTORY_BIN_NUM - 1);
    if (period->seconds > 1)
    {
        uint32_t tail = period->seconds % binSeconds + liveHistory.timeInterval;
        appendLiveHistory(period->seconds / binSeconds + tail / binSeconds, HISTORY_NO_DATA);
        liveHistory.timeInterval = tail % binSeconds;
        liveHistory.cumulativePulseCount = 0;
        liveHistory.gap = liveHistory.timeInterval != 0;
        return;
    }

    liveHistory.cumulativePulseCount = addClamped(liveHistory.cumulativePulseCount, period->pulseCount);
    if (++liveHistory.timeInterval == binSeconds)
    {
        appendLiveHistory(1, liveHistory.gap ? HISTORY_NO_DATA : getHistoryLogValue((float)liveHistory.cumulativePulseCount / binSeconds));
        liveHistory.timeInterval = 0;
        liveHistory.cumulativePulseCount = 0;
        liveHistory.gap = false;
    }
}

void advanceHistoryTab(void)
{
    // The H240 has only the session graph.
}

void drawHistoryView(void)
{
    const Unit *unit = &pulseUnits[DOSE_UNITS_CPM].rate;
    drawTitleBar(getString(STRING_HISTORY));
    drawHistory(unit->scale, unit->name, 10, STRING_HISTORY_10_MINUTES, liveHistory.logValues, 0, 0);
}
#else
typedef enum
{
    HISTORY_TAB_10_MINUTES,
    HISTORY_TAB_1_HOUR,
    HISTORY_TAB_1_DAY,
    HISTORY_TAB_1_WEEK,
    HISTORY_TAB_1_MONTH,
    HISTORY_TAB_1_YEAR,

    HISTORY_TAB_NUM,
} HistoryTab;

typedef struct
{
    cstring name;
    uint32_t binInterval;
    uint8_t timeTicksNum;
} History;

typedef struct
{
    uint32_t timeInterval;

    float cumulativePulseCount;

    uint8_t logValues[HISTORY_BIN_NUM];
} HistoryState;

static const History histories[] = {
    {STRING_HISTORY_10_MINUTES, 10 * 60 / (HISTORY_BIN_NUM - 1), 10},
    {STRING_HISTORY_1_HOUR, 60 * 60 / (HISTORY_BIN_NUM - 1), 6},
    {STRING_HISTORY_1_DAY, 24 * 60 * 60 / (HISTORY_BIN_NUM - 1), 8},
    {STRING_HISTORY_1_WEEK, 7 * 24 * 60 * 60 / (HISTORY_BIN_NUM - 1), 7},
    {STRING_HISTORY_1_MONTH, 28 * 24 * 60 * 60 / (HISTORY_BIN_NUM - 1), 4},
    {STRING_HISTORY_1_YEAR, 365 * 24 * 60 * 60 / (HISTORY_BIN_NUM - 1), 12},
};

static HistoryState historyStates[HISTORY_TAB_NUM];

static HistoryTab historyTab;

void resetHistory(void)
{
    clearHistory();
}

void clearHistory(void)
{
    memset(&historyStates, 0, sizeof(historyStates));
}

typedef struct
{
    uint32_t binIndex;
    uint32_t binStart;
    uint32_t binEnd;

    uint32_t cumulativeTime;
    uint64_t cumulativePulseCountInt;
    float cumulativePulseCountFloat;
} LoadHistoryState;

static void updateLoadHistory(LoadHistoryState *state, uint8_t *logValues)
{
    uint32_t cumulativeTime = state->cumulativeTime;
    uint64_t cumulativePulseCountInt = state->cumulativePulseCountInt;
    float cumulativePulseCountFloat = state->cumulativePulseCountFloat;

    while (cumulativePulseCountInt >> 32)
    {
        cumulativeTime >>= 8;
        cumulativePulseCountInt >>= 8;
        cumulativePulseCountFloat /= 256.0F;
    }

    float rate = cumulativeTime ? (cumulativePulseCountFloat + (float)(uint32_t)cumulativePulseCountInt) / (float)cumulativeTime : 0.0F;
    logValues[state->binIndex] = getHistoryLogValue(rate);
}

void loadHistory(void)
{
    uint32_t historyEnd = getDeviceTime();

    LoadHistoryState states[HISTORY_TAB_NUM];
    memset(states, 0, HISTORY_TAB_NUM * sizeof(LoadHistoryState));

    uint32_t historiesStart[HISTORY_TAB_NUM];
    for (uint32_t historyIndex = 0; historyIndex < HISTORY_TAB_NUM; historyIndex++)
    {
        uint32_t binInterval = histories[historyIndex].binInterval;
        historiesStart[historyIndex] = historyEnd - HISTORY_BIN_NUM * binInterval;
    }

#if defined(FAST_SYSTEM_CLOCK)
    setFastSystemClock(true);
#endif

    if (startDatalogRead())
    {
        Dose prevDose;
        DatalogRecord record = {0};

        if (readDatalog(&record))
        {
            prevDose = record.dose;

            while (readDatalog(&record))
            {
                reloadWatchdog();

                // Skip session starts and pulse count discontinuities
                if (!record.sessionStart &&
                    (record.dose.pulseCount >= prevDose.pulseCount))
                {
                    int32_t intervalTime = record.dose.time - prevDose.time;
                    uint32_t intervalPulseCount = record.dose.pulseCount - prevDose.pulseCount;

                    // The data log holds raw pulse counts: compensate dead
                    // time from the record's average rate
                    if (intervalTime > 0)
                        intervalPulseCount = (uint32_t)(intervalPulseCount *
                                                        getDeadTimeCompensationFactor((float)intervalPulseCount / intervalTime));

                    for (uint32_t historyIndex = 0; historyIndex < HISTORY_TAB_NUM; historyIndex++)
                    {
                        const History *history = &histories[historyIndex];
                        HistoryState *historyState = &historyStates[historyIndex];

                        uint32_t historyStart = historiesStart[historyIndex];
                        LoadHistoryState *state = &states[historyIndex];

                        // Overlap record interval with history interval
                        uint32_t recordStart = (prevDose.time > historyStart) ? prevDose.time : historyStart;
                        uint32_t recordEnd = (record.dose.time < historyEnd) ? record.dose.time : historyEnd;

                        if (recordStart < recordEnd)
                        {
                            if ((record.dose.time > state->binStart) &&
                                (record.dose.time <= state->binEnd))
                            {
                                state->cumulativeTime += intervalTime;
                                state->cumulativePulseCountInt += intervalPulseCount;
                            }
                            else if (intervalTime > 0)
                            {
                                float intervalRate = (float)intervalPulseCount / (float)intervalTime;

                                uint32_t binInterval = history->binInterval;
                                uint8_t *logValues = historyState->logValues;

                                uint32_t binIndexStart = (recordStart - historyStart) / binInterval;
                                uint32_t binIndexEnd = (recordEnd - 1 - historyStart) / binInterval + 1;

                                for (uint32_t binIndex = binIndexStart; binIndex < binIndexEnd; binIndex++)
                                {
                                    // Overlap record interval with bin interval
                                    uint32_t binStart = historyStart + binIndex * binInterval;
                                    uint32_t binEnd = binStart + binInterval;

                                    uint32_t overlapStart = (binStart > recordStart) ? binStart : recordStart;
                                    uint32_t overlapEnd = (binEnd < recordEnd) ? binEnd : recordEnd;

                                    uint32_t overlapTime = overlapEnd - overlapStart;
                                    float overlapPulseCount = intervalRate * (float)overlapTime;

                                    if (binIndex != state->binIndex)
                                    {
                                        updateLoadHistory(state, logValues);

                                        state->binIndex = binIndex;
                                        state->binStart = binStart;
                                        state->binEnd = binEnd;

                                        state->cumulativeTime = 0;
                                        state->cumulativePulseCountInt = 0;
                                        state->cumulativePulseCountFloat = 0;
                                    }

                                    state->cumulativeTime += overlapTime;
                                    state->cumulativePulseCountFloat += overlapPulseCount;
                                }
                            }
                        }
                    }
                }

                prevDose = record.dose;
            }

            for (uint32_t historyIndex = 0; historyIndex < HISTORY_TAB_NUM; historyIndex++)
            {
                LoadHistoryState *state = &states[historyIndex];
                uint8_t *logValues = historyStates[historyIndex].logValues;

                updateLoadHistory(state, logValues);
            }
        }
    }

#if defined(FAST_SYSTEM_CLOCK)
    setFastSystemClock(false);
#endif
}

void updateHistory(void)
{
    // Each bin averages the instantaneous rate over all its seconds (also
    // those with a wide confidence interval, such as right after a rate
    // change: skipping them would delay drops and could leave bins empty)
    float rate = getInstantaneousRate();

    for (uint32_t historyIndex = 0; historyIndex < HISTORY_TAB_NUM; historyIndex++)
    {
        const History *history = &histories[historyIndex];
        HistoryState *historyState = &historyStates[historyIndex];

        historyState->cumulativePulseCount += rate;

        historyState->timeInterval++;
        if (historyState->timeInterval >= history->binInterval)
        {
            float binRate = historyState->cumulativePulseCount / history->binInterval;
            for (uint32_t i = 0; i < HISTORY_BIN_NUM - 1; i++)
                historyState->logValues[i] = historyState->logValues[i + 1];
            historyState->logValues[HISTORY_BIN_NUM - 1] = getHistoryLogValue(binRate);

            historyState->timeInterval = 0;
            historyState->cumulativePulseCount = 0;
        }
    }
}

// History view

void advanceHistoryTab(void)
{
    historyTab = getNextMeasurementTab(historyTab, HISTORY_TAB_NUM);
}

void drawHistoryView(void)
{
    const HistoryState *historyState = &historyStates[historyTab];
    const Unit *rateUnit = &pulseUnits[settings.doseUnits].rate;

    drawTitleBar(getString(STRING_HISTORY));
    drawHistory(rateUnit->scale,
                rateUnit->name,
                histories[historyTab].timeTicksNum,
                histories[historyTab].name,
                historyState->logValues,
                getHistoryLogValue(rateAlerts[settings.rateWarning] / pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale),
                getHistoryLogValue(rateAlerts[settings.rateAlarm] / pulseUnits[DOSE_UNITS_SIEVERTS].rate.scale));
}
#endif
