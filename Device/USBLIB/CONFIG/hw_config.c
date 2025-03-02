/********************************** (C) COPYRIGHT *******************************
 * File Name          : hw_config.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2021/08/08
 * Description        : USB configuration file.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 *******************************************************************************/
#include "usb_lib.h"
#include "usb_prop.h"
#include "usb_desc.h"
#include "usb_istr.h"
#include "hw_config.h"
#include "usb_pwr.h"
#include "string.h"
#include "stdarg.h"
#include "stdio.h"
#include "usbd_composite_km.h"

void USBWakeUp_IRQHandler(void) __attribute__((naked));
void USB_LP_CAN1_RX0_IRQHandler(void) __attribute__((naked));

/*******************************************************************************
 * @fn        USBWakeUp_IRQHandler
 *
 * @brief     Wrapper function for USBWakeUp_IRQHandler_Real
 *
 * @return    None
 */
void USBWakeUp_IRQHandler(void)
{
  __asm volatile("call USBWakeUp_IRQHandler_Real; mret");
}

/*******************************************************************************
 * @fn        USBWakeUp_IRQHandler_Real
 *
 * @brief     This function handles USB wake up exception.
 *
 * @return    None
 */
void USBWakeUp_IRQHandler_Real(void)
{
  EXTI_ClearITPendingBit(EXTI_Line18);
}

/*******************************************************************************
 * @fn           USB_LP_CAN1_RX0_IRQHandler
 *
 * @brief        Wrapper function for USB_LP_CAN1_RX0_IRQHandler_Real
 *
 * @return None
 */
void USB_LP_CAN1_RX0_IRQHandler(void)
{
  __asm volatile("call USB_LP_CAN1_RX0_IRQHandler_Real; mret");
}

/*******************************************************************************
 * @fn           USB_LP_CAN1_RX0_IRQHandler_Real
 *
 * @brief        This function handles USB exception.
 *
 * @return None
 */
void USB_LP_CAN1_RX0_IRQHandler_Real(void)
{
  USB_Istr();
}

/*******************************************************************************
 * @fn        Set_USBConfig
 *
 * @brief     Set_USBConfig .
 *
 * @return    None
 */
void Set_USBConfig()
{
  if (SystemCoreClock == 144000000)
  {
    RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div3);
  }
  else if (SystemCoreClock == 96000000)
  {
    RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div2);
  }
  else if (SystemCoreClock == 48000000)
  {
    RCC_USBCLKConfig(RCC_USBCLKSource_PLLCLK_Div1);
  }
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USB, ENABLE);
}

/*******************************************************************************
 * @fn        Enter_LowPowerMode
 *
 * @brief     Enter low power mode.
 *
 * @return    None
 */
void Enter_LowPowerMode(void)
{
  printf("usb enter low power mode\r\n");
  USBD_Sleep_Status |= 0x02;
  if (USBD_Sleep_Status == 0x03)
  {
    MCU_Sleep_Wakeup_Operate();
  }
  bDeviceState = SUSPENDED;
}

/*******************************************************************************
 * @fn         Leave_LowPowerMode
 *
 * @brief      Leave low power mode.
 *
 * @return     None
 */
void Leave_LowPowerMode(void)
{
  DEVICE_INFO *pInfo = &Device_Info;
  printf("usb leave low power mode\r\n");
  USBD_Sleep_Status &= ~0x02;
  if (pInfo->Current_Configuration != 0)
    bDeviceState = CONFIGURED;
  else
    bDeviceState = ATTACHED;
}

/*******************************************************************************
 * @fn         USB_Interrupts_Config
 *
 * @brief      Configrate USB interrupt.
 *
 * @return     None
 */
void USB_Interrupts_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;
  EXTI_InitTypeDef EXTI_InitStructure;

  EXTI_ClearITPendingBit(EXTI_Line18);
  EXTI_InitStructure.EXTI_Line = EXTI_Line18;
  EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
  EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
  EXTI_InitStructure.EXTI_LineCmd = ENABLE;
  EXTI_Init(&EXTI_InitStructure);

  NVIC_InitStructure.NVIC_IRQChannel = USB_LP_CAN1_RX0_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

  NVIC_InitStructure.NVIC_IRQChannel = USBWakeUp_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
  NVIC_Init(&NVIC_InitStructure);
}

