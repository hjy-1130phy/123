#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* RGB 灯共阳、低电平点亮；红灯 = PB5 */
#define LED_RED_PORT   GPIOB
#define LED_RED_PIN    GPIO_Pin_5
#define LED_RED_ON()   GPIO_ResetBits(LED_RED_PORT, LED_RED_PIN)
#define LED_RED_OFF()  GPIO_SetBits(LED_RED_PORT, LED_RED_PIN)

void LED_GPIO_Config(void);

#endif /* __BSP_LED_H */
