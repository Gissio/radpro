/*
 * Rad Pro
 * Cloud chamber
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(APP_CLOUDCHAMBER)

#include <stdbool.h>
#include <string.h>

#include "../apps/cloudchamber.h"
#include "../measurements/pulses.h"
#include "../peripherals/display.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../ui/apps.h"
#include "../ui/cloudchamber.h"
#include "../ui/system.h"
#include "../ui/view.h"

#define CLOUDCHAMBER_TRACKS_MAX 200 // Per second

// Each second draws one track per indicated pulse, and turns off a quarter of
// the pixels of the tracks of the previous seconds. The tracks are not stored:
// they are drawn again from the pulse counts.
static struct
{
    // At the end of each second, latest first
    uint32_t pulseCounts[CLOUDCHAMBER_PHASE_NUM + 2];

    // Phase turned off in the latest second
    uint32_t phase;

    bool redrawRequested;
    bool stepRequested;
} cloudChamber;

static void updateCloudChamber(void)
{
    memmove(cloudChamber.pulseCounts + 1, cloudChamber.pulseCounts,
            sizeof(cloudChamber.pulseCounts) - sizeof(cloudChamber.pulseCounts[0]));
    cloudChamber.pulseCounts[0] = getIndicatedPulseCount();

    cloudChamber.phase = (cloudChamber.phase + 1) % CLOUDCHAMBER_PHASE_NUM;

    cloudChamber.stepRequested = true;

    // The view is not being drawn
    if (isLockModeEnabled() || !isDisplayEnabled())
        cloudChamber.redrawRequested = true;
}

// Draws the tracks detected a number of seconds ago
static void drawTracks(uint32_t second, uint32_t phaseMask, bool on)
{
    uint32_t pulseCount = cloudChamber.pulseCounts[second];
    uint32_t trackNum = MIN(pulseCount - cloudChamber.pulseCounts[second + 1], CLOUDCHAMBER_TRACKS_MAX);

    // The multiplication spreads the seeds of similar pulse counts
    drawCloudChamberTracks(pulseCount * 0x9e3779b1, trackNum, phaseMask, on);
}

static void drawCloudChamber(void)
{
    drawTitleBar(getString(STRING_CLOUD_CHAMBER));

    startCloudChamberUpdate();

    if (cloudChamber.redrawRequested)
    {
        clearCloudChamber();

        uint32_t phaseMask = CLOUDCHAMBER_PHASE_ALL;
        for (uint32_t i = 0; i < CLOUDCHAMBER_PHASE_NUM; i++)
        {
            drawTracks(i, phaseMask, true);

            phaseMask &= ~(1 << ((cloudChamber.phase - i) % CLOUDCHAMBER_PHASE_NUM));
        }
    }
    else if (cloudChamber.stepRequested)
    {
#if defined(DISPLAY_COLOR)
        // The new tracks go first, so that their pixels are not turned off:
        // otherwise, they would blink
        drawTracks(0, CLOUDCHAMBER_PHASE_ALL, true);
#endif

        for (uint32_t i = 1; i <= CLOUDCHAMBER_PHASE_NUM; i++)
            drawTracks(i, 1 << cloudChamber.phase, false);

#if defined(DISPLAY_MONOCHROME)
        drawTracks(0, CLOUDCHAMBER_PHASE_ALL, true);
#endif
    }

    cloudChamber.redrawRequested = false;
    cloudChamber.stepRequested = false;
}

static void onCloudChamberViewEvent(ViewEvent event)
{
    switch (event)
    {
    case EVENT_KEY_RESET:
        showAppsMenu();

        break;

    case EVENT_HEARTBEAT:
        updateCloudChamber();

        break;

    case EVENT_DRAW:
        drawCloudChamber();

        break;

    default:
        onAppEvent(event);

        break;
    }
}

bool isCloudChamberViewShown(void)
{
    return isViewShown(onCloudChamberViewEvent);
}

void showCloudChamberView(void)
{
    // Start without tracks
    for (uint32_t i = 0; i < ARRAY_SIZE(cloudChamber.pulseCounts); i++)
        cloudChamber.pulseCounts[i] = getIndicatedPulseCount();
    cloudChamber.redrawRequested = true;

    showView(onCloudChamberViewEvent);
}

#endif
