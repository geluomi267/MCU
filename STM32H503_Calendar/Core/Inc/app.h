/**
  ******************************************************************************
  * @file    app.h
  * @brief   应用层入口：万年历 + 按键 + 显示 + 闹钟
  ******************************************************************************
  */
#ifndef __APP_H
#define __APP_H

#include <stdint.h>

void App_Init(void);        /* 初始化（在 GPIO/TIM 初始化之后调用） */
void App_Loop(void);        /* 主循环，需不断调用                   */
void App_Tick1ms(void);     /* 在 TIM 更新中断中调用，1 ms 一次     */

#endif /* __APP_H */
