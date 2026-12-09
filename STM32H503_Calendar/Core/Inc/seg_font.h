/**
  ******************************************************************************
  * @file    seg_font.h
  * @brief   共阴数码管段码表
  *          段位分配：bit0=a  bit1=b  bit2=c  bit3=d  bit4=e  bit5=f
  *                    bit6=g  bit7=dp
  *          段码高电平点亮，bit0→PB2，bit1~bit7→PA1~PA7。
  ******************************************************************************
  */
#ifndef __SEG_FONT_H
#define __SEG_FONT_H

#include <stdint.h>

#define SEG_0        0x3Fu
#define SEG_1        0x06u
#define SEG_2        0x5Bu
#define SEG_3        0x4Fu
#define SEG_4        0x66u
#define SEG_5        0x6Du
#define SEG_6        0x7Du
#define SEG_7        0x07u
#define SEG_8        0x7Fu
#define SEG_9        0x6Fu

#define SEG_A        0x77u      /* A */
#define SEG_B        0x7Cu      /* b */
#define SEG_C        0x39u      /* C */
#define SEG_D        0x5Eu      /* d */
#define SEG_E        0x79u      /* E */
#define SEG_F        0x71u      /* F */
#define SEG_H        0x76u      /* H */
#define SEG_L        0x38u      /* L */
#define SEG_N        0x54u      /* n */
#define SEG_O        0x5Cu      /* o */
#define SEG_P        0x73u      /* P */
#define SEG_R        0x50u      /* r */
#define SEG_T        0x78u      /* t */
#define SEG_U        0x3Eu      /* U */
#define SEG_Y        0x6Eu      /* y */
#define SEG_MINUS    0x40u      /* - */
#define SEG_BLANK    0x00u
#define SEG_DP       0x80u      /* 小数点，与其它段按位或 */

/* 0~9 查表 */
static const uint8_t SEG_DIGIT[10] =
{
    SEG_0, SEG_1, SEG_2, SEG_3, SEG_4,
    SEG_5, SEG_6, SEG_7, SEG_8, SEG_9
};

#endif /* __SEG_FONT_H */
