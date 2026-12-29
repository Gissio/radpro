/*
 * Rad Pro
 * Keyboard check commands
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * Included by check.py in docs/screenshots/harness.c, which has the other
 * script commands:
 *
 *   sensitivity <index>  Sets the tube sensitivity (settings.tubeSensitivity).
 *   state                Prints the state of the firmware.
 */

#include "measurements/instantaneous.h"
#include "measurements/measurements.h"
#include "measurements/pulses.h"

// Added by check.py to the source files that have this data
const char *getShownView(void);
const char *getShownMenu(void);
uint32_t getShownMenuIndex(void);
uint32_t getHomeView(void);
uint32_t getHomeTab(void);
uint32_t getIntervalNum(void);
uint32_t getTrackNum(void);

int main(void);

#if defined(KEYBOARD_KNOB)
// The script holds the up and down keys instead
uint32_t readKeyboardKnob(void)
{
    return 0;
}
#endif

static void printState(void)
{
    // check.py gets the name of the view from its address
    printf("view=%lld;menu=%s;item=%u;home=%u;tab=%u;on=%d;display=%d;locked=%d;"
           "sound=%d;alert=%d;rate=%.3f;intervals=%u;tracks=%u\n",
           (long long)(getShownView() - (const char *)main),
           getShownMenu(), (unsigned)getShownMenuIndex(),
           (unsigned)getHomeView(), (unsigned)getHomeTab(),
           isPoweredOn(), isDisplayAwake(), isLockModeEnabled(),
           (int)settings.pulseSound, isAlertPending(),
           (double)getInstantaneousRate(),
           (unsigned)getIntervalNum(), (unsigned)getTrackNum());
}

static bool runCommand(char *line)
{
    unsigned index;
    if (!strcmp(line, "state"))
        printState();
    else if (sscanf(line, "sensitivity %u", &index) == 1)
    {
        settings.tubeSensitivity = index;
        updateDoseUnits();
    }
    else
        return runHarnessCommand(line);

    return true;
}
