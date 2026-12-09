/**
  ******************************************************************************
  * @file    stm32h5xx_it.h
  * @brief   中断服务函数声明（Cortex-M33 内核异常）
  *
  * @note    TIM6_IRQHandler 写在 main.c 中，本文件不重复声明。
  ******************************************************************************
  */
#ifndef __STM32H5xx_IT_H
#define __STM32H5xx_IT_H

#ifdef __cplusplus
extern "C" {
#endif

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __STM32H5xx_IT_H */
