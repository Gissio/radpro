/*
 * Rad Pro
 * STM32 bootloader
 *
 * (C) 2026 Gissio
 *
 * License: MIT
 */

// Receives a program over the serial port and runs it from RAM. Used on devices
// whose system bootloader can't use the serial port. See docs/comm.md.
//
// The device turns off when USB is disconnected: powerOff() has disabled the
// power, so it only runs while USB powers it. With PWR_USB_USART, USB is the only
// power source, but needs the power enabled.

#if defined(STM32) && defined(BOOTLOADER_RAM)

#include "../stm32/device.h"
#include "../system/power.h"
#include "../system/system.h"

#define BOOTLOADER_READY 0x79

// Polls of the serial port before giving up (about 10 s at 8 MHz)
#define BOOTLOADER_RECEIVE_POLLS 4000000

// Top of the RAM, used by the stack of the receiver
#define BOOTLOADER_STACK_SIZE 0x200

#define FIRMWARE_VECTOR_TABLE ((const VectorTable *)FIRMWARE_BASE)
#define PROGRAM_VECTOR_TABLE ((const VectorTable *)SRAM_BASE)

#define PROGRAM_SIZE_MAX (FIRMWARE_VECTOR_TABLE->sp - BOOTLOADER_STACK_SIZE - SRAM_BASE)

// Lets the watchdog reset the device: the firmware then powers on by itself
static __attribute__((noreturn)) void restart(void)
{
    while (true)
        ;
}

static uint32_t receiveByte(void)
{
    for (uint32_t i = 0; i < BOOTLOADER_RECEIVE_POLLS; i++)
    {
        iwdg_reload();

        if (usart_is_receive_ready(USART_INTERFACE))
            return (uint8_t)usart_receive(USART_INTERFACE);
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

// Receives the size of the program, its checksum and the program. The memory of
// the firmware is overwritten.
static __attribute__((noreturn, used)) void receiveProgram(void)
{
    usart_send(USART_INTERFACE, BOOTLOADER_READY);

    uint32_t size = receiveWord();
    uint32_t checksum = receiveWord();

    if (size > PROGRAM_SIZE_MAX)
        restart();

    uint8_t *program = (uint8_t *)SRAM_BASE;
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

#if defined(PWR_USB_USART)
    setPowerEnabled(true);
#endif

    // Move the stack to the top of the RAM, out of the way of the program
    __asm__ volatile("msr msp, %0\n"
                     "bx %1\n"
                     : : "r"(FIRMWARE_VECTOR_TABLE->sp), "r"(receiveProgram));
    __builtin_unreachable();
}

#endif
