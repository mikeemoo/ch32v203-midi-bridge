/********************************** (C) COPYRIGHT *******************************
 * File Name          : usb_desc.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2019/10/15
 * Description        : USB Descriptors.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/
#include "usb_lib.h"
#include "usb_desc.h"

/* USB Device Descriptors */
const uint8_t USBD_DeviceDescriptor[] = {
    USBD_SIZE_DEVICE_DESC, // bLength
    0x01,                  // bDescriptorType
    0x10, 0x01,            // bcdUSB
    0x00,                  // bDeviceClass
    0x00,                  // bDeviceSubClass
    0x00,                  // bDeviceProtocol
    DEF_USBD_UEP0_SIZE,    // bMaxPacketSize0
    0x86, 0x1A,            // idVendor
    0x00, 0xFE,            // idProduct
    0x00, 0x01,            // bcdDevice
    0x01,                  // iManufacturer
    0x02,                  // iProduct
    0x00,                  // iSerialNumber
    0x01,                  // bNumConfigurations
};

/* USB Configration Descriptors */
const uint8_t USBD_ConfigDescriptor[] = {
    /* Configuration Descriptor */
    0x09,                                                     // bLength
    0x02,                                                     // bDescriptorType
    USBD_SIZE_CONFIG_DESC & 0xFF, USBD_SIZE_CONFIG_DESC >> 8, // wTotalLength
    0x02,                                                     // bNumInterfaces
    0x01,                                                     // bConfigurationValue
    0x00,                                                     // iConfiguration
    0xA0,                                                     // bmAttributes: Bus Powered; Remote Wakeup
    0x32,                                                     // MaxPower: 100mA

    /* Standard AC Interface Descriptor */
    0x09, // bLength
    0x04, // bDescriptorType
    0x00, // bInterfaceNumber
    0x00, // bAlternateSetting
    0x00, // bNumEndpoints
    0x01, // bInterfaceClass (Audio)
    0x01, // bInterfaceSubClass (Audio Control)
    0x00, // bInterfaceProtocol
    0x00, // iInterface

    /* Class-specific AC Interface Descriptor */
    0x09,       // bLength
    0x24,       // bDescriptorType (CS_INTERFACE)
    0x01,       // bDescriptorSubtype (HEADER)
    0x00, 0x01, // bcdADC (1.0)
    0x09, 0x00, // wTotalLength
    0x01,       // bInCollection
    0x01,       // baInterfaceNr(0)

    /* Standard MS Interface Descriptor */
    0x09, // bLength
    0x04, // bDescriptorType
    0x01, // bInterfaceNumber
    0x00, // bAlternateSetting
    0x02, // bNumEndpoints
    0x01, // bInterfaceClass (Audio)
    0x03, // bInterfaceSubClass (MIDI Streaming)
    0x00, // bInterfaceProtocol
    0x00, // iInterface

    /* Class-specific MS Interface Descriptor */
    0x07,       // bLength
    0x24,       // bDescriptorType (CS_INTERFACE)
    0x01,       // bDescriptorSubtype (MS_HEADER)
    0x00, 0x01, // bcdMSC (1.0)
    0x41, 0x00, // wTotalLength

    /* MIDI IN Jack Descriptor (Embedded) */
    0x06, // bLength
    0x24, // bDescriptorType (CS_INTERFACE)
    0x02, // bDescriptorSubtype (MIDI_IN_JACK)
    0x01, // bJackType (EMBEDDED)
    0x01, // bJackID
    0x00, // iJack

    /* MIDI IN Jack Descriptor (External) */
    0x06, // bLength
    0x24, // bDescriptorType (CS_INTERFACE)
    0x02, // bDescriptorSubtype (MIDI_IN_JACK)
    0x02, // bJackType (EXTERNAL)
    0x02, // bJackID
    0x00, // iJack

    /* MIDI OUT Jack Descriptor (Embedded) */
    0x09, // bLength
    0x24, // bDescriptorType (CS_INTERFACE)
    0x03, // bDescriptorSubtype (MIDI_OUT_JACK)
    0x01, // bJackType (EMBEDDED)
    0x03, // bJackID
    0x01, // bNrInputPins
    0x02, // baSourceID(0)
    0x01, // baSourcePin(0)
    0x00, // iJack

    /* MIDI OUT Jack Descriptor (External) */
    0x09, // bLength
    0x24, // bDescriptorType (CS_INTERFACE)
    0x03, // bDescriptorSubtype (MIDI_OUT_JACK)
    0x02, // bJackType (EXTERNAL)
    0x04, // bJackID
    0x01, // bNrInputPins
    0x01, // baSourceID(0)
    0x01, // baSourcePin(0)
    0x00, // iJack

    /* Standard Bulk OUT Endpoint Descriptor */
    0x09,                                               // bLength
    0x05,                                               // bDescriptorType (ENDPOINT)
    0x01,                                               // bEndpointAddress (OUT, 1)
    0x02,                                               // bmAttributes (Bulk)
    DEF_ENDP_SIZE_MIDI & 0xFF, DEF_ENDP_SIZE_MIDI >> 8, // wMaxPacketSize
    0x00,                                               // bInterval
    0x00,                                               // bRefresh
    0x00,                                               // bSynchAddress

    /* Class-specific MS Bulk OUT Endpoint Descriptor */
    0x05, // bLength
    0x25, // bDescriptorType (CS_ENDPOINT)
    0x01, // bDescriptorSubtype (MS_GENERAL)
    0x01, // bNumEmbMIDIJack
    0x01, // baAssocJackID(0)

    /* Standard Bulk IN Endpoint Descriptor */
    0x09,                                               // bLength
    0x05,                                               // bDescriptorType (ENDPOINT)
    0x81,                                               // bEndpointAddress (IN, 1)
    0x02,                                               // bmAttributes (Bulk)
    DEF_ENDP_SIZE_MIDI & 0xFF, DEF_ENDP_SIZE_MIDI >> 8, // wMaxPacketSize
    0x00,                                               // bInterval
    0x00,                                               // bRefresh
    0x00,                                               // bSynchAddress

    /* Class-specific MS Bulk IN Endpoint Descriptor */
    0x05, // bLength
    0x25, // bDescriptorType (CS_ENDPOINT)
    0x01, // bDescriptorSubtype (MS_GENERAL)
    0x01, // bNumEmbMIDIJack
    0x03  // baAssocJackID(0)
};

