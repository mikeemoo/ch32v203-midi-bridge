/********************************** (C) COPYRIGHT *******************************
 * File Name          : usb_prop.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2022/08/20
 * Description        : USB Processing
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/
#include "usb_lib.h"
#include "usb_conf.h"
#include "usb_prop.h"
#include "usb_desc.h"
#include "usb_pwr.h"
#include "hw_config.h"
#include "usbd_midi.h"

uint8_t Request = 0;

extern uint8_t USBD_Endp1_Busy, USBD_Endp2_Busy;
volatile uint8_t USBD_Sleep_Status = 0x00;

DEVICE Device_Table =
    {
        EP_NUM,
        1};

DEVICE_PROP Device_Property =
    {
        USBD_init,
        USBD_Reset,
        USBD_Status_In,
        USBD_Status_Out,
        USBD_Data_Setup,
        USBD_NoData_Setup,
        USBD_Get_Interface_Setting,
        USBD_GetDeviceDescriptor,
        USBD_GetConfigDescriptor,
        USBD_GetStringDescriptor,
        0,
        DEF_USBD_UEP0_SIZE};

USER_STANDARD_REQUESTS User_Standard_Requests =
    {
        USBD_GetConfiguration,
        USBD_SetConfiguration,
        USBD_GetInterface,
        USBD_SetInterface,
        USBD_GetStatus,
        USBD_ClearFeature,
        USBD_SetEndPointFeature,
        USBD_SetDeviceFeature,
        USBD_SetDeviceAddress};

ONE_DESCRIPTOR Device_Descriptor =
    {
        (uint8_t *)USBD_DeviceDescriptor,
        USBD_SIZE_DEVICE_DESC};

ONE_DESCRIPTOR Config_Descriptor =
    {
        (uint8_t *)USBD_ConfigDescriptor,
        USBD_SIZE_CONFIG_DESC};

ONE_DESCRIPTOR String_Descriptor[4] =
    {
        {(uint8_t *)USBD_StringLangID, USBD_SIZE_STRING_LANGID},
        {(uint8_t *)USBD_StringVendor, USBD_SIZE_STRING_VENDOR},
        {(uint8_t *)USBD_StringProduct, USBD_SIZE_STRING_PRODUCT},
        {(uint8_t *)USBD_StringSerial, USBD_SIZE_STRING_SERIAL}};

/*********************************************************************
 * @fn      USBD_SetConfiguration.
 *
 * @brief     Update the device state to configured.
 *
 * @return    None.
 */
void USBD_SetConfiguration(void)
{
  DEVICE_INFO *pInfo = &Device_Info;

  if (pInfo->Current_Configuration != 0)
  {
    bDeviceState = CONFIGURED;
    printf("USB Device CONFIGURED\r\n");
  }
}

/*********************************************************************
 * @fn      USBD_SetDeviceAddress.
 *
 * @brief   Update the device state to addressed.
 *
 * @return  None.
 */
void USBD_SetDeviceAddress(void)
{
  bDeviceState = ADDRESSED;
  printf("USB Device ADDRESSED\r\n");
}

/*********************************************************************
 * @fn      USBD_SetDeviceFeature.
 *
 * @brief   Set device remote wakeup feature.
 *
 * @return  None.
 */
void USBD_SetDeviceFeature(void)
{
  if (pInformation->USBwValue0 == DEVICE_REMOTE_WAKEUP)
  {
    pInformation->Current_Feature |= 0x02;
  }
}

/*********************************************************************
 * @fn      USBD_ClearFeature.
 *
 * @brief   Clear the device features.
 *
 * @return  None.
 */
void USBD_ClearFeature(void)
{
  if (pInformation->USBwValue0 == DEVICE_REMOTE_WAKEUP)
  {
    pInformation->Current_Feature &= ~0x02;
  }
}

/*********************************************************************
 * @fn      USBD_Status_In.
 *
 * @brief    USBD Status In Routine.
 *
 * @return   None.
 */
void USBD_Status_In(void)
{
}

/*********************************************************************
 * @fn      USBD_Status_Out
 *
 * @brief    USBD Status OUT Routine.
 *
 * @return   None.
 */
void USBD_Status_Out(void)
{
}

/*********************************************************************
 * @fn      USBD_init.
 *
 * @brief   Init routine.
 *
 * @return  None.
 */
void USBD_init(void)
{
  pInformation->Current_Configuration = 0;
  PowerOn();
  USB_SIL_Init();
  bDeviceState = UNCONNECTED;
}

/*********************************************************************
 * @fn      USBD_Reset
 *
 * @brief   Reset routine.
 *
 * @return  None.
 */
