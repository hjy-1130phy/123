#include "bsp_key.h"
#include "bsp_delay.h"

void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* 按键电路带硬件消抖电容，输入用浮空即可 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/*
 * 按键扫描：检测到按下 -> 软件延时消抖 -> 再次确认 -> 等待松开。
 * 返回 1 表示"完成一次按下"，避免长按连续触发。
 */
static uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_PRESSED)
    {
        Delay_ms(20);                                    /* 消抖 */
        if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_PRESSED)
        {
            while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_PRESSED)
            {
                /* 等松开 */
            }
            Delay_ms(10);                                /* 松开消抖 */
            return 1;
        }
    }
    return 0;
}

uint8_t KEY1_Scan(void)
{
    return KEY_Scan(KEY1_GPIO_PORT, KEY1_PIN);
}

uint8_t KEY2_Scan(void)
{
    return KEY_Scan(KEY2_GPIO_PORT, KEY2_PIN);
}
