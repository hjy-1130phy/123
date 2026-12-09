/* 2026-12-09 今日提交：野火指南者蜂鸣器标准库代码（PA8 状态机 + SysTick 延时） */
#include "stm32f10x.h"
#include "misc.h"

/* 野火「指南者」蜂鸣器：PA8 -> R27(1K) -> Q4(S8050) 基极，
 * Q4 发射极接地、蜂鸣器另一端接 3V3：PA8 高电平响，低电平不响。 */

#define BEEP_GPIO_PORT          GPIOA
#define BEEP_GPIO_CLK           RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN           GPIO_Pin_8
#define BEEP_ON()               GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()              GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

#define BEEP_ON_TIME_MS         500u   /* 响 500ms */
#define BEEP_OFF_TIME_MS        500u   /* 不响 500ms */

/* SysTick 时钟 HCLK/8 = 9MHz，1ms = 9000 个节拍；
 * 阻塞式 1ms 延时宏，直接展开在 main 里，不需要单独的延时函数 */
#define DELAY_1MS() do {                                                    \
        SysTick->LOAD = (SystemCoreClock / 8000UL) - 1UL;                   \
        SysTick->VAL  = 0;                                                  \
        SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;                           \
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0) { }       \
        SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;                          \
        SysTick->VAL  = 0;                                                  \
    } while (0)

int main(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    uint8_t beepState = 0;   /* 状态：0=不响，1=响 */
    uint32_t i;

    /* 1. 蜂鸣器 GPIO 初始化 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);
    BEEP_OFF();

    /* 2. SysTick 时钟源选择：HCLK/8 */
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);

    /* 3. 主循环：状态机 + 延时全部写在 main 里 */
    while (1)
    {
        if (beepState == 0)
        {
            /* 状态 0：不响，保持 500ms 后切到响 */
            BEEP_OFF();
            for (i = 0; i < BEEP_OFF_TIME_MS; i++)
            {
                DELAY_1MS();
            }
            beepState = 1;
        }
        else
        {
            /* 状态 1：响，保持 500ms 后切到不响 */
            BEEP_ON();
            for (i = 0; i < BEEP_ON_TIME_MS; i++)
            {
                DELAY_1MS();
            }
            beepState = 0;
        }
    }
}
