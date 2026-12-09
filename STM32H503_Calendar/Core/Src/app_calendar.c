/**
  ******************************************************************************
  * @file    app_calendar.c
  * @brief   软件日历算法实现
  *
  *  进位链：秒 → 分 → 时 → 日 → 月 → 年
  *    秒满 60 进 1 分；分满 60 进 1 时；时满 24 进 1 日；
  *    日超过当月天数进 1 月；月满 12 进 1 年。
  *
  *  闰年规则（格里高利历）：
  *    能被 4 整除且不能被 100 整除，或能被 400 整除。
  *    即 2000 年是闰年，2100 年不是闰年。
  *
  *  星期计算（Sakamoto 算法，返回 0=周日）：
  *    w = (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7
  *    其中 m<3 时先把年份减 1，t[] 为月份修正表。
  ******************************************************************************
  */
#include "board.h"
#include "app_calendar.h"

/* 平年每月天数 */
static const uint8_t DAYS_TABLE[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

/* Sakamoto 月份修正表 */
static const uint8_t WEEK_TABLE[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};

/* 当前时间：仅中断写、主循环读 */
static dt_t s_now;

/* -------------------------------------------------------------------------- */
uint8_t Cal_IsLeap(uint16_t year)
{
    return (uint8_t)(((year % 4u) == 0u && (year % 100u) != 0u) || ((year % 400u) == 0u));
}

uint8_t Cal_DaysInMonth(uint16_t year, uint8_t month)
{
    if (month < 1u || month > 12u)
    {
        return 31u;
    }
    if (month == 2u && Cal_IsLeap(year))
    {
        return 29u;
    }
    return DAYS_TABLE[month - 1u];
}

uint8_t Cal_Weekday(uint16_t year, uint8_t month, uint8_t day)
{
    uint16_t y = year;
    uint8_t  m = month;

    if (m < 3u)
    {
        y = (uint16_t)(y - 1u);
    }
    return (uint8_t)((y + y / 4u - y / 100u + y / 400u + WEEK_TABLE[m - 1u] + day) % 7u);
}

/* -------------------------------------------------------------------------- */
void Cal_Init(uint16_t year, uint8_t month, uint8_t day,
              uint8_t hour, uint8_t min, uint8_t sec)
{
    s_now.year    = year;
    s_now.month   = month;
    s_now.day     = day;
    s_now.hour    = hour;
    s_now.min     = min;
    s_now.sec     = sec;
    s_now.weekday = Cal_Weekday(year, month, day);
}

void Cal_Get(dt_t *out)
{
    if (out == 0)
    {
        return;
    }
    __disable_irq();
    *out = s_now;
    __enable_irq();
}

void Cal_Set(const dt_t *in)
{
    if (in == 0)
    {
        return;
    }
    __disable_irq();
    s_now.year    = in->year;
    s_now.month   = in->month;
    s_now.day     = in->day;
    s_now.hour    = in->hour;
    s_now.min     = in->min;
    s_now.sec     = in->sec;
    s_now.weekday = Cal_Weekday(in->year, in->month, in->day);
    __enable_irq();
}

/* --------------------------------------------------------------------------
 * 秒进位：每 1000 ms 调用一次
 * -------------------------------------------------------------------------- */
void Cal_TickSecond(void)
{
    s_now.sec++;
    if (s_now.sec < 60u)
    {
        return;
    }
    s_now.sec = 0u;

    s_now.min++;
    if (s_now.min < 60u)
    {
        return;
    }
    s_now.min = 0u;

    s_now.hour++;
    if (s_now.hour < 24u)
    {
        return;
    }
    s_now.hour = 0u;

    /* 跨日：重新计算星期，再处理月末 */
    s_now.day++;
    s_now.weekday = (uint8_t)((s_now.weekday + 1u) % 7u);

    if (s_now.day > Cal_DaysInMonth(s_now.year, s_now.month))
    {
        s_now.day = 1u;
        s_now.month++;
        if (s_now.month > 12u)
        {
            s_now.month = 1u;
            s_now.year++;
            if (s_now.year > 2099u)
            {
                s_now.year = 2000u;     /* 百年回卷，防止显示溢出 */
            }
        }
    }
}
