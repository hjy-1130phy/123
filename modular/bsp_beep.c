#include "bsp_beep.h"

/*
 * 函数名：BEEP_GPIO_Config
 * 描述  ：初始化蜂鸣器控制引脚 PA8 为推挽输出，默认关闭蜂鸣器
 */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;      /* 通用推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* 上电默认不响 */
    BEEP_OFF();
}
