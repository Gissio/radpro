/*
 * Rad Pro
 * STM32 bootloader
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

// Receives a program over the serial port or USB and runs it from RAM. Used on
// devices whose system bootloader can't use them. See docs/comm.md.

#if defined(STM32) && defined(BOOTLOADER_RAM)

#include "../stm32/device.h"
#include "../stm32/stm32_restart.h"
#include "../system/system.h"

#define BOOTLOADER_READY 0x79

#if defined(USB_INTERFACE)

#include "../stm32/stm32_usb.h"

// Polls of USB before giving up (about 10 s at 72 MHz)
#define BOOTLOADER_RECEIVE_POLLS 10000000

#else

// Polls of the serial port before giving up (about 10 s at 16 MHz)
#define BOOTLOADER_RECEIVE_POLLS 8000000

// Top of the RAM, used by the stack of the receiver
#define BOOTLOADER_STACK_SIZE 0x200

#define FIRMWARE_VECTOR_TABLE ((const VectorTable *)FIRMWARE_BASE)

#define BOOTLOADER_PROGRAM_BASE SRAM_BASE
#define BOOTLOADER_PROGRAM_SIZE (FIRMWARE_VECTOR_TABLE->sp - BOOTLOADER_STACK_SIZE - SRAM_BASE)

#endif

#define PROGRAM_VECTOR_TABLE ((const VectorTable *)BOOTLOADER_PROGRAM_BASE)

static uint32_t receiveByte(void)
{
    for (uint32_t i = 0; i < BOOTLOADER_RECEIVE_POLLS; i++)
    {
        iwdg_reload();

#if defined(USB_INTERFACE)
        int32_t value = pollUSB();
        if (value >= 0)
            return value;
#else
        if (usart_is_receive_ready(USART_INTERFACE))
            return (uint8_t)usart_receive(USART_INTERFACE);
#endif
    }

    restart();
}

static uint32_t receiveWord(void)
{
    uint32_t value = 0;
    for (uint32_t i = 0; i < 4; i++)
        value = (value << 8) | receiveByte();

    return value;
}

static void sendReady(void)
{
#if defined(USB_INTERFACE)
    // The endpoint is busy until the host reads the previous packet
    const uint8_t data = BOOTLOADER_READY;
    for (uint32_t i = 0; i < BOOTLOADER_RECEIVE_POLLS; i++)
    {
        iwdg_reload();

        if (usbd_ep_write(&usbDevice, USB_DATA_TRANSMIT_ENDPOINT, &data, 1) >= 0)
            break;
    }
#else
    usart_send(USART_INTERFACE, BOOTLOADER_READY);
#endif
}

// Receives the size of the program, its checksum and the program. Over the
// serial port, the memory of the firmware is overwritten.
static __attribute__((noreturn, used)) void receiveProgram(void)
{
    sendReady();

    uint32_t size = receiveWord();
    uint32_t checksum = receiveWord();

    if (size > BOOTLOADER_PROGRAM_SIZE)
        restart();

    uint8_t *program = (uint8_t *)BOOTLOADER_PROGRAM_BASE;
    for (uint32_t i = 0; i < size; i++)
    {
        uint32_t value = receiveByte();
        program[i] = value;
        checksum -= value;
        checksum = (checksum << 1) | (checksum >> 31);
    }

    if (checksum)
        restart();

    __asm__ volatile("msr msp, %0\n"
                     "bx %1\n"
                     : : "r"(PROGRAM_VECTOR_TABLE->sp), "r"(PROGRAM_VECTOR_TABLE->onReset));
    __builtin_unreachable();
}

void startBootloader(void)
{
    __disable_irq();

#if defined(USB_INTERFACE)
    usbd_reg_endpoint(&usbDevice, USB_DATA_RECEIVE_ENDPOINT, onUSBPolledData);

    receiveProgram();
#else
    // Move the stack to the top of the RAM, out of the way of the program
    __asm__ volatile("msr msp, %0\n"
                     "bx %1\n"
                     : : "r"(FIRMWARE_VECTOR_TABLE->sp), "r"(receiveProgram));
    __builtin_unreachable();
#endif
}

#endif
