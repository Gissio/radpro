/*
 * Rad Pro
 * UI view
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../measurements/measurements.h"
#include "../peripherals/display.h"
#include "../peripherals/keyboard.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/power.h"
#include "../system/settings.h"
#include "../ui/view.h"

static struct
{
    OnViewEvent *onViewEvent;

    bool drawUpdate;
} view;

void initView(void)
{
#if defined(DISPLAY_MONOCHROME)
    refreshDisplay();
    setDisplayEnabled(true);
#endif
}

void updateView(void)
{
    // Key events
    while (true)
    {
        ViewEvent event = getKeyboardEvent();

        if (event == EVENT_NONE)
            break;

        if (!isPoweredOn())
        {
            if (event == EVENT_KEY_POWER)
                powerOn();
            else
                view.onViewEvent(EVENT_KEY_TOGGLEBACKLIGHT);
        }
        else
        {
            if (event == EVENT_KEY_POWER)
            {
                if (!isLockModeEnabled())
                {
                    triggerAndwaitForVibration();

                    powerOff();
                }
            }
            else
            {
                if (event == EVENT_KEY_TOGGLELOCK)
                {
                    if (!isLockModeEnabled())
                    {
                        setMeasurementView();
                        setLockModeEnabled(true);

                        event = EVENT_KEY_TOGGLEBACKLIGHT;
                    }
                    else
                        setLockModeEnabled(false);
                }
                else
                    view.onViewEvent(event);

                if ((event == EVENT_KEY_TOGGLEBACKLIGHT) && isDisplayAwake())
                    cancelBacklight();
                else
                    requestBacklightTrigger();
            }
        }
    }

    // Pre-draw
    if (isBacklightTriggerRequested())
        view.drawUpdate = true;
    else
    {
#if defined(DISPLAY_COLOR)
        bool isDisplayActive = isBacklightActive() || (settings.pulseDisplayFlash && isPoweredOn());
        if (!isDisplayActive)
        {
            view.drawUpdate = false;

            if (isDisplayEnabled())
                setDisplayEnabled(false);
        }
#endif
    }

    // Draw
    if (view.drawUpdate)
    {
        view.drawUpdate = false;

        view.onViewEvent(EVENT_DRAW);

#if defined(DISPLAY_MONOCHROME)
        refreshDisplay();
#elif defined(DISPLAY_COLOR)
        if (!isDisplayEnabled())
            setDisplayEnabled(true);
#endif

        if (isBacklightTriggerRequested())
            triggerBacklight();

        // Post-draw
        view.onViewEvent(EVENT_POSTDRAW);
    }
}

void requestViewUpdate(void)
{
    view.drawUpdate = true;
}

NOINLINE void showView(OnViewEvent *onViewEvent)
{
    view.onViewEvent = onViewEvent;

    requestViewUpdate();
}

void updateViewHeartbeat(void)
{
    view.onViewEvent(EVENT_HEARTBEAT);

    requestViewUpdate();
}

// Lock mode

static bool lockModeEnabled;

void setLockModeEnabled(bool value)
{
    lockModeEnabled = value;

    requestViewUpdate();
    triggerVibration();
}

bool isLockModeEnabled(void)
{
    return lockModeEnabled;
}
