#include "bsp_led.h"

/* RGB 三色 LED 推挽输出，初始全灭（共阳，输出高电平灭） */
void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_RED_PIN | LED_GREEN_PIN | LED_BLUE_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    LED_SetStatus(LED_STATUS_OFF);
}

/* r/g/b: 1=亮 0=灭 */
void LED_SetColor(uint8_t r, uint8_t g, uint8_t b)
{
    if (r) LED_RED_ON();   else LED_RED_OFF();
    if (g) LED_GREEN_ON(); else LED_GREEN_OFF();
    if (b) LED_BLUE_ON();  else LED_BLUE_OFF();
}

/* 状态灯：正常绿 / 温度超红 / 湿度超蓝 / 危险红蓝 */
void LED_SetStatus(LED_Status_TypeDef status)
{
    switch (status)
    {
        case LED_STATUS_NORMAL:      LED_SetColor(0, 1, 0); break;  /* 绿 */
        case LED_STATUS_TEMP_ALARM:  LED_SetColor(1, 0, 0); break;  /* 红 */
        case LED_STATUS_HUMI_ALARM:  LED_SetColor(0, 0, 1); break;  /* 蓝 */
        case LED_STATUS_DANGER:      LED_SetColor(1, 0, 1); break;  /* 红+蓝=品红 */
        case LED_STATUS_OFF:
        default:                     LED_SetColor(0, 0, 0); break;
    }
}
