/*
 * Rad Pro
 * STM32 installer
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

// This program installs Rad Pro on devices whose bootloader shows up as a USB
// drive. It takes the place of the firmware, and starts the loader (see
// stm32_loader.c) from RAM, for the web installer. It never changes the flash
// memory by itself.

#if defined(INSTALLER)

#include "mcu-renderer-st7789.h"

#include FONT_SMALL
#include FONT_MEDIUM

// Vertically centers the visible part of the text
#define INSTALLER_TITLE_Y 64
#define INSTALLER_TEXT_Y 120

mr_t mr;

static void drawCenteredText(const char *text, int16_t y, int16_t height)
{
    mr_rectangle_t rectangle = {0, y, 320, height};
    mr_point_t offset = {(320 - mr_get_text_width(&mr, text)) / 2, 0};

    mr_draw_text(&mr, text, &rectangle, &offset);
}

static void drawInstaller(const char *line1, const char *line2)
{
    int16_t y = line2 ? 0 : FONT_SMALL_LINE_HEIGHT / 2;

    const mr_rectangle_t screen = {0, 0, 320, 240};
    mr_set_fill_color(&mr, mr_get_color(0x000000));
    mr_set_stroke_color(&mr, mr_get_color(0xffffff));
    mr_draw_rectangle(&mr, &screen);

    mr_set_font(&mr, font_medium);
    drawCenteredText("Rad Pro", y + INSTALLER_TITLE_Y, FONT_MEDIUM_LINE_HEIGHT);

    mr_set_font(&mr, font_small);
    drawCenteredText(line1, y + INSTALLER_TEXT_Y, FONT_SMALL_LINE_HEIGHT);
    if (line2)
        drawCenteredText(line2, INSTALLER_TEXT_Y + FONT_SMALL_LINE_HEIGHT, FONT_SMALL_LINE_HEIGHT);
}

#if defined(STM32)

#include <string.h>

#include "../peripherals/display.h"
#include "../stm32/device.h"
#include "../stm32/stm32_loader.h"
#include "../system/events.h"
#include "../system/power.h"
#include "../system/system.h"

// The loader, which must be built first
__asm__(".pushsection .rodata.loader\n"
        ".balign 4\n"
        ".global loader\n"
        ".global loaderEnd\n"
        "loader:\n"
        ".incbin \".pio/build/loader-fnirsi-gc01_ch32f103r8/firmware.bin\"\n"
        ".balign 4\n"
        "loaderEnd:\n"
        ".popsection\n");
extern const uint32_t loader[];
extern const uint32_t loaderEnd[];

// Used by the display driver
void sleep(uint32_t value)
{
    // At least 4 cycles per loop
    for (volatile uint32_t i = value * (SYSCLK_FREQUENCY / 4000); i; i--)
        ;
}

void initBacklight(void)
{
    // Active low
    gpio_set(DISPLAY_BACKLIGHT_PORT, DISPLAY_BACKLIGHT_PIN);
    gpio_setup(DISPLAY_BACKLIGHT_PORT, DISPLAY_BACKLIGHT_PIN, GPIO_MODE_OUTPUT_2MHZ_PUSHPULL);
}

int main(void)
{
    initGPIO();
    initSystem();

    gpio_set(PWR_EN_PORT, PWR_EN_PIN);
    gpio_setup(PWR_EN_PORT, PWR_EN_PIN, GPIO_MODE_OUTPUT_2MHZ_PUSHPULL);

    // The microcontrollers differ in the size of the flash memory
    uint32_t flashSize = *(const uint16_t *)FLASHSIZE_BASE;
    bool apm32 = (flashSize == 128);
    bool valid = (flashSize == 64) || apm32;

    initDisplay();
    if (valid)
        drawInstaller("Open the web installer:", "gissio.github.io/radpro-installer");
    else
        drawInstaller("Unknown MCU", NULL);
    setDisplayEnabled(true);
    gpio_clear(DISPLAY_BACKLIGHT_PORT, DISPLAY_BACKLIGHT_PIN);

    if (valid)
    {
        __disable_irq();

        uint32_t *program = (uint32_t *)BOOTLOADER_PROGRAM_BASE;
        for (uint32_t i = 0; i < (uint32_t)(loaderEnd - loader); i++)
            program[i] = loader[i];

        // The loader is the one of the CH32
        LoaderHeader *header = (LoaderHeader *)program;
        if (apm32)
        {
            header->flashSize = 0x20000;
            memcpy(header->deviceName, DEVICE_NAME_APM32, sizeof(DEVICE_NAME_APM32));
        }

        __asm__ volatile("msr msp, %0\n"
                         "bx %1\n"
                         : : "r"(header->sp), "r"(header->onReset));
    }

    while (true)
        ;
}

#endif

#endif
