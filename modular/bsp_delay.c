#include "bsp_delay.h"
#include "misc.h"

/* 1 微秒需要的 SysTick 节拍数：72MHz / 8 = 9MHz，即 9 个节拍 */
static uint32_t s_fac_us = 0;

/*
 * 函数名：Delay_Init
 * 描述  ：选择 SysTick 时钟源并计算 1us 对应的节拍数
 */
void Delay_Init(void)
{
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);
    s_fac_us = SystemCoreClock / 8000000UL;
}

/*
 * 函数名：Delay_us
 * 描述  ：微秒级阻塞延时（SysTick 为 24 位递减计数器，单次最大约 1.86s@72MHz）
 */
void Delay_us(uint32_t us)
{
    uint32_t ticks;

    if ((us == 0) || (s_fac_us == 0))
    {
        return;
    }

    ticks = us * s_fac_us;

    SysTick->LOAD = ticks - 1;
    SysTick->VAL  = 0;
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

    /* 等计数到 0，COUNTFLAG 置 1；读 CTRL 会自动清除 COUNTFLAG */
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0)
    {
    }

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->VAL  = 0;
}

/*
 * 函数名：Delay_ms
 * 描述  ：毫秒级阻塞延时
 */
void Delay_ms(uint32_t ms)
{
    while (ms--)
    {
        Delay_us(1000);
    }
}
