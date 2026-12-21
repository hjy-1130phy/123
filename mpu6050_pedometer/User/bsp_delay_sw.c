#include "bsp_delay_sw.h"
#include "stm32f10x.h"

/* 粗略毫秒延时：72MHz 下 1ms ≈ 72000 个内核周期。
 * 内层循环每次约 6 个周期，故 1ms 约 12000 次。 */
void Delay_ms_sw(uint32_t ms)
{
    volatile uint32_t i;
    const uint32_t loops_per_ms = (SystemCoreClock / 1000UL) / 6UL;
    while (ms--)
    {
        i = loops_per_ms;
        while (i--)
        {
        }
    }
}
