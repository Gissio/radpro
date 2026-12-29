/*
 * Rad Pro
 * STM32 communications
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(STM32)

#include "../peripherals/comm.h"
#include "../stm32/device.h"
#include "../system/cstring.h"
#include "../system/events.h"
#include "../system/power.h"
#include "../system/system.h"

#define COMM_SERIAL_BAUDRATE 115200

// Keeps the compiler (with LTO) from moving buffer writes past the state
// change that hands the buffer to the interrupt handler
#define COMM_BARRIER() __asm__ volatile("" ::: "memory")

#if defined(USART_INTERFACE)

// Pins. With PWR_USB_USART, a pull-down on RX detects when the serial adapter is
// disconnected, also while the comm is closed.
#if defined(STM32F0) || defined(STM32G0) || defined(STM32L4)
#if defined(PWR_USB_USART)
#define USART_RX_PULL GPIO_PULL_PULLDOWN
#define disableRX()
#else
#define USART_RX_PULL GPIO_PULL_FLOATING
#define disableRX() gpio_setup_analog(USART_RX_PORT, USART_RX_PIN, GPIO_PULL_FLOATING)
#endif
#define enableRX() \
    gpio_setup_af(USART_RX_PORT, USART_RX_PIN, GPIO_OUTPUTTYPE_PUSHPULL, GPIO_OUTPUTSPEED_50MHZ, USART_RX_PULL, USART_RX_AF)
#define enableTX() \
    gpio_setup_af(USART_TX_PORT, USART_TX_PIN, GPIO_OUTPUTTYPE_PUSHPULL, GPIO_OUTPUTSPEED_50MHZ, GPIO_PULL_FLOATING, USART_TX_AF)
#define pullUpTX() gpio_setup_input(USART_TX_PORT, USART_TX_PIN, GPIO_PULL_PULLUP)
#define disableTX() gpio_setup_analog(USART_TX_PORT, USART_TX_PIN, GPIO_PULL_FLOATING)
#elif defined(STM32F1)
#if defined(PWR_USB_USART)
#define enableRX() // Set up by initPower()
#else
#define enableRX() gpio_setup(USART_RX_PORT, USART_RX_PIN, GPIO_MODE_INPUT_FLOATING)
#endif
#define disableRX() // Stays an input
#define enableTX() gpio_setup(USART_TX_PORT, USART_TX_PIN, GPIO_MODE_OUTPUT_50MHZ_AF_PUSHPULL)
#define pullUpTX() gpio_setup(USART_TX_PORT, USART_TX_PIN, GPIO_MODE_INPUT_PULLUP)
#define disableTX() gpio_setup(USART_TX_PORT, USART_TX_PIN, GPIO_MODE_INPUT_FLOATING)
#endif

void openComm(void)
{
    // RCC
    rcc_reset_usart(USART_INTERFACE);
    rcc_enable_usart(USART_INTERFACE);

    // GPIO
    enableRX();
#if !defined(PWR_USB_USART)
    enableTX();
#endif

    // USART
    usart_setup_8n1(USART_INTERFACE, (USART_APB_FREQUENCY + COMM_SERIAL_BAUDRATE / 2) / COMM_SERIAL_BAUDRATE);
    usart_enable_receive_interrupt(USART_INTERFACE);

    // Reset the comm state before the interrupt handler can use it
    clearComm(true);

    nvic_set_priority(USART_IRQ, 0x40);
    NVIC_EnableIRQ(USART_IRQ);
}

void closeComm(void)
{
    NVIC_DisableIRQ(USART_IRQ);

    // GPIO
    disableRX();
    disableTX();

    // RCC
    rcc_disable_usart(USART_INTERFACE);

    clearComm(false);
}

void transmitComm(void)
{
    COMM_BARRIER();

    comm.state = COMM_TX;

#if defined(PWR_USB_USART)
    enableTX();
#endif

    usart_enable_transmit_interrupt(USART_INTERFACE);
}

void USART_IRQ_HANDLER(void)
{
    // Check for overrun before reading the data register: on STM32F1,
    // reading the status and then the data register clears the flag
    bool overrun = usart_is_overrun(USART_INTERFACE);

    int16_t c = -1;

    if (usart_is_receive_ready(USART_INTERFACE))
        c = usart_receive(USART_INTERFACE);

    if (overrun)
    {
        // On STM32F1, the data register read above already cleared the flag
        // (overrun implies receive ready); another read could discard a
        // character that just arrived
#if !defined(STM32F1)
        usart_clear_overrun(USART_INTERFACE);
#endif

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
        if (usart_is_send_ready(USART_INTERFACE))
        {
            c = comm.buffer[comm.bufferIndex++];
            if (c != '\0')
            {
                usart_send(USART_INTERFACE, c);
#if defined(PWR_USB_USART) && !defined(STM32F1)
                // On GD32F150, sending does not clear the flag
                usart_clear_transmission_complete(USART_INTERFACE);
#endif
            }
            else
            {
                usart_disable_transmit_interrupt(USART_INTERFACE);

                endCommTransmit();
            }
        }

        break;

    default:
        break;
    }
}

#elif defined(USB_INTERFACE)

#include "../stm32/stm32_usb.h"

static volatile bool commResetRequested;

// Called from the USB interrupt when the host closes the port, deconfigures
// or resets the device: an unfinished exchange would otherwise stall, and a
// stalled datalog transfer keeps logging paused
void onUSBDisconnect(void)
{
    if (comm.state == COMM_RX)
    {
        // The interrupt owns the buffer while receiving: drop any partial command
        comm.bufferIndex = 0;
        comm.previousChar = '\0';
    }
    else
    {
        // The main loop owns the buffer: let pollComm() reset the comm state
        commResetRequested = true;
    }
}

void onUSBData(usbd_device *dev, uint8_t event, uint8_t ep)
{
    char receiveBuffer[USB_DATA_PACKETSIZE_MAX];
    int32_t receivedBytes;

    if (event == usbd_evt_eprx)
        receivedBytes = usbd_ep_read(dev, USB_DATA_RECEIVE_ENDPOINT, receiveBuffer, USB_DATA_PACKETSIZE_MAX);
    else
        receivedBytes = 0;

    if (!comm.open)
        return;

    switch (comm.state)
    {
    case COMM_RX:
        // Nothing is left over from a closed connection while receiving,
        // so a pending reset must not discard this new command
        commResetRequested = false;

        for (int32_t i = 0;
             i < receivedBytes;
             i++)
        {
            if (receiveCommChar(receiveBuffer[i]))
            {
                // Dummy write to generate write interrupts
                usbd_ep_write(dev, USB_DATA_TRANSMIT_ENDPOINT, NULL, 0);

                // Discard the rest of the packet, so it does not overwrite the command
                break;
            }
        }

        break;

    case COMM_RX_READY:
    case COMM_TX_READY:
        // Zero-length writes generate transmit events, which keep polling
        // until the main loop has a response ready
        usbd_ep_write(dev, USB_DATA_TRANSMIT_ENDPOINT, NULL, 0);

        break;

    case COMM_TX:
    {
        const char *sendBuffer = comm.buffer + comm.bufferIndex;

        int32_t sentBytes = usbd_ep_write(dev, USB_DATA_TRANSMIT_ENDPOINT, sendBuffer, strlen(sendBuffer));

        // Endpoint still busy (e.g. on a receive event): retry on the next
        // transmit event
        if (sentBytes < 0)
            break;

        comm.bufferIndex += sentBytes;

        if (comm.buffer[comm.bufferIndex] == '\0')
            endCommTransmit();

        break;
    }
    }
}

void transmitComm(void)
{
    COMM_BARRIER();

    comm.state = COMM_TX;
}

void USB_IRQ_HANDLER(void)
{
    usbd_poll(&usbDevice);
}

void initCommHardware(void)
{
    clearComm(false);

    // The bootloader may have left USB running: the interrupt handler can only
    // run after setting up the device
    initUSB();

    nvic_set_priority(USB_IRQ, 0x80);
    NVIC_EnableIRQ(USB_IRQ);
}

// Resets the comm state without the USB interrupt handler running halfway
static void resetComm(bool open)
{
    NVIC_DisableIRQ(USB_IRQ);

    commResetRequested = false;
    clearComm(open);

    NVIC_EnableIRQ(USB_IRQ);
}

void openComm(void)
{
    resetComm(true);
}

void closeComm(void)
{
    resetComm(false);
}

void pollComm(void)
{
    if (commResetRequested)
        resetComm(comm.open);
}

#else

void openComm(void)
{
    clearComm(true);
}

void closeComm(void)
{
    clearComm(false);
}

void transmitComm(void)
{
    // No comm hardware: discard the response
    endCommTransmit();
}

#endif

// USART or no comm hardware
#if defined(USART_INTERFACE) || !defined(USB_INTERFACE)

void initCommHardware(void)
{
}

void pollComm(void)
{
#if defined(PWR_USB_USART)
    // Between responses, a pull-up keeps the TX line high: driving it would
    // power the serial adapter after unplugging USB, and its TX line would stay
    // high
    if (comm.open &&
        (comm.state == COMM_RX) &&
        usart_is_transmission_complete(USART_INTERFACE))
        pullUpTX();
#endif
}

#endif

#endif
