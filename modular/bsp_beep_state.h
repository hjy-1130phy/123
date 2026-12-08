#ifndef __BSP_BEEP_STATE_H
#define __BSP_BEEP_STATE_H

#include "stm32f10x.h"

/* 响 / 不响 的持续时间，单位 ms，可按需修改 */
#define BEEP_ON_TIME_MS         500u
#define BEEP_OFF_TIME_MS        500u

/* 蜂鸣器状态机的两个状态 */
typedef enum
{
    BEEP_STATE_OFF = 0,         /* 不响 */
    BEEP_STATE_ON               /* 响 */
} BeepState_t;

void BEEP_StateMachine_Init(void);
void BEEP_StateMachine_Run(void);

#endif /* __BSP_BEEP_STATE_H */
