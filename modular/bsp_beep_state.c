#include "bsp_beep_state.h"
#include "bsp_beep.h"
#include "bsp_delay.h"

/* 当前状态：静态变量，只在状态机模块内部维护 */
static BeepState_t s_beepState = BEEP_STATE_OFF;

/*
 * 函数名：BEEP_StateMachine_Init
 * 描述  ：状态机复位到「不响」状态并关闭蜂鸣器
 */
void BEEP_StateMachine_Init(void)
{
    s_beepState = BEEP_STATE_OFF;
    BEEP_OFF();
}

/*
 * 函数名：BEEP_StateMachine_Run
 * 描述  ：在主循环中反复调用，每调用一次完成一个状态动作：
 *         不响状态 -> 保持关闭并延时 -> 切到响状态
 *         响  状态 -> 打开蜂鸣器并延时 -> 切到不响状态
 */
void BEEP_StateMachine_Run(void)
{
    switch (s_beepState)
    {
        case BEEP_STATE_OFF:
            BEEP_OFF();
            Delay_ms(BEEP_OFF_TIME_MS);
            s_beepState = BEEP_STATE_ON;
            break;

        case BEEP_STATE_ON:
            BEEP_ON();
            Delay_ms(BEEP_ON_TIME_MS);
            s_beepState = BEEP_STATE_OFF;
            break;

        default:
            /* 状态异常时回到安全状态：关闭蜂鸣器 */
            s_beepState = BEEP_STATE_OFF;
            BEEP_OFF();
            break;
    }
}
