#include "bsp_delay.h"

/*
 * 纯软件延时：不用 SysTick，也不占用任何定时器。
 * 原理：让 CPU 反复执行空循环来消耗时间。
 * 72MHz 主频下，一层 for(i=0;i<9000;i++) 空循环约 1ms（经验值，不精确）。
 * 本工程只用毫秒级延时做按键消抖，精度足够。
 */
void Delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms--)
    {
        for (i = 0; i < 9000; i++)
        {
            /* 空循环 */
        }
    }
}
