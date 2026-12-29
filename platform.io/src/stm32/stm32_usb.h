/*
 * Rad Pro
 * STM32 USB serial port
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(STM32_USB_H)
#define STM32_USB_H

#include "usb.h"
#include "usb_cdc.h"

#define USB_DATA_RECEIVE_ENDPOINT 0x01
#define USB_DATA_TRANSMIT_ENDPOINT 0x81

#define USB_DATA_PACKETSIZE_MAX 0x40

extern usbd_device usbDevice;

void initUSB(void);

// Called when the host closes the port, or deconfigures or resets the device
void onUSBDisconnect(void);
// Called when data was received or sent
void onUSBData(usbd_device *dev, uint8_t event, uint8_t ep);

// Without interrupts, onUSBPolledData() and pollUSB() receive the data

void onUSBPolledData(usbd_device *dev, uint8_t event, uint8_t ep);
// Returns a byte, or -1 if there is none
int32_t pollUSB(void);

#endif
