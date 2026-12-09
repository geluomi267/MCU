/**
  ******************************************************************************
  * @file    app_display.h
  * @brief   8 位数码管动态扫描驱动（双 74HC573 段选/位选分离锁存）
  ******************************************************************************
  */
#ifndef __APP_DISPLAY_H
#define __APP_DISPLAY_H

#include <stdint.h>

/* 显示缓冲区：位置 0~7 对应 前片DIGIT1 → 后片DIGIT4（左 → 右） */
void Display_Init(void);
void Display_Clear(void);
void Display_SetSeg(uint8_t pos, uint8_t code, uint8_t dp);
void Display_SetNum(uint8_t pos, uint8_t num, uint8_t dp);
void Display_SetBlank(uint8_t pos);

/* 1 ms 调用一次：完成一位数码管的消隐 + 送位码 + 送段码 */
void Display_Tick1ms(void);

#endif /* __APP_DISPLAY_H */
