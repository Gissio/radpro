/*
 * Rad Pro
 * STM32 loader
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

// This program accesses the flash memory of the device, over the serial port,
// to update the firmware. It is run from RAM by the receiver in the firmware
// (stm32_bootloader.c), and is built by the loader environments of
// platformio.ini.
//
// It speaks the protocol of the STM32 system bootloader (AN3155), except that
// the baud rate is fixed, the synchronization byte is always acknowledged,
// Get ID returns the name of the device, and the whole flash memory can't be
// erased at once.

#if defined(STM32) && defined(LOADER)

#include <stddef.h>

#include "../stm32/device.h"

#define LOADER_BAUDRATE 115200

#define LOADER_VERSION 0x10

#define LOADER_SYNC 0x7f
#define LOADER_ACK 0x79
#define LOADER_NACK 0x1f

#define LOADER_GET 0x00
#define LOADER_GET_ID 0x02
#define LOADER_READ 0x11
#define LOADER_GO 0x21
#define LOADER_WRITE 0x31
#define LOADER_ERASE 0x43

// Polls of the serial port before giving up on a byte (about 1 s at 8 MHz), and
// number of times this can happen between commands before restarting
#define LOADER_RECEIVE_POLLS 250000
#define LOADER_IDLE_TIMEOUTS 30

#define FLASH_END (FLASH_BASE_ + FLASH_SIZE_)

#define FLASH_FIRST_PAGE ((FIRMWARE_BASE - FLASH_BASE_) / FLASH_PAGE_SIZE)
#define FLASH_PAGE_NUM (FLASH_SIZE_ / FLASH_PAGE_SIZE)

static const char deviceName[] = DEVICE_NAME;

// Whether flash memory was erased: the firmware may not work
static bool erased;

static void enablePower(void)
{
#if defined(PWR_EN_ACTIVE_LOW)
    gpio_clear(PWR_EN_PORT, PWR_EN_PIN);
#else
    gpio_set(PWR_EN_PORT, PWR_EN_PIN);
#endif
}

// Serial port

// Returns a byte, or -1 on timeout
static int32_t receiveByte(void)
{
    for (uint32_t i = 0; i < LOADER_RECEIVE_POLLS; i++)
    {
        iwdg_reload();

        if (usart_is_receive_ready(USART_INTERFACE))
            // Without the parity bit
            return usart_receive(USART_INTERFACE) & 0xff;

        if (usart_is_overrun(USART_INTERFACE))
            usart_clear_overrun(USART_INTERFACE);
    }

    return -1;
}

static void sendByte(uint8_t value)
{
    usart_send_blocking(USART_INTERFACE, value);
}

// Receives data followed by a checksum, which is the exclusive or of the data
// and the initial value
static bool receiveData(uint8_t *data, uint32_t count, uint8_t checksum)
{
    while (true)
    {
        int32_t value = receiveByte();
        if (value < 0)
            return false;

        if (!count)
            return (value == checksum);

        *data++ = value;
        checksum ^= value;
        count--;
    }
}

// Acknowledges a request, or rejects it. Returns whether it is valid.
static bool acknowledge(bool valid)
{
    sendByte(valid ? LOADER_ACK : LOADER_NACK);

    return valid;
}

// Receives an address. On error, returns 0, which is never a valid address.
static uint32_t receiveAddress(void)
{
    uint8_t data[4];
    if (!receiveData(data, sizeof(data), 0))
        return 0;

    return (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
}

// Commands

static const uint8_t loaderCommands[] = {
    LOADER_GET,
    LOADER_GET_ID,
    LOADER_READ,
    LOADER_GO,
    LOADER_WRITE,
    LOADER_ERASE,
};

static void processGet(void)
{
    sendByte(sizeof(loaderCommands));
    sendByte(LOADER_VERSION);
    for (uint32_t i = 0; i < sizeof(loaderCommands); i++)
        sendByte(loaderCommands[i]);

    acknowledge(true);
}

static void processGetId(void)
{
    const uint32_t length = sizeof(DEVICE_NAME) - 1;

    sendByte(length - 1);
    for (uint32_t i = 0; i < length; i++)
        sendByte(deviceName[i]);

    acknowledge(true);
}

static void processRead(void)
{
    uint32_t address = receiveAddress();
    if (!acknowledge((address >= FLASH_BASE_) && (address < FLASH_END)))
        return;

    uint8_t count;
    if (!acknowledge(receiveData(&count, 1, 0xff) && (address + count < FLASH_END)))
        return;

    for (uint32_t i = 0; i <= count; i++)
        sendByte(((const uint8_t *)address)[i]);
}

static bool finishFlashOperation(void)
{
    flash_wait_while_busy();

    FLASH->CR = FLASH_CR_LOCK;

    return !flash_has_errors();
}

static bool eraseFlashPage(uint32_t page)
{
    iwdg_reload();

    flash_unlock();
    flash_clear_status();
    FLASH->CR = FLASH_CR_PER;
    FLASH->AR = FLASH_BASE_ + page * FLASH_PAGE_SIZE;
    FLASH->CR = FLASH_CR_PER | FLASH_CR_STRT;

    return finishFlashOperation();
}

static bool writeFlashHalfword(uint32_t address, uint16_t value)
{
    flash_unlock();
    flash_clear_status();
    FLASH->CR = FLASH_CR_PG;
    *(__IO uint16_t *)address = value;

    return finishFlashOperation() && (*(__IO uint16_t *)address == value);
}

// Addresses and sizes must be even
static void processWrite(void)
{
    uint32_t address = receiveAddress();
    if (!acknowledge((address >= FIRMWARE_BASE) && (address < FLASH_END) && !(address & 1)))
        return;

    uint16_t data[128];
    int32_t count = receiveByte();
    bool valid = (count >= 0) && (count & 1) &&
                 (address + count < FLASH_END) &&
                 receiveData((uint8_t *)data, count + 1, count);

    for (int32_t i = 0; valid && (i <= count); i += 2)
        valid = writeFlashHalfword(address + i, data[i / 2]);

    acknowledge(valid);
}

static void processErase(void)
{
    uint8_t pages[FLASH_PAGE_NUM];
    int32_t count = receiveByte();
    bool valid = (count >= 0) && (count < FLASH_PAGE_NUM) &&
                 receiveData(pages, count + 1, count);

    for (int32_t i = 0; valid && (i <= count); i++)
        valid = (pages[i] >= FLASH_FIRST_PAGE) && (pages[i] < FLASH_PAGE_NUM);

    if (valid)
    {
        // Stay on if USB is disconnected, so that the update can be resumed
        enablePower();
        erased = true;
    }

    for (int32_t i = 0; valid && (i <= count); i++)
        valid = eraseFlashPage(pages[i]);

    acknowledge(valid);
}

// Lets the watchdog reset the device: the firmware then powers on by itself
static __attribute__((noreturn)) void restart(void)
{
    while (true)
        ;
}

// Only supports the address of the firmware, which restarts the device
static void processGo(void)
{
    uint32_t address = receiveAddress();
    if (acknowledge(address == FIRMWARE_BASE))
        restart();
}

static __attribute__((noreturn)) void processCommands(void)
{
    uint32_t idleCount = 0;

    while (true)
    {
        int32_t command = receiveByte();
        if (command < 0)
        {
            // Restart if there is no host, unless an update is unfinished
            if (!erased && (++idleCount >= LOADER_IDLE_TIMEOUTS))
                restart();

            continue;
        }
        idleCount = 0;

        if (command == LOADER_SYNC)
        {
            acknowledge(true);

            continue;
        }

        // Reject incomplete and unknown commands
        if (receiveByte() != (command ^ 0xff))
            command = -1;

        void (*process)(void);
        switch (command)
        {
        case LOADER_GET:
            process = processGet;
            break;

        case LOADER_GET_ID:
            process = processGetId;
            break;

        case LOADER_READ:
            process = processRead;
            break;

        case LOADER_GO:
            process = processGo;
            break;

        case LOADER_WRITE:
            process = processWrite;
            break;

        case LOADER_ERASE:
            process = processErase;
            break;

        default:
            process = NULL;
            break;
        }

        if (acknowledge(process != NULL))
            process();
    }
}

static __attribute__((noreturn)) void startLoader(void)
{
#if defined(PWR_USB_USART)
    enablePower();
#endif

    erased = false;

    usart_setup_8e1(USART_INTERFACE, (USART_APB_FREQUENCY + LOADER_BAUDRATE / 2) / LOADER_BAUDRATE);

    processCommands();
}

// The receiver leaves the interrupts disabled
extern uint32_t _estack;

__attribute__((section(".loader"), used)) const struct
{
    uint32_t *sp;
    void (*onReset)(void);
} loaderVectorTable = {&_estack, startLoader};

#endif
