/********************************** (C) COPYRIGHT  *******************************
 * File Name          : app_km.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2022/09/01
 * Description        : The USB host operates the MIDI device.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

/********************************************************************************/
/* Header File */
#include "usb_host_config.h"
#include "usbd_midi.h"
#include "main.h"

/*******************************************************************************/
/* Variable Definition */
uint8_t DevDesc_Buf[18];          // Device Descriptor Buffer
uint8_t Com_Buf[DEF_COM_BUF_LEN]; // General Buffer

// Use extern to reference the variables defined in usbd_midi.c
extern uint8_t MIDI_Data_Pack[64];    // Primary MIDI buffer
extern uint8_t MIDI_Data_Buffer[64];  // Secondary MIDI buffer
extern uint8_t MIDI_Data_Pack_Full;   // Primary MIDI buffer state
extern uint8_t MIDI_Data_Buffer_Full; // Secondary MIDI buffer state
extern uint8_t MIDI_Data_State;       // Current MIDI buffer

struct _ROOT_HUB_DEVICE RootHubDev;
struct __HOST_CTL HostCtl[DEF_TOTAL_ROOT_HUB * DEF_ONE_USB_SUP_DEV_TOTAL];

/*******************************************************************************/
/* Interrupt Function Declaration */
void TIM3_IRQHandler(void) __attribute__((naked));

/*********************************************************************
 * @fn      TIM3_Init
 *
 * @brief   Initialize timer3 for getting MIDI data.
 *
 * @param   arr - The specific period value.
 *          psc - The specifies prescaler value.
 *
 * @return  none
 */
void TIM3_Init(uint16_t arr, uint16_t psc)
{
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure = {0};
  NVIC_InitTypeDef NVIC_InitStructure = {0};

  /* Enable timer3 clock */
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

  /* Initialize timer3 */
  TIM_TimeBaseStructure.TIM_Period = arr;
  TIM_TimeBaseStructure.TIM_Prescaler = psc;
  TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
  TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
  TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

  /* Enable updating timer3 interrupt */
  TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);

  /* Configure timer3 interrupt */
  NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

  /* Enable timer3 */
  TIM_Cmd(TIM3, ENABLE);

  /* Enable timer3 interrupt */
  NVIC_EnableIRQ(TIM3_IRQn);
}

/*********************************************************************
 * @fn      TIM3_IRQHandler
 *
 * @brief   Wrapper function for TIM3_IRQHandler_Real
 *
 * @return  none
 */
void TIM3_IRQHandler(void)
{
  __asm volatile("call TIM3_IRQHandler_Real; mret");
}

/*********************************************************************
 * @fn      TIM3_IRQHandler_Real
 *
 * @brief   This function handles TIM3 global interrupt request.
 *
 * @return  none
 */
void TIM3_IRQHandler_Real(void)
{
  uint8_t index;
  uint8_t hub_port;
  uint8_t intf_num, in_num;

  if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)
  {
    /* Clear interrupt flag */
    TIM_ClearITPendingBit(TIM3, TIM_IT_Update);

    /* USB MIDI Device Input Endpoint Timing */
    if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS)
    {
      index = RootHubDev.DeviceIndex;
      if (RootHubDev.bType == USB_DEV_CLASS_AUDIO)
      {
        for (intf_num = 0; intf_num < HostCtl[index].InterfaceNum; intf_num++)
        {
          for (in_num = 0; in_num < HostCtl[index].Interface[intf_num].InEndpNum; in_num++)
          {
            HostCtl[index].Interface[intf_num].InEndpTimeCount[in_num]++;
          }
        }
      }
      else if (RootHubDev.bType == USB_DEV_CLASS_HUB)
      {
        HostCtl[index].Interface[0].InEndpTimeCount[0]++;
        for (hub_port = 0; hub_port < RootHubDev.bPortNum; hub_port++)
        {
          if (RootHubDev.Device[hub_port].bStatus >= ROOT_DEV_SUCCESS)
          {
            index = RootHubDev.Device[hub_port].DeviceIndex;

            if (RootHubDev.Device[hub_port].bType == USB_DEV_CLASS_AUDIO)
            {
              for (intf_num = 0; intf_num < HostCtl[index].InterfaceNum; intf_num++)
              {
                for (in_num = 0; in_num < HostCtl[index].Interface[intf_num].InEndpNum; in_num++)
                {
                  HostCtl[index].Interface[intf_num].InEndpTimeCount[in_num]++;
                }
              }
            }
          }
        }
      }
    }
  }
}

