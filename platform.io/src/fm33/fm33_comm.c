/*
 * Rad Pro
 * FM33 communications
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * UART5 on PD0/PD1, connected to the USB serial bridge.
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../peripherals/comm.h"
#include "../system/system.h"

#define COMM_SERIAL_BAUDRATE 115200

// Keeps the compiler (with LTO) from moving buffer writes past the state
// change that hands the buffer to the interrupt handler
#define COMM_BARRIER() __asm__ volatile("" ::: "memory")

// Bounds the wait for the last character (87 us at 115200 baud)
#define COMM_TX_TIMEOUT 10000

void initCommHardware(void)
{
}

void openComm(void)
{
    // UART: 8N1
    set_bits(RCC->PCLKCR3, RCC_PCLKCR3_UART5);

    UART_INTERFACE->CSR = 0;
    UART_INTERFACE->BGR = (APB_FREQUENCY + COMM_SERIAL_BAUDRATE / 2) / COMM_SERIAL_BAUDRATE - 1;
    UART_INTERFACE->ISR = UART_ISR_OERR;
    UART_INTERFACE->IER = UART_IER_RXBF_IE;
    UART_INTERFACE->CSR = UART_CSR_PDSEL_8BIT | UART_CSR_RXEN | UART_CSR_TXEN;

    // GPIO
    gpio_setup_digital(UART_RX_PORT, UART_RX_PIN, false);
    gpio_setup_digital(UART_TX_PORT, UART_TX_PIN, false);

    // Reset the comm state before the interrupt handler can use it
    clearComm(true);

    NVIC_SetPriority(UART_IRQ, 1);
    NVIC_EnableIRQ(UART_IRQ);
}

void closeComm(void)
{
    NVIC_DisableIRQ(UART_IRQ);

    UART_INTERFACE->IER = 0;

    // Let the last character leave the shift register
    for (uint32_t i = 0; i < COMM_TX_TIMEOUT; i++)
    {
        if (get_bits(UART_INTERFACE->ISR, UART_ISR_TXSE))
            break;
    }

    // GPIO
    gpio_setup_analog(UART_RX_PORT, UART_RX_PIN);
    gpio_setup_analog(UART_TX_PORT, UART_TX_PIN);

    // UART
    UART_INTERFACE->CSR = 0;
    clear_bits(RCC->PCLKCR3, RCC_PCLKCR3_UART5);

    clearComm(false);
}

void transmitComm(void)
{
    COMM_BARRIER();

    comm.state = COMM_TX;

    set_bits(UART_INTERFACE->IER, UART_IER_TXBE_IE);
}

void pollComm(void)
{
}

void UART_IRQ_HANDLER(void)
{
    uint32_t status = UART_INTERFACE->ISR;

    int16_t c = -1;

    if (status & UART_ISR_RXBF)
        c = UART_INTERFACE->RXBUF & 0xff;

    if (status & UART_ISR_OERR)
    {
        // Write 1 to clear
        UART_INTERFACE->ISR = UART_ISR_OERR;

        // Characters were lost: discard the command
        if (comm.state == COMM_RX)
            invalidateCommCommand();
    }

    switch (comm.state)
    {
    case COMM_RX:
        if (c >= 0)
            receiveCommChar(c);

        break;

    case COMM_TX:
        if (status & UART_ISR_TXBE)
        {
            c = comm.buffer[comm.bufferIndex++];
            if (c != '\0')
                UART_INTERFACE->TXBUF = c;
            else
            {
                clear_bits(UART_INTERFACE->IER, UART_IER_TXBE_IE);

                endCommTransmit();
            }
        }

        break;

    default:
        break;
    }
}

#endif
