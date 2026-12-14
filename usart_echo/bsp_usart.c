#include "bsp_usart.h"

/*
 * USART1 初始化：PA9(TX 复用推挽) / PA10(RX 浮空输入)，115200 8N1。
 * 打开接收中断，电脑发来的数据进中断原样回显。
 */
void USART_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 开时钟：GPIOA、USART1 都在 APB2 */
    RCC_APB2PeriphClockCmd(DEBUG_USART_GPIO_CLK | DEBUG_USART_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* 2. PA9 -> USART1_TX，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    /* 3. PA10 -> USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    /* 4. USART1 参数：115200 / 8N1 / 收发全双工 */
    USART_InitStructure.USART_BaudRate            = DEBUG_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USARTx, &USART_InitStructure);

    /* 5. 使能接收中断（RXNE：收到一个字节就进中断） */
    USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);

    /* 6. NVIC 配置 USART1 中断 */
    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 7. 使能 USART1 */
    USART_Cmd(DEBUG_USARTx, ENABLE);
}

/* 发送单字节（查询方式，等发送寄存器空） */
void USART_SendByte(uint8_t ch)
{
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(DEBUG_USARTx, ch);
}

/* 发送字符串，遇 '\0' 结束 */
void USART_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART_SendByte((uint8_t)*str);
        str++;
    }
}

/*
 * USART1 中断服务函数：收到什么就发回什么（原样回显）。
 * 读 DR 会自动清 RXNE 中断标志。
 */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(DEBUG_USARTx);
        USART_SendByte(ch);
    }
}
