/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2021/06/06
 * Description        : Main program body.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/

#include "debug.h"
#include "usb_lib.h"
#include "usb_desc.h"
#include "usb_pwr.h"
#include "usb_prop.h"
#include "usbd_composite_km.h"
#include "usb_host_config.h"
#include "hw_config.h"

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
 * @fn      MIDI_SendTestMessage
 *
 * @brief   Send a test MIDI note message to verify MIDI functionality.
 *
 * @return  none
 */
void MIDI_SendTestMessage(void)
{
  static uint8_t note = 60; // Middle C
  static uint8_t velocity = 127;
  static uint8_t noteState = 0; // 0 = note off, 1 = note on
  uint8_t midiMsg[4];

  // MIDI message format for USB MIDI:
  // Byte 0: Cable Number (0-15) in upper nibble, Code Index Number (CIN) in lower nibble
  // Byte 1: MIDI status byte
  // Byte 2: MIDI data byte 1
  // Byte 3: MIDI data byte 2

  if (noteState == 0)
  {
    // Note On message
    midiMsg[0] = 0x09; // Cable 0, Note On (CIN = 9)
    midiMsg[1] = 0x90; // Note On channel 1
    midiMsg[2] = note;
    midiMsg[3] = velocity;
    noteState = 1;
    printf("MIDI Test: Note On - Note: %d, Velocity: %d\r\n", note, velocity);
  }
  else
  {
    // Note Off message
    midiMsg[0] = 0x08; // Cable 0, Note Off (CIN = 8)
    midiMsg[1] = 0x80; // Note Off channel 1
    midiMsg[2] = note;
    midiMsg[3] = 0;
    noteState = 0;

    // Change note for next time (cycle through an octave)
    note = 60 + ((note - 60 + 1) % 12);
    printf("MIDI Test: Note Off - Note: %d\r\n", note - 1);
  }

  // Send the MIDI message
  USB_SIL_Write(EP1_IN, midiMsg, 4);
  SetEPTxValid(ENDP1);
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

  printf("\r\n==== USB MIDI Device ====\r\n");
  printf("VID: 0x1A86, PID: 0xFE00\r\n");

  /* Turn LED off at startup */
  GPIO_ResetBits(GPIOA, GPIO_Pin_15);

  /* Initialize timer for Keyboard and mouse scan timing */
  TIM3_Init(1, SystemCoreClock / 10000 - 1);

  /* USB initialization */
  printf("Initializing USB...\r\n");
  Set_USBConfig();

  /* Reset USB port to ensure proper detection */
  printf("Resetting USB port...\r\n");
  USB_Port_Set(DISABLE, DISABLE);
  Delay_Ms(20);
  USB_Port_Set(ENABLE, ENABLE);

  printf("Initializing USB core...\r\n");
  USB_Init();

  printf("Configuring USB interrupts...\r\n");
  USB_Interrupts_Config();

  printf("Waiting for USB enumeration...\r\n");
  printf("Current USB state: %d\r\n", bDeviceState);

  /* Wait for USB configuration - no LED patterns, just wait */
  while (bDeviceState != CONFIGURED)
  {
    /* Just wait for configuration */
    Delay_Ms(100);

    /* Periodically print the current state */
    static uint8_t lastState = 0xFF;
    if (lastState != bDeviceState)
    {
      printf("USB state changed to: %d\r\n", bDeviceState);
      lastState = bDeviceState;
    }
  }

  printf("USB Device CONFIGURED! Starting main loop.\r\n");

  /* Turn LED on when USB is configured */
  GPIO_SetBits(GPIOA, GPIO_Pin_15);

  USBFS_RCC_Init();
  USBFS_Host_Init(ENABLE);
  memset(&RootHubDev.bStatus, 0, sizeof(ROOT_HUB_DEVICE));
  memset(&HostCtl[DEF_USBFS_PORT_INDEX * DEF_ONE_USB_SUP_DEV_TOTAL].InterfaceNum, 0, DEF_ONE_USB_SUP_DEV_TOTAL * sizeof(HOST_CTL));

  while (1)
  {
    if (bDeviceState == CONFIGURED)
    {
      USBH_MainDeal();

      /* Simple heartbeat blink when configured */
      GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      Delay_Ms(50);
      GPIO_SetBits(GPIOA, GPIO_Pin_15);

      /* Send a MIDI test message every second */
      MIDI_SendTestMessage();
      Delay_Ms(500); // 500ms delay between note on/off
    }
    else
    {
      /* If USB becomes unconfigured after being configured, turn LED off */
      GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      printf("USB Device disconnected! State: %d\r\n", bDeviceState);
      Delay_Ms(1000);
    }
  }
}
