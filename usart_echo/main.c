/* 野火指南者 USART1 串口实验
 * 波特率 115200，8N1
 * 1. 每次上电 / 按 RESET 复位后，串口自动发送 "reset\r\n" 给电脑
 * 2. 电脑发来的数据，板子原样回显（收发全靠中断，不占用主循环）
 */
#include "stm32f10x.h"
#include "bsp_usart.h"

int main(void)
{
    /* 串口初始化：USART1 PA9/PA10，115200，开接收中断 */
    USART_Config();

    /* 复位/上电后发送 "reset" 通知电脑 */
    USART_SendString("reset\r\n");

    /* 主循环空转，收发全部由 USART1 中断完成 */
    while (1)
    {
    }
}
