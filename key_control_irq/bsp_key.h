#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 野火指南者：KEY1=PA0，KEY2=PC13，按下为高电平 */
#define KEY1_GPIO_PORT          GPIOA
#define KEY1_GPIO_CLK           RCC_APB2Periph_GPIOA
#define KEY1_PIN                GPIO_Pin_0

#define KEY2_GPIO_PORT          GPIOC
#define KEY2_GPIO_CLK           RCC_APB2Periph_GPIOC
#define KEY2_PIN                GPIO_Pin_13

#define KEY_PRESSED             1
#define KEY_RELEASED            0

/* 读单个按键电平 */
#define KEY1_READ()             GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_PIN)
#define KEY2_READ()             GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_PIN)

void KEY_GPIO_Config(void);
uint8_t KEY1_Scan(void);         /* 返回 1=按下一次 */
uint8_t KEY2_Scan(void);

#endif /* __BSP_KEY_H */
