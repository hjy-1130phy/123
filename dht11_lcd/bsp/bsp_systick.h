#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

void SysTick_Init(void);
void Delay_ms(uint32_t ms);
uint32_t GetTick_ms(void);

#endif /* __BSP_SYSTICK_H */
