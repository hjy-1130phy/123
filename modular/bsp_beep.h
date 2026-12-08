#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 野火「指南者」原理图第 3 页：蜂鸣器由 PA8 经 R27(1K) 驱动 Q4(S8050)，
 * Q4 发射极接地、蜂鸣器另一端接 3V3，因此 PA8 输出高电平蜂鸣器响、低电平不响。 */
#define BEEP_GPIO_PORT          GPIOA
#define BEEP_GPIO_CLK           RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN           GPIO_Pin_8

#define BEEP_ON()               GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()              GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_GPIO_Config(void);

#endif /* __BSP_BEEP_H */
