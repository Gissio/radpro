/*
 * Rad Pro
 * UI cloud chamber
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(APP_CLOUDCHAMBER)

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "../system/cmath.h"
#include "../ui/cloudchamber.h"
#include "../ui/draw.h"

#if defined(DISPLAY_COLOR)
#define CLOUDCHAMBER_PIXEL_SIZE 2
#else
#define CLOUDCHAMBER_PIXEL_SIZE 1
#endif

#define CLOUDCHAMBER_WIDTH (CONTENT_WIDTH / CLOUDCHAMBER_PIXEL_SIZE)
#define CLOUDCHAMBER_HEIGHT (CONTENT_HEIGHT / CLOUDCHAMBER_PIXEL_SIZE)

#if defined(DISPLAY_COLOR)
// Pixels drawn in this update, one bit each. They share the text buffer, so no
// text can be drawn in the meantime.
#define CLOUDCHAMBER_DRAWN_SIZE ((CLOUDCHAMBER_WIDTH * CLOUDCHAMBER_HEIGHT + 7) / 8)

#if !defined(SIMULATOR)
extern mr_t mr;

#define drawnPixels ((uint8_t *)mr.buffer)
#else
// The simulator has no text buffer
static uint8_t drawnPixels[CLOUDCHAMBER_DRAWN_SIZE];
#endif
#endif

#define CLOUDCHAMBER_THIN_LENGTH 30
#define CLOUDCHAMBER_THICK_LENGTH 7
#define CLOUDCHAMBER_THICK_PROBABILITY 90 // Of 256: 35%

static void setCloudChamberColor(bool on)
{
#if defined(DISPLAY_COLOR)
    setFillColor(on ? COLOR_CLOUDCHAMBER_TRACK : COLOR_CLOUDCHAMBER_BACKGROUND);
#else
    setFillColor(on ? COLOR_INSTRUMENT_ENHANCED_SECONDARY : COLOR_CONTAINER_BACKGROUND);
#endif
}

void startCloudChamberUpdate(void)
{
#if defined(DISPLAY_COLOR)
    memset(drawnPixels, 0, CLOUDCHAMBER_DRAWN_SIZE);
#endif
}

void clearCloudChamber(void)
{
    setCloudChamberColor(false);
    drawRectangle(&contentRectangle);
}

static uint32_t getNextRandom(uint32_t value)
{
    // xorshift32
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;

    return value;
}

static void drawCloudChamberPixel(int32_t x, int32_t y, uint32_t phaseMask)
{
    if (((uint32_t)x >= CLOUDCHAMBER_WIDTH) ||
        ((uint32_t)y >= CLOUDCHAMBER_HEIGHT))
        return;

    // Every pixel has a fixed phase, spread like noise
    uint32_t hash = (x + (y << 8)) * 0x9e3779b1;
    hash = (hash ^ (hash >> 15)) * 0x85ebca77;
    if (!((phaseMask >> (hash >> 30)) & 1))
        return;

#if defined(DISPLAY_COLOR)
    // Draw every pixel once
    uint32_t index = x + y * CLOUDCHAMBER_WIDTH;
    uint8_t *drawn = &drawnPixels[index >> 3];
    uint32_t drawnMask = 1 << (index & 7);
    if (*drawn & drawnMask)
        return;
    *drawn |= drawnMask;
#endif

    drawRectangle(&(mr_rectangle_t){CONTENT_LEFT + x * CLOUDCHAMBER_PIXEL_SIZE,
                                    CONTENT_TOP + y * CLOUDCHAMBER_PIXEL_SIZE,
                                    CLOUDCHAMBER_PIXEL_SIZE,
                                    CLOUDCHAMBER_PIXEL_SIZE});
}

void drawCloudChamberTracks(uint32_t seed, uint32_t trackNum, uint32_t phaseMask, bool on)
{
    setCloudChamberColor(on);

    for (; trackNum; trackNum--)
    {
        seed = getNextRandom(seed);
        int32_t x = ((seed & 0xffff) * CLOUDCHAMBER_WIDTH) >> 16;
        int32_t y = ((seed >> 16) * CLOUDCHAMBER_HEIGHT) >> 16;

        seed = getNextRandom(seed);
        bool thick = (seed & 0xff) < CLOUDCHAMBER_THICK_PROBABILITY;
        int32_t length = thick ? CLOUDCHAMBER_THICK_LENGTH : CLOUDCHAMBER_THIN_LENGTH;
        int32_t dx = (int32_t)((((seed >> 8) & 0xfff) * (2 * length + 1)) >> 12) - length;
        int32_t dy = (int32_t)(((seed >> 20) * (2 * length + 1)) >> 12) - length;

        // Bresenham's line algorithm
        int32_t stepX = (dx < 0) ? -1 : 1;
        int32_t stepY = (dy < 0) ? -1 : 1;
        dx = abs(dx);
        dy = abs(dy);
        int32_t error = dx - dy;

        for (int32_t i = MAX(dx, dy); i >= 0; i--)
        {
            drawCloudChamberPixel(x, y, phaseMask);
            if (thick)
                drawCloudChamberPixel(x + (dy > dx), y + (dy <= dx), phaseMask);

            int32_t error2 = 2 * error;
            if (error2 > -dy)
            {
                error -= dy;
                x += stepX;
            }
            if (error2 < dx)
            {
                error += dx;
                y += stepY;
            }
        }
    }
}

#endif
