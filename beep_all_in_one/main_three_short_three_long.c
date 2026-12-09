/* 野火「指南者」蜂鸣器：PA8 -> R27(1K) -> Q4(S8050) 基极，
 * Q4 发射极接地、蜂鸣器另一端接 3V3：PA8 高电平响、低电平不响。
 * 效果：三短（滴 滴 滴）+ 三长（嘟—— 嘟—— 嘟——），循环播放。
 */
#include "stm32f10x.h"
#include "misc.h"

#define BEEP_GPIO_PORT          GPIOA
#define BEEP_GPIO_CLK           RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN           GPIO_Pin_8
#define BEEP_ON()               GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()              GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

/* 节奏参数，单位 ms */
#define BEEP_SHORT_MS           100u   /* 短声 */
#define BEEP_LONG_MS            500u   /* 长声 */
#define BEEP_GAP_MS             100u   /* 每声之间的间隔 */
#define BEEP_PAUSE_MS           800u   /* 一轮结束后的停顿 */

/* SysTick 时钟 HCLK/8 = 9MHz，1ms = 9000 个节拍；阻塞式延时宏 */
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
    uint8_t idx = 0;             /* 当前播放到时序表的第几段 */
    uint32_t i;

    /* 时序表写在主函数里：偶数下标 = 响，奇数下标 = 停 */
    const uint16_t beepSeq[] = {
        BEEP_SHORT_MS, BEEP_GAP_MS,   /* 短 1 */
        BEEP_SHORT_MS, BEEP_GAP_MS,   /* 短 2 */
        BEEP_SHORT_MS, BEEP_GAP_MS,   /* 短 3 */
        BEEP_LONG_MS,  BEEP_GAP_MS,   /* 长 1 */
        BEEP_LONG_MS,  BEEP_GAP_MS,   /* 长 2 */
        BEEP_LONG_MS,  BEEP_PAUSE_MS  /* 长 3 + 大停顿 */
    };
    const uint8_t seqLen = sizeof(beepSeq) / sizeof(beepSeq[0]);

    /* 1. 蜂鸣器 GPIO 初始化 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);
    BEEP_OFF();

    /* 2. SysTick 时钟源：HCLK/8 */
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);

    /* 3. 主循环：按时序表播放 三短三长 */
    while (1)
    {
        /* 偶数段响，奇数段停 */
        if ((idx & 1) == 0)
        {
            BEEP_ON();
        }
        else
        {
            BEEP_OFF();
        }

        /* 按该段时长延时 */
        for (i = 0; i < beepSeq[idx]; i++)
        {
            DELAY_1MS();
        }

        idx++;
        if (idx >= seqLen)
        {
            idx = 0;             /* 一轮结束，从头循环 */
        }
    }
}
