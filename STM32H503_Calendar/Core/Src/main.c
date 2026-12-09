/**
  ******************************************************************************
  * @file    main.c
  * @brief   基于 STM32H503CBT6 的双 74HC573 八位数码管万年历（含闹钟）
  *
  *  功能：
  *    1) TIM6 产生 1 ms 中断，软件累计计时，秒→分→时→日→月→年自动进位
  *    2) 闰年、大小月、二月自适应，星期用 Sakamoto 公式计算
  *    3) 四页面：年月日 / 时分秒 / 闹钟 / 星期
  *    4) 按键 K1~K4 完成切页、进入编辑、加减、退出；长按连发
  *    5) 状态灯 PB10 编辑时常亮；闹钟灯 PB15 触发时 500 ms 闪烁
  *
  *  时钟：HSI 64 MHz（无需外部晶振，TIM6 预分频按实际 PCLK1 自动计算）
  *  若工程里已有自己的 SystemClock_Config，可删除本文件的同名函数。
  ******************************************************************************
  */
#include "board.h"
#include "app.h"

TIM_HandleTypeDef htim6;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM6_Init(void);
void Error_Handler(void);

/* ==========================================================================
 * main
 * ========================================================================== */
int main(void)
{
    HAL_Init();                 /* 复位所有外设、初始化 Flash 接口和 SysTick */
    SystemClock_Config();       /* HSI 64 MHz                              */
    MX_GPIO_Init();             /* 段选 PA1~PA7/PB2、位选 PA8~PA12/PB12~PB14、按键、LED */
    MX_TIM6_Init();             /* 1 kHz 更新中断                          */

    App_Init();                 /* 日历、显示缓冲、按键、闹钟初始化         */

    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK)
    {
        Error_Handler();
    }

    while (1)
    {
        App_Loop();             /* 非阻塞主循环：按键、闹钟、LED、刷新     */
    }
}

/* ==========================================================================
 * 系统时钟：HSI 64 MHz
 * 复位后默认即为 HSI 64 MHz，这里显式配置一遍，保证与 TIM6 预分频一致。
 * ========================================================================== */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState        = RCC_PLL_NONE;

    /* 即使下面两步失败，芯片仍运行在复位默认的 HSI 64 MHz，
       而 TIM6 的预分频是按实际 PCLK1 自动计算的，所以不会死机 */
    (void)HAL_RCC_OscConfig(&osc);

    clk.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                         RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2 |
                         RCC_CLOCKTYPE_PCLK3;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_HSI;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    clk.APB3CLKDivider = RCC_HCLK_DIV1;

    (void)HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_3);
}

/* ==========================================================================
 * GPIO
 *   PA1~PA7 / PB2   段选总线（推挽输出；PA0 让给模块 WKUP 按键，D0 改到 PB2）
 *   PA8~PA12 / PB13 / PB14 / PB12   位选总线（推挽输出，逐根配置）
 *   PA13/PA14/PA15 为 SWDIO/SWCLK/JTDI，不配置、不占用，下载调试随便用
 *   PB5~PB8   按键输入（内部上拉；PB9=VCAP1 不能用，K4 改到 PB5）
 *   PB10/PB15 LED 输出
 *
 *   位选引脚顺序不写死在这里，统一由 board.h 的 DIG_LINES 表决定，
 *   这里直接照着表配置，改板只改表，避免两处不一致。
 * ========================================================================== */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef g = {0};
    uint8_t i;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* 段选总线：D1~D7 = PA1 ~ PA7 */
    g.Pin   = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
              GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOA, &g);

    /* 段选 D0 = PB2（PB2 上有 10K 下拉，推挽输出不受影响） */
    g.Pin   = SEG_D0_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(SEG_D0_PORT, &g);

    /* PA0 已不参与段选。模块上 PA0 仍接着 WKUP 按键（按下直通 3V3），
       这里配成下拉输入：按键只把引脚拉高，不会和输出打架 */
    g.Pin   = GPIO_PIN_0;
    g.Mode  = GPIO_MODE_INPUT;
    g.Pull  = GPIO_PULLDOWN;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &g);

    /* 位选总线：按 DIG_LINES 表逐根配置
       （D0~D4 = PA8~PA12，D5 = PB13，D6 = PB14，D7 = PB12） */
    for (i = 0u; i < SCAN_DIGITS; i++)
    {
        g.Pin   = DIG_LINES[i].pin;
        g.Mode  = GPIO_MODE_OUTPUT_PP;
        g.Pull  = GPIO_NOPULL;
        g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        HAL_GPIO_Init(DIG_LINES[i].port, &g);
    }

    /* 按键：PB5~PB8，上拉输入 */
    g.Pin  = KEY1_PIN | KEY2_PIN | KEY3_PIN | KEY4_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &g);

    /* LED：PB10、PB15 */
    g.Pin   = LED_STATUS_PIN | LED_ALARM_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &g);

    /* 上电全部熄灭：段码清 0，位码全 1（共阴，位选高电平 = 不点亮） */
    HAL_GPIO_WritePin(SEG_BUS_PORT, SEG_BUS_MASK, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_D0_PORT, SEG_D0_PIN, GPIO_PIN_RESET);
    for (i = 0u; i < SCAN_DIGITS; i++)
    {
        HAL_GPIO_WritePin(DIG_LINES[i].port, DIG_LINES[i].pin, GPIO_PIN_SET);
    }
    HAL_GPIO_WritePin(GPIOB, LED_STATUS_PIN | LED_ALARM_PIN, GPIO_PIN_RESET);
}

/* ==========================================================================
 * TIM6：1 kHz 更新中断
 *   预分频按实际定时器时钟自动计算，兼容 HSI 64 MHz / PLL 250 MHz 等配置
 * ========================================================================== */
static void MX_TIM6_Init(void)
{
    uint32_t hclk    = HAL_RCC_GetHCLKFreq();
    uint32_t pclk1   = HAL_RCC_GetPCLK1Freq();
    uint32_t tim_clk = (pclk1 == hclk) ? pclk1 : (pclk1 * 2u);

    htim6.Instance               = TIM6;
    htim6.Init.Prescaler         = (tim_clk / 1000000u) - 1u;   /* 计数时钟 1 MHz */
    htim6.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim6.Init.Period            = (1000000u / TICK_HZ) - 1u;   /* 1000 - 1 → 1 kHz */
    htim6.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
    {
        Error_Handler();
    }
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        __HAL_RCC_TIM6_CLK_ENABLE();
        HAL_NVIC_SetPriority(TIM6_IRQn, 2, 0);
        HAL_NVIC_EnableIRQ(TIM6_IRQn);
    }
}

void TIM6_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim6);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        App_Tick1ms();
    }
}

/* ==========================================================================
 * 错误处理
 * ========================================================================== */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
