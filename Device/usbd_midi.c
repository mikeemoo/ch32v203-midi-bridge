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

/* Device to Host MIDI Data Buffers */
uint8_t Device_MIDI_Data[64] = {0x00}; // Buffer for device-to-host data
uint8_t Device_MIDI_Data_Ready = 0;    // Flag indicating data is ready to send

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

/*********************************************************************
 * @fn      MIDI_PrepareDeviceData
 *
 * @brief   Prepare MIDI data from device to be sent to host
 *
 * @param   data - MIDI data buffer
 *          len - data length
 *
 * @return  none
 */
void MIDI_PrepareDeviceData(uint8_t *data, uint16_t len)
{
  if (len > 0 && len <= 64 && !Device_MIDI_Data_Ready)
  {
    /* Copy data to device buffer */
    for (uint16_t i = 0; i < len; i++)
    {
      Device_MIDI_Data[i] = data[i];
    }

    /* Set flag indicating data is ready to send */
    Device_MIDI_Data_Ready = 1;
  }
}

/*********************************************************************
 * @fn      MIDI_GetDeviceData
 *
 * @brief   Get MIDI data from device to send to host
 *
 * @param   data - Buffer to store MIDI data
 *          len - Pointer to store data length
 *
 * @return  1 if data is available, 0 otherwise
 */
uint8_t MIDI_GetDeviceData(uint8_t *data, uint16_t *len)
{
  if (Device_MIDI_Data_Ready)
  {
    /* Copy data to output buffer */
    for (uint16_t i = 0; i < 64; i++)
    {
      data[i] = Device_MIDI_Data[i];
    }

    /* Set length */
    *len = 64;

    /* Clear flag */
    Device_MIDI_Data_Ready = 0;

    return 1;
  }

  return 0;
}
