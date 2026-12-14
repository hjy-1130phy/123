/* 野火指南者：按键控制 LED 与蜂鸣器（分模块工程，不使用任何定时器）
 * K1(PA0)  -> 切换 RGB 灯颜色（红->绿->蓝->黄->品红->青->白->灭 循环）
 * K2(PC13) -> 蜂鸣器 响/停 切换
 * 按键采用外部中断(EXTI)方式，主循环只读事件标志，响应更快、不阻塞。
 */
#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_exti.h"

/* 七色 + 灭 的切换表，放在 main 里作为调度顺序 */
static const uint8_t colorTable[] = {
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,
    LED_COLOR_MAGENTA,
    LED_COLOR_CYAN,
    LED_COLOR_WHITE,
    LED_COLOR_OFF
};
#define COLOR_TABLE_LEN  (sizeof(colorTable) / sizeof(colorTable[0]))

int main(void)
{
    uint8_t colorIdx = 0;

    /* 各模块初始化 */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    EXTI_Key_Config();             /* 按键改为外部中断 */

    /* 主循环：只处理中断产生的按键事件 + 调度模块 */
    while (1)
    {
        /* K1 事件：切换 LED 到下一个颜色 */
        if (g_key1Event)
        {
            g_key1Event = 0;       /* 消费事件 */
            colorIdx++;
            if (colorIdx >= COLOR_TABLE_LEN)
            {
                colorIdx = 0;
            }
            LED_SetColor(colorTable[colorIdx]);
        }

        /* K2 事件：蜂鸣器响/停翻转 */
        if (g_key2Event)
        {
            g_key2Event = 0;       /* 消费事件 */
            BEEP_Toggle();
        }
    }
}
