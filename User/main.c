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
  /* Set flag for any data received - we'll blink the LED for any activity */
  if (len > 0)
  {
    midi_note_received = 1;
  }
}

/*********************************************************************
 * @fn      Test_LED
 *
 * @brief   Test LED functionality
 *
 * @return  none
 */
void Test_LED(void)
{
  /* Simple test pattern to verify LED is working */
  for (int i = 0; i < 5; i++)
  {
    GPIO_SetBits(GPIOA, GPIO_Pin_15);
    Delay_Ms(100);
    GPIO_ResetBits(GPIOA, GPIO_Pin_15);
    Delay_Ms(100);
  }
}

/*********************************************************************
 * @fn      Display_Device_Type
 *
 * @brief   Display device type using LED patterns
 *
 * @param   device_type - USB device type
 *
 * @return  none
 */
void Display_Device_Type(uint8_t device_type)
{
  /* First turn LED off to signal start of indicator */
  GPIO_ResetBits(GPIOA, GPIO_Pin_15);
  Delay_Ms(1000);

  /* Display device type with a simple long duration */
  switch (device_type)
  {
  case USB_DEV_CLASS_AUDIO: // Audio/MIDI device
    /* 5 seconds on for Audio/MIDI */
    GPIO_SetBits(GPIOA, GPIO_Pin_15);
    Delay_Ms(5000);
    GPIO_ResetBits(GPIOA, GPIO_Pin_15);
    break;

  case USB_DEV_CLASS_HID: // HID device
    /* 10 seconds on for HID */
    GPIO_SetBits(GPIOA, GPIO_Pin_15);
    Delay_Ms(10000);
    GPIO_ResetBits(GPIOA, GPIO_Pin_15);
    break;

  case USB_DEV_CLASS_STORAGE: // Storage device
    /* 15 seconds on for Storage */
    GPIO_SetBits(GPIOA, GPIO_Pin_15);
    Delay_Ms(15000);
    GPIO_ResetBits(GPIOA, GPIO_Pin_15);
    break;

  default: // Unknown or other device type
    /* 20 seconds on for Unknown */
    GPIO_SetBits(GPIOA, GPIO_Pin_15);
    Delay_Ms(20000);
    GPIO_ResetBits(GPIOA, GPIO_Pin_15);
    break;
  }

  /* Pause before returning to normal operation */
  Delay_Ms(1000);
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

  /* Test LED at startup */
  Test_LED();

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

  uint8_t last_status = 0xFF; // Initialize to invalid value to force first display
  uint8_t last_type = 0xFF;   // Initialize to invalid value to force first display
  uint8_t display_type = 0;   // Flag to indicate when to display device type

  while (1)
  {
    if (bDeviceState == CONFIGURED)
    {
      /* Process USB host tasks */
      USBH_MainDeal();

      /* Check if device status or type has changed */
      if (RootHubDev.bStatus != last_status || RootHubDev.bType != last_type)
      {
        /* If device is newly connected and enumerated */
        if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS &&
            (last_status < ROOT_DEV_SUCCESS || last_type != RootHubDev.bType))
        {
          display_type = 1; // Display device type
        }

        last_status = RootHubDev.bStatus;
        last_type = RootHubDev.bType;
      }

      /* Display device type using LED if needed */
      if (display_type)
      {
        Display_Device_Type(RootHubDev.bType);
        display_type = 0;
      }

      /* Check USB host connection state */
      if (RootHubDev.bStatus >= ROOT_DEV_SUCCESS)
      {
        /* Device connected and enumerated successfully */
        if (RootHubDev.bType == USB_DEV_CLASS_AUDIO)
        {
          /* MIDI device detected - LED on */
          GPIO_SetBits(GPIOA, GPIO_Pin_15);
        }
        else
        {
          /* Non-MIDI device detected - LED off */
          GPIO_ResetBits(GPIOA, GPIO_Pin_15);
        }
      }
      else
      {
        /* No device or not enumerated - LED off */
        GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      }

      /* Check if MIDI note was received */
      if (midi_note_received)
      {
        /* MIDI note received - toggle LED */
        GPIO_WriteBit(GPIOA, GPIO_Pin_15, (BitAction)!GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_15));

        /* Reset flag */
        midi_note_received = 0;

        /* Small delay to make toggle visible */
        Delay_Ms(100);
      }
      else
      {
        /* Small delay to prevent CPU hogging */
        Delay_Ms(10);
      }
    }
    else
    {
      /* USB device not configured - LED off */
      GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      Delay_Ms(500);
    }
  }
}