/*********************************************************************
 * @fn      Check_For_MIDI_Interface
 *
 * @brief   Manually check for MIDI interfaces in the configuration descriptor
 *
 * @param   pcfg_buf - Configuration descriptor buffer
 *          len - Length of the configuration descriptor
 *
 * @return  1 if MIDI interface found, 0 otherwise
 */
uint8_t Check_For_MIDI_Interface(uint8_t *pcfg_buf, uint16_t len)
{
  uint16_t i = 0;

  /* Scan through the entire configuration descriptor */
  while (i < len)
  {
    /* Check if this is an interface descriptor */
    if (pcfg_buf[i + 1] == DEF_DECR_INTERFACE)
    {
      /* Check if this is an Audio class interface */
      if (pcfg_buf[i + 5] == 0x01) // Audio class
      {
        /* Check if this is a MIDI Streaming subclass */
        if (pcfg_buf[i + 6] == 0x03) // MIDI Streaming subclass
        {
          return 1; // MIDI interface found
        }
      }
    }

    /* Move to the next descriptor */
    if (pcfg_buf[i] == 0) // Invalid descriptor length
    {
      break;
    }
    i += pcfg_buf[i]; // Move to next descriptor
  }

  return 0; // No MIDI interface found
}

/*********************************************************************
 * @fn      USBH_AnalyseType
 *
 * @brief   Simply analyze USB device type.
 *
 * @para     pdev_buf: Device descriptor buffer
 *          pcfg_buf: Configuration descriptor buffer
 *          ptype: Device type.
 *
 * @return  none
 */
void USBH_AnalyseType(uint8_t *pdev_buf, uint8_t *pcfg_buf, uint8_t *ptype)
{
  uint8_t dv_cls, if_cls;
  uint16_t cfg_len;

  dv_cls = pdev_buf[4];                       // bDeviceClass
  if_cls = pcfg_buf[14];                      // First interface class
  cfg_len = pcfg_buf[2] + (pcfg_buf[3] << 8); // wTotalLength

  /* Check for MIDI interface first - this is our priority */
  if (Check_For_MIDI_Interface(pcfg_buf, cfg_len))
  {
    *ptype = USB_DEV_CLASS_AUDIO;
    return;
  }

  /* If no MIDI interface found, check standard device classes */
  if ((dv_cls == USB_DEV_CLASS_STORAGE) || (if_cls == USB_DEV_CLASS_STORAGE))
  {
    *ptype = USB_DEV_CLASS_STORAGE;
  }
  else if ((dv_cls == USB_DEV_CLASS_PRINTER) || (if_cls == USB_DEV_CLASS_PRINTER))
  {
    *ptype = USB_DEV_CLASS_PRINTER;
  }
  else if ((dv_cls == USB_DEV_CLASS_HID) || (if_cls == USB_DEV_CLASS_HID))
  {
    *ptype = USB_DEV_CLASS_HID;
  }
  else if ((dv_cls == USB_DEV_CLASS_HUB) || (if_cls == USB_DEV_CLASS_HUB))
  {
    *ptype = USB_DEV_CLASS_HUB;
  }
  else if ((dv_cls == USB_DEV_CLASS_AUDIO) || (if_cls == USB_DEV_CLASS_AUDIO))
  {
    *ptype = USB_DEV_CLASS_AUDIO;
  }
  else
  {
    *ptype = DEF_DEV_TYPE_UNKNOWN;
  }
}

/*********************************************************************
 * @fn      USBH_EnumRootDevice
 *
 * @brief   Generally enumerate a device connected to host port.
 *
 * @para    index: USB host port
 *
 * @return  Enumeration result
 */
