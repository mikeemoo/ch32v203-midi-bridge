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

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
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
  u8 i = 0;

  /* Initialize timer for Keyboard and mouse scan timing */
  TIM3_Init(1, SystemCoreClock / 10000 - 1);

  Set_USBConfig();
  USB_Init();
  USB_Interrupts_Config();

  /* Blink LED while waiting for USB configuration */
  while (bDeviceState != CONFIGURED)
  {
    Delay_Ms(100);
    GPIO_WriteBit(GPIOA, GPIO_Pin_15, (i == 0) ? (i = Bit_SET) : (i = Bit_RESET));
  }

  USBFS_RCC_Init();
  USBFS_Host_Init(ENABLE);
  memset(&RootHubDev.bStatus, 0, sizeof(ROOT_HUB_DEVICE));
  memset(&HostCtl[DEF_USBFS_PORT_INDEX * DEF_ONE_USB_SUP_DEV_TOTAL].InterfaceNum, 0, DEF_ONE_USB_SUP_DEV_TOTAL * sizeof(HOST_CTL));

  while (1)
  {
    if (bDeviceState == CONFIGURED)
    {
      USBH_MainDeal();
    }
  }
}
