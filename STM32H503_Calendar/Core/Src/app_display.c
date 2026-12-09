/**
  ******************************************************************************
  * @file    app_display.c
  * @brief   双 74HC573 + 8 位共阴数码管动态扫描
  *
  *  硬件通路：
  *    PA1~PA7 / PB2  ──► 段选573.D0~D7 ──(LE锁存)──► 段码 a~g,dp（两片数码管并联）
  *    PA8~PA12 / PB13 / PB14 / PB12
  *              ──► 位选573.D0~D7 ──(LE锁存)──► 前片DIGIT1~4 / 后片DIGIT1~4
  *
  *  扫描时序（每 1 ms 换一位，8 位一帧 = 8 ms，刷新率 125 Hz）：
  *    ① 段码送 0x00 并锁存        —— 消隐，避免换位时出现"重影"
  *    ② 送位码并锁存              —— 选中当前位
  *    ③ 送该位段码并锁存          —— 点亮
  *
  *  注 1：段码总线上两片数码管的同名段并联，因此任何时刻只能点亮 1 位，
  *        靠人眼视觉暂留形成 8 位同时显示的视觉效果。
  *  注 2：位选总线不是连续的 8 位 IO（D5~D7 挪到了 PB13/PB14/PB12，给调试口让路），
  *        所以下面 dig_bus_write() 是逐根 IO 写的，映射表见 board.h 的 DIG_LINES。
  ******************************************************************************
  */
#include "board.h"
#include "app_display.h"
#include "seg_font.h"

/* --------------------------------------------------------------------------
 * 位选总线引脚表：i 号元素 = 第 i 位数码管的位码引脚（从左到右）
 *   0→PA8  1→PA9  2→PA10  3→PA11  4→PA12  5→PB13  6→PB14  7→PB12
 * PA13/PA14 (SWD)、PA15 (JTDI) 是调试口，故意一根都不用。改板只改这张表。
 * -------------------------------------------------------------------------- */
const dig_line_t DIG_LINES[SCAN_DIGITS] =
{
    { GPIOA, GPIO_PIN_8  },     /* 前片 DIGIT1 */
    { GPIOA, GPIO_PIN_9  },     /* 前片 DIGIT2 */
    { GPIOA, GPIO_PIN_10 },     /* 前片 DIGIT3 */
    { GPIOA, GPIO_PIN_11 },     /* 前片 DIGIT4 */
    { GPIOA, GPIO_PIN_12 },     /* 后片 DIGIT1 */
    { GPIOB, GPIO_PIN_13 },     /* 后片 DIGIT2 */
    { GPIOB, GPIO_PIN_14 },     /* 后片 DIGIT3 */
    { GPIOB, GPIO_PIN_12 }      /* 后片 DIGIT4 */
};

/* 显示缓冲区（主循环写，中断读；单字节写为原子操作，撕裂只影响一帧，肉眼不可见） */
static uint8_t s_code[SCAN_DIGITS];   /* 段码 */
static uint8_t s_dp[SCAN_DIGITS];     /* 小数点 */
static uint8_t s_scan;                /* 当前扫描位 0~7 */

/* --------------------------------------------------------------------------
 * 总线写入
 *   段选：D1~D7 在 PA1~PA7 连续 7 位，一次 BSRR 写完；
 *         D0 在 PB2，单独写一次 BSRR（两次写之间差几十 ns，LE 脉冲在后面，无影响）。
 *   位选总线分散在 PA8~PA12、PB13、PB14、PB12，只能一根一根写。
 * -------------------------------------------------------------------------- */
static inline void seg_bus_write(uint8_t v)
{
    /* D1~D7 → PA1~PA7 */
    SEG_BUS_PORT->BSRR = (((uint32_t)v & SEG_BUS_MASK) << SEG_BUS_SHIFT)
                       | (((uint32_t)(~v) & SEG_BUS_MASK) << (SEG_BUS_SHIFT + 16u));
    /* D0 → PB2 */
    SEG_D0_PORT->BSRR = ((v & 0x01u) != 0u) ? (uint32_t)SEG_D0_PIN
                                            : ((uint32_t)SEG_D0_PIN << 16);
}

