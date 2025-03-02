/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2021/06/06
 * Description        : Main program body.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

#include "main.h"

/* Global variables for MIDI note detection */
volatile uint8_t midi_note_received = 0;

/*********************************************************************
 * @fn      LED_Init
 *
 * @brief   Initialize the onboard LED (PA15).
 *
 * @return  none
 */
void LED_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure = {0};

  /* Enable GPIOA clock */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/*********************************************************************
 * @fn      Process_MIDI_Data
 *
 * @brief   Process MIDI data from host to check for note messages
 *
 * @param   data - MIDI data buffer
 *          len - Data length
 *
 * @return  none
 */
void Process_MIDI_Data(uint8_t *data, uint16_t len)
{
  /* No LED blinking - just process the data silently */
  /* This function can be used for any MIDI data processing if needed in the future */
}

/*********************************************************************
 * @fn      main
 *
 * @brief   Main program.
 *
 * @return  none
 */
int main(void)
{
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
  Delay_Init();
  USART_Printf_Init(115200);
  LED_Init();

  /* Turn LED off after test */
  GPIO_ResetBits(GPIOA, GPIO_Pin_15);

  /* Initialize timer for USB host timing */
  TIM3_Init(1, SystemCoreClock / 10000 - 1);

  /* USB initialization */
  Set_USBConfig();

  /* Reset USB port to ensure proper detection */
  USB_Port_Set(DISABLE, DISABLE);
  Delay_Ms(20);
  USB_Port_Set(ENABLE, ENABLE);

  USB_Init();
  USB_Interrupts_Config();

  /* Wait for USB configuration */
  while (bDeviceState != CONFIGURED)
  {
    Delay_Ms(100);
  }

  /* Initialize USB host */
  USBFS_RCC_Init();
  USBFS_Host_Init(ENABLE);
  memset(&RootHubDev.bStatus, 0, sizeof(ROOT_HUB_DEVICE));
  memset(&HostCtl[DEF_USBFS_PORT_INDEX * DEF_ONE_USB_SUP_DEV_TOTAL].InterfaceNum, 0, DEF_ONE_USB_SUP_DEV_TOTAL * sizeof(HOST_CTL));

  /* Variables for MIDI data bridging */
  uint8_t host_to_device_data[64];
  uint16_t host_to_device_len = 0;
  uint8_t device_to_host_data[64];
  uint16_t device_to_host_len = 0;
  uint8_t host_to_device_ready = 0;
  uint8_t device_to_host_ready = 0;

  /* Variables to track USB device and host status */
  uint8_t last_device_state = 0;
  uint8_t last_host_state = 0;
  uint8_t midi_bridge_active = 0;

  while (1)
  {
    /* Check device state changes */
    if (last_device_state != bDeviceState)
    {
      last_device_state = bDeviceState;

      /* If device is configured, check if we can activate the bridge */
      if (bDeviceState == CONFIGURED)
      {
        /* Device side is ready */
        if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS && RootHubDev.bType == USB_DEV_CLASS_AUDIO)
        {
          /* Both host and device are ready - activate bridge */
          midi_bridge_active = 1;
        }
      }
      else
      {
        /* Device not configured - deactivate bridge */
        midi_bridge_active = 0;
      }
    }

    /* Check host state changes */
    if (last_host_state != RootHubDev.bStatus)
    {
      last_host_state = RootHubDev.bStatus;

      /* If host has a device connected and it's a MIDI device */
      if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS && RootHubDev.bType == USB_DEV_CLASS_AUDIO)
      {
        /* Host side is ready */
        if (bDeviceState == CONFIGURED)
        {
          /* Both host and device are ready - activate bridge */
          midi_bridge_active = 1;
        }
      }
      else
      {
        /* Host not ready - deactivate bridge */
        midi_bridge_active = 0;
      }
    }

    /* Process USB host tasks */
    USBH_MainDeal();

    if (midi_bridge_active)
    {
      /* BRIDGE PART 1: Host to Device */

      /* Check if we have MIDI data from the host to send to the device */
      if (MIDI_Data_Pack_Full || MIDI_Data_Buffer_Full)
      {
        /* Copy data from the appropriate buffer */
        if (MIDI_Data_State)
        {
          /* Copy from secondary buffer */
          memcpy(host_to_device_data, MIDI_Data_Buffer, sizeof(MIDI_Data_Buffer));
          host_to_device_len = sizeof(MIDI_Data_Buffer);

          /* Clear buffer */
          memset(MIDI_Data_Buffer, 0, sizeof(MIDI_Data_Buffer));
          MIDI_Data_Buffer_Full = 0;
        }
        else
        {
          /* Copy from primary buffer */
          memcpy(host_to_device_data, MIDI_Data_Pack, sizeof(MIDI_Data_Pack));
          host_to_device_len = sizeof(MIDI_Data_Pack);

          /* Clear buffer */
          memset(MIDI_Data_Pack, 0, sizeof(MIDI_Data_Pack));
          MIDI_Data_Pack_Full = 0;
        }

        /* Toggle buffer state */
        MIDI_Data_State = !MIDI_Data_State;

        /* Set flag to send data to device */
        host_to_device_ready = 1;
      }

      /* Send MIDI data from host to device if available */
      if (host_to_device_ready && bDeviceState == CONFIGURED)
      {
        /* Send data to the device side */
        uint8_t result = USBD_ENDPx_DataUp(ENDP1, host_to_device_data, host_to_device_len);

        if (result == READY)
        {
          /* Data sent successfully */
          host_to_device_ready = 0;
        }
        else
        {
          /* Small delay to prevent tight loop if send fails */
          Delay_Ms(1);
        }
      }

      /* BRIDGE PART 2: Device to Host */

      /* Check if we have data from the device ready to send to the host */
      if (Device_MIDI_Data_Ready && !device_to_host_ready)
      {
        /* Get data from device buffer */
        if (MIDI_GetDeviceData(device_to_host_data, &device_to_host_len))
        {
          /* Set flag to send data to host */
          device_to_host_ready = 1;
        }
      }

      /* Send data to the host if available */
      if (device_to_host_ready && RootHubDev.bStatus >= ROOT_DEV_SUCCESS &&
          RootHubDev.bType == USB_DEV_CLASS_AUDIO)
      {
        uint8_t index = RootHubDev.DeviceIndex;
        uint8_t sent = 0;

        /* Find the first OUT endpoint in the MIDI interface */
        for (uint8_t intf_num = 0; intf_num < HostCtl[index].InterfaceNum && !sent; intf_num++)
        {
          for (uint8_t out_num = 0; out_num < HostCtl[index].Interface[intf_num].OutEndpNum && !sent; out_num++)
          {
            /* Send data to the host */
            uint8_t status = USBFSH_SendEndpData(HostCtl[index].Interface[intf_num].OutEndpAddr[out_num],
                                                 &HostCtl[index].Interface[intf_num].OutEndpTog[out_num],
                                                 device_to_host_data, device_to_host_len);

            if (status == ERR_SUCCESS)
            {
              /* Data sent successfully */
              device_to_host_ready = 0;
              sent = 1;
            }
          }
        }

        /* If we couldn't send the data, add a small delay */
        if (!sent)
        {
          Delay_Ms(1);
        }
      }
    }
    else
    {
      /* MIDI bridge not active - reset all buffers and flags */
      if (MIDI_Data_Pack_Full || MIDI_Data_Buffer_Full || Device_MIDI_Data_Ready ||
          host_to_device_ready || device_to_host_ready)
      {
        memset(MIDI_Data_Pack, 0, sizeof(MIDI_Data_Pack));
        memset(MIDI_Data_Buffer, 0, sizeof(MIDI_Data_Buffer));
        memset(Device_MIDI_Data, 0, sizeof(Device_MIDI_Data));
        MIDI_Data_Pack_Full = 0;
        MIDI_Data_Buffer_Full = 0;
        MIDI_Data_State = 0;
        Device_MIDI_Data_Ready = 0;
        host_to_device_ready = 0;
        device_to_host_ready = 0;
      }
    }
  }
}