uint8_t USBH_EnumRootDevice(void)
{
  uint8_t s;
  uint8_t enum_cnt;
  uint8_t cfg_val;
  uint16_t i;
  uint16_t len;

  DUG_PRINTF("Enum:\r\n");

  enum_cnt = 0;
ENUM_START:
  /* Delay and wait for the device to stabilize */
  Delay_Ms(100);
  enum_cnt++;
  Delay_Ms(8 << enum_cnt);

  /* Reset the USB device and wait for the USB device to reconnect */
  USBFSH_ResetRootHubPort(0);
  for (i = 0, s = 0; i < DEF_RE_ATTACH_TIMEOUT; i++)
  {
    if (USBFSH_EnableRootHubPort(&RootHubDev.bSpeed) == ERR_SUCCESS)
    {
      i = 0;
      s++;
      if (s > 6)
      {
        break;
      }
    }
    Delay_Ms(1);
  }
  if (i)
  {
    /* Determine whether the maximum number of retries has been reached, and retry if not reached */
    if (enum_cnt <= 5)
    {
      goto ENUM_START;
    }
    return ERR_USB_DISCON;
  }

  /* Get USB device device descriptor */
  DUG_PRINTF("Get DevDesc: ");
  s = USBFSH_GetDeviceDescr(&RootHubDev.bEp0MaxPks, DevDesc_Buf);
  if (s == ERR_SUCCESS)
  {
    /* Print USB device device descriptor */
#if DEF_DEBUG_PRINTF
    for (i = 0; i < 18; i++)
    {
      DUG_PRINTF("%02x ", DevDesc_Buf[i]);
    }
    DUG_PRINTF("\r\n");
#endif
  }
  else
  {
    /* Determine whether the maximum number of retries has been reached, and retry if not reached */
    DUG_PRINTF("Err(%02x)\r\n", s);
    if (enum_cnt <= 5)
    {
      goto ENUM_START;
    }
    return DEF_DEV_DESCR_GETFAIL;
  }

  /* Set the USB device address */
  DUG_PRINTF("Set DevAddr: ");
  RootHubDev.bAddress = (uint8_t)(USB_DEVICE_ADDR);
  s = USBFSH_SetUsbAddress(RootHubDev.bEp0MaxPks, RootHubDev.bAddress);
  if (s == ERR_SUCCESS)
  {
    DUG_PRINTF("OK\r\n");

    RootHubDev.bAddress = USB_DEVICE_ADDR;
  }
  else
  {
    /* Determine whether the maximum number of retries has been reached, and retry if not reached */
    DUG_PRINTF("Err(%02x)\r\n", s);
    if (enum_cnt <= 5)
    {
      goto ENUM_START;
    }
    return DEF_DEV_ADDR_SETFAIL;
  }
  Delay_Ms(5);

  /* Get the USB device configuration descriptor */
  DUG_PRINTF("Get CfgDesc: ");
  s = USBFSH_GetConfigDescr(RootHubDev.bEp0MaxPks, Com_Buf, DEF_COM_BUF_LEN, &len);
  if (s == ERR_SUCCESS)
  {
    cfg_val = ((USB_CFG_DESCR *)Com_Buf)->bConfigurationValue;

    /* Print USB device configuration descriptor  */
#if DEF_DEBUG_PRINTF
    for (i = 0; i < len; i++)
    {
      DUG_PRINTF("%02x ", Com_Buf[i]);
    }
    DUG_PRINTF("\r\n");
#endif

    /* Simply analyze USB device type  */
    USBH_AnalyseType(DevDesc_Buf, Com_Buf, &RootHubDev.bType);
    DUG_PRINTF("DevType: %02x\r\n", RootHubDev.bType);
  }
  else
  {
    /* Determine whether the maximum number of retries has been reached, and retry if not reached */
    DUG_PRINTF("Err(%02x)\r\n", s);
    if (enum_cnt <= 5)
    {
      goto ENUM_START;
    }
    return DEF_CFG_DESCR_GETFAIL;
  }

  /* Set USB device configuration value */
  DUG_PRINTF("Set Cfg: ");
  s = USBFSH_SetUsbConfig(RootHubDev.bEp0MaxPks, cfg_val);
  if (s == ERR_SUCCESS)
  {
    DUG_PRINTF("OK\r\n");
  }
  else
  {
    /* Determine whether the maximum number of retries has been reached, and retry if not reached */
    DUG_PRINTF("Err(%02x)\r\n", s);
    if (enum_cnt <= 5)
    {
      goto ENUM_START;
    }
    return ERR_USB_UNSUPPORT;
  }

  return ERR_SUCCESS;
}

/*********************************************************************
 * @fn      MIDI_AnalyzeConfigDesc
 *
 * @brief   Analyze MIDI configuration descriptor.
 *
 * @para    index: USB host port
 *
 * @return  The result of the analysis.
 */
