#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/* 纯软件延时：不使用 SysTick，也不使用任何定时器，只靠空循环消耗指令 */
void Delay_ms(uint32_t ms);

#endif /* __BSP_DELAY_H */
