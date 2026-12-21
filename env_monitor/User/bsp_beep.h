#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 蜂鸣器 PA8，高电平响 */
#define BEEP_PORT   GPIOA
#define BEEP_PIN    GPIO_Pin_8
#define BEEP_ON()   GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#define BEEP_OFF()  GPIO_ResetBits(BEEP_PORT, BEEP_PIN)

void BEEP_GPIO_Config(void);

#endif /* __BSP_BEEP_H */