uint8_t MIDI_AnalyzeConfigDesc(uint8_t index, uint8_t ep0_size)
{
  uint8_t s = 0;
  uint16_t i;
  uint8_t num, innum, outnum;
  uint8_t midi_interface_found = 0;

  num = 0;
  for (i = 0; i < (Com_Buf[2] + ((uint16_t)Com_Buf[3] << 8));)
  {
    if (Com_Buf[i + 1] == DEF_DECR_CONFIG)
    {
      /* Save the number of interface of the USB device, only up to 4 */
      if (Com_Buf[i + 2] > DEF_INTERFACE_NUM_MAX)
      {
        HostCtl[index].InterfaceNum = DEF_INTERFACE_NUM_MAX;
      }
      else
      {
        HostCtl[index].InterfaceNum = Com_Buf[i + 4];
      }
      i += Com_Buf[i];
    }
    else if (Com_Buf[i + 1] == DEF_DECR_INTERFACE)
    {
      if (num == DEF_INTERFACE_NUM_MAX)
      {
        return s;
      }

      /* Check for Audio class interface */
      if (Com_Buf[i + 5] == 0x01) // Audio class
      {
        /* Check for MIDI Streaming subclass */
        if (Com_Buf[i + 6] == 0x03) // MIDI Streaming subclass
        {
          HostCtl[index].Interface[num].Type = DEC_MIDI;
          s = ERR_SUCCESS;
          midi_interface_found = 1;

          /* Force device type to AUDIO */
          RootHubDev.bType = USB_DEV_CLASS_AUDIO;

          i += Com_Buf[i];
          innum = 0;
          outnum = 0;
          while (1)
          {
            if ((Com_Buf[i + 1] == DEF_DECR_INTERFACE) || (i >= Com_Buf[2]))
            {
              break;
            }
            else
            {
              /* Analyze each endpoint of the current interface */
              if (Com_Buf[i + 1] == DEF_DECR_ENDPOINT)
              {
                /* Save endpoint related information (endpoint address, attribute, max packet size, polling interval) */
                if (Com_Buf[i + 2] & 0x80)
                {
                  /* IN */
                  HostCtl[index].Interface[num].InEndpAddr[innum] = Com_Buf[i + 2] & 0x0F;
                  HostCtl[index].Interface[num].InEndpType[innum] = Com_Buf[i + 3];
                  HostCtl[index].Interface[num].InEndpSize[innum] = Com_Buf[i + 4] + (uint16_t)(Com_Buf[i + 5] << 8);
                  HostCtl[index].Interface[num].InEndpInterval[innum] = Com_Buf[i + 6];
                  HostCtl[index].Interface[num].InEndpNum++;

                  innum++;
                }
                else
                {
                  /* OUT */
                  HostCtl[index].Interface[num].OutEndpAddr[outnum] = Com_Buf[i + 2] & 0x0f;
                  HostCtl[index].Interface[num].OutEndpType[outnum] = Com_Buf[i + 3];
                  HostCtl[index].Interface[num].OutEndpSize[outnum] = Com_Buf[i + 4] + (uint16_t)(Com_Buf[i + 5] << 8);
                  HostCtl[index].Interface[num].OutEndpNum++;

                  outnum++;
                }

                i += Com_Buf[i];
              }
              else
              {
                i += Com_Buf[i];
              }
            }
          }
        }
        else
        {
          HostCtl[index].Interface[num].Type = DEC_UNKNOW;
          i += Com_Buf[i];
        }
      }
      else
      {
        /* USB device type unknown */
        HostCtl[index].Interface[num].Type = DEC_UNKNOW;
        i += Com_Buf[i];
      }

      num++;
    }
    else
    {
      i += Com_Buf[i];
    }
  }

  /* If we found a MIDI interface, force the device type to AUDIO */
  if (midi_interface_found)
  {
    RootHubDev.bType = USB_DEV_CLASS_AUDIO;
  }

  return s;
}

/*********************************************************************
 * @fn      USBH_EnumMidiDevice
 *
 * @brief   Further enumerate MIDI device.
 *
 * @para    index: USB host port
 *
 * @return  The result of the further enumeration.
 */
