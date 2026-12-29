/*
 * Rad Pro
 * STM32 USB serial port
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

// Also used by the loader (stm32_loader.c). Both must identify themselves in
// the same way, or web browsers ask for permission to use the port again.

#if defined(STM32)

#include "../stm32/device.h"

#if defined(USB_INTERFACE)

#include <string.h>

#include "../stm32/stm32_usb.h"
#include "../system/events.h"
#include "../system/system.h"

#define USB_VID 0x0483
#define USB_PID 0x5740

#define USB_CONTROL_ENDPOINT 0x82

#define USB_EP0_PACKETSIZE_MAX 0x08
#define USB_CONTROL_PACKETSIZE_MAX 0x08

#define USB_CDC_CONTROL_LINE_DTR 0x01

// Declaration of the report descriptor

struct cdc_config
{
    struct usb_config_descriptor config;
    struct usb_iad_descriptor comm_iad;
    struct usb_interface_descriptor comm;
    struct usb_cdc_header_desc cdc_hdr;
    struct usb_cdc_call_mgmt_desc cdc_mgmt;
    struct usb_cdc_acm_desc cdc_acm;
    struct usb_cdc_union_desc cdc_union;
    struct usb_endpoint_descriptor comm_ep;
    struct usb_interface_descriptor data;
    struct usb_endpoint_descriptor data_eprx;
    struct usb_endpoint_descriptor data_eptx;
} __attribute__((packed));

// Device descriptor

static const struct usb_device_descriptor device_desc = {
    .bLength = sizeof(struct usb_device_descriptor),
    .bDescriptorType = USB_DTYPE_DEVICE,
    .bcdUSB = VERSION_BCD(2, 0, 0),
    .bDeviceClass = USB_CLASS_IAD,
    .bDeviceSubClass = USB_SUBCLASS_IAD,
    .bDeviceProtocol = USB_PROTO_IAD,
    .bMaxPacketSize0 = USB_EP0_PACKETSIZE_MAX,
    .idVendor = USB_VID,
    .idProduct = USB_PID,
    .bcdDevice = VERSION_BCD(1, 0, 0),
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = INTSERIALNO_DESCRIPTOR,
    .bNumConfigurations = 1,
};

// Device configuration descriptor

static const struct cdc_config config_desc = {
    .config = {
        .bLength = sizeof(struct usb_config_descriptor),
        .bDescriptorType = USB_DTYPE_CONFIGURATION,
        .wTotalLength = sizeof(struct cdc_config),
        .bNumInterfaces = 2,
        .bConfigurationValue = 1,
        .iConfiguration = NO_DESCRIPTOR,
        .bmAttributes = USB_CFG_ATTR_RESERVED | USB_CFG_ATTR_SELFPOWERED,
        .bMaxPower = USB_CFG_POWER_MA(500),
    },
    .comm_iad = {
        .bLength = sizeof(struct usb_iad_descriptor),
        .bDescriptorType = USB_DTYPE_INTERFASEASSOC,
        .bFirstInterface = 0,
        .bInterfaceCount = 2,
        .bFunctionClass = USB_CLASS_CDC,
        .bFunctionSubClass = USB_CDC_SUBCLASS_ACM,
        .bFunctionProtocol = USB_PROTO_NONE,
        .iFunction = NO_DESCRIPTOR,
    },
    .comm = {
        .bLength = sizeof(struct usb_interface_descriptor),
        .bDescriptorType = USB_DTYPE_INTERFACE,
        .bInterfaceNumber = 0,
        .bAlternateSetting = 0,
        .bNumEndpoints = 1,
        .bInterfaceClass = USB_CLASS_CDC,
        .bInterfaceSubClass = USB_CDC_SUBCLASS_ACM,
        .bInterfaceProtocol = USB_PROTO_NONE,
        .iInterface = NO_DESCRIPTOR,
    },
    .cdc_hdr = {
        .bFunctionLength = sizeof(struct usb_cdc_header_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_HEADER,
        .bcdCDC = VERSION_BCD(1, 1, 0),
    },
    .cdc_mgmt = {
        .bFunctionLength = sizeof(struct usb_cdc_call_mgmt_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_CALL_MANAGEMENT,
        .bmCapabilities = 0,
        .bDataInterface = 1,

    },
    .cdc_acm = {
        .bFunctionLength = sizeof(struct usb_cdc_acm_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_ACM,
        .bmCapabilities = 0,
    },
    .cdc_union = {
        .bFunctionLength = sizeof(struct usb_cdc_union_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_UNION,
        .bMasterInterface0 = 0,
        .bSlaveInterface0 = 1,
    },
    .comm_ep = {
        .bLength = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType = USB_DTYPE_ENDPOINT,
        .bEndpointAddress = USB_CONTROL_ENDPOINT,
        .bmAttributes = USB_EPTYPE_INTERRUPT,
        .wMaxPacketSize = USB_CONTROL_PACKETSIZE_MAX,
        .bInterval = 0xFF,
    },
    .data = {
        .bLength = sizeof(struct usb_interface_descriptor),
        .bDescriptorType = USB_DTYPE_INTERFACE,
        .bInterfaceNumber = 1,
        .bAlternateSetting = 0,
        .bNumEndpoints = 2,
        .bInterfaceClass = USB_CLASS_CDC_DATA,
        .bInterfaceSubClass = USB_SUBCLASS_NONE,
        .bInterfaceProtocol = USB_PROTO_NONE,
        .iInterface = NO_DESCRIPTOR,
    },
    .data_eprx = {
        .bLength = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType = USB_DTYPE_ENDPOINT,
        .bEndpointAddress = USB_DATA_RECEIVE_ENDPOINT,
        .bmAttributes = USB_EPTYPE_BULK,
        .wMaxPacketSize = USB_DATA_PACKETSIZE_MAX,
        .bInterval = 0x01,
    },
    .data_eptx = {
        .bLength = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType = USB_DTYPE_ENDPOINT,
        .bEndpointAddress = USB_DATA_TRANSMIT_ENDPOINT,
        .bmAttributes = USB_EPTYPE_BULK,
        .wMaxPacketSize = USB_DATA_PACKETSIZE_MAX,
        .bInterval = 0x01,
    },
};

static const struct usb_string_descriptor lang_desc = USB_ARRAY_DESC(USB_LANGID_ENG_US);
static const struct usb_string_descriptor manuf_desc_en = USB_STRING_DESC(FIRMWARE_AUTHOR);
static const struct usb_string_descriptor prod_desc_en = USB_STRING_DESC(FIRMWARE_NAME);

static const struct usb_string_descriptor *const dtable[] = {
    &lang_desc,
    &manuf_desc_en,
    &prod_desc_en,
};

usbd_device usbDevice;
// Control transfers: 8-byte request plus the largest data stage, the 18-byte
// serial number string descriptor (other descriptors are sent from flash)
static uint32_t usbdBuffer[0x08];

static struct usb_cdc_line_coding cdc_line = {
    .dwDTERate = 115200,
    .bCharFormat = USB_CDC_1_STOP_BITS,
    .bParityType = USB_CDC_NO_PARITY,
    .bDataBits = 8,
};

static void onUSBReset(usbd_device *dev, uint8_t event, uint8_t ep)
{
    onUSBDisconnect();
}

static usbd_respond onUSBGetDescription(usbd_ctlreq *req, void **address, uint16_t *length)
{
    const uint8_t dtype = req->wValue >> 8;
    const uint8_t dnumber = req->wValue & 0xFF;
    const void *desc;
    uint16_t len = 0;

    switch (dtype)
    {
    case USB_DTYPE_DEVICE:
        desc = &device_desc;

        break;

    case USB_DTYPE_CONFIGURATION:
        desc = &config_desc;
        len = sizeof(config_desc);

        break;

    case USB_DTYPE_STRING:
        if (dnumber < (sizeof(dtable) / sizeof(dtable[0])))
            desc = dtable[dnumber];
        else
            return usbd_fail;

        break;

    default:
        return usbd_fail;
    }

    if (len == 0)
        len = ((struct usb_header_descriptor *)desc)->bLength;

    *address = (void *)desc;
    *length = len;

    return usbd_ack;
}

static usbd_respond onUSBControl(usbd_device *dev, usbd_ctlreq *req, usbd_rqc_callback *callback)
{
    if (((USB_REQ_RECIPIENT | USB_REQ_TYPE) & req->bmRequestType) == (USB_REQ_INTERFACE | USB_REQ_CLASS) &&
        req->wIndex == 0)
    {
        switch (req->bRequest)
        {
        case USB_CDC_SET_CONTROL_LINE_STATE:
            // The host clears DTR when it closes the port
            if (!(req->wValue & USB_CDC_CONTROL_LINE_DTR))
                onUSBDisconnect();

            return usbd_ack;

        case USB_CDC_SET_LINE_CODING:
            memcpy(&cdc_line, req->data, sizeof(cdc_line));

            return usbd_ack;

        case USB_CDC_GET_LINE_CODING:
            dev->status.data_ptr = &cdc_line;
            dev->status.data_count = sizeof(cdc_line);

            return usbd_ack;

        default:
            return usbd_fail;
        }
    }

    return usbd_fail;
}

static usbd_respond onUSBConfigure(usbd_device *dev, uint8_t cfg)
{
    switch (cfg)
    {
    case 0:
        // Deconfigure device
        usbd_ep_deconfig(dev, USB_CONTROL_ENDPOINT);
        usbd_ep_deconfig(dev, USB_DATA_TRANSMIT_ENDPOINT);
        usbd_ep_deconfig(dev, USB_DATA_RECEIVE_ENDPOINT);

        usbd_reg_endpoint(dev, USB_DATA_RECEIVE_ENDPOINT, NULL);
        usbd_reg_endpoint(dev, USB_DATA_TRANSMIT_ENDPOINT, NULL);

        onUSBDisconnect();

        return usbd_ack;

    case 1:
        // Configure device
        usbd_ep_config(dev, USB_DATA_RECEIVE_ENDPOINT, USB_EPTYPE_BULK, USB_DATA_PACKETSIZE_MAX);
        usbd_ep_config(dev, USB_DATA_TRANSMIT_ENDPOINT, USB_EPTYPE_BULK, USB_DATA_PACKETSIZE_MAX);
        usbd_ep_config(dev, USB_CONTROL_ENDPOINT, USB_EPTYPE_INTERRUPT, USB_CONTROL_PACKETSIZE_MAX);

        usbd_reg_endpoint(dev, USB_DATA_RECEIVE_ENDPOINT, onUSBData);
        usbd_reg_endpoint(dev, USB_DATA_TRANSMIT_ENDPOINT, onUSBData);

        return usbd_ack;

    default:
        return usbd_fail;
    }
}

void initUSB(void)
{
    // Enable USB pull-up
#if defined(USB_CH32_PULLUP)
    usb_enable_pullup();
#endif

    // Force USB device reenumeration
    gpio_setup(USB_DP_PORT, USB_DP_PIN, GPIO_MODE_OUTPUT_50MHZ_PUSHPULL);
    gpio_clear(USB_DP_PORT, USB_DP_PIN);
    sleep(50);

    usbd_init(&usbDevice, &usbd_hw, USB_EP0_PACKETSIZE_MAX, usbdBuffer, sizeof(usbdBuffer));
    usbd_reg_config(&usbDevice, onUSBConfigure);
    usbd_reg_control(&usbDevice, onUSBControl);
    usbd_reg_descr(&usbDevice, onUSBGetDescription);
    usbd_reg_event(&usbDevice, usbd_evt_reset, onUSBReset);

    usbd_enable(&usbDevice, true);
    usbd_connect(&usbDevice, true);
}

#if defined(BOOTLOADER_RAM) || defined(LOADER)

static uint8_t usbReceiveBuffer[USB_DATA_PACKETSIZE_MAX];
static int32_t usbReceiveCount;
static int32_t usbReceiveIndex;

void onUSBPolledData(usbd_device *dev, uint8_t event, uint8_t ep)
{
    if (event == usbd_evt_eprx)
    {
        usbReceiveCount = usbd_ep_read(dev, USB_DATA_RECEIVE_ENDPOINT, usbReceiveBuffer, USB_DATA_PACKETSIZE_MAX);
        usbReceiveIndex = 0;
    }
}

int32_t pollUSB(void)
{
    // Handles one event, so that no packet is read before using the previous one
    if (usbReceiveIndex >= usbReceiveCount)
        usbd_poll(&usbDevice);

    return (usbReceiveIndex < usbReceiveCount) ? usbReceiveBuffer[usbReceiveIndex++] : -1;
}

#endif

#endif

#endif
