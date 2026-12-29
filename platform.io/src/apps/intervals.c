/*
 * Rad Pro
 * Pulse intervals
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(APP_INTERVALS)

#include <string.h>

#include "../apps/intervals.h"
#include "../measurements/history.h"
#include "../measurements/measurements.h"
#include "../peripherals/keyboard.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/settings.h"
#include "../ui/apps.h"
#include "../ui/history.h"
#include "../ui/system.h"
#include "../ui/view.h"

// Bars double in width: 8-16 µs, 16-32 µs, ..., 67-134 s
#define INTERVALS_BAR_NUM 24
#define INTERVALS_BAR_LOG2_MIN 3
#define INTERVALS_INTERVAL_MAX ((1UL << (INTERVALS_BAR_NUM + INTERVALS_BAR_LOG2_MIN)) - 1)

// The time axis covers 10 µs to 100 s
#define INTERVALS_AXIS_DECADES 7

// Bar position of the axis start, and step per column, in 16.16 fixed point
#define INTERVALS_LOG2_10 3.321928095F
#define INTERVALS_AXIS_START ((uint32_t)(65536 * (INTERVALS_LOG2_10 - INTERVALS_BAR_LOG2_MIN)))
#define INTERVALS_AXIS_STEP ((uint32_t)(65536 * INTERVALS_AXIS_DECADES * INTERVALS_LOG2_10 / (HISTORY_BIN_NUM - 1)))

// Puts 1 count just above the lowest history value (0 means no data)
#define INTERVALS_COUNT_SCALE (1.07F * HISTORY_VALUE_MIN)

// Counts beyond the range of the history values shift the axis up
#define INTERVALS_COUNT_MAX 1E6F

static struct
{
    bool started;
    uint32_t previousTick;

    uint32_t counts[INTERVALS_BAR_NUM];
} intervals;

void resetIntervals(void)
{
    memset(intervals.counts, 0, sizeof(intervals.counts));
}

// The interval up to the first pulse is not a pulse interval. Call this before
// setTubeHVEnabled(), which makes that interval invalid.
void startIntervals(void)
{
    intervals.started = false;
}

void onPulseInterval(uint32_t interval, bool isValid)
{
    uint32_t tick = currentTick;
    uint32_t ticks = tick - intervals.previousTick;
    intervals.previousTick = tick;

    // Valid intervals (16-bit) are frequent, the others are not
    if (!isValid)
    {
        if (!intervals.started)
        {
            intervals.started = true;

            return;
        }

        // Too short for a timer wrap: a flash operation
        if (ticks < 2)
            return;

        interval = ticks * (1000000 / SYSTICK_FREQUENCY);
        if (interval > INTERVALS_INTERVAL_MAX)
            interval = INTERVALS_INTERVAL_MAX;
    }

    uint32_t *bar = intervals.counts;
#if defined(__ARM_FEATURE_CLZ)
    bar += 31 - __builtin_clz((interval >> INTERVALS_BAR_LOG2_MIN) | 1);
#else
    // Count bits (fewest steps at high rates, when intervals are short)
    interval >>= INTERVALS_BAR_LOG2_MIN + 1;
    while (interval)
    {
        interval >>= 1;
        bar++;
    }
#endif

    uint32_t count = *bar + 1;
    if (count)
        *bar = count;
}

// Intervals view

static void drawIntervalsView(void)
{
    uint32_t maxCount = 0;
    for (uint32_t i = 0; i < INTERVALS_BAR_NUM; i++)
        maxCount = MAX(maxCount, intervals.counts[i]);

    float scale = 1.0F;
    while (maxCount * scale > INTERVALS_COUNT_MAX)
        scale *= 0.1F;

    uint8_t logValues[HISTORY_BIN_NUM];
    uint32_t position = INTERVALS_AXIS_START;
    for (uint32_t i = 0; i < HISTORY_BIN_NUM; i++)
    {
        logValues[i] = getHistoryLogValue(intervals.counts[position >> 16] * scale * INTERVALS_COUNT_SCALE);

        position += INTERVALS_AXIS_STEP;
    }

    drawTitleBar(getString(STRING_INTERVALS));
    drawHistory(1.0F / (scale * INTERVALS_COUNT_SCALE),
                getString(STRING_COUNTS),
                0,
                INTERVALS_AXIS_DECADES,
                getString("10 " STRING_MICROSECONDS),
                getString("100 " STRING_SECONDS),
                logValues,
                0,
                0);
}

static void onIntervalsViewEvent(ViewEvent event)
{
    switch (event)
    {
    case EVENT_KEY_RESET:
        triggerVibration();

        resetIntervals();

        requestViewUpdate();

        break;

    case EVENT_DRAW:
        drawIntervalsView();

        break;

    default:
        onAppEvent(event);

        break;
    }
}

#if defined(KEYBOARD_3_KEYS)
bool isIntervalsViewShown(void)
{
    return isViewShown(onIntervalsViewEvent);
}
#endif

void showIntervalsView(void)
{
    setKeyboardMode(KEYBOARD_MODE_MEASUREMENT);

    showView(onIntervalsViewEvent);
}

#endif
