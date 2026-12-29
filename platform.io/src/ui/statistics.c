/*
 * Rad Pro
 * UI statistics
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../measurements/pulses.h"
#include "../system/cstring.h"
#include "../system/power.h"
#include "../system/system.h"
#include "../ui/draw.h"
#include "../ui/statistics.h"
#include "../ui/system.h"

#define STATISTICS_LINE_HEIGHT FONT_SMALL_LINE_HEIGHT
#define STATISTICS_LINES_HEIGHT (STATISTICS_LINE_NUM * STATISTICS_LINE_HEIGHT)
#define STATISTICS_TOPMARGIN_HEIGHT ((CONTENT_HEIGHT - STATISTICS_LINES_HEIGHT) / 2)
#define STATISTICS_BOTTOMMARGIN_HEIGHT (CONTENT_HEIGHT - STATISTICS_TOPMARGIN_HEIGHT - STATISTICS_LINES_HEIGHT)
#define STATISTICS_KEY_LEFT 0
#define STATISTICS_KEY_OFFSETX PADDING_LEFT
#define STATISTICS_VALUE_GAP (FONT_SMALL_LINE_HEIGHT / 3)

static cstring statisticsKeyStrings[] = {
#if defined(DISPLAY_LANDSCAPE)
    STRING_TUBE_LIFE,
    STRING_PULSES,
    STRING_DEAD_TIME,
    STRING_DEVICE_ID,
    STRING_EMPTY,
    STRING_BATTERY,
#elif defined(DISPLAY_PORTRAIT)
    STRING_TUBE,
    STRING_LIFE,
    STRING_PULSES,
    STRING_DEAD_TIME,
    STRING_EMPTY,
    STRING_DEVICE,
    STRING_ID,
    STRING_EMPTY,
    STRING_BATTERY,
#endif
};

enum
{
    STATISTICS_TITLE,
    STATISTICS_TUBE_TIME,
    STATISTICS_TUBE_PULSES,
    STATISTICS_DEAD_TIME,
    STATISTICS_DEVICEID_1,
    STATISTICS_DEVICEID_2,
    STATISTICS_VOLTAGE,
};

static const uint8_t statisticsType[] = {
#if defined(DISPLAY_LANDSCAPE)
    STATISTICS_TUBE_TIME,
    STATISTICS_TUBE_PULSES,
    STATISTICS_DEAD_TIME,
    STATISTICS_DEVICEID_1,
    STATISTICS_DEVICEID_2,
    STATISTICS_VOLTAGE,
#elif defined(DISPLAY_PORTRAIT)
    STATISTICS_TITLE,
    STATISTICS_TUBE_TIME,
    STATISTICS_TUBE_PULSES,
    STATISTICS_DEAD_TIME,
    STATISTICS_TITLE,
    STATISTICS_TITLE,
    STATISTICS_DEVICEID_1,
    STATISTICS_DEVICEID_2,
    STATISTICS_VOLTAGE,
#endif
};

#define STATISTICS_LINE_NUM sizeof(statisticsType)

void drawStatistics(void)
{
    drawTitleBar(getString(STRING_STATISTICS));

    setFont(font_small);

    char valueString[32];

    mr_rectangle_t rectangle;
    mr_point_t offset;

    uint32_t y = CONTENT_TOP;

    for (uint32_t i = 0; i < STATISTICS_LINE_NUM; i++)
    {
        const char *value = valueString;
        const char *unitString = "";
        strclr(valueString);

        switch (statisticsType[i])
        {
        case STATISTICS_TITLE:
            break;

        case STATISTICS_TUBE_TIME:
            strcatTime(valueString, getTubeTime());

            break;

        case STATISTICS_TUBE_PULSES:
            strcatUInt32(valueString, getTubePulseCount(), 0);

            break;

        case STATISTICS_DEAD_TIME:
        {
            float deadTime = getTubeDeadTime();
            if (deadTime >= 0.064F)
                strcpy(valueString, getString(STRING_NOVALUE));
            else
            {
                strcpy(valueString, getString(STRING_LESSTHAN));
                strcatFloat(valueString, 1000000 * deadTime, 1);
                unitString = " " STRING_MICROSECONDS;
            }

            break;
        }

        case STATISTICS_DEVICEID_1:
            getDeviceId(valueString);
            valueString[12] = '\0';

            break;

        case STATISTICS_DEVICEID_2:
            getDeviceId(valueString);
            value += 12;

            break;

        case STATISTICS_VOLTAGE:
            strcatFloat(valueString, getBatteryVoltage(), 3);
            unitString = " " STRING_VOLT_UNIT;

            break;
        }

        // The value is right-aligned, the key gets the remaining width
        int32_t keyWidth = CONTENT_WIDTH;
        if (statisticsType[i] != STATISTICS_TITLE)
        {
            keyWidth -= PADDING_RIGHT + STATISTICS_VALUE_GAP + getTextWidth(value) + getTextWidth(unitString);
            if (keyWidth < 0)
                keyWidth = 0;
        }

        // Key
        rectangle = (mr_rectangle_t){
            STATISTICS_KEY_LEFT,
            y,
            keyWidth,
            STATISTICS_LINE_HEIGHT,
        };

        offset = (mr_point_t){
            STATISTICS_KEY_OFFSETX,
            0,
        };
        if (i == 0)
        {
            rectangle.height += STATISTICS_TOPMARGIN_HEIGHT;
            offset.y += STATISTICS_TOPMARGIN_HEIGHT;
            y += STATISTICS_TOPMARGIN_HEIGHT;
        }
        else if (i == (STATISTICS_LINE_NUM - 1))
            rectangle.height += STATISTICS_BOTTOMMARGIN_HEIGHT;

        setStrokeColor((statisticsType[i] == STATISTICS_TITLE) ? COLOR_ELEMENT_ACTIVE : COLOR_ELEMENT_NEUTRAL);
        drawText(getString(statisticsKeyStrings[i]), &rectangle, &offset);

        // Value
        if (statisticsType[i] != STATISTICS_TITLE)
        {
            rectangle.x = keyWidth;
            rectangle.width = CONTENT_WIDTH - keyWidth;
            offset.x = STATISTICS_VALUE_GAP;
            drawValueAndUnit(value, unitString, &rectangle, &offset, COLOR_INSTRUMENT_ENHANCED_SECONDARY);
        }

        y += STATISTICS_LINE_HEIGHT;
    }
}
