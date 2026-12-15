#include "bsp_systick.h"

/* 毫秒计数，SysTick 每 1ms 中断一次自增 */
static volatile uint32_t s_tick = 0;

/*
 * SysTick 初始化：按 SystemCoreClock 配置为 1ms 一次中断。
 * 时钟源选 HCLK/8（SysTick_CLKSource_HCLK_Div8），SysTick_Config 内部已设。
 */
void SysTick_Init(void)
{
    /* SystemCoreClock/1000 = 1ms 的装载值；返回 1 表示装载值非法 */
    if (SysTick_Config(SystemCoreClock / 1000) != 0)
    {
        while (1)
        {
        }
    }
    s_tick = 0;
}

/* 获取上电以来经过的毫秒数 */
uint32_t GetTick_ms(void)
{
    return s_tick;
}

/* 毫秒延时（基于 SysTick 计数，精度远高于空循环） */
void Delay_ms(uint32_t ms)
{
    uint32_t start = s_tick;
    while ((s_tick - start) < ms)
    {
    }
}

/*
 * SysTick 中断服务函数：每 1ms 进一次，只做计数自增。
 * 注意：若工程 stm32f10x_it.c 里有空的 SysTick_Handler，需注释掉，避免重复定义。
 */
void SysTick_Handler(void)
{
    s_tick++;
}
