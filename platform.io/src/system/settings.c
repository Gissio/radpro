/*
 * Rad Pro
 * Settings
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#if defined(SIMULATOR)
#include <time.h>
#endif

#include "../extras/game.h"
#include "../extras/rng.h"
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
#include "../system/statistics.h"
#include "../system/system.h"
#include "../ui/menu.h"

static const Menu settingsMenu;

// Settings

Settings settings;

static const Settings defaultSettings = {
    .pulseSound = true,
    .pulseLED = true,

    .secondaryDoseUnits = DOSE_UNITS_CPM,

#if defined(RADPRO_RAW_COUNTER)
    .doseUnits = DOSE_UNITS_CPS,
    .instantaneousAveraging = INSTANTANEOUSAVERAGING_ADAPTIVEFAST,
#else
    .rateWarning = RATE_1_USVH,
    .rateAlarm = RATE_10_USVH,
    .tubeType = TUBE_TYPE_DEFAULT,
    .loggingMode = DATALOG_LOGGINGMODE_10_MINUTES,
#endif
    .alertSound = true,
    .alertVoice = true,
    .alertVibration = true,
    .alertPulseLED = true,
    .alertDisplayFlash = true,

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

#if !defined(RADPRO_RAW_COUNTER) || defined(H240_STANDBY_FLASH_WRITE)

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
#if defined(H240_STANDBY_FLASH_WRITE)
    uint32_t commit;
#endif
} State;

#if defined(H240_STANDBY_FLASH_WRITE)
#define H240_STATE_COMMITTED 0U
_Static_assert(offsetof(State, commit) % FLASH_WORD_SIZE == 0, "Settings commit must be word-aligned");
#endif

static uint32_t stateOffset;

#define STATES_PAGE_SIZE FLASH_PAGE_SIZE
#define STATES_PAGE_LASTSTATE_OFFSET ((STATES_PAGE_ID_OFFSET / sizeof(State)) * sizeof(State))
#define STATES_PAGE_ID_OFFSET (STATES_PAGE_SIZE - STATES_PAGE_ID_SIZE)
#define STATES_PAGE_ID_SIZE 8

#if defined(H240_STANDBY_FLASH_WRITE)
// Separate experimental H240 states from the pre-merge settings layout.
static const uint8_t statesPageId[STATES_PAGE_ID_SIZE] = {'H', '2', '4', '0', 's', 't', '0', '1'};
#else
static const uint8_t statesPageId[STATES_PAGE_ID_SIZE] = SETTINGS_VERSION;
#endif

static bool validateState(const State *state)
{
    const Settings *s = &state->settings;

    return (!s->empty &&
#if defined(H240_STANDBY_FLASH_WRITE)
            (state->commit == H240_STATE_COMMITTED) &&
            (s->doseUnits == DOSE_UNITS_CPS || s->doseUnits == DOSE_UNITS_CPM) &&
            (s->secondaryDoseUnits == DOSE_UNITS_CPS || s->secondaryDoseUnits == DOSE_UNITS_CPM) &&
            (s->instantaneousAveraging < INSTANTANEOUSAVERAGING_NUM) &&
#endif
            (s->source < SOURCE_NUM) &&
            // Standard profiles can remap legacy instantaneous modes.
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

#if defined(H240_STANDBY_FLASH_WRITE)
    stateOffset = 0;
#endif

    // Find last state
    for (uint32_t offset = 0; offset < STATES_PAGE_LASTSTATE_OFFSET; offset += sizeof(State))
    {
        const State *state = (const State *)(page + offset);
#if defined(H240_STANDBY_FLASH_WRITE)
        // An interrupted write may have consumed the slot without committing it.
        for (size_t i = 0; i < sizeof(State); ++i)
            if (page[offset + i] != UINT8_MAX)
            {
                stateOffset = offset + sizeof(State);
                break;
            }
#endif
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
#if defined(H240_STANDBY_FLASH_WRITE)
    if (stateOffset >= STATES_PAGE_LASTSTATE_OFFSET)
    {
        if (!eraseFlash(STATES_BASE) ||
            !writeFlash(STATES_BASE + STATES_PAGE_ID_OFFSET, statesPageId, STATES_PAGE_ID_SIZE))
            return;
        stateOffset = 0;
    }

    uint32_t address = STATES_BASE + stateOffset;
    const uint8_t *bytes = (const uint8_t *)state;
    // A partially programmed commit word must not validate a slot.
    const size_t commit = offsetof(State, commit);
    if (writeFlash(address, bytes, commit))
        writeFlash(address + commit, bytes + commit, FLASH_WORD_SIZE);
#else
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
#endif

    stateOffset += sizeof(State);
}

#endif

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

#if !defined(RADPRO_RAW_COUNTER) || defined(H240_STANDBY_FLASH_WRITE)
    // Load state
    const State *state = loadLatestState();
    if (state)
    {
        *getTubeDose() = state->tube;
        *getCumulativeDose() = state->dose;
        settings = state->settings;
    }
#endif
}

void resetSettings(void)
{
    selectMenuItem(&settingsMenu, 0);
}

void saveSettings(void)
{
#if !defined(RADPRO_RAW_COUNTER) || defined(H240_STANDBY_FLASH_WRITE)
    State state = {
        .tube = *getTubeDose(),
        .dose = *getCumulativeDose(),
        .settings = settings,
#if defined(H240_STANDBY_FLASH_WRITE)
        .commit = H240_STATE_COMMITTED,
#endif
    };

    appendState(&state);
#endif
}

// Settings menu

static const ViewOption settingsMenuOptions[] = {
    {STRING_PULSES, showPulsesMenu},
#if !defined(RADPRO_RAW_COUNTER)
    {STRING_ALERTS, showAlertsMenu},
#endif
    {STRING_MEASUREMENTS, showMeasurementsMenu},
#if !defined(RADPRO_RAW_COUNTER)
    {STRING_GEIGER_TUBE, showTubeMenu},
    {STRING_DATALOG, showDatalogMenu},
#endif
    {STRING_DISPLAY, showDisplayMenu},
#if defined(SOUND)
    {STRING_SOUND, showSoundMenu},
#endif
#if !defined(RADPRO_RAW_COUNTER) || defined(CA32)
    {STRING_DATE_AND_TIME, showRTCMenu},
#endif
#if defined(POWER_MENU)
    {STRING_POWER, showPowerMenu},
#endif
#if !defined(H240)
    {STRING_RANDOM_GENERATOR, showRNGMenu},
#endif
#if defined(GAME)
    {STRING_GAME, showGameMenu},
#endif
#if !defined(RADPRO_RAW_COUNTER)
    {STRING_STATISTICS, showStatisticsView},
#endif
};

static const char *onSettingsMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    *menuStyle = MENUSTYLE_SUBMENU;

    return getString(settingsMenuOptions[index].title);
}

static void onSettingsMenuSelect(menu_size_t index)
{
    settingsMenuOptions[index].showView();
}

static MenuState settingsMenuState;

static const Menu settingsMenu = {
    STRING_SETTINGS,
    &settingsMenuState,
    ARRAY_SIZE(settingsMenuOptions),
    onSettingsMenuGetOption,
    onSettingsMenuSelect,
    setMeasurementView,
};

void showSettingsMenu(void)
{
    showMenu(&settingsMenu);
}
