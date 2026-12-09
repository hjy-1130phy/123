#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* RGB 三色灯：共阳接 3V3，低电平点亮 */
#define LED_GPIO_PORT           GPIOB
#define LED_GPIO_CLK            RCC_APB2Periph_GPIOB
#define LED_R_PIN               GPIO_Pin_5   /* 红 */
#define LED_G_PIN               GPIO_Pin_0   /* 绿 */
#define LED_B_PIN               GPIO_Pin_1   /* 蓝 */
#define LED_ALL_PINS            (LED_R_PIN | LED_G_PIN | LED_B_PIN)

/* 颜色位：1=点亮该颜色（底层会转成低电平输出） */
#define LED_COLOR_RED           0x01u
#define LED_COLOR_GREEN         0x02u
#define LED_COLOR_BLUE          0x04u
#define LED_COLOR_YELLOW        (LED_COLOR_RED | LED_COLOR_GREEN)
#define LED_COLOR_MAGENTA       (LED_COLOR_RED | LED_COLOR_BLUE)
#define LED_COLOR_CYAN          (LED_COLOR_GREEN | LED_COLOR_BLUE)
#define LED_COLOR_WHITE         (LED_COLOR_RED | LED_COLOR_GREEN | LED_COLOR_BLUE)
#define LED_COLOR_OFF           0x00u

void LED_GPIO_Config(void);
void LED_SetColor(uint8_t color);

#endif /* __BSP_LED_H */
