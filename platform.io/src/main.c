/*
 * Rad Pro
 * Main module
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#include "extras/game.h"
#include "measurements/datalog.h"
#include "peripherals/adc.h"
#include "peripherals/comm.h"
#include "peripherals/display.h"
#include "peripherals/flash.h"
#include "peripherals/keyboard.h"
#include "peripherals/led.h"
#include "peripherals/sound.h"
#include "peripherals/tube.h"
#include "peripherals/vibrator.h"
#include "system/events.h"
#include "system/power.h"
#include "system/settings.h"
#include "system/system.h"
#include "ui/view.h"

#if defined(SIMULATOR)
#include "sdl/sdlsim.h"

static void simulateFrame(void)
{
    while (onSDLTick())
    {
        updateEvents();
#if defined(APP_CHESS)
        updateGame();
#endif
    }
}
#endif

#if !defined(SIMULATOR)
// Called by the startup code. There are no static constructors, so the C
// library's version and the compiler's startup files are left out.
__attribute__((used)) void __libc_init_array(void)
{
}
#endif

int main(void)
{
    // System initialization
    initGPIO();
    if (wasResetByWatchdog())
        initPower(true);
    initSystem();
    initEvents();
    if (!wasResetByWatchdog())
        initPower(false);
    initFlash();
    initSettings();
    initADC();
    initTube();
    initDatalog();
    initComm();
    initKeyboard();
    initDisplay();
    initView();
#if defined(SOUND)
    initSound();
#endif
#if defined(VIBRATOR)
    initVibrator();
#endif
#if defined(PULSE_LED) || defined(PULSE_LED_EN)
    initLED();
#endif

    boot();

    // Main loop
#if defined(SIMULATOR)
#if defined(__EMSCRIPTEN__)
    emscripten_set_main_loop(simulateFrame, 0, 1);
#else
    while (true)
        simulateFrame();
#endif
#else
    while (true)
    {
        syncTick();

        updateEvents();
#if defined(APP_CHESS)
        updateGame();
#endif
    }
#endif
}
