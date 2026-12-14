#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * 野火指南者 USB 转串口：USART1
 *   PA9  = USART1_TX -> CH340G -> 电脑
 *   PA10 = USART1_RX <- CH340G <- 电脑
 * 波特率 115200，8 数据位 / 1 停止位 / 无校验。
 */
#define DEBUG_USARTx              USART1
#define DEBUG_USART_CLK           RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_CLK      RCC_APB2Periph_GPIOA
#define DEBUG_USART_TX_PIN        GPIO_Pin_9
#define DEBUG_USART_RX_PIN        GPIO_Pin_10
#define DEBUG_USART_GPIO_PORT     GPIOA
#define DEBUG_USART_BAUDRATE      115200
#define DEBUG_USART_IRQn          USART1_IRQn

void USART_Config(void);
void USART_SendByte(uint8_t ch);
void USART_SendString(const char *str);

#endif /* __BSP_USART_H */
