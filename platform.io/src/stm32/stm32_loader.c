/*
 * Rad Pro
 * STM32 loader
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

// This program accesses the flash memory of the device, over the serial port or
// USB, to update the firmware. It is run from RAM by the receiver in the firmware
// (stm32_bootloader.c), and is built by the loader environments of
// platformio.ini.
//
// It speaks the protocol of the STM32 system bootloader (AN3155), except that
// the baud rate is fixed, the synchronization byte is always acknowledged,
// Get ID returns the name of the device, and the whole flash memory can't be
// erased at once.

#if defined(STM32) && defined(LOADER)

#include <stddef.h>
#include <string.h>

#include "../peripherals/flash.h"
#include "../stm32/device.h"
#include "../stm32/stm32_restart.h"
#if defined(USB_INTERFACE)
#include "../stm32/stm32_loader.h"
#include "../stm32/stm32_usb.h"
#include "../system/events.h"

extern const volatile LoaderHeader loaderHeader;
#endif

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

// Polls of the serial port (at 8 MHz) or USB (at 72 MHz) before giving up on a
// byte (about 1 s), and number of times this can happen between commands before
// restarting
#if defined(USB_INTERFACE)
#define LOADER_RECEIVE_POLLS 1000000
#else
#define LOADER_RECEIVE_POLLS 250000
#endif
#define LOADER_IDLE_TIMEOUTS 30

#if defined(USB_INTERFACE)
// Set by the installer (see stm32_loader.h)
#define flashSize (loaderHeader.flashSize)
#define deviceName (loaderHeader.deviceName)
#define FLASH_PAGE_NUM_MAX 128
#else
#define flashSize FLASH_SIZE_
#define FLASH_PAGE_NUM_MAX FLASH_PAGE_NUM
static const char deviceName[] = DEVICE_NAME;
#endif

#define FLASH_END (FLASH_BASE_ + flashSize)

#define FLASH_FIRST_PAGE ((FIRMWARE_BASE - FLASH_BASE_) / FLASH_PAGE_SIZE)
#define FLASH_PAGE_NUM (flashSize / FLASH_PAGE_SIZE)

// Whether flash memory was erased: the firmware may not work
static bool erased;

#if defined(USB_INTERFACE)

// USB

// Shorter than a USB packet: the host waits for more data after a full packet
static uint8_t sendBuffer[USB_DATA_PACKETSIZE_MAX - 1];
static uint32_t sendCount;

// Used by initUSB()
void sleep(uint32_t value)
{
    // At least 4 cycles per loop
    for (volatile uint32_t i = value * (SYSCLK_FREQUENCY / 4000); i; i--)
        iwdg_reload();
}

void onUSBDisconnect(void)
{
}

void onUSBData(usbd_device *dev, uint8_t event, uint8_t ep)
{
    onUSBPolledData(dev, event, ep);
}

static void flushSend(void)
{
    // The data is lost if the host does not read it
    for (uint32_t i = 0; sendCount && (i < LOADER_RECEIVE_POLLS); i++)
    {
        iwdg_reload();

        if (usbd_ep_write(&usbDevice, USB_DATA_TRANSMIT_ENDPOINT, sendBuffer, sendCount) >= 0)
            break;
    }
    sendCount = 0;
}

static void sendByte(uint8_t value)
{
    sendBuffer[sendCount++] = value;
    if (sendCount == sizeof(sendBuffer))
        flushSend();
}

// Returns a byte, or -1 on timeout
static int32_t receiveByte(void)
{
    flushSend();

    for (uint32_t i = 0; i < LOADER_RECEIVE_POLLS; i++)
    {
        iwdg_reload();

        int32_t value = pollUSB();
        if (value >= 0)
            return value;
    }

    return -1;
}

#else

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

#endif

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
#if defined(USB_INTERFACE)
    uint32_t length = 0;
    while (deviceName[length])
        length++;
#else
    const uint32_t length = sizeof(DEVICE_NAME) - 1;
#endif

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

// Addresses and sizes must be multiples of FLASH_WORD_SIZE
static void processWrite(void)
{
    uint32_t address = receiveAddress();
    if (!acknowledge((address >= FIRMWARE_BASE) && (address < FLASH_END) && !(address % FLASH_WORD_SIZE)))
        return;

    uint8_t data[256];
    int32_t count = receiveByte();
    bool valid = (count >= 0) && !((count + 1) % FLASH_WORD_SIZE) &&
                 (address + count < FLASH_END) &&
                 receiveData(data, count + 1, count);

    acknowledge(valid &&
                writeFlash(address, data, count + 1) &&
                !memcmp((const void *)address, data, count + 1));
}

static void processErase(void)
{
    uint8_t pages[FLASH_PAGE_NUM_MAX];
    int32_t count = receiveByte();
    bool valid = (count >= 0) && (count < FLASH_PAGE_NUM) &&
                 receiveData(pages, count + 1, count);

    for (int32_t i = 0; valid && (i <= count); i++)
        valid = (pages[i] >= FLASH_FIRST_PAGE) && (pages[i] < FLASH_PAGE_NUM);

    if (valid)
        erased = true;

    for (int32_t i = 0; valid && (i <= count); i++)
    {
        iwdg_reload();

        valid = eraseFlash(FLASH_BASE_ + pages[i] * FLASH_PAGE_SIZE);
    }

    acknowledge(valid);
}

// Only supports the address of the firmware, which restarts the device
static void processGo(void)
{
    uint32_t address = receiveAddress();
    if (acknowledge(address == FIRMWARE_BASE))
    {
#if defined(USB_INTERFACE)
        // Let the host read the acknowledgement
        flushSend();
        sleep(50);
#endif
        restart();
    }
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

static __attribute__((noreturn)) void startLoader(void);

extern uint32_t _estack;
#if defined(USB_INTERFACE)
extern uint32_t _sbss;
extern uint32_t _ebss;
#endif

#if defined(STM32G0)
// Handles damaged flash words: the one in the firmware may be erased
void NMI_Handler(void);
#endif

#if defined(USB_INTERFACE)

__attribute__((section(".loader"), used)) const volatile LoaderHeader loaderHeader = {
    &_estack,
    startLoader,
    FLASH_SIZE_,
    DEVICE_NAME,
};

#else

__attribute__((section(".loader"), used)) const struct
{
    uint32_t *sp;
    void (*onReset)(void);
#if defined(STM32G0)
    void (*onNMI)(void);
#endif
} loaderVectorTable = {
    &_estack,
    startLoader,
#if defined(STM32G0)
    NMI_Handler,
#endif
};

#endif

// The receiver leaves the interrupts disabled and the power enabled
static __attribute__((noreturn)) void startLoader(void)
{
#if defined(STM32G0)
    SCB->VTOR = (uint32_t)&loaderVectorTable;
#endif

#if defined(USB_INTERFACE)
    memset(&_sbss, 0, (uint32_t)&_ebss - (uint32_t)&_sbss);

    // Turn off USB, which the firmware left on: otherwise it keeps its pins, and
    // the host does not notice the disconnection
    set_bits(RCC->APB1RSTR, RCC_APB1RSTR_USBRST);
    clear_bits(RCC->APB1RSTR, RCC_APB1RSTR_USBRST);
    clear_bits(RCC->APB1ENR, RCC_APB1ENR_USBEN);

    // The installer is not signed: wait for the host, as after erasing
    erased = !((const uint32_t *)FIRMWARE_BASE)[8];

    initUSB();
#else
    erased = false;

    usart_setup_8e1(USART_INTERFACE, (USART_APB_FREQUENCY + LOADER_BAUDRATE / 2) / LOADER_BAUDRATE);
#endif

    processCommands();
}

#endif
