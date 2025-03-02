/********************************** (C) COPYRIGHT *******************************
 * File Name          : usb_endp.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2021/08/08
 * Description        : Endpoint routines
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/
#include "usb_lib.h"
#include "usb_desc.h"
#include "usb_mem.h"
#include "hw_config.h"
#include "usb_istr.h"
#include "usb_pwr.h"
#include "usbd_midi.h"

uint8_t USBD_Endp1_Busy, USBD_Endp2_Busy;
u16 USB_Rx_Cnt = 0;

/*********************************************************************
 * @fn      EP1_IN_Callback
 *
 * @brief  Endpoint 1 IN.
 *
 * @return  none
 */
void EP1_IN_Callback(void)
{
  USBD_Endp1_Busy = 0;
}

/*********************************************************************
 * @fn      EP2_IN_Callback
 *
 * @brief  Endpoint 2 IN.
 *
 * @return  none
 */
void EP2_IN_Callback(void)
{
  USBD_Endp2_Busy = 0;
}

/*********************************************************************
 * @fn      EP1_OUT_Callback
 *
 * @brief  Endpoint 1 OUT - Used for MIDI data from host
 *
 * @return  none
 */
void EP1_OUT_Callback(void)
{
  uint16_t USB_Rx_Cnt;
  uint8_t USB_Rx_Buffer[64];

  /* Get the received data buffer and update the counter */
  USB_Rx_Cnt = USB_SIL_Read(EP1_OUT, USB_Rx_Buffer);

  /* Toggle LED to indicate MIDI data reception from host */
  LED_Toggle();

  /* Process MIDI data */
  MIDI_ProcessPacket(USB_Rx_Buffer, USB_Rx_Cnt);

  /* Enable the receive of data on EP1 */
  SetEPRxStatus(ENDP1, EP_RX_VALID);
}

/*********************************************************************
 * @fn      USBD_ENDPx_DataUp
 *
 * @brief  USBD ENDPx DataUp Function
 *
 * @param   endp - endpoint num.
 *          *pbuf - A pointer points to data.
 *          len - data length to transmit.
 *
 * @return  data up status.
 */
uint8_t USBD_ENDPx_DataUp(uint8_t endp, uint8_t *pbuf, uint16_t len)
{
  if (endp == ENDP1)
  {
    if (USBD_Endp1_Busy)
    {
      return USB_ERROR;
    }

    /* Toggle LED to indicate MIDI data transmission to host */
    LED_Toggle();

    USB_SIL_Write(EP1_IN, pbuf, len);
    USBD_Endp1_Busy = 1;
    SetEPTxStatus(ENDP1, EP_TX_VALID);
  }
  else if (endp == ENDP2)
  {
    if (USBD_Endp2_Busy)
    {
      return USB_ERROR;
    }

    /* Toggle LED to indicate data transmission to host */
    LED_Toggle();

    USB_SIL_Write(EP2_IN, pbuf, len);
    USBD_Endp2_Busy = 1;
    SetEPTxStatus(ENDP2, EP_TX_VALID);
  }
  else
  {
    return USB_ERROR;
  }
  return USB_SUCCESS;
}
