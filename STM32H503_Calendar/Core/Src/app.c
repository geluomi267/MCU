/**
  ******************************************************************************
  * @file    app.c
  * @brief   应用层：页面状态机 + 按键处理 + 显示刷新 + 闹钟逻辑
  *
  *  页面：
  *    PAGE_DATE  年月日  YY.MM.DD
  *    PAGE_TIME  时分秒  HH.MM.SS
  *    PAGE_ALARM 闹钟    HH.MM   + 开/关指示
  *    PAGE_WEEK  星期    dAy + 星期序号（拓展）
  *
  *  按键：
  *    K1 短按：切换页面（编辑中则先退出编辑）
  *    K2 短按：进入编辑 / 切换设置项（年→月→日、时→分→秒、时→分）
  *    K3 短按/连发：参数 +1；非编辑且闹钟页：切换闹钟开关
  *    K4 短按/连发：参数 -1；长按：退出编辑
  *    闹钟响铃时：任意键关闭
  ******************************************************************************
  */
#include "board.h"
#include "app.h"
#include "app_calendar.h"
#include "app_display.h"
#include "app_key.h"
#include "seg_font.h"

/* --------------------------------------------------------------------------
 * 页面定义
 * -------------------------------------------------------------------------- */
typedef enum
{
    PAGE_DATE = 0,
    PAGE_TIME,
    PAGE_ALARM,
    PAGE_WEEK,
    PAGE_COUNT
} page_t;

/* 应用状态 */
static page_t   s_page;
static uint8_t  s_edit;         /* 1 = 编辑模式（状态灯常亮） */
static uint8_t  s_field;        /* 当前编辑项               */
static uint32_t s_last_active;  /* 最近一次按键时刻         */

/* 闹钟 */
static uint8_t  s_alarm_en;
static uint8_t  s_alarm_h;
static uint8_t  s_alarm_m;
static volatile uint8_t  s_ringing;
static uint16_t s_ring_sec;

/* 时基 */
static volatile uint32_t s_ms;          /* 上电后毫秒数        */
static volatile uint32_t s_sec_ticks;   /* 上电后整秒数        */
static uint16_t s_ms_in_sec;
static uint32_t s_seen_sec;
static uint32_t s_last_tick;

/* --------------------------------------------------------------------------
 * 内部函数声明
 * -------------------------------------------------------------------------- */
static void app_on_second(void);
static void app_update_leds(uint32_t now);
static void app_render(void);
static void app_adjust(int8_t dir);
static uint8_t app_field_count(void);

/* ==========================================================================
 * 初始化
 * ========================================================================== */
void App_Init(void)
{
    Cal_Init(DEFAULT_YEAR, DEFAULT_MONTH, DEFAULT_DAY,
             DEFAULT_HOUR, DEFAULT_MIN, DEFAULT_SEC);

    Display_Init();
    Key_Init();

    HAL_GPIO_WritePin(LED_STATUS_PORT, LED_STATUS_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_ALARM_PORT,  LED_ALARM_PIN,  GPIO_PIN_RESET);

    s_page        = PAGE_DATE;
    s_edit        = 0u;
    s_field       = 0u;
    s_last_active = 0u;

    s_alarm_en = 1u;
    s_alarm_h  = DEFAULT_ALARM_HOUR;
    s_alarm_m  = DEFAULT_ALARM_MIN;

    s_ringing  = 0u;
    s_ring_sec = 0u;

    s_ms         = 0u;
    s_sec_ticks  = 0u;
    s_ms_in_sec  = 0u;
    s_seen_sec   = 0u;
    s_last_tick  = 0u;
}

/* ==========================================================================
 * 1 ms 中断：显示扫描 + 软件计时
 * ========================================================================== */
void App_Tick1ms(void)
{
    s_ms++;
    Display_Tick1ms();

    s_ms_in_sec++;
    if (s_ms_in_sec >= 1000u)
    {
        s_ms_in_sec = 0u;
        Cal_TickSecond();
        s_sec_ticks++;
    }
}

/* ==========================================================================
 * 主循环
 * ========================================================================== */
void App_Loop(void)
{
    uint32_t now = s_ms;

    /* 10 ms 节拍：按键扫描 + 界面刷新 */
    if ((uint32_t)(now - s_last_tick) >= KEY_SCAN_MS)
    {
        s_last_tick = now;
        Key_Scan10ms();
        app_render();
    }

    /* 新的一秒：闹钟触发 / 超时关闭 */
    if (s_seen_sec != s_sec_ticks)
    {
        s_seen_sec = s_sec_ticks;
        app_on_second();
    }

    /* 编辑状态无操作超时自动退出（拓展功能 2） */
    if (s_edit && ((uint32_t)(now - s_last_active) >= UI_IDLE_EXIT_MS))
    {
        s_edit  = 0u;
        s_field = 0u;
    }

    app_update_leds(now);
}

/* --------------------------------------------------------------------------
 * 秒事件
 * -------------------------------------------------------------------------- */
