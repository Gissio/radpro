/*
 * Rad Pro
 * Settings
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(SETTINGS_H)
#define SETTINGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Settings

enum
{
    RATE_OFF,
    RATE_0_5_USVH,
    RATE_1_USVH,
    RATE_2_USVH,
    RATE_5_USVH,
    RATE_10_USVH,
    RATE_20_USVH,
    RATE_50_USVH,
    RATE_100_USVH,
    RATE_200_USVH,
    RATE_500_USVH,
    RATE_1000_USVH,
    RATE_2000_USVH,
    RATE_5000_USVH,
    RATE_10000_USVH,
    RATE_20000_USVH,

    RATE_NUM,
};

enum
{
    DOSE_OFF,
    DOSE_2_USV,
    DOSE_5_USV,
    DOSE_10_USV,
    DOSE_20_USV,
    DOSE_50_USV,
    DOSE_100_USV,
    DOSE_200_USV,
    DOSE_500_USV,
    DOSE_1000_USV,
    DOSE_2000_USV,
    DOSE_5000_USV,
    DOSE_10000_USV,
    DOSE_20000_USV,
    DOSE_50000_USV,
    DOSE_100000_USV,

    DOSE_NUM,
};

enum
{
    ELECTRIC_FIELD_OFF,
    ELECTRIC_FIELD_50_V_M,
    ELECTRIC_FIELD_100_V_M,
    ELECTRIC_FIELD_200_V_M,
    ELECTRIC_FIELD_500_V_M,
    ELECTRIC_FIELD_1000_V_M,
    ELECTRIC_FIELD_2000_V_M,
    ELECTRIC_FIELD_5000_V_M,

    ELECTRIC_FIELD_NUM,
};

enum
{
    MAGNETIC_FIELD_OFF,
    MAGNETIC_FIELD_1_UT,
    MAGNETIC_FIELD_2_UT,
    MAGNETIC_FIELD_5_UT,
    MAGNETIC_FIELD_10_UT,
    MAGNETIC_FIELD_20_UT,
    MAGNETIC_FIELD_50_UT,
    MAGNETIC_FIELD_100_UT,

    MAGNETIC_FIELD_NUM,
};

enum
{
    DOSE_UNITS_SIEVERTS,
    DOSE_UNITS_REM,
    DOSE_UNITS_ROENTGEN,
    DOSE_UNITS_CPM,
    DOSE_UNITS_CPS,
    DOSE_UNITS_BACKGROUND,

    DOSE_UNITS_NUM,
};

enum
{
    SOURCE_CS137,
    SOURCE_CO60,
    SOURCE_TC99M,
    SOURCE_I131,
    SOURCE_LU177,
    SOURCE_AM241,
    SOURCE_RADIUM,
    SOURCE_URANIUM_ORE,
    SOURCE_URANIUM_GLAZE,
    SOURCE_DEPLETED_URANIUM,
    SOURCE_THORIUM_ORE,
    SOURCE_XRAY_TUBE,
    SOURCE_K40,
    SOURCE_NATURAL_BACKGROUND,

    SOURCE_NUM,
};

enum
{
    INSTANTANEOUSAVERAGING_ADAPTIVEFAST,
    INSTANTANEOUSAVERAGING_ADAPTIVEPRECISION,
    INSTANTANEOUSAVERAGING_60_SECONDS,

    INSTANTANEOUSAVERAGING_NUM,
};

enum
{
    AVERAGING_UNLIMITED,
    AVERAGING_24_HOURS,
    AVERAGING_12_HOURS,
    AVERAGING_6_HOURS,
    AVERAGING_3_HOURS,
    AVERAGING_1_HOUR,
    AVERAGING_30_MINUTES,
    AVERAGING_10_MINUTES,
    AVERAGING_5_MINUTES,
    AVERAGING_1_MINUTE,
    AVERAGING_30_SECONDS,
    AVERAGING_10_SECONDS,
    AVERAGING_5_SECONDS,
    AVERAGING_1_SECOND,
    AVERAGING_TIME_NUM,

    AVERAGING_CONFIDENCE_50 = AVERAGING_TIME_NUM,
    AVERAGING_CONFIDENCE_20,
    AVERAGING_CONFIDENCE_10,
    AVERAGING_CONFIDENCE_5,
    AVERAGING_CONFIDENCE_2,
    AVERAGING_CONFIDENCE_1,

    AVERAGING_NUM,
};

enum
{
    MAGNETIC_FIELD_UNITS_TESLA,
    MAGNETIC_FIELD_UNITS_GAUSS,

    MAGNETIC_FIELD_UNITS_NUM,
};

enum
{
    TUBE_TYPE_J305,
    TUBE_TYPE_M4011,
    TUBE_TYPE_J321,
    TUBE_TYPE_HH614,
    TUBE_TYPE_SBM20,
    TUBE_TYPE_SI3BG,
    TUBE_TYPE_LND7317,

    TUBE_TYPE_NUM,
};

#define TUBE_SENSITIVITY_VALUE_MIN 1.0F
#define TUBE_SENSITIVITY_VALUE_MAX 10000.01F
#define TUBE_SENSITIVITY_VALUE_LOG2_MAX_MIN 13.28771237F
#define TUBE_SENSITIVITY_VALUE_NUM 241
#define TUBE_SENSITIVITY_NUM (TUBE_SENSITIVITY_VALUE_NUM + 1)

#define TUBE_DEADTIMECOMPENSATION_VALUE_MIN 0.000005F
#define TUBE_DEADTIMECOMPENSATION_VALUE_MAX 0.000500F
#define TUBE_DEADTIMECOMPENSATION_VALUE_LOG2_MAX_MIN 6.643856189F
#define TUBE_DEADTIMECOMPENSATION_VALUE_NUM 121
#define TUBE_DEADTIMECOMPENSATION_NUM (TUBE_DEADTIMECOMPENSATION_VALUE_NUM + 1)

#if defined(SIMULATOR)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_M4011
#define TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY 40000
#define TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE 0.5F
#elif defined(FS2011) || defined(FS600) || defined(FS1000)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_HH614
#define TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY 40000
#define TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE 0.5F
#define TUBE_HVPROFILE_ACCURACY_FREQUENCY 2500
#define TUBE_HVPROFILE_ACCURACY_DUTYCYCLE 0.065F
#define TUBE_HVPROFILE_ENERGYSAVING_FREQUENCY 2500
#define TUBE_HVPROFILE_ENERGYSAVING_DUTYCYCLE 0.03F
#elif defined(FS5000)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_M4011
#elif defined(GC01)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_M4011
#if defined(CH32)
#define TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY 9207.16F
#define TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE 0.75F
#elif defined(APM32)
#define TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY 50000.0F
#define TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE 0.5F
#endif
#elif defined(GC03)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_M4011
#define TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY 33000.0F
#define TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE 0.4125F
#elif defined(GMC800)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_M4011
#define TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY 2500
#define TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE 0.163F
#elif defined(UT334A)
#define TUBE_TYPE_DEFAULT TUBE_TYPE_HH614
#endif

enum
{
    TUBE_HVPROFILE_FACTORYDEFAULT,
#if defined(TUBE_HVPROFILE_ACCURACY_FREQUENCY)
    TUBE_HVPROFILE_ACCURACY,
#endif
#if defined(TUBE_HVPROFILE_ENERGYSAVING_FREQUENCY)
    TUBE_HVPROFILE_ENERGYSAVING,
#endif
    TUBE_HVPROFILE_CUSTOM,

    TUBE_HVPROFILE_NUM,
};

enum
{
    TUBE_HVFREQUENCY_1_25_KHZ,
    TUBE_HVFREQUENCY_2_5_KHZ,
    TUBE_HVFREQUENCY_5_KHZ,
    TUBE_HVFREQUENCY_10_KHZ,
    TUBE_HVFREQUENCY_20_KHZ,
    TUBE_HVFREQUENCY_40_KHZ,

    TUBE_HVFREQUENCY_NUM,
};

#define TUBE_HVDUTYCYCLE_MIN 0.0025F
#define TUBE_HVDUTYCYCLE_MAX 0.9F
#define TUBE_HVDUTYCYCLE_STEP 0.0025F
#define TUBE_HVDUTYCYCLE_NUM ((menu_size_t)((TUBE_HVDUTYCYCLE_MAX -   \
                                             TUBE_HVDUTYCYCLE_MIN +   \
                                             TUBE_HVDUTYCYCLE_STEP) / \
                                            TUBE_HVDUTYCYCLE_STEP))

enum
{
    DATALOG_LOGGINGMODE_OFF,
    DATALOG_LOGGINGMODE_60_MINUTES,
    DATALOG_LOGGINGMODE_10_MINUTES,
    DATALOG_LOGGINGMODE_1_MINUTE,
    DATALOG_LOGGINGMODE_10_SECONDS,
    DATALOG_LOGGINGMODE_1_SECOND,

    DATALOG_LOGGINGMODE_NUM,
};

#define DISPLAY_CONTRAST_DEFAULT 4
#define DISPLAY_CONTRAST_NUM 8

enum
{
    DISPLAY_THEME_DAY,
    DISPLAY_THEME_DUSK,
    DISPLAY_THEME_NIGHT,

    DISPLAY_THEME_NUM,
};

enum
{
    DISPLAY_BRIGHTNESS_VERYLOW,
    DISPLAY_BRIGHTNESS_LOW,
    DISPLAY_BRIGHTNESS_MEDIUM,
    DISPLAY_BRIGHTNESS_HIGH,

    DISPLAY_BRIGHTNESS_NUM,
};

enum
{
#if defined(DISPLAY_MONOCHROME)
    DISPLAY_SLEEP_ALWAYS_OFF,
#endif
    DISPLAY_SLEEP_10_SECONDS,
    DISPLAY_SLEEP_30_SECONDS,
    DISPLAY_SLEEP_1_MINUTE,
    DISPLAY_SLEEP_2_MINUTES,
    DISPLAY_SLEEP_5_MINUTES,
    DISPLAY_SLEEP_ALWAYS_ON,

    DISPLAY_SLEEP_NUM,
};

enum
{
    SOUND_PULSETYPE_CLICKS,
    SOUND_PULSETYPE_CHIRPS,
    SOUND_PULSETYPE_BEEPS,

    SOUND_PULSETYPE_NUM,
};

enum
{
    SOUND_PULSEVOLUME_VERYLOW,
    SOUND_PULSEVOLUME_LOW,
    SOUND_PULSEVOLUME_MEDIUM,
    SOUND_PULSEVOLUME_HIGH,

    SOUND_PULSEVOLUME_NUM,
};

enum
{
    SOUND_ALERTSTYLE_SHORT,
    SOUND_ALERTSTYLE_LONG,

    SOUND_ALERTSTYLE_NUM,
};

enum
{
    SOUND_ALERTVOLUME_VERYLOW,
    SOUND_ALERTVOLUME_LOW,
    SOUND_ALERTVOLUME_MEDIUM,
    SOUND_ALERTVOLUME_HIGH,

    SOUND_ALERTVOLUME_NUM,
};

enum
{
    SOUND_VOICEVOLUME_VERYLOW,
    SOUND_VOICEVOLUME_LOW,
    SOUND_VOICEVOLUME_MEDIUM,
    SOUND_VOICEVOLUME_HIGH,

    SOUND_VOICEVOLUME_NUM,
};

enum
{
    RTC_TIMEZONE_M1200,
    RTC_TIMEZONE_M1100,
    RTC_TIMEZONE_M1000,
    RTC_TIMEZONE_M0900,
    RTC_TIMEZONE_M0800,
    RTC_TIMEZONE_M0700,
    RTC_TIMEZONE_M0600,
    RTC_TIMEZONE_M0500,
    RTC_TIMEZONE_M0400,
    RTC_TIMEZONE_M0300,
    RTC_TIMEZONE_M0200,
    RTC_TIMEZONE_M0100,
    RTC_TIMEZONE_P0000,
    RTC_TIMEZONE_P0100,
    RTC_TIMEZONE_P0200,
    RTC_TIMEZONE_P0300,
    RTC_TIMEZONE_P0400,
    RTC_TIMEZONE_P0500,
    RTC_TIMEZONE_P0600,
    RTC_TIMEZONE_P0700,
    RTC_TIMEZONE_P0800,
    RTC_TIMEZONE_P0900,
    RTC_TIMEZONE_P1000,
    RTC_TIMEZONE_P1100,
    RTC_TIMEZONE_P1200,
    RTC_TIMEZONE_P1300,
    RTC_TIMEZONE_P1400,

    RTC_TIMEZONE_NUM,
};

enum
{
    RTC_TIMEFORMAT_24_HOUR,
    RTC_TIMEFORMAT_12_HOUR,

    RTC_TIMEFORMAT_NUM,
};

enum
{
#if defined(BATTERY_REMOVABLE)
    BATTERYTYPE_NI_MH,
    BATTERYTYPE_ALKALINE,
#else
    BATTERYTYPE_LI_ION,
#endif

    BATTERYTYPE_NUM,
};

enum
{
    GAME_STRENGTH_1,
    GAME_STRENGTH_2,
    GAME_STRENGTH_3,
    GAME_STRENGTH_4,
    GAME_STRENGTH_5,
    GAME_STRENGTH_6,
    GAME_STRENGTH_7,
    GAME_STRENGTH_8,

    GAME_STRENGTH_NUM,
};

// Name and size in bits. A field must not cross a 32-bit boundary (checked in
// settings.c): the compiler would add padding, and the offsets would be wrong
#define SETTINGS_FIELDS(FIELD) \
    FIELD(empty, 1)                    \
                                       \
    FIELD(pulseSound, 1)               \
    FIELD(pulseVibration, 1)           \
    FIELD(pulseLED, 1)                 \
    FIELD(pulseDisplayFlash, 1)        \
    FIELD(pulseThreshold, 4)           \
                                       \
    FIELD(source, 4)                   \
    FIELD(doseUnits, 3)                \
    FIELD(secondaryDoseUnits, 3)       \
    FIELD(instantaneousAveraging, 3)   \
    FIELD(averaging, 5)                \
    FIELD(magneticFieldUnits, 1)       \
                                       \
    FIELD(rateWarning, 4)              \
    FIELD(doseWarning, 4)              \
    FIELD(rateAlarm, 4)                \
    FIELD(doseAlarm, 4)                \
    FIELD(electricFieldAlarm, 3)       \
    FIELD(magneticFieldAlarm, 3)       \
    FIELD(alertSound, 1)               \
    FIELD(alertVoice, 1)               \
    FIELD(alertVibration, 1)           \
    FIELD(alertPulseLED, 1)            \
    FIELD(alertDisplayFlash, 1)        \
                                       \
    FIELD(tubeType, 4)                 \
    FIELD(reserved, 5)                 \
    FIELD(tubeSensitivity, 8)          \
    FIELD(tubeDeadTimeCompensation, 7) \
    FIELD(tubeHVProfile, 2)            \
    FIELD(tubeHVFrequency, 3)          \
    FIELD(tubeHVDutyCycle, 9)          \
                                       \
    FIELD(loggingMode, 3)              \
                                       \
    FIELD(displayContrast, 3)          \
    FIELD(displayTheme, 2)             \
    FIELD(displayBrightness, 2)        \
    FIELD(displaySleep, 3)             \
                                       \
    FIELD(soundPulseStyle, 2)          \
    FIELD(soundPulseVolume, 2)         \
    FIELD(soundAlertStyle, 1)          \
    FIELD(soundAlertVolume, 2)         \
    FIELD(soundVoiceVolume, 2)         \
                                       \
    FIELD(rtcTimeZone, 5)              \
    FIELD(rtcTimeFormat, 1)            \
                                       \
    FIELD(powerBatteryType, 1)         \
    FIELD(powerUSBAutoPowerOn, 1)      \
                                       \
    FIELD(unused, 1) /* Data mode */   \
                                       \
    FIELD(gameStrength, 3)

#define SETTINGS_BITFIELD(name, size) unsigned int name : size;
#define SETTINGS_BITS(name, size) char name[size];

typedef struct
{
    SETTINGS_FIELDS(SETTINGS_BITFIELD)
} Settings;

// One char per bit, to get the position of a setting at compile time
typedef struct
{
    SETTINGS_FIELDS(SETTINGS_BITS)
} SettingsBits;

#define SETTING_OFFSET(name) offsetof(SettingsBits, name)
#define SETTING_SIZE(name) sizeof(((SettingsBits *)0)->name)

extern Settings settings;

extern const struct Menu settingsMenu;

uint32_t getSetting(uint32_t offset, uint32_t size);
void setSetting(uint32_t offset, uint32_t size, uint32_t value);

void initSettings(void);
void resetSettings(void);

void saveSettings(void);

void showSettingsMenu(void);

#endif