uint8_t USBH_EnumMidiDevice(uint8_t index, uint8_t ep0_size)
{
  uint8_t s;
#if DEF_DEBUG_PRINTF
  uint8_t i;
#endif

  DUG_PRINTF("Enum MIDI Device:\r\n");

  /* Analyze MIDI class device configuration descriptor and save relevant parameters */
  DUG_PRINTF("Analyze CfgDesc: ");
  s = MIDI_AnalyzeConfigDesc(index, ep0_size);
  if (s == ERR_SUCCESS)
  {
    DUG_PRINTF("OK\r\n");
  }
  else
  {
    DUG_PRINTF("Err(%02x)\r\n", s);
    return s;
  }

  /* Get the string descriptor contained in the configuration descriptor if it exists */
  if (Com_Buf[6])
  {
    DUG_PRINTF("Get StringDesc4: ");
    s = USBFSH_GetStrDescr(ep0_size, Com_Buf[6], Com_Buf);
    if (s == ERR_SUCCESS)
    {
      /* Print the string descriptor contained in the configuration descriptor */
#if DEF_DEBUG_PRINTF
      for (i = 0; i < Com_Buf[0]; i++)
      {
        DUG_PRINTF("%02x ", Com_Buf[i]);
      }
      DUG_PRINTF("\r\n");
#endif
    }
    else
    {
      DUG_PRINTF("Err(%02x)\r\n", s);
    }
  }

  /* Get the string descriptor contained in the device descriptor if it exists */
  if (DevDesc_Buf[14])
  {
    DUG_PRINTF("Get StringDesc1: ");
    s = USBFSH_GetStrDescr(ep0_size, DevDesc_Buf[14], Com_Buf);
    if (s == ERR_SUCCESS)
    {
      /* Print the string descriptor contained in the device descriptor */
#if DEF_DEBUG_PRINTF
      for (i = 0; i < Com_Buf[0]; i++)
      {
        DUG_PRINTF("%02x ", Com_Buf[i]);
      }
      DUG_PRINTF("\r\n");
#endif
    }
    else
    {
      DUG_PRINTF("Err(%02x)\r\n", s);
    }
  }

  /* Get the product string descriptor if it exists */
  if (DevDesc_Buf[15])
  {
    DUG_PRINTF("Get StringDesc2: ");
    s = USBFSH_GetStrDescr(ep0_size, DevDesc_Buf[15], Com_Buf);
    if (s == ERR_SUCCESS)
    {
      /* Print the product string descriptor */
#if DEF_DEBUG_PRINTF
      for (i = 0; i < Com_Buf[0]; i++)
      {
        DUG_PRINTF("%02x ", Com_Buf[i]);
      }
      DUG_PRINTF("\r\n");
#endif
    }
    else
    {
      DUG_PRINTF("Err(%02x)\r\n", s);
    }
  }

  return ERR_SUCCESS;
}

