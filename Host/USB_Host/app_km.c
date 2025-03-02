/********************************** (C) COPYRIGHT  *******************************
 * File Name          : app_km.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2022/09/01
 * Description        : The USB host operates the keyboard and mouse.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

/********************************************************************************/
/* Header File */
#include "usb_host_config.h"
#include "usbd_composite_km.h"

/*******************************************************************************/
/* Variable Definition */
uint8_t DevDesc_Buf[18];                    // Device Descriptor Buffer
uint8_t Com_Buf[DEF_COM_BUF_LEN];           // General Buffer
uint8_t KB_Data_Pack[8] = {0x00};           // Primary HID buffer
uint8_t KB_Data_Buffer[8] = {0x00};         // Secondary HID buffer
uint8_t KB_Data_Pack_Full = 0;              // Primary HID buffer state
uint8_t KB_Data_Buffer_Full = 0;            // Secondary HID buffer state
uint8_t KB_Data_State = 0;                  // Current HID buffer
volatile uint8_t KB_LED_Last_Status = 0x00; // Keyboard LED Last Result
uint8_t scroll_lock_led = 0;                // Scroll lock LED state

struct _ROOT_HUB_DEVICE RootHubDev;
struct __HOST_CTL HostCtl[DEF_TOTAL_ROOT_HUB * DEF_ONE_USB_SUP_DEV_TOTAL];

/*******************************************************************************/
/* Interrupt Function Declaration */
void TIM3_IRQHandler(void) __attribute__((naked));

