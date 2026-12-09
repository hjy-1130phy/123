/* 野火「指南者」蜂鸣器 + RGB 三色灯七色循环
 * 硬件：RGB LED 共阳接 3V3，低电平点亮；红=PB5、绿=PB0、蓝=PB1
 *       蜂鸣器 PA8 经 Q4(S8050) 驱动，高电平响
 * 效果：红 -> 绿 -> 蓝 -> 黄 -> 品红 -> 青 -> 白，循环；
 *       每切换一种颜色，蜂鸣器短响 300ms 作提示。
 */
#include "stm32f10x.h"
#include "misc.h"

/* RGB LED 引脚（低电平点亮） */
#define LED_R_PIN               GPIO_Pin_5
#define LED_G_PIN               GPIO_Pin_0
#define LED_B_PIN               GPIO_Pin_1
#define LED_PINS                (LED_R_PIN | LED_G_PIN | LED_B_PIN)
#define LED_PORT                GPIOB
#define LED_CLK                 RCC_APB2Periph_GPIOB

/* 蜂鸣器引脚（高电平响） */
#define BEEP_PORT               GPIOA
#define BEEP_PIN                GPIO_Pin_8
#define BEEP_CLK                RCC_APB2Periph_GPIOA
#define BEEP_ON()               GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#define BEEP_OFF()              GPIO_ResetBits(BEEP_PORT, BEEP_PIN)

/* 颜色位：bit0=红 bit1=绿 bit2=蓝 */
#define C_RED                   0x01u
#define C_GREEN                 0x02u
#define C_BLUE                  0x04u
#define C_YELLOW                (C_RED | C_GREEN)   /* 黄 */
#define C_MAGENTA               (C_RED | C_BLUE)    /* 品红 */
#define C_CYAN                  (C_GREEN | C_BLUE)  /* 青 */
#define C_WHITE                 (C_RED | C_GREEN | C_BLUE)

#define BEEP_TICK_MS            300u   /* 蜂鸣器响的时长 */
#define COLOR_HOLD_MS           1000u  /* 每种颜色保持时长 */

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

    /* 七色序列表写在主函数里 */
    const uint8_t colorSeq[] = {
        C_RED, C_GREEN, C_BLUE,
        C_YELLOW, C_MAGENTA, C_CYAN,
        C_WHITE
    };
    const uint8_t colorNum = sizeof(colorSeq) / sizeof(colorSeq[0]);

    uint8_t idx = 0;      /* 当前颜色序号 */
    uint8_t color;        /* 当前颜色位组合 */
    uint32_t i;

    /* 1. GPIO 初始化：RGB 灯 + 蜂鸣器 */
    RCC_APB2PeriphClockCmd(LED_CLK | BEEP_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = LED_PINS;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);
    GPIO_SetBits(LED_PORT, LED_PINS);        /* 共阳：全高 = 全灭 */

    GPIO_InitStructure.GPIO_Pin = BEEP_PIN;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);
    BEEP_OFF();

    /* 2. SysTick 时钟源：HCLK/8 */
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);

    /* 3. 主循环：七色循环 + 蜂鸣器提示 */
    while (1)
    {
        color = colorSeq[idx];

        /* 需要的颜色位输出低（点亮），其余输出高（熄灭） */
        if (color & C_RED)   GPIO_ResetBits(LED_PORT, LED_R_PIN);
        else                 GPIO_SetBits(LED_PORT, LED_R_PIN);

        if (color & C_GREEN) GPIO_ResetBits(LED_PORT, LED_G_PIN);
        else                 GPIO_SetBits(LED_PORT, LED_G_PIN);

        if (color & C_BLUE)  GPIO_ResetBits(LED_PORT, LED_B_PIN);
        else                 GPIO_SetBits(LED_PORT, LED_B_PIN);

        /* 蜂鸣器短响一下 */
        BEEP_ON();
        for (i = 0; i < BEEP_TICK_MS; i++)
        {
            DELAY_1MS();
        }
        BEEP_OFF();

        /* 剩余时间保持当前颜色 */
        for (i = 0; i < (COLOR_HOLD_MS - BEEP_TICK_MS); i++)
        {
            DELAY_1MS();
        }

        idx++;
        if (idx >= colorNum)
        {
            idx = 0;         /* 一轮结束，从头循环 */
        }
    }
}
