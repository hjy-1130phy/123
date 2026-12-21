#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* RGB 三色 LED：共阳，低电平点亮
 *   红 = PB5, 绿 = PB0, 蓝 = PB1
 */
#define LED_RED_PORT    GPIOB
#define LED_RED_PIN     GPIO_Pin_5
#define LED_GREEN_PORT  GPIOB
#define LED_GREEN_PIN   GPIO_Pin_0
#define LED_BLUE_PORT   GPIOB
#define LED_BLUE_PIN    GPIO_Pin_1

#define LED_RED_ON()    GPIO_ResetBits(LED_RED_PORT,  LED_RED_PIN)
#define LED_RED_OFF()   GPIO_SetBits(LED_RED_PORT,    LED_RED_PIN)
#define LED_GREEN_ON()  GPIO_ResetBits(LED_GREEN_PORT,LED_GREEN_PIN)
#define LED_GREEN_OFF() GPIO_SetBits(LED_GREEN_PORT,  LED_GREEN_PIN)
#define LED_BLUE_ON()   GPIO_ResetBits(LED_BLUE_PORT, LED_BLUE_PIN)
#define LED_BLUE_OFF()  GPIO_SetBits(LED_BLUE_PORT,   LED_BLUE_PIN)

/* 颜色状态：0=全灭 1=绿(正常) 2=红(温度超限) 3=蓝(湿度超限) 4=红蓝闪(危险) */
typedef enum {
    LED_STATUS_OFF = 0,
    LED_STATUS_NORMAL,
    LED_STATUS_TEMP_ALARM,
    LED_STATUS_HUMI_ALARM,
    LED_STATUS_DANGER
} LED_Status_TypeDef;

void LED_GPIO_Config(void);
void LED_SetColor(uint8_t r, uint8_t g, uint8_t b);  /* 1=亮 0=灭 */
void LED_SetStatus(LED_Status_TypeDef status);

#endif /* __BSP_LED_H */
