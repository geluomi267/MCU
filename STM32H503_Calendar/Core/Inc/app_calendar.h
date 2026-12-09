/**
  ******************************************************************************
  * @file    app_calendar.h
  * @brief   纯软件万年历：闰年判断、大小月、逐级进位、星期计算
  ******************************************************************************
  */
#ifndef __APP_CALENDAR_H
#define __APP_CALENDAR_H

#include <stdint.h>

typedef struct
{
    uint16_t year;      /* 2000 ~ 2099 */
    uint8_t  month;     /* 1 ~ 12     */
    uint8_t  day;       /* 1 ~ 31     */
    uint8_t  hour;      /* 0 ~ 23     */
    uint8_t  min;       /* 0 ~ 59     */
    uint8_t  sec;       /* 0 ~ 59     */
    uint8_t  weekday;   /* 0=周日 1=周一 ... 6=周六 */
} dt_t;

void    Cal_Init(uint16_t year, uint8_t month, uint8_t day,
                 uint8_t hour, uint8_t min, uint8_t sec);

/* 读/写当前时间（内部关中断保护，可在主循环中安全调用） */
void    Cal_Get(dt_t *out);
void    Cal_Set(const dt_t *in);

/* 秒进位：由 1 ms 中断累计满 1000 次后调用 */
void    Cal_TickSecond(void);

uint8_t Cal_IsLeap(uint16_t year);
uint8_t Cal_DaysInMonth(uint16_t year, uint8_t month);
uint8_t Cal_Weekday(uint16_t year, uint8_t month, uint8_t day);

#endif /* __APP_CALENDAR_H */
