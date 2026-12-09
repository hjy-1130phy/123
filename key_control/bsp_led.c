#include "bsp_led.h"

void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);

    LED_SetColor(LED_COLOR_OFF);   /* 共阳：全高 = 全灭 */
}

/*
 * color 用位组合表示要点亮的颜色（LED_COLOR_xxx）。
 * 共阳低电平有效：需要点亮的输出低电平，其余输出高电平。
 */
void LED_SetColor(uint8_t color)
{
    if (color & LED_COLOR_RED)
        GPIO_ResetBits(LED_GPIO_PORT, LED_R_PIN);
    else
        GPIO_SetBits(LED_GPIO_PORT, LED_R_PIN);

    if (color & LED_COLOR_GREEN)
        GPIO_ResetBits(LED_GPIO_PORT, LED_G_PIN);
    else
        GPIO_SetBits(LED_GPIO_PORT, LED_G_PIN);

    if (color & LED_COLOR_BLUE)
        GPIO_ResetBits(LED_GPIO_PORT, LED_B_PIN);
    else
        GPIO_SetBits(LED_GPIO_PORT, LED_B_PIN);
}