/*******************************************************************************
 * @fn         USB_Port_Set
 *
 * @brief      Set USB IO port.
 *
 * @param      NewState: DISABLE or ENABLE.
 *             Pin_In_IPU: Enables or Disables intenal pull-up resistance.
 *
 * @return     None
 */
void USB_Port_Set(FunctionalState NewState, FunctionalState Pin_In_IPU)
{
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

  if (NewState)
  {
    _SetCNTR(_GetCNTR() & (~(1 << 1)));
    GPIOA->CFGHR &= 0XFFF00FFF;
    GPIOA->OUTDR &= ~(3 << 11); // PA11/12=0
    GPIOA->CFGHR |= 0X00044000; // float
  }
  else
  {
    _SetCNTR(_GetCNTR() | (1 << 1));
    GPIOA->CFGHR &= 0XFFF00FFF;
    GPIOA->OUTDR &= ~(3 << 11); // PA11/12=0
    GPIOA->CFGHR |= 0X00033000; // LOW
  }

  if (Pin_In_IPU)
    (EXTEN->EXTEN_CTR) |= EXTEN_USBD_PU_EN;
  else
    (EXTEN->EXTEN_CTR) &= ~EXTEN_USBD_PU_EN;
}

/*******************************************************************************
 * @fn        LED_Init
 *
 * @brief     Initialize the LED on PA15.
 *
 * @return    None
 */
void LED_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure = {0};

  printf("LED_Init: Initializing LED on PA15\r\n");

  // Enable GPIOA clock
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

  // Disable JTAG to free up PA15 (if it's being used for JTAG)
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
  GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);

  // Configure PA15 as push-pull output
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOA, &GPIO_InitStructure);

  // Initialize LED to off state (assuming active high)
  GPIO_WriteBit(GPIOA, GPIO_Pin_15, Bit_RESET);

  printf("LED_Init: LED initialized and turned off\r\n");
}

/*******************************************************************************
 * @fn        LED_On
 *
 * @brief     Turn on the LED.
 *
 * @return    None
 */
void LED_On(void)
{
  printf("LED_On: Turning LED on\r\n");
  GPIO_WriteBit(GPIOA, GPIO_Pin_15, Bit_SET);
}

/*******************************************************************************
 * @fn        LED_Off
 *
 * @brief     Turn off the LED.
 *
 * @return    None
 */
void LED_Off(void)
{
  printf("LED_Off: Turning LED off\r\n");
  GPIO_WriteBit(GPIOA, GPIO_Pin_15, Bit_RESET);
}

/*******************************************************************************
 * @fn        LED_Toggle
 *
 * @brief     Toggle the LED state.
 *
 * @return    None
 */
void LED_Toggle(void)
{
  static uint8_t i = 0;

  if (i == 0)
  {
    printf("LED_Toggle: Turning LED on\r\n");
    GPIO_WriteBit(GPIOA, GPIO_Pin_15, Bit_SET);
    i = 1;
  }
  else
  {
    printf("LED_Toggle: Turning LED off\r\n");
    GPIO_WriteBit(GPIOA, GPIO_Pin_15, Bit_RESET);
    i = 0;
  }
}

/*******************************************************************************
 * @fn        LED_Blink
 *
 * @brief     Blink the LED a specified number of times with a given interval.
 *
 * @param     times: Number of blinks
 * @param     interval: Time in milliseconds between state changes
 *
 * @return    None
 */
void LED_Blink(uint8_t times, uint16_t interval)
{
  printf("LED_Blink: Blinking LED %d times with %d ms interval\r\n", times, interval);
  for (uint8_t i = 0; i < times; i++)
  {
    LED_On();
    Delay_Ms(interval);
    LED_Off();
    Delay_Ms(interval);
  }
  printf("LED_Blink: Finished blinking\r\n");
}
