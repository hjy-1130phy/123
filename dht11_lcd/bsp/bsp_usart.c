#include "bsp_usart.h"

/* 接收中断里存下命令字节，主循环读取处理 */
volatile uint8_t g_usartCmd = 0;

void USART_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(DEBUG_USART_GPIO_CLK | DEBUG_USART_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* PA9 -> TX 复用推挽 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    /* PA10 -> RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = DEBUG_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USARTx, &USART_InitStructure);

    USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(DEBUG_USARTx, ENABLE);
}

void USART_SendByte(uint8_t ch)
{
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(DEBUG_USARTx, ch);
}

void USART_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART_SendByte((uint8_t)*str++);
    }
}

/* 收到一个字节就存到 g_usartCmd，主循环根据命令控制 LED / 蜂鸣器 */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
    {
        g_usartCmd = (uint8_t)USART_ReceiveData(DEBUG_USARTx);
        USART_SendByte(g_usartCmd);   /* 原样回显，方便在串口助手里确认 */
    }
}