void USBH_MainDeal(void)
{
  uint8_t s;
  uint8_t index;
  uint8_t intf_num, in_num;
  uint16_t len;
  uint16_t i;

  s = USBFSH_CheckRootHubPortStatus(RootHubDev.bStatus); // Check USB device connection or disconnection
  if (s == ROOT_DEV_CONNECTED)
  {
    DUG_PRINTF("USB Port Dev In.\r\n");

    /* Set root device state parameters */
    RootHubDev.bStatus = ROOT_DEV_CONNECTED;
    RootHubDev.DeviceIndex = DEF_USBFS_PORT_INDEX * DEF_ONE_USB_SUP_DEV_TOTAL;

    s = USBH_EnumRootDevice(); // Simply enumerate root device
    if (s == ERR_SUCCESS)
    {
      if (RootHubDev.bType == USB_DEV_CLASS_AUDIO) // Further enumerate it if this device is a MIDI device
      {
        DUG_PRINTF("Root Device Is MIDI Device.\r\n");

        s = USBH_EnumMidiDevice(RootHubDev.DeviceIndex, RootHubDev.bEp0MaxPks);
        DUG_PRINTF("Further Enum Result: ");
        if (s == ERR_SUCCESS)
        {
          DUG_PRINTF("OK\r\n");

          /* Set the connection status of the device  */
          RootHubDev.bStatus = ROOT_DEV_SUCCESS;
        }
        else if (s != ERR_USB_DISCON)
        {
          DUG_PRINTF("Err(%02x)\r\n", s);

          RootHubDev.bStatus = ROOT_DEV_FAILED;
        }
      }
      else // Detect that this device is a NON-MIDI device
      {
        DUG_PRINTF("Root Device Is ");
        switch (RootHubDev.bType)
        {
        case USB_DEV_CLASS_STORAGE:
          DUG_PRINTF("Storage Device.\r\n");
          break;
        case USB_DEV_CLASS_PRINTER:
          DUG_PRINTF("Printer Device.\r\n");
          break;
        case USB_DEV_CLASS_HID:
          DUG_PRINTF("HID Device.\r\n");
          break;
        case DEF_DEV_TYPE_UNKNOWN:
          DUG_PRINTF("Unknown Device.\r\n");
          break;
        default:
          DUG_PRINTF("Other Type Device.\r\n");
          break;
        }
        DUG_PRINTF("End Enum.\r\n");

        RootHubDev.bStatus = ROOT_DEV_SUCCESS;
      }
    }
    else if (s != ERR_USB_DISCON)
    {
      /* Enumeration failed */
      DUG_PRINTF("Enum Fail with Error Code:%x\r\n", s);

      RootHubDev.bStatus = ROOT_DEV_FAILED;
    }
  }
  else if (s == ROOT_DEV_DISCONNECT)
  {
    DUG_PRINTF("USB Port Dev Out.\r\n");

    /* Clear parameters */
    index = RootHubDev.DeviceIndex;
    memset(&RootHubDev.bStatus, 0, sizeof(ROOT_HUB_DEVICE));
    memset(&HostCtl[index].InterfaceNum, 0, sizeof(HOST_CTL));
  }

  /* Get the data of the MIDI device connected to the USB host port */
  if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS)
  {
    index = RootHubDev.DeviceIndex;

    if (RootHubDev.bType == USB_DEV_CLASS_AUDIO)
    {
      for (intf_num = 0; intf_num < HostCtl[index].InterfaceNum; intf_num++)
      {
        for (in_num = 0; in_num < HostCtl[index].Interface[intf_num].InEndpNum; in_num++)
        {
          /* Get endpoint data based on the interval time of the device */
          if (HostCtl[index].Interface[intf_num].InEndpTimeCount[in_num] >= HostCtl[index].Interface[intf_num].InEndpInterval[in_num])
          {
            HostCtl[index].Interface[intf_num].InEndpTimeCount[in_num] %= HostCtl[index].Interface[intf_num].InEndpInterval[in_num];

            /* Get endpoint data */
            s = USBFSH_GetEndpData(HostCtl[index].Interface[intf_num].InEndpAddr[in_num],
                                   &HostCtl[index].Interface[intf_num].InEndpTog[in_num], Com_Buf, &len);
            if (s == ERR_SUCCESS)
            {
              // Store MIDI data in buffer
              if (MIDI_Data_State)
              {
                for (i = 0; i < len; i++)
                {
                  MIDI_Data_Buffer[i] = Com_Buf[i];
                }
                MIDI_Data_Buffer_Full = 1;
              }
              else
              {
                for (i = 0; i < len; i++)
                {
                  MIDI_Data_Pack[i] = Com_Buf[i];
                }
                MIDI_Data_Pack_Full = 1;
              }

              // Process MIDI data for LED blinking
              Process_MIDI_Data(Com_Buf, len);
            }
            else if (s == ERR_USB_DISCON)
            {
              break;
            }

            // Send MIDI data to the other side
            if (MIDI_Data_Pack_Full + MIDI_Data_Buffer_Full)
            {
              if (MIDI_Data_State)
              {
                s = USBD_ENDPx_DataUp(ENDP1, MIDI_Data_Buffer, len);
              }
              else
              {
                s = USBD_ENDPx_DataUp(ENDP1, MIDI_Data_Pack, len);
              }

              if (s != NoREADY)
              {
                if (MIDI_Data_State)
                {
                  memset(MIDI_Data_Buffer, 0x00, sizeof(MIDI_Data_Buffer));
                  MIDI_Data_State = 0;
                  MIDI_Data_Buffer_Full = 0;
                }
                else
                {
                  memset(MIDI_Data_Pack, 0x00, sizeof(MIDI_Data_Pack));
                  MIDI_Data_State = 1;
                  MIDI_Data_Pack_Full = 0;
                }
              }
            }
          }
        }

        if (s == ERR_USB_DISCON)
        {
          break;
        }
      }
    }
  }
}
