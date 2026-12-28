/*
 * Rad Pro
 * Settings
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <stdbool.h>
#if defined(SIMULATOR)
#include <time.h>
#endif

#include "../measurements/cumulative.h"
#include "../measurements/datalog.h"
#include "../measurements/measurements.h"
#include "../peripherals/display.h"
#include "../peripherals/flash.h"
#include "../peripherals/rtc.h"
#include "../peripherals/sound.h"
#include "../peripherals/tube.h"
#include "../system/cmath.h"
#include "../system/power.h"
#include "../system/settings.h"
#include "../system/system.h"
#include "../ui/apps.h"
#include "../ui/menu.h"

// Settings

Settings settings;

#define SETTINGS_CHECK_FIELD(name, size)                                                      \
    _Static_assert((SETTING_OFFSET(name) / 32) == ((SETTING_OFFSET(name) + (size) - 1) / 32), \
                   #name " must not cross a 32-bit boundary");
SETTINGS_FIELDS(SETTINGS_CHECK_FIELD)

// Access by position, for the menus

uint32_t getSetting(uint32_t offset, uint32_t size)
{
    const unsigned int *words = (const unsigned int *)&settings;

    return (words[offset / 32] >> (offset % 32)) & ((1U << size) - 1);
}

void setSetting(uint32_t offset, uint32_t size, uint32_t value)
{
    unsigned int *word = (unsigned int *)&settings + offset / 32;
    uint32_t mask = ((1U << size) - 1) << (offset % 32);

    *word = (*word & ~mask) | ((value << (offset % 32)) & mask);
}

static const Settings defaultSettings = {
    .pulseSound = true,
    .pulseLED = true,

    .secondaryDoseUnits = DOSE_UNITS_CPM,

    .rateWarning = RATE_1_USVH,
    .rateAlarm = RATE_10_USVH,
    .alertSound = true,
    .alertVoice = true,
    .alertVibration = true,
    .alertPulseLED = true,
    .alertDisplayFlash = true,

    .tubeType = TUBE_TYPE_DEFAULT,

    .loggingMode = DATALOG_LOGGINGMODE_10_MINUTES,

    .displayContrast = DISPLAY_CONTRAST_DEFAULT,
#if defined(SIMULATOR)
    .displayBrightness = DISPLAY_BRIGHTNESS_HIGH,
#else
    .displayBrightness = DISPLAY_BRIGHTNESS_MEDIUM,
#endif
    .displaySleep = DISPLAY_SLEEP_30_SECONDS,

#if defined(BUZZER_VOLUME)
    .soundPulseVolume = SOUND_PULSEVOLUME_HIGH,
#endif
#if defined(BUZZER_VOLUME) || defined(VOICE)
    .soundAlertVolume = SOUND_ALERTVOLUME_HIGH,
#endif
#if defined(VOICE)
    .soundAlertStyle = SOUND_ALERTSTYLE_LONG,
    .soundVoiceVolume = SOUND_VOICEVOLUME_HIGH,
#endif

    .rtcTimeZone = RTC_TIMEZONE_P0000,
};

// State

typedef
#if defined(__GNUC__)
    __attribute__((aligned(8)))
#elif defined(_MSC_VER)
    __declspec(align(8))
#endif
    struct
{
    Dose tube;
    Dose dose;
    Settings settings;
} State;

static uint32_t stateOffset;

#define STATES_PAGE_SIZE FLASH_PAGE_SIZE
#define STATES_PAGE_LASTSTATE_OFFSET ((STATES_PAGE_ID_OFFSET / sizeof(State)) * sizeof(State))
#define STATES_PAGE_ID_OFFSET (STATES_PAGE_SIZE - STATES_PAGE_ID_SIZE)
#define STATES_PAGE_ID_SIZE 8

static const uint8_t statesPageId[STATES_PAGE_ID_SIZE] = SETTINGS_VERSION;

static bool validateState(const State *state)
{
    const Settings *s = &state->settings;

    return (!s->empty &&
            (s->source < SOURCE_NUM) &&
            (s->doseUnits < DOSE_UNITS_NUM) &&
            (s->secondaryDoseUnits < DOSE_UNITS_NUM) &&
            (s->instantaneousAveraging < INSTANTANEOUSAVERAGING_NUM) &&
            (s->averaging < AVERAGING_NUM) &&
            (s->tubeType < TUBE_TYPE_NUM) &&
            (s->tubeSensitivity < TUBE_SENSITIVITY_NUM) &&
            (s->tubeDeadTimeCompensation < TUBE_DEADTIMECOMPENSATION_NUM) &&
#if defined(TUBE_HV_PWM)
            (s->tubeHVProfile < TUBE_HVPROFILE_NUM) &&
            (s->tubeHVFrequency < TUBE_HVFREQUENCY_NUM) &&
            (s->tubeHVDutyCycle < TUBE_HVDUTYCYCLE_NUM) &&
#endif
            (s->loggingMode < DATALOG_LOGGINGMODE_NUM) &&
#if defined(DISPLAY_COLOR)
            (s->displayTheme < DISPLAY_THEME_NUM) &&
#endif
            (s->displaySleep < DISPLAY_SLEEP_NUM) &&
            (s->soundPulseStyle < SOUND_PULSETYPE_NUM) &&
            (s->rtcTimeZone < RTC_TIMEZONE_NUM) &&
            (s->powerBatteryType < BATTERYTYPE_NUM));
}

static const State *loadLatestState(void)
{
    const State *lastState = NULL;
    stateOffset = STATES_PAGE_LASTSTATE_OFFSET;

    const uint8_t *page = readFlash(STATES_BASE, STATES_SIZE);

    // Validate page
    for (uint32_t i = 0; i < STATES_PAGE_ID_SIZE; i++)
        if (page[STATES_PAGE_ID_OFFSET + i] != statesPageId[i])
            return NULL;

    // Find last state
    for (uint32_t offset = 0; offset < STATES_PAGE_LASTSTATE_OFFSET; offset += sizeof(State))
    {
        const State *state = (const State *)(page + offset);
        if (validateState(state))
        {
            lastState = state;

            stateOffset = offset + sizeof(State);
        }
    }

    return lastState;
}

static void appendState(const State *state)
{
    // A failed write leaves its slot non-erased (e.g. an interrupted
    // save, found again on the next boot), so retry once on a freshly
    // erased page instead of losing this save. If the retry fails too,
    // the next save goes to the following (still erased) slot.
    if ((stateOffset >= STATES_PAGE_LASTSTATE_OFFSET) ||
        !writeFlash(STATES_BASE + stateOffset, (const uint8_t *)state, sizeof(State)))
    {
        eraseFlash(STATES_BASE);
        writeFlash(STATES_BASE + STATES_PAGE_ID_OFFSET, statesPageId, STATES_PAGE_ID_SIZE);

        stateOffset = 0;
        writeFlash(STATES_BASE, (const uint8_t *)state, sizeof(State));
    }

    stateOffset += sizeof(State);
}

void initSettings(void)
{
    // Default settings
    settings = defaultSettings;

#if defined(SIMULATOR)
    // Local UTC offset including DST, rounded to the nearest hour
    time_t unixTime = time(NULL);
    struct tm *localTM = localtime(&unixTime);
    RTCDateTime localDateTime = {
        .year = localTM->tm_year + 1900,
        .month = localTM->tm_mon + 1,
        .day = localTM->tm_mday,
        .hour = localTM->tm_hour,
        .minute = localTM->tm_min,
        .second = localTM->tm_sec,
    };
    int32_t utcOffset = (int32_t)(getTimeFromDateTime(&localDateTime) - (uint32_t)unixTime);
    setDeviceTimeZone(utcOffset / 3600.0F);
#endif

    // Load state
    const State *state = loadLatestState();
    if (state)
    {
        *getTubeDose() = state->tube;
        *getCumulativeDose() = state->dose;
        settings = state->settings;
    }
}

void saveSettings(void)
{
    State state = {
        *getTubeDose(),
        *getCumulativeDose(),
        settings,
    };

    appendState(&state);
}

// Settings menu

static const Menu *const settingsMenuOptions[] = {
    &pulsesMenu,
    &alertsMenu,
    &measurementsMenu,
    &tubeMenu,
    &datalogMenu,
    &displayMenu,
#if defined(SOUND)
    &soundMenu,
#endif
    &rtcMenu,
#if defined(POWER_MENU)
    &powerMenu,
#endif
};

static MenuState settingsMenuState;

static const Menu settingsMenu = {
    .title = STRING_SETTINGS,
    .state = &settingsMenuState,
    MENU_SUBMENUS(settingsMenuOptions),
    .onBack = showAppsMenu,
};

void resetSettings(void)
{
    // All menus below the settings menu
    resetMenu(&settingsMenu);
}

void showSettingsMenu(void)
{
    showMenu(&settingsMenu);
}
