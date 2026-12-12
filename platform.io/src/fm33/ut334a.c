/*
 * Rad Pro
 * UNI-T UT334A driver
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(UT334A)

#include "mcu-renderer-st7789.h"

#include "../fm33/device.h"
#include "../peripherals/display.h"
#include "../peripherals/keyboard.h"
#include "../system/events.h"
#include "../system/system.h"

// System

void initGPIO(void)
{
    // GPIO registers
    set_bits(RCC->PCLKCR1, RCC_PCLKCR1_PAD);
}

void initSystem(void)
{
    set_bits(RCC->PCLKCR1, RCC_PCLKCR1_ANAC | RCC_PCLKCR1_IWDT | RCC_PCLKCR1_PMU | RCC_PCLKCR1_RTC);
    set_bits(RCC->PCLKCR2, RCC_PCLKCR2_FLASH);

    // PLL: RCHF 8 MHz / 8 * 64 = 64 MHz
    RCC->PLLCR = (63U << RCC_PLLCR_DB_Pos) | RCC_PLLCR_REFPRSC_DIV8;
    set_bits(RCC->PLLCR, RCC_PLLCR_EN);
    wait_until_bits_set(RCC->PLLCR, RCC_PLLCR_LOCKED);

    // Flash: 2 wait states, prefetch
    modify_bits(FLASH->RDCR, FLASH_RDCR_WAIT_Msk, FLASH_RDCR_WAIT_2);
    set_bits(FLASH->PFCR, FLASH_PFCR_PRFTEN);

    // AHB and APB undivided, PLL as system clock
    modify_bits(RCC->SYSCLKCR,
                RCC_SYSCLKCR_APBPRES2_Msk | RCC_SYSCLKCR_APBPRES1_Msk |
                    RCC_SYSCLKCR_AHBPRES_Msk | RCC_SYSCLKCR_SYSCLKSEL_Msk,
                RCC_SYSCLKCR_SYSCLKSEL_PLL);

    // Start the 32.768 kHz crystal (stopped by any reset) with the stock
    // firmware's drive setting; initRTC() switches LSCLK to it
    gpio_setup_analog(XTLF_IN_PORT, XTLF_IN_PIN);
    gpio_setup_analog(XTLF_OUT_PORT, XTLF_OUT_PIN);
    RCC->XTLFCR = RCC_XTLFCR_EN_ENABLE | 0b001U;
}

// Communications

const char *const commId = "UNI-T UT334A;" FIRMWARE_NAME " " FIRMWARE_VERSION "/" LANGUAGE;

// Keyboard

void initKeyboardHardware(void)
{
    // Inputs with pull-up, active low
    gpio_setup_input(KEY_LEFT_PORT, KEY_LEFT_PIN, true);
    gpio_setup_input(KEY_RIGHT_PORT, KEY_RIGHT_PIN, true);
    gpio_setup_input(KEY_OK_PORT, KEY_OK_PIN, true);
}

uint32_t readKeyboardKeys(void)
{
    return (!gpio_get(KEY_LEFT_PORT, KEY_LEFT_PIN) << KEY_LEFT) |
           (!gpio_get(KEY_RIGHT_PORT, KEY_RIGHT_PIN) << KEY_RIGHT) |
           (!gpio_get(KEY_OK_PORT, KEY_OK_PIN) << KEY_OK);
}

// Display

extern mr_t mr;

static bool displayEnabled;

static uint8_t displayTextbuffer[88 * 88];

// Stock panel settings. mcu-renderer sends COLMOD while the panel sleeps,
// which this panel ignores: as stock, leave sleep first, then set MADCTL
// and COLMOD.
static const uint8_t displayInitSequence[] = {
    MR_SEND_COMMAND(MR_ST7789_SLPOUT),
    MR_SLEEP(120),
    MR_SEND_COMMAND(MR_ST7789_MADCTL),
    MR_SEND_DATA(0x00),
    MR_SEND_COMMAND(MR_ST7789_COLMOD),
    MR_SEND_DATA(MR_ST7789_COLMOD_16BPP),
    MR_SEND_COMMAND(MR_ST7789_PORCTRL),
    MR_SEND_DATA(0x0c),
    MR_SEND_DATA(0x0c),
    MR_SEND_DATA(0x00),
    MR_SEND_DATA(0x33),
    MR_SEND_DATA(0x33),
    MR_SEND_COMMAND(MR_ST7789_GCTRL),
    MR_SEND_DATA(0x35),
    MR_SEND_COMMAND(MR_ST7789_VCOMS),
    MR_SEND_DATA(0x32),
    MR_SEND_COMMAND(MR_ST7789_VDVVRHEN),
    MR_SEND_DATA(0x01),
    MR_SEND_COMMAND(MR_ST7789_VRHS),
    MR_SEND_DATA(0x15),
    MR_SEND_COMMAND(MR_ST7789_VDVS),
    MR_SEND_DATA(0x20),
    MR_SEND_COMMAND(MR_ST7789_FRCTRL2),
    MR_SEND_DATA(0x0f),
    MR_SEND_COMMAND(MR_ST7789_PWCTRL1),
    MR_SEND_DATA(0xa4),
    MR_SEND_DATA(0xa1),
    MR_SEND_COMMAND(MR_ST7789_PVGAMCTRL),
    MR_SEND_DATA(0xd0),
    MR_SEND_DATA(0x08),
    MR_SEND_DATA(0x0e),
    MR_SEND_DATA(0x09),
    MR_SEND_DATA(0x09),
    MR_SEND_DATA(0x05),
    MR_SEND_DATA(0x31),
    MR_SEND_DATA(0x33),
    MR_SEND_DATA(0x48),
    MR_SEND_DATA(0x17),
    MR_SEND_DATA(0x14),
    MR_SEND_DATA(0x15),
    MR_SEND_DATA(0x31),
    MR_SEND_DATA(0x34),
    MR_SEND_COMMAND(MR_ST7789_NVGAMCTRL),
    MR_SEND_DATA(0xd0),
    MR_SEND_DATA(0x08),
    MR_SEND_DATA(0x0e),
    MR_SEND_DATA(0x09),
    MR_SEND_DATA(0x09),
    MR_SEND_DATA(0x15),
    MR_SEND_DATA(0x31),
    MR_SEND_DATA(0x33),
    MR_SEND_DATA(0x48),
    MR_SEND_DATA(0x17),
    MR_SEND_DATA(0x14),
    MR_SEND_DATA(0x15),
    MR_SEND_DATA(0x31),
    MR_SEND_DATA(0x34),
    MR_SEND_COMMAND(MR_ST7789_INVON),
    MR_END(),
};

static void onDisplaySetReset(bool value)
{
    gpio_modify(DISPLAY_RESX_PORT, DISPLAY_RESX_PIN, !value);
}

static void onDisplaySetChipselect(bool value)
{
    spi_wait_while_busy(DISPLAY_SPI);

    gpio_modify(DISPLAY_CSX_PORT, DISPLAY_CSX_PIN, !value);
}

static void onDisplaySetCommand(bool value)
{
    spi_wait_while_busy(DISPLAY_SPI);

    gpio_modify(DISPLAY_DCX_PORT, DISPLAY_DCX_PIN, !value);
}

static void onDisplaySend(uint16_t value)
{
    spi_send(DISPLAY_SPI, value);
}

static void onDisplaySend16(uint16_t value)
{
    spi_send(DISPLAY_SPI, (value >> 8) & 0xff);
    spi_send(DISPLAY_SPI, (value >> 0) & 0xff);
}

void initDisplay(void)
{
    // GPIO
    gpio_set(DISPLAY_RESX_PORT, DISPLAY_RESX_PIN);
    gpio_set(DISPLAY_CSX_PORT, DISPLAY_CSX_PIN);
    gpio_setup_output(DISPLAY_RESX_PORT, DISPLAY_RESX_PIN);
    gpio_setup_output(DISPLAY_CSX_PORT, DISPLAY_CSX_PIN);
    gpio_setup_output(DISPLAY_DCX_PORT, DISPLAY_DCX_PIN);
    gpio_setup_digital(DISPLAY_SCL_PORT, DISPLAY_SCL_PIN, false);
    gpio_setup_digital(DISPLAY_SDA_PORT, DISPLAY_SDA_PIN, false);

    // Display supply on (active low)
    gpio_clear(DISPLAY_PWR_PORT, DISPLAY_PWR_PIN);
    gpio_setup_output(DISPLAY_PWR_PORT, DISPLAY_PWR_PIN);
    sleep(2);

    // SPI: master, transmit only, 8 bits, APB clock / 2 = 32 MHz (as stock)
    set_bits(RCC->PCLKCR3, RCC_PCLKCR3_SPI1);
    DISPLAY_SPI->CR2 = 0;
    DISPLAY_SPI->CR1 = SPI_CR1_MM | SPI_CR1_BAUD_DIV2;
    DISPLAY_SPI->CR2 = SPI_CR2_TXO | SPI_CR2_SPIEN;

    // mcu-renderer
    mr_st7789_init(&mr,
                   240,
                   320,
                   MR_DISPLAY_ROTATION_0,
                   displayTextbuffer,
                   sizeof(displayTextbuffer),
                   sleep,
                   onDisplaySetReset,
                   onDisplaySetChipselect,
                   onDisplaySetCommand,
                   onDisplaySend,
                   onDisplaySend16);

    mr_send_sequence(&mr, displayInitSequence);

    initBacklight();
}

void setDisplayEnabled(bool value)
{
    mr_st7789_set_display(&mr, value);
    mr_st7789_set_sleep(&mr, !value);

    displayEnabled = value;
}

bool isDisplayEnabled(void)
{
    return displayEnabled;
}

void refreshDisplay(void)
{
}

#endif
