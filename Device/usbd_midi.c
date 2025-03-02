/********************************** (C) COPYRIGHT *******************************
 * File Name          : usbd_midi.c
 * Author             : WCH (Modified for MIDI)
 * Version            : V1.0.0
 * Date               : 2024/06/01
 * Description        : USB MIDI device implementation
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

/*******************************************************************************/
/* Header Files */
#include "usbd_midi.h"
#include "main.h"

/*******************************************************************************/
/* Variable Definition */

/* MIDI Data Buffers */
uint8_t MIDI_Data_Pack[64] = {0x00};   // Primary MIDI buffer
uint8_t MIDI_Data_Buffer[64] = {0x00}; // Secondary MIDI buffer
uint8_t MIDI_Data_Pack_Full = 0;       // Primary MIDI buffer state
uint8_t MIDI_Data_Buffer_Full = 0;     // Secondary MIDI buffer state
uint8_t MIDI_Data_State = 0;           // Current MIDI buffer

/*********************************************************************
 * @fn      MIDI_ProcessPacket
 *
 * @brief   Process MIDI packet from host
 *
 * @param   buf - MIDI data buffer
 *          len - Data length
 *
 * @return  none
 */
void MIDI_ProcessPacket(uint8_t *buf, uint16_t len)
{
  /* Process MIDI data for LED blinking - do this first */
  Process_MIDI_Data(buf, len);

  /* Store MIDI data in buffer for forwarding */
  if (len > 0 && len <= 64)
  {
    if (MIDI_Data_State)
    {
      for (uint16_t i = 0; i < len; i++)
      {
        MIDI_Data_Pack[i] = buf[i];
      }
      MIDI_Data_Pack_Full = 1;
    }
    else
    {
      for (uint16_t i = 0; i < len; i++)
      {
        MIDI_Data_Buffer[i] = buf[i];
      }
      MIDI_Data_Buffer_Full = 1;
    }
  }
}

/*********************************************************************
 * @fn      MIDI_SendPacket
 *
 * @brief   Send MIDI packet to host
 *
 * @param   data - MIDI data buffer
 *          len - data length
 *
 * @return  status
 */
uint8_t MIDI_SendPacket(uint8_t *data, uint16_t len)
{
  uint8_t status;

  // Send MIDI data to the host
  status = USBD_ENDPx_DataUp(ENDP1, data, len);

  return status;
}