static void app_on_second(void)
{
    dt_t t;

    Cal_Get(&t);

    if (s_ringing)
    {
        s_ring_sec++;
        if (s_ring_sec >= ALARM_RING_TIMEOUT_S)     /* 拓展功能 3：超时自动关闭 */
        {
            s_ringing  = 0u;
            s_ring_sec = 0u;
        }
    }
    else if (s_alarm_en && (t.sec == 0u) &&
             (t.hour == s_alarm_h) && (t.min == s_alarm_m))
    {
        s_ringing  = 1u;                            /* 整分触发 */
        s_ring_sec = 0u;
    }
}

/* --------------------------------------------------------------------------
 * LED 指示
 *   状态灯 PB10：编辑模式常亮，其余熄灭
 *   闹钟灯 PB15：响铃期间 500 ms 翻转，其余熄灭
 * -------------------------------------------------------------------------- */
static void app_update_leds(uint32_t now)
{
    HAL_GPIO_WritePin(LED_STATUS_PORT, LED_STATUS_PIN,
                      s_edit ? GPIO_PIN_SET : GPIO_PIN_RESET);

    if (s_ringing)
    {
        uint8_t on = (uint8_t)(((now / ALARM_BLINK_MS) & 1u) == 0u);
        HAL_GPIO_WritePin(LED_ALARM_PORT, LED_ALARM_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
    else
    {
        HAL_GPIO_WritePin(LED_ALARM_PORT, LED_ALARM_PIN, GPIO_PIN_RESET);
    }
}

/* --------------------------------------------------------------------------
 * 显示刷新（10 ms 一次）
 * -------------------------------------------------------------------------- */
static void app_render(void)
{
    dt_t    t;
    uint8_t hide;           /* 编辑时被编辑项闪烁隐藏 */
    uint8_t yy;
    uint8_t w;

    Cal_Get(&t);

    hide = (uint8_t)(s_edit && (((s_ms / 250u) & 1u) == 0u));

    Display_Clear();

    switch (s_page)
    {
    case PAGE_DATE:
        yy = (uint8_t)(t.year % 100u);
        if (!(hide && (s_field == 0u)))
        {
            Display_SetNum(0, (uint8_t)(yy / 10u), 0u);
            Display_SetNum(1, (uint8_t)(yy % 10u), 1u);     /* 25. */
        }
        if (!(hide && (s_field == 1u)))
        {
            Display_SetNum(2, (uint8_t)(t.month / 10u), 0u);
            Display_SetNum(3, (uint8_t)(t.month % 10u), 1u);/* 01. */
        }
        if (!(hide && (s_field == 2u)))
        {
            Display_SetNum(4, (uint8_t)(t.day / 10u), 0u);
            Display_SetNum(5, (uint8_t)(t.day % 10u), 0u);
        }
        break;

    case PAGE_TIME:
        if (!(hide && (s_field == 0u)))
        {
            Display_SetNum(0, (uint8_t)(t.hour / 10u), 0u);
            Display_SetNum(1, (uint8_t)(t.hour % 10u), 1u); /* 08. */
        }
        if (!(hide && (s_field == 1u)))
        {
            Display_SetNum(2, (uint8_t)(t.min / 10u), 0u);
            Display_SetNum(3, (uint8_t)(t.min % 10u), 1u);  /* 30. */
        }
        if (!(hide && (s_field == 2u)))
        {
            Display_SetNum(4, (uint8_t)(t.sec / 10u), 0u);
            Display_SetNum(5, (uint8_t)(t.sec % 10u), 0u);  /* 00  */
        }
        break;

    case PAGE_ALARM:
        if (!(hide && (s_field == 0u)))
        {
            Display_SetNum(0, (uint8_t)(s_alarm_h / 10u), 0u);
            Display_SetNum(1, (uint8_t)(s_alarm_h % 10u), 1u);
        }
        if (!(hide && (s_field == 1u)))
        {
            Display_SetNum(2, (uint8_t)(s_alarm_m / 10u), 0u);
            Display_SetNum(3, (uint8_t)(s_alarm_m % 10u), 0u);
        }
        /* 第 6~8 位显示 on / oFF，表示闹钟是否开启（拓展功能 4） */
        Display_SetSeg(5, SEG_O, 0u);
        Display_SetSeg(6, (uint8_t)(s_alarm_en ? SEG_N : SEG_F), 0u);
        if (!s_alarm_en)
        {
            Display_SetSeg(7, SEG_F, 0u);
        }
        break;

    case PAGE_WEEK:
        Display_SetSeg(0, SEG_D, 0u);       /* d */
        Display_SetSeg(1, SEG_A, 0u);       /* A */
        Display_SetSeg(2, SEG_Y, 0u);       /* y */
        w = (uint8_t)((t.weekday == 0u) ? 7u : t.weekday);   /* 周日显示 7 */
        Display_SetNum(7, w, 0u);
        break;

    default:
        break;
    }
}

/* --------------------------------------------------------------------------
 * 设置项数量
 * -------------------------------------------------------------------------- */
static uint8_t app_field_count(void)
{
    switch (s_page)
    {
    case PAGE_DATE:  return 3u;
    case PAGE_TIME:  return 3u;
    case PAGE_ALARM: return 2u;
    default:         return 0u;
    }
}

/* --------------------------------------------------------------------------
 * 参数加减
 * -------------------------------------------------------------------------- */
static void app_adjust(int8_t dir)
{
    dt_t    t;
    uint8_t dim;

    Cal_Get(&t);

    switch (s_page)
    {
    case PAGE_DATE:
        if (s_field == 0u)                      /* 年 */
        {
            int y = (int)t.year + dir;
            if (y < 2000) { y = 2099; }
            if (y > 2099) { y = 2000; }
            t.year = (uint16_t)y;
        }
        else if (s_field == 1u)                 /* 月 */
        {
            int m = (int)t.month + dir;
            if (m < 1)  { m = 12; }
            if (m > 12) { m = 1;  }
            t.month = (uint8_t)m;
        }
        else                                    /* 日 */
        {
            int d = (int)t.day + dir;
            dim = Cal_DaysInMonth(t.year, t.month);
            if (d < 1)   { d = (int)dim; }
            if (d > (int)dim) { d = 1;   }
            t.day = (uint8_t)d;
        }
        /* 改年/月后日期可能越界（如 1 月 31 日 → 2 月） */
        dim = Cal_DaysInMonth(t.year, t.month);
        if (t.day > dim)
        {
            t.day = dim;
        }
        Cal_Set(&t);
        break;

    case PAGE_TIME:
        if (s_field == 0u)                      /* 时 */
        {
            int h = (int)t.hour + dir;
            if (h < 0)  { h = 23; }
            if (h > 23) { h = 0;  }
            t.hour = (uint8_t)h;
        }
        else if (s_field == 1u)                 /* 分 */
        {
            int m = (int)t.min + dir;
            if (m < 0)  { m = 59; }
            if (m > 59) { m = 0;  }
            t.min = (uint8_t)m;
        }
        else                                    /* 秒 */
        {
            int s = (int)t.sec + dir;
            if (s < 0)  { s = 59; }
            if (s > 59) { s = 0;  }
            t.sec = (uint8_t)s;
        }
        Cal_Set(&t);
        break;

    case PAGE_ALARM:
        if (s_field == 0u)                      /* 闹钟时 */
        {
            int h = (int)s_alarm_h + dir;
            if (h < 0)  { h = 23; }
            if (h > 23) { h = 0;  }
            s_alarm_h = (uint8_t)h;
        }
        else                                    /* 闹钟分 */
        {
            int m = (int)s_alarm_m + dir;
            if (m < 0)  { m = 59; }
            if (m > 59) { m = 0;  }
            s_alarm_m = (uint8_t)m;
        }
        break;

    default:
        break;
    }
}

/* ==========================================================================
 * 按键事件回调（由 app_key.c 调用）
 * ========================================================================== */
void App_KeyEvent(uint8_t id, uint8_t ev)
{
    s_last_active = s_ms;

    /* 闹钟响铃：任意键关闭 */
    if (s_ringing)
    {
        s_ringing  = 0u;
        s_ring_sec = 0u;
        return;
    }

    switch (id)
    {
    case KEY_ID_1:                              /* K1：切页 / 退出编辑 */
        if (ev == KEY_EV_SHORT)
        {
            s_edit  = 0u;
            s_field = 0u;
            s_page  = (page_t)((s_page + 1) % PAGE_COUNT);
        }
        break;

    case KEY_ID_2:                              /* K2：进入编辑 / 换项 */
        if (ev == KEY_EV_SHORT)
        {
            if (!s_edit)
            {
                if (app_field_count() > 0u)
                {
                    s_edit  = 1u;
                    s_field = 0u;
                }
            }
            else
            {
                s_field++;
                if (s_field >= app_field_count())
                {
                    s_field = 0u;
                }
            }
        }
        break;

    case KEY_ID_3:                              /* K3：+1 / 闹钟开关 */
        if (ev == KEY_EV_SHORT)
        {
            if (s_edit)
            {
                app_adjust(+1);
            }
            else if (s_page == PAGE_ALARM)
            {
                s_alarm_en = (uint8_t)!s_alarm_en;
            }
        }
        else if ((ev == KEY_EV_REPEAT) && s_edit)
        {
            app_adjust(+1);
        }
        break;

    case KEY_ID_4:                              /* K4：-1 / 长按退出 */
        if (ev == KEY_EV_SHORT)
        {
            if (s_edit)
            {
                app_adjust(-1);
            }
        }
        else if (ev == KEY_EV_LONG)
        {
            s_edit  = 0u;
            s_field = 0u;
        }
        break;

    default:
        break;
    }
}