void USBD_Reset(void)
{
  printf("USB Reset called\r\n");

  pInformation->Current_Configuration = 0;
  pInformation->Current_Feature = 0;
  pInformation->Current_Interface = 0;

  SetBTABLE(BTABLE_ADDRESS);

  SetEPType(ENDP0, EP_CONTROL);
  SetEPTxStatus(ENDP0, EP_TX_STALL);
  SetEPRxAddr(ENDP0, ENDP0_RXADDR);
  SetEPTxAddr(ENDP0, ENDP0_TXADDR);
  Clear_Status_Out(ENDP0);
  SetEPRxCount(ENDP0, Device_Property.MaxPacketSize);
  SetEPRxValid(ENDP0);
  _ClearDTOG_RX(ENDP0);
  _ClearDTOG_TX(ENDP0);

  /* Initialize Endpoint 1 for MIDI */
  printf("Configuring ENDP1 for MIDI\r\n");

  /* Configure EP1 for BULK transfers */
  SetEPType(ENDP1, EP_BULK);

  /* Configure EP1 for TX (IN) */
  SetEPTxAddr(ENDP1, ENDP1_TXADDR);
  SetEPTxStatus(ENDP1, EP_TX_NAK);
  _ClearDTOG_TX(ENDP1);

/* Configure EP1 for RX (OUT) */
/* We need to allocate a buffer for receiving data from host */
/* Use the address right after the TX buffer */
#define ENDP1_RXADDR (ENDP1_TXADDR + DEF_ENDP_SIZE_MIDI)
  SetEPRxAddr(ENDP1, ENDP1_RXADDR);
  SetEPRxCount(ENDP1, DEF_ENDP_SIZE_MIDI);
  SetEPRxStatus(ENDP1, EP_RX_VALID);
  _ClearDTOG_RX(ENDP1);

  /* Set this device to response on default address */
  SetDeviceAddress(0);
  printf("Device address set to 0\r\n");

  bDeviceState = ATTACHED;
  printf("Device state set to ATTACHED\r\n");

  USBD_Endp1_Busy = 0;
  USBD_Endp2_Busy = 0;
}

/*********************************************************************
 * @fn      USBD_GetDeviceDescriptor.
 *
 * @brief   Gets the device descriptor.
 *
 * @param   Length.
 *
 * @return  The address of the device descriptor.
 */
uint8_t *USBD_GetDeviceDescriptor(uint16_t Length)
{
  return Standard_GetDescriptorData(Length, &Device_Descriptor);
}

/*********************************************************************
 * @fn      USBD_GetConfigDescriptor.
 *
 * @brief   get the configuration descriptor.
 *
 * @param   Length.
 *
 * @return  The address of the configuration descriptor.
 */
uint8_t *USBD_GetConfigDescriptor(uint16_t Length)
{
  return Standard_GetDescriptorData(Length, &Config_Descriptor);
}

/*********************************************************************
 * @fn      USBD_GetStringDescriptor
 *
 * @brief   Gets the string descriptors according to the needed index
 *
 * @param   Length.
 *
 * @return  The address of the string descriptors.
 */
uint8_t *USBD_GetStringDescriptor(uint16_t Length)
{
  uint8_t wValue0 = pInformation->USBwValue0;

  if (wValue0 > 4)
  {
    return NULL;
  }
  else
  {
    return Standard_GetDescriptorData(Length, &String_Descriptor[wValue0]);
  }
}

/*********************************************************************
 * @fn      USBD_Get_Interface_Setting.
 *
 * @brief   test the interface and the alternate setting according to the
 *          supported one.
 *
 * @param   Interface - interface number.
 *          AlternateSetting - Alternate Setting number.
 *
 * @return  USB_UNSUPPORT or USB_SUCCESS.
 */
RESULT USBD_Get_Interface_Setting(uint8_t Interface, uint8_t AlternateSetting)
{
  if (AlternateSetting > 0)
  {
    return USB_UNSUPPORT;
  }
  else if (Interface > 1)
  {
    return USB_UNSUPPORT;
  }

  return USB_SUCCESS;
}

/*********************************************************************
 * @fn      USBD_Data_Setup
 *
 * @brief   handle the data class specific requests
 *
 * @param   Request Nb.
 *
 * @return  USB_UNSUPPORT or USB_SUCCESS.
 */
RESULT USBD_Data_Setup(uint8_t RequestNo)
{
  uint8_t *(*CopyRoutine)(uint16_t);

  CopyRoutine = NULL;

  if ((RequestNo == GET_DESCRIPTOR) && (Type_Recipient == (STANDARD_REQUEST | INTERFACE_RECIPIENT)) && (pInformation->USBwIndex0 == 0))
  {
    // MIDI devices don't use HID descriptors, so we don't need to handle these cases
    return USB_UNSUPPORT;
  }

  /* MIDI class requests */
  if (Type_Recipient == (CLASS_REQUEST | INTERFACE_RECIPIENT))
  {
    /* No specific MIDI class requests to handle */
    return USB_UNSUPPORT;
  }

  if (CopyRoutine == NULL)
  {
    return USB_UNSUPPORT;
  }

  pInformation->Ctrl_Info.CopyData = CopyRoutine;
  pInformation->Ctrl_Info.Usb_wOffset = 0;
  (*CopyRoutine)(0);
  return USB_SUCCESS;
}

/*********************************************************************
 * @fn      USBD_NoData_Setup.
 *
 * @brief   handle the no data class specific requests.
 *
 * @param   Request Nb.
 *
 * @return  USB_UNSUPPORT or USB_SUCCESS.
 */
RESULT USBD_NoData_Setup(uint8_t RequestNo)
{
  if (Type_Recipient == (CLASS_REQUEST | INTERFACE_RECIPIENT))
  {
    /* No specific MIDI class requests to handle */
    return USB_UNSUPPORT;
  }

  return USB_UNSUPPORT;
}
