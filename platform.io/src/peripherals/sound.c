/*
 * Rad Pro
 * Sound
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../peripherals/sound.h"

#if defined(SOUND)

#include "../peripherals/buzzer.h"
#include "../peripherals/pulsesoundenable.h"
#include "../peripherals/voice.h"
#include "../system/cmath.h"
#include "../system/events.h"
#include "../system/settings.h"
#include "../ui/menu.h"

void initSound(void)
{
#if defined(BUZZER)
    initBuzzer();
#endif

#if defined(VOICE)
    initVoice();
#endif
}

// Volume options

#if defined(BUZZER_VOLUME) || defined(VOICE)
static cstring volumeMenuOptions[] = {
    STRING_VERY_LOW,
    STRING_LOW,
    STRING_MEDIUM,
    STRING_HIGH,
};
#endif

// Sound pulse style menu

#if defined(BUZZER)

static cstring soundPulseStyleMenuOptions[] = {
    STRING_CLICKS,
    STRING_CHIRPS,
    STRING_BEEPS,
};

static void onSoundPulseStyleMenuSelect(menu_size_t index)
{
    triggerPulseSound();
}

static MenuState soundPulseStyleMenuState;

static const Menu soundPulseStyleMenu = {
    .title = STRING_PULSESTYLE,
    .state = &soundPulseStyleMenuState,
    MENU_STRINGS(soundPulseStyleMenuOptions),
    MENU_SETTING(soundPulseStyle),
    .onSelect = onSoundPulseStyleMenuSelect,
    .onBack = showSoundMenu,
};

#endif

// Sound pulse volume menu

#if defined(BUZZER_VOLUME)

static void onSoundPulseVolumeMenuSelect(menu_size_t index)
{
    triggerPulseSound();
}

static MenuState soundPulseVolumeMenuState;

static const Menu soundPulseVolumeMenu = {
    .title = STRING_PULSEVOLUME,
    .state = &soundPulseVolumeMenuState,
    MENU_STRINGS(volumeMenuOptions),
    MENU_SETTING(soundPulseVolume),
    .onSelect = onSoundPulseVolumeMenuSelect,
    .onBack = showSoundMenu,
};

#endif

// Sound alert style menu

#if defined(BUZZER) || defined(VOICE)

static cstring soundAlertStyleMenuOptions[] = {
    STRING_SHORT,
    STRING_LONG,
};

static void onSoundAlertStyleMenuSelect(menu_size_t index)
{
    triggerAlert(true);
}

static MenuState soundAlertStyleMenuState;

static const Menu soundAlertStyleMenu = {
    .title = STRING_ALERTSTYLE,
    .state = &soundAlertStyleMenuState,
    MENU_STRINGS(soundAlertStyleMenuOptions),
    MENU_SETTING(soundAlertStyle),
    .onSelect = onSoundAlertStyleMenuSelect,
    .onBack = showSoundMenu,
};

#endif

// Sound alert volume menu

#if defined(BUZZER_VOLUME) || defined(VOICE)

static void onSoundAlertVolumeMenuSelect(menu_size_t index)
{
    triggerAlert(true);
}

static MenuState soundAlertVolumeMenuState;

static const Menu soundAlertVolumeMenu = {
    .title = STRING_ALERTVOLUME,
    .state = &soundAlertVolumeMenuState,
    MENU_STRINGS(volumeMenuOptions),
    MENU_SETTING(soundAlertVolume),
    .onSelect = onSoundAlertVolumeMenuSelect,
    .onBack = showSoundMenu,
};

#endif

// Sound voice volume menu

#if defined(VOICE)

static void onSoundVoiceVolumeMenuSelect(menu_size_t index)
{
    playVoiceTest();
}

static MenuState soundVoiceVolumeMenuState;

static const Menu soundVoiceVolumeMenu = {
    .title = STRING_VOICEVOLUME,
    .state = &soundVoiceVolumeMenuState,
    MENU_STRINGS(volumeMenuOptions),
    MENU_SETTING(soundVoiceVolume),
    .onSelect = onSoundVoiceVolumeMenuSelect,
    .onBack = showSoundMenu,
};

#endif

// Sound menu

static const Menu *const soundMenuOptions[] = {
#if defined(BUZZER)
    &soundPulseStyleMenu,
#endif
#if defined(BUZZER_VOLUME)
    &soundPulseVolumeMenu,
#endif
#if defined(BUZZER) || defined(VOICE)
    &soundAlertStyleMenu,
#endif
#if defined(BUZZER_VOLUME) || defined(VOICE)
    &soundAlertVolumeMenu,
#endif
#if defined(VOICE)
    &soundVoiceVolumeMenu,
#endif
};

static MenuState soundMenuState;

const Menu soundMenu = {
    .title = STRING_SOUND,
    .state = &soundMenuState,
    MENU_SUBMENUS(soundMenuOptions),
    .onBack = showSettingsMenu,
};

void showSoundMenu(void)
{
    showMenu(&soundMenu);
}

#endif
