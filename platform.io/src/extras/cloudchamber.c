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

#include "../extras/cloudchamber.h"
#include "../measurements/pulses.h"
#include "../peripherals/display.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../ui/apps.h"
#include "../ui/cloudchamber.h"
#include "../ui/system.h"
#include "../ui/view.h"

#define CLOUDCHAMBER_TRACKS_MAX 200 // Per second

// Each second draws one track per pulse, and turns off a quarter of the
// pixels of the tracks of the previous seconds. The tracks are not stored:
// they are drawn again from their random seed.
static struct
{
    uint32_t pulseCount;

    bool clearRequested;
    bool stepRequested;

    uint32_t phase;
    uint32_t seed;
    uint32_t trackNum;
    struct
    {
        uint32_t seed;
        uint32_t trackNum;
    } seconds[CLOUDCHAMBER_PHASE_NUM];
} cloudChamber;

static void updateCloudChamber(void)
{
    uint32_t pulseCount = getTubePulseCount();
    cloudChamber.trackNum = MIN(pulseCount - cloudChamber.pulseCount, CLOUDCHAMBER_TRACKS_MAX);
    cloudChamber.pulseCount = pulseCount;

    cloudChamber.stepRequested = true;

    // The tracks on the display were lost
    if (isLockModeEnabled() || !isDisplayEnabled())
        cloudChamber.clearRequested = true;
}

static void drawCloudChamber(void)
{
    drawTitleBar(getString(STRING_CLOUD_CHAMBER));

    if (cloudChamber.clearRequested)
    {
        cloudChamber.clearRequested = false;
        cloudChamber.stepRequested = false;

        cloudChamber.seed = ~cloudChamber.pulseCount;
        memset(cloudChamber.seconds, 0, sizeof(cloudChamber.seconds));

        clearCloudChamber();
    }

    if (!cloudChamber.stepRequested)
        return;
    cloudChamber.stepRequested = false;

    uint32_t phase = cloudChamber.phase;
    for (uint32_t i = 0; i < CLOUDCHAMBER_PHASE_NUM; i++)
        drawCloudChamberTracks(cloudChamber.seconds[i].seed, cloudChamber.seconds[i].trackNum, phase);

    // The oldest second is now completely off
    cloudChamber.seconds[phase].seed = cloudChamber.seed;
    cloudChamber.seconds[phase].trackNum = cloudChamber.trackNum;
    cloudChamber.seed = drawCloudChamberTracks(cloudChamber.seed, cloudChamber.trackNum, CLOUDCHAMBER_PHASE_NUM);

    cloudChamber.phase = (phase + 1) % CLOUDCHAMBER_PHASE_NUM;
}

static void onCloudChamberViewEvent(ViewEvent event)
{
    switch (event)
    {
    case EVENT_KEY_BACK:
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
        break;
    }
}

void showCloudChamberView(void)
{
    cloudChamber.pulseCount = getTubePulseCount();
    cloudChamber.clearRequested = true;

    showView(onCloudChamberViewEvent);
}

#endif
