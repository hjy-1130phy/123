#ifndef __BSP_EXTI_H
#define __BSP_EXTI_H

#include "stm32f10x.h"

/*
 * 外部中断方式按键：按键按下瞬间触发中断，主循环只读取事件标志，
 * 不再像轮询方式那样 while 死等松开，响应更快、两个按键互不阻塞。
 * 野火指南者：KEY1=PA0(EXTI0)，KEY2=PC13(EXTI13)，按下为高电平 -> 上升沿触发。
 */
extern volatile uint8_t g_key1Event;   /* KEY1 按下事件：1=有效，主循环读取后清零 */
extern volatile uint8_t g_key2Event;   /* KEY2 按下事件：1=有效，主循环读取后清零 */

void EXTI_Key_Config(void);

#endif /* __BSP_EXTI_H */
