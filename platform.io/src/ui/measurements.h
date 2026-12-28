/*
 * Rad Pro
 * UI measurements
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(UI_MEASUREMENTS_H)
#define UI_MEASUREMENTS_H

#include <stdint.h>

typedef enum
{
    MEASUREMENTSTYLE_NORMAL,
    MEASUREMENTSTYLE_WARNING,
    MEASUREMENTSTYLE_ALARM,
    MEASUREMENTSTYLE_DONE,
} MeasurementStyle;

void drawMeasurementValue(const char *valueString, const char *unitString, float confidence, MeasurementStyle style);
void drawMeasurementAlert(const char *alertString);
void drawMeasurementInfo(const char *keyString, const char *valueString, const char *unitString, MeasurementStyle style);
#if defined(EMFMETER)
#define MEASUREMENT_INFO_ROWS 3

void drawMeasurementInfoRow(uint32_t row, const char *keyString, const char *valueString, const char *unitString, MeasurementStyle style);
#endif
void drawMeasurementBar(float value, int32_t minExponent, float warningValue, float alarmValue);

#endif
