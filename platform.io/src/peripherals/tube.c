/*
 * Rad Pro
 * Tube
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include <limits.h>

#include "../measurements/pulses.h"
#include "../peripherals/tube.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../ui/system.h"

#define SOURCE_FACTOR_DATA_MIN 0.125F
#define SOURCE_FACTOR_DATA_SCALE 36

static cstring tubeTypeStrings[] = {
    STRING_J305,
    STRING_M4011,
    STRING_J321,
    STRING_HH614,
    STRING_SBM20,
    STRING_SI3BG,
    STRING_LND7317,
};

static const float tubeSensitivities[] = {
    135.200F,
    108.345F,
    30.157F,
    106.105F,
    3.267F,
    252.567F,
};

static const uint8_t tubeSourceFactors[][14] = {
    {108, 113, 204, 107, 172, 236, 111, 117, 124, 123, 113, 196, 110, 123},
    {108, 113, 204, 107, 173, 236, 111, 118, 124, 123, 113, 196, 110, 123},
    {108, 124, 156, 93, 113, 185, 106, 106, 106, 112, 62, 153, 125, 112},
    {108, 95, 169, 103, 126, 207, 100, 105, 110, 110, 100, 198, 92, 108},
    {108, 125, 153, 93, 113, 77, 107, 106, 108, 112, 89, 0, 128, 109},
    {108, 107, 154, 104, 127, 167, 107, 111, 114, 113, 108, 161, 107, 115},
};

#if defined(TUBE_HV_PWM)
static const Menu hvCustomProfileMenu;

static struct
{
    float pwmFrequency;
    float pwmDutyCycle;
} tube;

static float getTubeHVFrequencyForIndex(uint32_t index);
static float getTubeHVDutyCycleForIndex(uint32_t index);

static const Menu hvProfilesMenu;
#endif

volatile uint32_t tubePulseCount;
volatile uint32_t tubeRandomBits;
volatile uint32_t tubeDeadTime;

void initTube(void)
{
#if defined(TUBE_HV_PWM)
    tube.pwmFrequency = getTubeHVFrequencyForIndex(settings.tubeHVFrequency);
    tube.pwmDutyCycle = getTubeHVDutyCycleForIndex(settings.tubeHVDutyCycle);
#endif

    tubeDeadTime = USHRT_MAX;

    initTubeHardware();
}

#if defined(TUBE_HV_PWM)
void resetTube(void)
{
    // Not a submenu of the tube menu
    resetMenu(&hvCustomProfileMenu);
}
#endif

// Logarithmic scale (logStep is a natural log: scale log2 steps by LN2 at compile time)

NOINLINE static float getLogScaleValue(float min, float logStep, int32_t index)
{
    return min * expf((float)index * logStep);
}

// Tube sensitivity

NOINLINE static uint32_t getTubeIndex()
{
    // J321 shares the M4011 data
    uint32_t tubeType = settings.tubeType;

    return tubeType - (tubeType > TUBE_TYPE_M4011);
}

static float getTubeSensitivityForIndex(uint32_t index)
{
    if (index == 0)
        return tubeSensitivities[getTubeIndex()];
    else
        return getLogScaleValue(TUBE_SENSITIVITY_VALUE_MIN,
                                LN2 * TUBE_SENSITIVITY_VALUE_LOG2_MAX_MIN / (TUBE_SENSITIVITY_VALUE_NUM - 1),
                                index - 1);
}

const char *getTubeType(void)
{
    return getString(tubeTypeStrings[settings.tubeType]);
}

float getTubeSensitivity(void)
{
    float sourceFactor = getLogScaleValue(SOURCE_FACTOR_DATA_MIN,
                                          LN2 / SOURCE_FACTOR_DATA_SCALE,
                                          tubeSourceFactors[getTubeIndex()][settings.source]);

    return sourceFactor * getTubeSensitivityForIndex(settings.tubeSensitivity);
}

uint32_t getLossOfCountTime(void)
{
    // (60 s/min) * (number of pulses) / (lowest expected radiation in uSv/h) / (sensitivity in cpm/uSv/h)
    return (uint32_t)(((60.0F) * (10.0F) / (0.05F)) / getTubeSensitivity()) + 1;
}

// Dead-time compensation

#define TUBE_DEADTIMECOMPENSATION_LOG_STEP \
    (LN2 * TUBE_DEADTIMECOMPENSATION_VALUE_LOG2_MAX_MIN / (TUBE_DEADTIMECOMPENSATION_VALUE_NUM - 1))

float getTubeDeadTimeCompensation(void)
{
    uint32_t index = settings.tubeDeadTimeCompensation;

    if (index == 0)
        return 0.0F;
    else
        return getLogScaleValue(TUBE_DEADTIMECOMPENSATION_VALUE_MIN,
                                TUBE_DEADTIMECOMPENSATION_LOG_STEP,
                                index - 1);
}

// HV PWM parameters

#if defined(TUBE_HV_PWM)

NOINLINE static float getTubeHVFrequencyForIndex(uint32_t index)
{
    uint32_t value = (1250 << index);

    return value;
}

NOINLINE static float getTubeHVDutyCycleForIndex(uint32_t index)
{
    float value = (index + 1);

    return TUBE_HVDUTYCYCLE_MIN * value;
}

// HV profiles, except custom
static const struct
{
    float frequency;
    float dutyCycle;
} hvProfiles[] = {
    {TUBE_HVPROFILE_FACTORYDEFAULT_FREQUENCY, TUBE_HVPROFILE_FACTORYDEFAULT_DUTYCYCLE},
#if defined(TUBE_HVPROFILE_ACCURACY_FREQUENCY)
    {TUBE_HVPROFILE_ACCURACY_FREQUENCY, TUBE_HVPROFILE_ACCURACY_DUTYCYCLE},
#endif
#if defined(TUBE_HVPROFILE_ENERGYSAVING_FREQUENCY)
    {TUBE_HVPROFILE_ENERGYSAVING_FREQUENCY, TUBE_HVPROFILE_ENERGYSAVING_DUTYCYCLE},
#endif
};

_Static_assert(ARRAY_SIZE(hvProfiles) == TUBE_HVPROFILE_CUSTOM,
               "hvProfiles must match the HV profiles");

float getTubeHVFrequency(void)
{
    uint32_t profile = settings.tubeHVProfile;
    float value;

    if (profile == TUBE_HVPROFILE_CUSTOM)
        value = tube.pwmFrequency;
#if defined(TUBE_DEFAULT_HVPROFILE_IN_FLASH)
    else if ((profile == TUBE_HVPROFILE_FACTORYDEFAULT) && getTubeDefaultHVFrequency(&value))
        ;
#endif
    else
        value = hvProfiles[profile].frequency;

    return value;
}

bool setTubeHVFrequency(float value)
{
    if ((value > 100000.0F) || (value < 100.0F))
        return false;

    // Nearest menu index at or below value (1.25 kHz << index), clamped
    uint32_t ratio = (uint32_t)(value / 1250.0F);
    uint32_t tubeHVFrequency = 0;
    while ((ratio >>= 1) && (tubeHVFrequency < (TUBE_HVFREQUENCY_NUM - 1)))
        tubeHVFrequency++;

    settings.tubeHVProfile = TUBE_HVPROFILE_CUSTOM;
    settings.tubeHVFrequency = tubeHVFrequency;

    tube.pwmFrequency = value;

    updateTubeHV();

    return true;
}

float getTubeHVDutyCycle(void)
{
    uint32_t profile = settings.tubeHVProfile;
    float value;

    if (profile == TUBE_HVPROFILE_CUSTOM)
        value = tube.pwmDutyCycle;
#if defined(TUBE_DEFAULT_HVPROFILE_IN_FLASH)
    else if ((profile == TUBE_HVPROFILE_FACTORYDEFAULT) && getTubeDefaultHVDutyCycle(&value))
        ;
#endif
    else
        value = hvProfiles[profile].dutyCycle;

    return value;
}

bool setTubeHVDutyCycle(float value)
{
    if ((value < 0.0F) || (value > 1.0F))
        return false;

    tube.pwmDutyCycle = value;

    // value >= 0, so the quotient is >= -0.5 and truncates to >= 0
    uint32_t tubeHVDutyCycle = (value - TUBE_HVDUTYCYCLE_MIN / 2) /
                               TUBE_HVDUTYCYCLE_STEP;
    if (tubeHVDutyCycle >= TUBE_HVDUTYCYCLE_NUM)
        tubeHVDutyCycle = TUBE_HVDUTYCYCLE_NUM - 1;

    settings.tubeHVProfile = TUBE_HVPROFILE_CUSTOM;
    settings.tubeHVDutyCycle = tubeHVDutyCycle;

    updateTubeHV();

    return true;
}

#endif

// Measurements source compensation menu

static cstring sourceCompensationMenuOptions[] = {
    STRING_CS137,
    STRING_CO60,
    STRING_TC99M,
    STRING_I131,
    STRING_LU177,
    STRING_AM241,
    STRING_RADIUM,
    STRING_URANIUM_ORE,
    STRING_URANIUM_GLASS,
    STRING_DEPLETED_URANIUM,
    STRING_THORIUM_ORE,
    STRING_XRAYS,
    STRING_K40,
    STRING_BACKGROUND_RADIATION,
};

// Also for the tube type and sensitivity menus
static void onSensitivityMenuSelect(menu_size_t index)
{
    updateDoseUnits();
}

static MenuState sourceMenuState;

const Menu sourceCompensationMenu = {
    .title = STRING_SOURCE_COMPENSATION,
    .state = &sourceMenuState,
    MENU_STRINGS(sourceCompensationMenuOptions),
    MENU_SETTING(source),
    .onSelect = onSensitivityMenuSelect,
    .parent = &measurementsMenu,
};

// Tube type menu

static MenuState tubeTypeMenuState;

static const Menu tubeTypeMenu = {
    .title = STRING_TUBE_TYPE,
    .state = &tubeTypeMenuState,
    MENU_STRINGS(tubeTypeStrings),
    MENU_SETTING(tubeType),
    .onSelect = onSensitivityMenuSelect,
    .parent = &tubeMenu,
};

// Value menu option

NOINLINE static const char *buildValueMenuOption(float value, const char *unit)
{
    strclr(menuOption);
    strcatFloat(menuOption, value, 2);
    strcatChar(menuOption, ' ');
    strcat(menuOption, unit);

    return menuOption;
}

// Sensitivity menu

static const char *onTubeSensitivityMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    if (index == 0)
        return getString(STRING_TUBE_DEFAULT);

    return buildValueMenuOption(getTubeSensitivityForIndex(index),
                                getString(STRING_CPMUSVH));
}

static MenuState tubeSensitivityMenuState;

static const Menu tubeSensitivityMenu = {
    .title = STRING_SENSITIVITY,
    .state = &tubeSensitivityMenuState,
    MENU_CUSTOM(onTubeSensitivityMenuGetOption, TUBE_SENSITIVITY_NUM),
    MENU_SETTING(tubeSensitivity),
    .onSelect = onSensitivityMenuSelect,
    .parent = &tubeMenu,
};

// Dead-time compensation menu

static const char *onTubeDeadTimeCompensationMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    if (index == 0)
        return getString(STRING_OFF);

    return buildValueMenuOption(getLogScaleValue(1000000.0F * TUBE_DEADTIMECOMPENSATION_VALUE_MIN,
                                                 TUBE_DEADTIMECOMPENSATION_LOG_STEP,
                                                 index - 1),
                                getString(STRING_MICROSECONDS));
}

static MenuState tubeDeadTimeCompensationMenuState;

static const Menu tubeDeadTimeCompensationMenu = {
    .title = STRING_DEAD_TIME_COMPENSATION,
    .state = &tubeDeadTimeCompensationMenuState,
    MENU_CUSTOM(onTubeDeadTimeCompensationMenuGetOption, TUBE_DEADTIMECOMPENSATION_NUM),
    MENU_SETTING(tubeDeadTimeCompensation),
    .parent = &tubeMenu,
};

#if defined(TUBE_HV_PWM)

// HV frequency menu

static const char *onHVFrequencyMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    return buildValueMenuOption(getTubeHVFrequencyForIndex(index) / 1000.0F,
                                getString(STRING_KHZ));
}

static void onHVFrequencyMenuSelect(menu_size_t index)
{
    setTubeHVFrequency(getTubeHVFrequencyForIndex(index));
}

static MenuState hvFrequencyMenuState;

static const Menu hvFrequencyMenu = {
    .title = STRING_PWMFREQUENCY,
    .state = &hvFrequencyMenuState,
    MENU_CUSTOM(onHVFrequencyMenuGetOption, TUBE_HVFREQUENCY_NUM),
    MENU_SETTING(tubeHVFrequency),
    .onSelect = onHVFrequencyMenuSelect,
    .parent = &hvCustomProfileMenu,
};

// HV duty cycle menu

static const char *onHVDutyCycleMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    strclr(menuOption);
    strcatFloat(menuOption, (float)(index + 1) * (100.0F * TUBE_HVDUTYCYCLE_MIN), 2);
    strcat(menuOption, getString(STRING_PERCENT));

    return menuOption;
}

static void onHVDutyCycleMenuSelect(menu_size_t index)
{
    setTubeHVDutyCycle(getTubeHVDutyCycleForIndex(index));
}

static MenuState hvDutyCycleMenuState;

static const Menu hvDutyCycleMenu = {
    .title = STRING_PWMDUTY_CYCLE,
    .state = &hvDutyCycleMenuState,
    MENU_CUSTOM(onHVDutyCycleMenuGetOption, TUBE_HVDUTYCYCLE_NUM),
    MENU_SETTING(tubeHVDutyCycle),
    .onSelect = onHVDutyCycleMenuSelect,
    .parent = &hvCustomProfileMenu,
};

// HV custom profile menu

static const Menu *const hvCustomProfileMenuOptions[] = {
    &hvFrequencyMenu,
    &hvDutyCycleMenu,
};

static MenuState hvCustomProfileMenuState;

static const Menu hvCustomProfileMenu = {
    .title = STRING_CUSTOM,
    .state = &hvCustomProfileMenuState,
    MENU_SUBMENUS(hvCustomProfileMenuOptions),
    .parent = &hvProfilesMenu,
};

// HV custom profile notification

static void onHVCustomProfileSelect(void)
{
    settings.tubeHVProfile = TUBE_HVPROFILE_CUSTOM;

    updateTubeHV();

    showMenu(&hvCustomProfileMenu);
}

static const Notification hvCustomProfileNotification = {
    .title = STRING_CUSTOM,
    .message = STRING_NOTIFICATION_HVCUSTOM,
    .onSelect = onHVCustomProfileSelect,
};

// HV profiles menu

static cstring hvProfilesMenuOptions[] = {
    STRING_FACTORY_DEFAULT,
#if defined(TUBE_HVPROFILE_ACCURACY_FREQUENCY)
    STRING_ACCURACY,
#endif
#if defined(TUBE_HVPROFILE_ENERGYSAVING_FREQUENCY)
    STRING_ENERGY_SAVING,
#endif
    STRING_CUSTOM,
};

static const char *onHVProfilesMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    if (index == TUBE_HVPROFILE_CUSTOM)
        *menuStyle |= MENUSTYLE_SUBMENU;

    return getString(hvProfilesMenuOptions[index]);
}

static void onHVProfilesMenuSelect(menu_size_t index)
{
    if (index != TUBE_HVPROFILE_CUSTOM)
    {
        settings.tubeHVProfile = index;

        updateTubeHV();
    }
    else
    {
        if (settings.tubeHVProfile != index)
            showNotification(&hvCustomProfileNotification);
        else
            showMenu(&hvCustomProfileMenu);
    }
}

static MenuState hvProfilesMenuState;

static const Menu hvProfilesMenu = {
    .title = STRING_HVPROFILE,
    .state = &hvProfilesMenuState,
    MENU_CUSTOM(onHVProfilesMenuGetOption, ARRAY_SIZE(hvProfilesMenuOptions)),
    MENU_SETTING(tubeHVProfile),
    .settingReadOnly = true,
    .onSelect = onHVProfilesMenuSelect,
    .parent = &tubeMenu,
};

#endif

// Tube menu

static const Menu *const tubeMenuOptions[] = {
    &tubeTypeMenu,
    &tubeSensitivityMenu,
    &tubeDeadTimeCompensationMenu,
#if defined(TUBE_HV_PWM)
    &hvProfilesMenu,
#endif
};

static MenuState tubeMenuState;

const Menu tubeMenu = {
    .title = STRING_GEIGER_TUBE,
    .state = &tubeMenuState,
    MENU_SUBMENUS(tubeMenuOptions),
    .parent = &settingsMenu,
};
