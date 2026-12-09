/**
  ******************************************************************************
  * @file    board.h
  * @brief   硬件引脚映射（按实际 PCB 网络表编写）
  *
  *  主控：STM32H503CBT6 (LQFP48)
  *
  *  ┌───────────────┬──────────────────────────────┬─────────────────────────┐
  *  │ 网络          │ MCU 引脚                     │ 说明                    │
  *  ├───────────────┼──────────────────────────────┼─────────────────────────┤
  *  │ SEG_D0~D7     │ PA1~PA7 / PB2                │ 段选 573 数据输入        │
  *  │ SEG_Q0~Q7     │ 74HC573 → 两片3944AS 的 A~DP │ 段码输出（并联）         │
  *  │ DIG_D0~D7     │ PA8~PA12 / PB12~PB14        │ 位选 573 数据输入        │
  *  │ DIG_Q0~Q3     │ → 前片 DIGIT1~DIGIT4         │ 位码输出（低电平有效）   │
  *  │ DIG_Q4~Q7     │ → 后片 DIGIT1~DIGIT4         │ 位码输出（低电平有效）   │
  *  │ LE_SEG        │ PB0                          │ 段选 573 锁存使能        │
  *  │ LE_DIG        │ PB1                          │ 位选 573 锁存使能        │
  *  │ K1~K4         │ PB6 / PB7 / PB8 / PB5        │ 独立按键，低有效         │
  *  │ LED_STATUS    │ PB10                         │ 状态灯（设置模式常亮）   │
  *  │ LED_ALARM     │ PB15                         │ 闹钟灯（闹钟闪烁）       │
  *  └───────────────┴──────────────────────────────┴─────────────────────────┘
  *
  *  @note    PB9 / PB11 在 H503 上是 VCAP1 / VCAP2（板上各挂 1µF，不能作 IO），
  *           所以 K4 改到 PB5、闹钟灯改到 PB15，这两个脚一根都不碰。
  *  @note    PA0 留着不接（模块上它是 WKUP 按键，按下直接上 3V3，没有串联电阻），
  *           段选 D0 改到 PB2（PB2 只有 R4 的 10K 下拉，作推挽输出无影响）。
  *  @note    PA13 / PA14 是 SWDIO / SWCLK、PA15 是 JTDI，三根调试脚一个都不占用，
  *           所以下载/调试随便用，不会出现"烧一次就连不上"。
  *           位选总线的 D5、D6、D7 改接到 PB13 / PB14 / PB12，映射见下面的
  *           DIG_LINES 表（唯一的引脚定义处，改板只改这一张表）。
  ******************************************************************************
  */
#ifndef __BOARD_H
#define __BOARD_H

#include "stm32h5xx_hal.h"
#include <stdint.h>

/* ==========================================================================
 * 一、显示部分
 * ========================================================================== */

/* 段选 573：D1~D7 = PA1~PA7（连续 7 位，可一次写 BSRR），D0 = PB2（单独一位）
 * 为什么 D0 不在 PA0：PA0 在模块上接着 WKUP 按键（按下直接 3V3，无串联电阻），
 * 做段选输出时按一下按键就是把 3V3 短到 IO，所以 D0 挪到 PB2。 */
#define SEG_BUS_PORT            GPIOA
#define SEG_BUS_SHIFT           0u
#define SEG_BUS_MASK            0xFEu           /* 值 bit1~bit7 → PA1~PA7 */
#define SEG_D0_PORT             GPIOB
#define SEG_D0_PIN              GPIO_PIN_2      /* 值 bit0 → PB2 */

/* 数码管位数：前片 4 位 + 后片 4 位 = 8 位，全部时间复用扫描 */
#define SCAN_DIGITS             8u

/* 位选有效电平：共阴数码管 → 位选（阴极）低电平点亮 */
#define DIGIT_ACTIVE_LOW        1

/* ---- 位选总线：一根位码线对应一个 GPIO ----------------------------------
 * 位选 573 的 D0~D7 → 8 个数码管位（低电平点亮被选中的那一位）。
 * DIG_LINES[i] 就是第 i 位的位码引脚，顺序即从左到右的显示顺序。
 *
 *   i : 0    1    2    3    4    5     6     7
 *   脚: PA8  PA9  PA10 PA11 PA12 PB13  PB14  PB12
 *
 * 为什么不是 PA8~PA15 连续 8 位？
 *   PA13 = SWDIO、PA14 = SWCLK、PA15 = JTDI，这三根是调试口。
 *   若把 PA13/PA14 配成推挽输出，下一次上电 SWD 就连不上；
 *   因此 D5/D6/D7 全部改到 PB12/PB13/PB14，PA13~PA15 一根不占，
 *   SWD 与 JTAG 都能正常用。
 *   代价是写位码要逐根 IO 写（不能一个字节一次写完），
 *   每次换位多写 6 次 BSRR，在 1 ms 的扫描周期里开销可以忽略。
 */
typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
} dig_line_t;

extern const dig_line_t DIG_LINES[SCAN_DIGITS];   /* 定义在 app_display.c */

/* 两片 573 的锁存使能 LE
 * 若你的原理图中 LE 直接接 VCC（573 作为普通缓冲器常通），
 * 把 LATCH_PIN_ENABLE 改成 0 即可，程序会自动跳过锁存脉冲。
 */
#define LATCH_PIN_ENABLE        1

#if LATCH_PIN_ENABLE
  #define LE_SEG_PORT           GPIOB
  #define LE_SEG_PIN            GPIO_PIN_0      /* 段选 573 的 LE → PB0 */
  #define LE_DIG_PORT           GPIOB
  #define LE_DIG_PIN            GPIO_PIN_1      /* 位选 573 的 LE → PB1 */
  #define LE_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOB_CLK_ENABLE()
#else
  /* LE 直接接 VCC 时不用控制脚，这里给出占位定义以便编译通过 */
  #define LE_SEG_PORT           GPIOB
  #define LE_SEG_PIN            GPIO_PIN_0
  #define LE_DIG_PORT           GPIOB
  #define LE_DIG_PIN            GPIO_PIN_1
  #define LE_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

/* ==========================================================================
 * 二、按键部分（PB5 ~ PB8，内部上拉，按下为低）
 *   PB9 是 VCAP1 不能当 IO，K4 因此改到 PB5
 * ========================================================================== */
#define KEY_NUM                 4u

#define KEY1_PORT               GPIOB
#define KEY1_PIN                GPIO_PIN_6      /* K1：页面切换 / 退出编辑      */
#define KEY2_PORT               GPIOB
#define KEY2_PIN                GPIO_PIN_7      /* K2：进入编辑 / 切换设置项    */
#define KEY3_PORT               GPIOB
#define KEY3_PIN                GPIO_PIN_8      /* K3：参数 +  / 闹钟开关       */
#define KEY4_PORT               GPIOB
#define KEY4_PIN                GPIO_PIN_5      /* K4：参数 -  / 长按退出编辑（原 PB9=VCAP1 不可用） */

/* ==========================================================================
 * 三、指示灯（高电平点亮）
 * ========================================================================== */
#define LED_STATUS_PORT         GPIOB
#define LED_STATUS_PIN          GPIO_PIN_10     /* 状态灯：编辑模式常亮         */
#define LED_ALARM_PORT          GPIOB
#define LED_ALARM_PIN           GPIO_PIN_15     /* 闹钟灯：闹钟触发时闪烁（原 PB11=VCAP2 不可用） */

/* ==========================================================================
 * 四、时间参数
 * ========================================================================== */
#define TICK_HZ                 1000u           /* TIM6 中断频率 1 kHz          */
#define KEY_SCAN_MS             10u             /* 按键扫描周期                 */
#define KEY_DEBOUNCE_CNT        2u              /* 2 × 10 ms = 20 ms 消抖       */
#define KEY_LONG_MS             1200u           /* 长按判定                     */
#define KEY_REPEAT_DELAY_MS     1200u           /* 连发起始延时（等于长按时长，避免长按退出时误改参数） */
#define KEY_REPEAT_RATE_MS      120u            /* 连发间隔                     */
#define UI_IDLE_EXIT_MS         10000u          /* 无操作自动退出编辑（拓展）   */
#define ALARM_RING_TIMEOUT_S    60u             /* 闹钟超时自动关闭（拓展）     */
#define ALARM_BLINK_MS          500u            /* 闹钟闪烁半周期               */

/* ==========================================================================
 * 五、上电默认值
 * ========================================================================== */
#define DEFAULT_YEAR            2025u
#define DEFAULT_MONTH           1u
#define DEFAULT_DAY             1u
#define DEFAULT_HOUR            8u
#define DEFAULT_MIN             0u
#define DEFAULT_SEC             0u

#define DEFAULT_ALARM_HOUR      7u
#define DEFAULT_ALARM_MIN       30u

#endif /* __BOARD_H */
