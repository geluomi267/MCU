/**
  ******************************************************************************
  * @file    app_key.h
  * @brief   4 路独立按键扫描（20 ms 消抖 + 短按/长按/连发）
  ******************************************************************************
  */
#ifndef __APP_KEY_H
#define __APP_KEY_H

#include <stdint.h>

/* 按键编号：0~3 对应 K1~K4 */
#define KEY_ID_1        0u
#define KEY_ID_2        1u
#define KEY_ID_3        2u
#define KEY_ID_4        3u

/* 按键事件 */
#define KEY_EV_SHORT    0u      /* 短按：释放时触发               */
#define KEY_EV_LONG     1u      /* 长按：按住满 1.2 s 触发一次     */
#define KEY_EV_REPEAT   2u      /* 连发：按住后每 120 ms 触发一次  */

void Key_Init(void);

/* 每 10 ms 调用一次（由 App_Loop 统一调度） */
void Key_Scan10ms(void);

/* 事件回调，由应用层实现 */
void App_KeyEvent(uint8_t id, uint8_t ev);

#endif /* __APP_KEY_H */
