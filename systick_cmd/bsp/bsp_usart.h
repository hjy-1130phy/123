#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

#define DEBUG_USARTx             USART1
#define DEBUG_USART_CLK          RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_CLK     RCC_APB2Periph_GPIOA
#define DEBUG_USART_GPIO_PORT    GPIOA
#define DEBUG_USART_TX_PIN       GPIO_Pin_9
#define DEBUG_USART_RX_PIN       GPIO_Pin_10
#define DEBUG_USART_BAUDRATE     115200
#define DEBUG_USART_IRQn         USART1_IRQn

/* 接收中断收到的命令字节（1/2/3/4），0 表示无 */
extern volatile uint8_t g_usartCmd;

void USART_Config(void);
void USART_SendByte(uint8_t ch);
void USART_SendString(const char *str);

#endif /* __BSP_USART_H */
