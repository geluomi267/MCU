/**
  ******************************************************************************
  * @file    app_key.c
  * @brief   独立按键扫描：状态机消抖 + 短按 / 长按 / 连发
  *
  *  时序：每 10 ms 采样一次
  *    ├─ 采样值与上次不同 → 重新计数（抖动期）
  *    ├─ 连续 2 次（20 ms）采样一致 → 认定电平稳定
  *    ├─ 稳定为"按下" → 开始计时；松开时若未判过长按/连发 → 短按
  *    ├─ 按住 ≥ 1200 ms → 长按事件（只发一次）
  *    └─ 按住 ≥ 700 ms 后，每 120 ms 发一次连发事件（用于快速调时）
  ******************************************************************************
  */
#include "board.h"
#include "app_key.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
} key_hw_t;

typedef struct
{
    uint8_t  last_raw;      /* 上一次采样电平（1=按下） */
    uint8_t  stable;        /* 消抖后的稳定状态         */
    uint8_t  cnt;           /* 连续一致计数             */
    uint16_t hold_ms;       /* 按住时长                 */
    uint8_t  long_sent;     /* 长按已上报               */
    uint8_t  rep_sent;      /* 连发已上报               */
    uint16_t rep_ms;        /* 连发计时                 */
} key_fsm_t;

static const key_hw_t KEY_HW[KEY_NUM] =
{
    { KEY1_PORT, KEY1_PIN },
    { KEY2_PORT, KEY2_PIN },
    { KEY3_PORT, KEY3_PIN },
    { KEY4_PORT, KEY4_PIN }
};

static key_fsm_t s_key[KEY_NUM];

/* -------------------------------------------------------------------------- */
void Key_Init(void)
{
    uint8_t i;
    for (i = 0; i < KEY_NUM; i++)
    {
        s_key[i].last_raw  = 0u;
        s_key[i].stable    = 0u;
        s_key[i].cnt       = 0u;
        s_key[i].hold_ms   = 0u;
        s_key[i].long_sent = 0u;
        s_key[i].rep_sent  = 0u;
        s_key[i].rep_ms    = 0u;
    }
}

void Key_Scan10ms(void)
{
    uint8_t i;

    for (i = 0; i < KEY_NUM; i++)
    {
        key_fsm_t *k = &s_key[i];
        uint8_t raw = (HAL_GPIO_ReadPin(KEY_HW[i].port, KEY_HW[i].pin) == GPIO_PIN_RESET) ? 1u : 0u;

        /* ---- 1. 边沿检测 + 消抖计数 ---- */
        if (raw != k->last_raw)
        {
            k->last_raw = raw;
            k->cnt = 0u;
        }
        else if (k->cnt < KEY_DEBOUNCE_CNT)
        {
            k->cnt++;
            if (k->cnt >= KEY_DEBOUNCE_CNT)
            {
                uint8_t prev = k->stable;

                if (raw)                    /* 确认按下 */
                {
                    k->stable    = 1u;
                    k->hold_ms   = 0u;
                    k->long_sent = 0u;
                    k->rep_sent  = 0u;
                    k->rep_ms    = 0u;
                }
                else                        /* 确认释放 */
                {
                    k->stable = 0u;
                    if (prev && !k->long_sent && !k->rep_sent)
                    {
                        App_KeyEvent(i, KEY_EV_SHORT);
                    }
                    k->long_sent = 0u;
                    k->rep_sent  = 0u;
                }
            }
        }

        /* ---- 2. 按住期间：长按 / 连发 ---- */
        if (k->stable)
        {
            k->hold_ms = (uint16_t)(k->hold_ms + KEY_SCAN_MS);

            if (!k->long_sent && k->hold_ms >= KEY_LONG_MS)
            {
                k->long_sent = 1u;
                App_KeyEvent(i, KEY_EV_LONG);
            }

            if (k->hold_ms >= KEY_REPEAT_DELAY_MS)
            {
                k->rep_ms = (uint16_t)(k->rep_ms + KEY_SCAN_MS);
                if (k->rep_ms >= KEY_REPEAT_RATE_MS)
                {
                    k->rep_ms   = 0u;
                    k->rep_sent = 1u;
                    App_KeyEvent(i, KEY_EV_REPEAT);
                }
            }
        }
    }
}
