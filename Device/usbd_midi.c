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
  /* Validate input parameters */
  if (buf == NULL || len == 0 || len > 64)
  {
    return;
  }

  /* Simple double-buffering approach */
  if (!MIDI_Data_Pack_Full)
  {
    /* Primary buffer is available */
    memset(MIDI_Data_Pack, 0, sizeof(MIDI_Data_Pack));
    memcpy(MIDI_Data_Pack, buf, len);
    MIDI_Data_Pack_Full = 1;
  }
  else if (!MIDI_Data_Buffer_Full)
  {
    /* Secondary buffer is available */
    memset(MIDI_Data_Buffer, 0, sizeof(MIDI_Data_Buffer));
    memcpy(MIDI_Data_Buffer, buf, len);
    MIDI_Data_Buffer_Full = 1;
  }
  /* If both buffers are full, we have to drop this packet */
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
  /* Validate input parameters */
  if (data == NULL || len == 0 || len > 64)
  {
    return;
  }

  /* Only proceed if the device buffer is not already full */
  if (!Device_MIDI_Data_Ready)
  {
    /* Clear buffer first to ensure no stale data */
    memset(Device_MIDI_Data, 0, sizeof(Device_MIDI_Data));

    /* Copy data to device buffer */
    memcpy(Device_MIDI_Data, data, len);

    /* Set flag indicating data is ready to send */
    Device_MIDI_Data_Ready = 1;
  }
  /* If buffer is full, we have to drop this packet */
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
  /* Validate input parameters */
  if (data == NULL || len == NULL)
  {
    return 0;
  }

  if (Device_MIDI_Data_Ready)
  {
    /* Copy data to output buffer */
    memcpy(data, Device_MIDI_Data, sizeof(Device_MIDI_Data));

    /* Set length - we always use the full buffer size for simplicity */
    *len = sizeof(Device_MIDI_Data);

    /* Clear the source buffer */
    memset(Device_MIDI_Data, 0, sizeof(Device_MIDI_Data));

    /* Clear flag */
    Device_MIDI_Data_Ready = 0;

    return 1;
  }

  return 0;
}
