/**
  ******************************************************************************
  * @file    stm32h5xx_it.c
  * @brief   Cortex-M33 内核异常中断服务函数
  *
  *  SysTick_Handler  →  HAL_IncTick()，为 HAL_Delay / HAL_GetTick 提供 1 ms 时基
  *  TIM6_IRQHandler  →  写在 main.c，本文件不得重复定义（否则链接报重复符号）
  ******************************************************************************
  */
#include "stm32h5xx_hal.h"
#include "stm32h5xx_it.h"

/* ==========================================================================
 * Cortex-M33 内核异常
 * ========================================================================== */

/* 不可屏蔽中断 */
void NMI_Handler(void)
{
}

/* 硬件错误：多为访问了未使能时钟的外设或非法地址 */
void HardFault_Handler(void)
{
    while (1)
    {
    }
}

/* 存储器管理错误 */
void MemManage_Handler(void)
{
    while (1)
    {
    }
}

/* 总线错误 */
void BusFault_Handler(void)
{
    while (1)
    {
    }
}

/* 用法错误 */
void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

/* 系统服务调用 */
void SVC_Handler(void)
{
}

/* 调试监控 */
void DebugMon_Handler(void)
{
}

/* PendSV：本工程不使用 RTOS，空实现 */
void PendSV_Handler(void)
{
}

/* SysTick：每 1 ms 一次，只负责 HAL 时基 */
void SysTick_Handler(void)
{
    HAL_IncTick();
}
