/* 野火指南者：串口命令控制红灯与蜂鸣器，SysTick 提供 1ms 时基
 *
 * 串口 USART1(PA9/PA10) 115200 8N1：
 *   发 1 -> 红灯亮
 *   发 2 -> 红灯灭
 *   发 3 -> 蜂鸣器响
 *   发 4 -> 蜂鸣器不响
 * 上电/复位后串口发 "reset\r\n"。
 */
#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_usart.h"
#include "bsp_led.h"
#include "bsp_beep.h"

int main(void)
{
    /* SysTick 1ms 时基 */
    SysTick_Init();

    /* 外设初始化 */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    USART_Config();

    /* 复位/上电通知 */
    USART_SendString("reset\r\n");

    /* 主循环：根据串口收到的命令控制外设，命令由 USART1 接收中断产生 */
    while (1)
    {
        switch (g_usartCmd)
        {
            case '1':                 /* 红灯亮 */
                LED_RED_ON();
                g_usartCmd = 0;
                break;

            case '2':                 /* 红灯灭 */
                LED_RED_OFF();
                g_usartCmd = 0;
                break;

            case '3':                 /* 蜂鸣器响 */
                BEEP_ON();
                g_usartCmd = 0;
                break;

            case '4':                 /* 蜂鸣器不响 */
                BEEP_OFF();
                g_usartCmd = 0;
                break;

            default:
                break;
        }
    }
}
