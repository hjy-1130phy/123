#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 蜂鸣器：PA8 经三极管驱动，高电平响 */
#define BEEP_GPIO_PORT          GPIOA
#define BEEP_GPIO_CLK           RCC_APB2Periph_GPIOA
#define BEEP_PIN                GPIO_Pin_8

#define BEEP_ON()               GPIO_SetBits(BEEP_GPIO_PORT, BEEP_PIN)
#define BEEP_OFF()              GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_PIN)

void BEEP_GPIO_Config(void);
void BEEP_Toggle(void);          /* 响/停 状态翻转 */

#endif /* __BSP_BEEP_H */
