/* 野火指南者：SysTick(1ms) + 串口命令 + DHT11 温湿度 + ILI9341 屏幕
 *
 * 串口 USART1(PA9/PA10) 115200 8N1：
 *   发 1 -> 红灯亮      发 2 -> 红灯灭
 *   发 3 -> 蜂鸣器响    发 4 -> 蜂鸣器不响
 *   发 5 -> 立即读一次 DHT11 并把温湿度打到串口
 * 上电/复位后串口发 "reset\r\n"。
 *
 * DHT11 数据脚 PA4（JP4 的 A4/CS 孔），屏幕 ILI9341(FSMC)。
 * 屏幕每 2s 自动刷新显示温湿度（DHT11 采样间隔要求 >=2s）。
 */
#include "stm32f10x.h"
#include <stdio.h>
#include "bsp_systick.h"
#include "bsp_usart.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_dht11.h"
#include "bsp_lcd.h"

static DHT11_Data_TypeDef g_dht;

/* 把温湿度格式化后同时送到串口和屏幕 */
static void Show_DHT11(void)
{
    char line1[32];
    char line2[32];

    /* DHT11 小数位通常为 0，温度小数最高位 Bit7 表示负温 */
    int16_t temp = g_dht.temp_int;
    if (g_dht.temp_dec & 0x80)
    {
        temp = -temp;
    }

    sprintf(line1, "TEMP: %d C", temp);
    sprintf(line2, "HUMI: %d %%", g_dht.humi_int);

    USART_SendString(line1);
    USART_SendString("\r\n");
    USART_SendString(line2);
    USART_SendString("\r\n\r\n");

    LCD_DisplayString(10, 40,  "DHT11 Monitor", LCD_COLOR_CYAN);
    LCD_DisplayString(10, 80,  line1,           LCD_COLOR_YELLOW);
    LCD_DisplayString(10, 110, line2,           LCD_COLOR_GREEN);
}

int main(void)
{
    uint32_t last_read_ms;

    /* 1ms 时基 */
    SysTick_Init();

    /* 外设初始化 */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    USART_Config();
    DHT11_Init();
    LCD_Init();

    /* 复位通知 */
    USART_SendString("reset\r\n");

    LCD_DisplayString(10, 10, "System Ready", LCD_COLOR_WHITE);

    /* DHT11 上电后需等待 2s 稳定 */
    Delay_ms(2000);
    last_read_ms = GetTick_ms();

    while (1)
    {
        /* 每 2s 自动采集并显示一次 */
        if ((GetTick_ms() - last_read_ms) >= 2000)
        {
            last_read_ms = GetTick_ms();
            if (DHT11_ReadData(&g_dht) == 0)
            {
                Show_DHT11();
            }
            else
            {
                USART_SendString("DHT11 read error\r\n");
                LCD_DisplayString(10, 140, "DHT11 ERROR", LCD_COLOR_RED);
            }
        }

        /* 串口命令：1/2/3/4 控制 LED、蜂鸣器，5 立即读温湿度 */
        switch (g_usartCmd)
        {
            case '1': LED_RED_ON();  g_usartCmd = 0; break;
            case '2': LED_RED_OFF(); g_usartCmd = 0; break;
            case '3': BEEP_ON();     g_usartCmd = 0; break;
            case '4': BEEP_OFF();    g_usartCmd = 0; break;
            case '5':
                g_usartCmd = 0;
                if (DHT11_ReadData(&g_dht) == 0)
                {
                    Show_DHT11();
                }
                else
                {
                    USART_SendString("DHT11 read error\r\n");
                }
                break;
            default:
                break;
        }
    }
}