/* USB String Descriptors */
const uint8_t USBD_StringLangID[USBD_SIZE_STRING_LANGID] = {
    USBD_SIZE_STRING_LANGID,
    USB_STRING_DESCRIPTOR_TYPE,
    0x09,
    0x04};

/* USB Device String Vendor */
const uint8_t USBD_StringVendor[USBD_SIZE_STRING_VENDOR] = {
    USBD_SIZE_STRING_VENDOR,
    USB_STRING_DESCRIPTOR_TYPE,
    'w', 0, 'c', 0, 'h', 0, '.', 0, 'c', 0, 'n', 0};

/* USB Device String Product */
const uint8_t USBD_StringProduct[USBD_SIZE_STRING_PRODUCT] = {
    USBD_SIZE_STRING_PRODUCT,
    USB_STRING_DESCRIPTOR_TYPE,
    'U', 0, 'S', 0, 'B', 0, ' ', 0, 'M', 0, 'I', 0, 'D', 0, 'I', 0};

/* USB Device String Serial */
uint8_t USBD_StringSerial[USBD_SIZE_STRING_SERIAL] = {
    USBD_SIZE_STRING_SERIAL,
    USB_STRING_DESCRIPTOR_TYPE,
    '0', 0, '1', 0, '2', 0, '0', 0, '3', 0, '2', 0, '0', 0, '2', 0, '0', 0, '3', 0};

/* HID Report Descriptor */
// Removing HID descriptors as they are not needed for MIDI device