static inline void dig_bus_write(uint8_t v)
{
    uint8_t i;

    for (i = 0u; i < SCAN_DIGITS; i++)
    {
        /* v 的 bit i 为 1 → 该脚输出高；为 0 → 输出低
           573 的 LE 此时为低电平，输出保持上一位，不会出现乱闪 */
        DIG_LINES[i].port->BSRR = (((v >> i) & 1u) != 0u)
                                ? (uint32_t)DIG_LINES[i].pin
                                : ((uint32_t)DIG_LINES[i].pin << 16);
    }
}

/* 573 锁存脉冲：LE 高 → 输出跟随输入；LE 下降沿 → 锁存当前数据 */
static inline void le_pulse(GPIO_TypeDef *port, uint16_t pin)
{
#if LATCH_PIN_ENABLE
    port->BSRR = (uint32_t)pin;
    __NOP(); __NOP(); __NOP(); __NOP();
    port->BSRR = (uint32_t)pin << 16;
    __NOP(); __NOP();
#else
    (void)port;
    (void)pin;
#endif
}

/* --------------------------------------------------------------------------
 * 对外接口
 * -------------------------------------------------------------------------- */
void Display_Init(void)
{
    uint8_t i;
    for (i = 0; i < SCAN_DIGITS; i++)
    {
        s_code[i] = SEG_BLANK;
        s_dp[i]   = 0u;
    }
    s_scan = 0u;

#if LATCH_PIN_ENABLE
    {
        GPIO_InitTypeDef g = {0};
        LE_GPIO_CLK_ENABLE();
        g.Pin   = LE_SEG_PIN | LE_DIG_PIN;
        g.Mode  = GPIO_MODE_OUTPUT_PP;
        g.Pull  = GPIO_NOPULL;
        g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        HAL_GPIO_Init(LE_SEG_PORT, &g);
        HAL_GPIO_WritePin(LE_SEG_PORT, LE_SEG_PIN | LE_DIG_PIN, GPIO_PIN_RESET);
    }
#endif

    /* 上电全灭：段码全 0，位码全 1（共阴，位选高电平 = 该位不亮） */
    seg_bus_write(0x00u);
    dig_bus_write(0xFFu);
    le_pulse(LE_SEG_PORT, LE_SEG_PIN);
    le_pulse(LE_DIG_PORT, LE_DIG_PIN);
}

void Display_Clear(void)
{
    uint8_t i;
    for (i = 0; i < SCAN_DIGITS; i++)
    {
        s_code[i] = SEG_BLANK;
        s_dp[i]   = 0u;
    }
}

void Display_SetSeg(uint8_t pos, uint8_t code, uint8_t dp)
{
    if (pos < SCAN_DIGITS)
    {
        s_code[pos] = code;
        s_dp[pos]   = (uint8_t)(dp ? SEG_DP : 0u);
    }
}

void Display_SetNum(uint8_t pos, uint8_t num, uint8_t dp)
{
    if (pos < SCAN_DIGITS)
    {
        s_code[pos] = (num < 10u) ? SEG_DIGIT[num] : SEG_BLANK;
        s_dp[pos]   = (uint8_t)(dp ? SEG_DP : 0u);
    }
}

void Display_SetBlank(uint8_t pos)
{
    if (pos < SCAN_DIGITS)
    {
        s_code[pos] = SEG_BLANK;
        s_dp[pos]   = 0u;
    }
}

/* --------------------------------------------------------------------------
 * 1 ms 扫描中断服务内容
 * -------------------------------------------------------------------------- */
void Display_Tick1ms(void)
{
    uint8_t i = s_scan;
    uint8_t mask;

    /* ① 消隐：先把段码清 0 并锁存，防止上一位的残余段码在本位闪现（重影） */
    seg_bus_write(0x00u);
    le_pulse(LE_SEG_PORT, LE_SEG_PIN);

    /* ② 送位码：bit i 对应第 i 位，低电平点亮该位 */
    mask = (uint8_t)~(1u << i);
#if DIGIT_ACTIVE_LOW
    dig_bus_write(mask);
#else
    dig_bus_write((uint8_t)(~mask));
#endif
    le_pulse(LE_DIG_PORT, LE_DIG_PIN);

    /* ③ 送段码：点亮当前位的笔画 */
    seg_bus_write((uint8_t)(s_code[i] | s_dp[i]));
    le_pulse(LE_SEG_PORT, LE_SEG_PIN);

    /* ④ 指针后移，8 位循环 */
    s_scan = (uint8_t)((i + 1u) & (SCAN_DIGITS - 1u));
}
