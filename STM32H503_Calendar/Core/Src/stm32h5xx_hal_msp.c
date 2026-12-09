/**
  ******************************************************************************
  * @file    stm32h5xx_hal_msp.c
  * @brief   HAL 全局 MSP 初始化
  *
  *  HAL_Init() 会自动调用 HAL_MspInit()。
  *  STM32H503 上本工程没有需要额外打开时钟的外设（GPIO/TIM 的时钟在
  *  main.c 的 MX_GPIO_Init / HAL_TIM_Base_MspInit 中使能），因此这里留空，
  *  与 ST 官方 Templates 工程保持完全一致（SYSCFG 时钟由硬件常开）。
  ******************************************************************************
  */
#include "stm32h5xx_hal.h"

void HAL_MspInit(void)
{
}

void HAL_MspDeInit(void)
{
}
