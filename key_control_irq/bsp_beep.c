#include "bsp_beep.h"

static uint8_t s_beepState = 0;   /* 0=停，1=响 */

void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    s_beepState = 0;
    BEEP_OFF();
}

void BEEP_Toggle(void)
{
    s_beepState ^= 1;

    if (s_beepState)
        BEEP_ON();
    else
        BEEP_OFF();
}
