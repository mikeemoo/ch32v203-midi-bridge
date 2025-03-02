/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.h
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2024/06/01
 * Description        : Main program header file.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

#ifndef __MAIN_H
#define __MAIN_H

#include "debug.h"
#include "usb_lib.h"
#include "usb_desc.h"
#include "usb_pwr.h"
#include "usb_prop.h"
#include "usbd_composite_km.h"
#include "usb_host_config.h"
#include "hw_config.h"

/* MIDI Code Index Number (CIN) definitions */
#define MIDI_CIN_NOTE_OFF 0x08
#define MIDI_CIN_NOTE_ON 0x09
#define MIDI_CIN_POLY_KEYPRESS 0x0A
#define MIDI_CIN_CONTROL_CHANGE 0x0B
#define MIDI_CIN_PROGRAM_CHANGE 0x0C
#define MIDI_CIN_AFTER_TOUCH 0x0D
#define MIDI_CIN_PITCH_BEND 0x0E
#define MIDI_CIN_SINGLE_BYTE 0x0F

/* Global variables for MIDI note detection */
extern volatile uint8_t midi_note_received;

/* External declarations for MIDI data buffers and state variables */
extern uint8_t MIDI_Data_Pack[64];    /* Primary MIDI buffer */
extern uint8_t MIDI_Data_Buffer[64];  /* Secondary MIDI buffer */
extern uint8_t MIDI_Data_Pack_Full;   /* Primary MIDI buffer state */
extern uint8_t MIDI_Data_Buffer_Full; /* Secondary MIDI buffer state */
extern uint8_t MIDI_Data_State;       /* Current MIDI buffer */

/* Device to Host MIDI Data Buffers */
extern uint8_t Device_MIDI_Data[64];   /* Buffer for device-to-host data */
extern uint8_t Device_MIDI_Data_Ready; /* Flag indicating data is ready to send */

/* Function declarations */
void LED_Init(void);
void Process_MIDI_Data(uint8_t *data, uint16_t len);

/* MIDI device functions */
void MIDI_ProcessPacket(uint8_t *data, uint16_t len);
uint8_t MIDI_SendPacket(uint8_t *data, uint16_t len);
void MIDI_PrepareDeviceData(uint8_t *data, uint16_t len);
uint8_t MIDI_GetDeviceData(uint8_t *data, uint16_t *len);

#endif /* __MAIN_H */
