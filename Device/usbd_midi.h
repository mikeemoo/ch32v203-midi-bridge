/********************************** (C) COPYRIGHT *******************************
 * File Name          : usbd_midi.h
 * Author             : WCH (Modified for MIDI)
 * Version            : V1.0.0
 * Date               : 2024/06/01
 * Description        : USB MIDI device header file
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

#ifndef __USBD_MIDI_H
#define __USBD_MIDI_H

/*******************************************************************************/
/* Included Header Files */
#include "debug.h"
#include "string.h"
#include "usb_lib.h"
#include "usb_desc.h"
#include "usb_prop.h"
#include "usb_pwr.h"
#include "ch32v20x_usb.h"

/*******************************************************************************/
/* MIDI Class-Specific Codes */
#define USB_DEVICE_CLASS_AUDIO 0x01
#define USB_INTERFACE_CLASS_AUDIO 0x01
#define USB_INTERFACE_SUBCLASS_MIDI_STREAMING 0x03

/* MIDI Descriptor Types */
#define AUDIO_INTERFACE_DESCRIPTOR_TYPE 0x24
#define MIDI_INTERFACE_DESCRIPTOR_TYPE 0x25

/* MIDI Descriptor Subtypes */
#define MIDI_DESCRIPTOR_HEADER 0x01
#define MIDI_DESCRIPTOR_IN_JACK 0x02
#define MIDI_DESCRIPTOR_OUT_JACK 0x03
#define MIDI_DESCRIPTOR_ELEMENT 0x04

/* MIDI Jack Types */
#define MIDI_JACK_TYPE_EMBEDDED 0x01
#define MIDI_JACK_TYPE_EXTERNAL 0x02

/* MIDI Data Message Format */
#define MIDI_CIN_MISC 0x00
#define MIDI_CIN_CABLE_EVENT 0x01
#define MIDI_CIN_SYSTEM_COMMON_2BYTE 0x02
#define MIDI_CIN_SYSTEM_COMMON_3BYTE 0x03
#define MIDI_CIN_SYSEX_START 0x04
#define MIDI_CIN_SYSEX_CONTINUE 0x05
#define MIDI_CIN_SYSEX_END_1BYTE 0x06
#define MIDI_CIN_SYSEX_END_2BYTE 0x07
#define MIDI_CIN_SYSEX_END_3BYTE 0x08
#define MIDI_CIN_NOTE_OFF 0x08
#define MIDI_CIN_NOTE_ON 0x09
#define MIDI_CIN_POLY_KEYPRESS 0x0A
#define MIDI_CIN_CONTROL_CHANGE 0x0B
#define MIDI_CIN_PROGRAM_CHANGE 0x0C
#define MIDI_CIN_CHANNEL_PRESSURE 0x0D
#define MIDI_CIN_PITCH_BEND 0x0E
#define MIDI_CIN_SINGLE_BYTE 0x0F

/* Device Type Definitions */
#define DEC_MIDI 0x03

/*******************************************************************************/
/* Function Declaration */
extern void TIM3_Init(uint16_t arr, uint16_t psc);
uint8_t USBD_ENDPx_DataUp(uint8_t endp, uint8_t *pbuf, uint16_t len);
void MIDI_ProcessPacket(uint8_t *buf, uint16_t len);
uint8_t MIDI_SendPacket(uint8_t *data, uint16_t len);
void MIDI_PrepareDeviceData(uint8_t *data, uint16_t len);
uint8_t MIDI_GetDeviceData(uint8_t *data, uint16_t *len);

/* External variables */
extern uint8_t Device_MIDI_Data[64];
extern uint8_t Device_MIDI_Data_Ready;
extern uint8_t MIDI_Data_Pack[64];
extern uint8_t MIDI_Data_Buffer[64];
extern uint8_t MIDI_Data_Pack_Full;
extern uint8_t MIDI_Data_Buffer_Full;
extern uint8_t MIDI_Data_State;

#endif