/*********************************************************************
 * @fn      TIM3_Init
 *
 * @brief   Initialize timer3 for getting keyboard and mouse data.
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

    /* USB HID Device Input Endpoint Timing */
    if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS)
    {
      index = RootHubDev.DeviceIndex;
      if (RootHubDev.bType == USB_DEV_CLASS_HID)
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

            if (RootHubDev.Device[hub_port].bType == USB_DEV_CLASS_HID)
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

  dv_cls = ((PUSB_DEV_DESCR)pdev_buf)->bDeviceClass;
  if_cls = ((PUSB_CFG_DESCR_LONG)pcfg_buf)->itf_descr.bInterfaceClass;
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
    cfg_val = ((PUSB_CFG_DESCR)Com_Buf)->bConfigurationValue;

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
 * @fn      KM_AnalyzeConfigDesc
 *
 * @brief   Analyze keyboard and mouse configuration descriptor.
 *
 * @para    index: USB host port
 *
 * @return  The result of the analysis.
 */
uint8_t KM_AnalyzeConfigDesc(uint8_t index, uint8_t ep0_size)
{
  uint8_t s = 0;
  uint16_t i;
  uint8_t num, innum, outnum;

  num = 0;
  for (i = 0; i < (Com_Buf[2] + ((uint16_t)Com_Buf[3] << 8));)
  {
    if (Com_Buf[i + 1] == DEF_DECR_CONFIG)
    {
      /* Save the number of interface of the USB device, only up to 4 */
      if (((PUSB_CFG_DESCR)(&Com_Buf[i]))->bNumInterfaces > DEF_INTERFACE_NUM_MAX)
      {
        HostCtl[index].InterfaceNum = DEF_INTERFACE_NUM_MAX;
      }
      else
      {
        HostCtl[index].InterfaceNum = ((PUSB_CFG_DESCR)(&Com_Buf[i]))->bNumInterfaces;
      }
      i += Com_Buf[i];
    }
    else if (Com_Buf[i + 1] == DEF_DECR_INTERFACE)
    {
      if (num == DEF_INTERFACE_NUM_MAX)
      {
        return s;
      }
      if (((PUSB_ITF_DESCR)(&Com_Buf[i]))->bInterfaceClass == 0x03)
      {
        /* HID devices (such as USB keyboard and mouse) */
        if (((PUSB_ITF_DESCR)(&Com_Buf[i]))->bInterfaceSubClass <= 0x01 &&
            ((PUSB_ITF_DESCR)(&Com_Buf[i]))->bInterfaceProtocol <= 2)
        {
          if (((PUSB_ITF_DESCR)(&Com_Buf[i]))->bInterfaceProtocol == 0x01) // Keyboard
          {
            HostCtl[index].Interface[num].Type = DEC_KEY;
            HID_SetIdle(ep0_size, num, 0, 0);
          }
          else if (((PUSB_ITF_DESCR)(&Com_Buf[i]))->bInterfaceProtocol == 0x02) // Mouse
          {
            HostCtl[index].Interface[num].Type = DEC_MOUSE;
            HID_SetIdle(ep0_size, num, 0, 0);
          }
          s = ERR_SUCCESS;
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
                if (((PUSB_ENDP_DESCR)(&Com_Buf[i]))->bEndpointAddress & 0x80)
                {
                  /* IN */
                  HostCtl[index].Interface[num].InEndpAddr[innum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->bEndpointAddress & 0x0F;
                  HostCtl[index].Interface[num].InEndpType[innum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->bmAttributes;
                  HostCtl[index].Interface[num].InEndpSize[innum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->wMaxPacketSizeL +
                                                                    (uint16_t)((((PUSB_ENDP_DESCR)(&Com_Buf[i]))->wMaxPacketSizeH) << 8);
                  HostCtl[index].Interface[num].InEndpInterval[innum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->bInterval;
                  HostCtl[index].Interface[num].InEndpNum++;

                  innum++;
                }
                else
                {
                  /* OUT */
                  HostCtl[index].Interface[num].OutEndpAddr[outnum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->bEndpointAddress & 0x0f;
                  HostCtl[index].Interface[num].OutEndpType[outnum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->bmAttributes;
                  HostCtl[index].Interface[num].OutEndpSize[outnum] = ((PUSB_ENDP_DESCR)(&Com_Buf[i]))->wMaxPacketSizeL +
                                                                      (uint16_t)((((PUSB_ENDP_DESCR)(&Com_Buf[i]))->wMaxPacketSizeH) << 8);
                  HostCtl[index].Interface[num].OutEndpNum++;

                  outnum++;
                }

                i += Com_Buf[i];
              }
              else if (Com_Buf[i + 1] == DEF_DECR_HID)
              {
                /* Save the current interface HID report descriptor length */
                HostCtl[index].Interface[num].HidDescLen = ((PUSB_HID_DESCR)(&Com_Buf[i]))->wDescriptorLengthL |
                                                           ((uint16_t)(((PUSB_HID_DESCR)(&Com_Buf[i]))->wDescriptorLengthH) << 8);
                i += Com_Buf[i];
              }
              else
              {
                i += Com_Buf[i];
              }
            }
          }

          if ((outnum == 1) && (HostCtl[index].Interface[num].Type == DEC_KEY))
          {
            HostCtl[index].Interface[num].SetReport_Swi = 0xFF;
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

        break;
      }

      num++;
    }
    else
    {
      i += Com_Buf[i];
    }
  }

  return s;
}

/*********************************************************************
 * @fn      KM_AnalyzeHidReportDesc
 *
 * @brief   Analyze keyboard and mouse report descriptor.
 *
 * @para    index: USB host port
 *
 * @return  The result of the analysis.
 */
void KM_AnalyzeHidReportDesc(uint8_t index, uint8_t intf_num)
{
  uint8_t id = 0x00;
  uint8_t led = 0x00;
  uint8_t size, type, tag;
  uint8_t report_size;
  uint8_t report_cnt;
  uint16_t report_bits;

  uint16_t i = 0;

  /* Usage Page(Generic Desktop), Usage(Kyeboard) */
  if ((Com_Buf[i + 0] == 0x05) && (Com_Buf[i + 1] == 0x01) &&
      (Com_Buf[i + 2] == 0x09) && (Com_Buf[i + 3] == 0x06))
  {
    i += 4;
    report_size = 0;
    report_cnt = 0;
    report_bits = 0;

    while (i < HostCtl[index].Interface[intf_num].HidDescLen)
    {
      /* Item Size, Item Type, Item Tag */
      size = Com_Buf[i] & 0x03;
      type = Com_Buf[i] & 0x0C;
      tag = Com_Buf[i] & 0xF0;

      switch (type)
      {
      /* MAIN */
      case 0x00:
        switch (tag)
        {
        /* Output */
        case 0x90:
          if (led)
          {
            report_bits += report_cnt * report_size;

            /* Save report ID for output */
            if ((id != 0) && (HostCtl[index].Interface[intf_num].IDFlag == 0))
            {
              HostCtl[index].Interface[intf_num].IDFlag = 1;
              HostCtl[index].Interface[intf_num].ReportID = id;
            }
          }
          i++;
          break;

        default:
          i++;
          break;
        }
        break;

      /* Global */
      case 0x04:
        switch (tag)
        {
        /* Report ID */
        case 0x80:
          i++;
          id = Com_Buf[i];
          break;

        /* Report Count */
        case 0x90:
          i++;
          report_cnt = Com_Buf[i];
          break;

        /* Report Size */
        case 0x70:
          i++;
          report_size = Com_Buf[i];
          break;

        /* Usage Page */
        case 0x00:
          i++;
          if (Com_Buf[i] == 0x08) // LED
          {
            led = 1;
          }
          else
          {
            led = 0;
          }
          break;

        default:
          i++;
          break;
        }
        break;

      /* Local */
      case 0x08:
        switch (tag)
        {
        /* Usage Minimum */
        case 0x10:
          i++;
          if (led)
          {
            HostCtl[index].Interface[intf_num].LED_Usage_Min = Com_Buf[i];
          }
          break;

        /* Usage Maximum */
        case 0x20:
          i++;
          if (led)
          {
            HostCtl[index].Interface[intf_num].LED_Usage_Max = Com_Buf[i];
          }
          break;

        default:
          i++;
          break;
        }
        break;

      default:
        i++;
        break;
      }
      i += size;
    }

    if (report_bits == 8)
    {
      if (HostCtl[index].Interface[intf_num].SetReport_Swi == 1)
      {
        HostCtl[index].Interface[intf_num].SetReport_Swi = 1;
      }
    }
    else
    {
      HostCtl[index].Interface[intf_num].SetReport_Swi = 0;
    }
  }
}

/*********************************************************************
 * @fn      KM_DealHidReportDesc
 *
 * @brief   Get and analyze keyboard and mouse report descriptor.
 *
 * @para    index: USB host port
 *
 * @return  The result of the acquisition and analysis.
 */
uint8_t KM_DealHidReportDesc(uint8_t index, uint8_t ep0_size)
{
  uint8_t s;
  uint8_t num, num_tmp;
  uint8_t getrep_cnt;
#if DEF_DEBUG_PRINTF
  uint16_t i;
#endif

  getrep_cnt = 0;
  num_tmp = HostCtl[index].InterfaceNum;
  while (num_tmp)
  {
    num = HostCtl[index].InterfaceNum - num_tmp;
    if (HostCtl[index].Interface[num].HidDescLen)
    {
    GETREP_START:
      getrep_cnt++;

      /* Get HID report descriptor */
      DUG_PRINTF("Get Interface%x RepDesc: ", num);
      s = HID_GetHidDesr(ep0_size, num, Com_Buf, &HostCtl[index].Interface[num].HidDescLen);
      if (s == ERR_SUCCESS)
      {
        /* Print HID report descriptor */
#if DEF_DEBUG_PRINTF
        for (i = 0; i < HostCtl[index].Interface[num].HidDescLen; i++)
        {
          DUG_PRINTF("%02x ", Com_Buf[i]);
        }
        DUG_PRINTF("\r\n");
#endif

        /* Analyze Report Descriptor */
        KM_AnalyzeHidReportDesc(index, num);

        num_tmp--;
      }
      else
      {
        DUG_PRINTF("Err(%02x)\r\n", s);
        if (getrep_cnt <= 5)
        {
          goto GETREP_START;
        }

        return DEF_REP_DESCR_GETFAIL;
      }
    }
    else
    {
      num_tmp--;
    }
  }

  return s;
}

/*********************************************************************
 * @fn      USBH_EnumHidDevice
 *
 * @brief   Enumerate HID device.
 *
 * @para    index: USB host port
 *
 * @return  The result of the enumeration.
 */
uint8_t USBH_EnumHidDevice(uint8_t index, uint8_t ep0_size)
{
  uint8_t s;
#if DEF_DEBUG_PRINTF
  uint8_t i;
#endif

  DUG_PRINTF("Enum Hid:\r\n");

  /* Analyze HID class device configuration descriptor and save relevant parameters */
  DUG_PRINTF("Analyze CfgDesc: ");
  s = KM_AnalyzeConfigDesc(index, ep0_size);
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

  /* Get HID report descriptor */
  s = KM_DealHidReportDesc(index, ep0_size);

  /* Get USB vendor string descriptor  */
  if (DevDesc_Buf[14])
  {
    DUG_PRINTF("Get StringDesc1: ");
    s = USBFSH_GetStrDescr(ep0_size, DevDesc_Buf[14], Com_Buf);
    if (s == ERR_SUCCESS)
    {
      /* Print USB vendor string descriptor */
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

  /* Get USB product string descriptor */
  if (DevDesc_Buf[15])
  {
    DUG_PRINTF("Get StringDesc2: ");
    s = USBFSH_GetStrDescr(ep0_size, DevDesc_Buf[15], Com_Buf);
    if (s == ERR_SUCCESS)
    {
      /* Print USB product string descriptor */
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

  return s;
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
      if (RootHubDev.bType == USB_DEV_CLASS_HID) // Further enumerate it if this device is a HID device
      {
        DUG_PRINTF("Root Device Is HID. ");

        s = USBH_EnumHidDevice(RootHubDev.DeviceIndex, RootHubDev.bEp0MaxPks);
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
      else // Detect that this device is a NON-HID device
      {
        DUG_PRINTF("Root Device Is ");
        switch (RootHubDev.bType)
        {
        case USB_DEV_CLASS_STORAGE:
          DUG_PRINTF("Storage. ");
          break;
        case USB_DEV_CLASS_PRINTER:
          DUG_PRINTF("Printer. ");
          break;
        case DEF_DEV_TYPE_UNKNOWN:
          DUG_PRINTF("Unknown. ");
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

  /* Get the data of the HID device connected to the USB host port */
  if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS)
  {
    index = RootHubDev.DeviceIndex;

    if (RootHubDev.bType == USB_DEV_CLASS_HID)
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
              for (i = 0; i < len; i++)
              {
#if DEF_DEBUG_PRINTF
                DUG_PRINTF("%02x ", Com_Buf[i]);
#endif
                if (len >= 8)
                {
                  if (KB_Data_State)
                  {
                    KB_Data_Buffer[i] = Com_Buf[i];
                    KB_Data_Buffer_Full = 1;
                  }
                  else
                  {
                    KB_Data_Pack[i] = Com_Buf[i];
                    KB_Data_Pack_Full = 1;
                  }
                }
              }
#if DEF_DEBUG_PRINTF
              DUG_PRINTF(" <--\r\n");
#endif
            }
            else if (s == ERR_USB_DISCON)
            {
              break;
            }
            if (KB_Data_Pack_Full + KB_Data_Buffer_Full)
            {
              if (KB_Data_State)
              {
                s = USBD_ENDPx_DataUp(ENDP1, KB_Data_Buffer, sizeof(KB_Data_Buffer));
              }
              else
              {
                s = USBD_ENDPx_DataUp(ENDP1, KB_Data_Pack, sizeof(KB_Data_Pack));
              }

              if (s == NoREADY)
              {
#if DEF_DEBUG_PRINTF
                DUG_PRINTF("Busy \r\n");
#endif
              }
              else
              {
                if (KB_Data_State)
                {
                  memset(KB_Data_Buffer, 0x00, sizeof(KB_Data_Buffer));
                  KB_Data_State = 0;
                  KB_Data_Buffer_Full = 0;
                }
                else
                {
                  memset(KB_Data_Pack, 0x00, sizeof(KB_Data_Pack));
                  KB_Data_State = 1;
                  KB_Data_Pack_Full = 0;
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
