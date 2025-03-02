/********************************** (C) COPYRIGHT *******************************
 * File Name          : ch32v20x_it.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2021/06/06
 * Description        : Main Interrupt Service Routines.
*********************************************************************************
* Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
*******************************************************************************/
#include "ch32v20x_it.h"

void NMI_Handler(void) __attribute__((naked));
void HardFault_Handler(void) __attribute__((naked));

/*********************************************************************
 * @fn      NMI_Handler
 *
 * @brief   This function handles NMI exception.
 *
 * @return  none
 */
void NMI_Handler(void)
{
  __asm volatile ("mret");
}

/*********************************************************************
 * @fn      HardFault_Handler
 *
 * @brief   Wrapper function for HardFault_Handler_Real
 *
 * @return  none
 */
void HardFault_Handler(void)
{
	__asm volatile ("call HardFault_Handler_Real; mret");
}


/*********************************************************************
 * @fn      HardFault_Handler_Real
 *
 * @brief   This function handles Hard Fault exception.
 *
 * @return  none
 */
void HardFault_Handler_Real(void)
{
  while (1)
  {
  }
}
