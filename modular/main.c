#include "stm32f10x.h"
#include "bsp_beep.h"
#include "bsp_delay.h"
#include "bsp_beep_state.h"

/*
 * 野火「指南者」(STM32F103VET6) 蜂鸣器交替响/不响示例 —— 标准库(SPL)版本
 *
 * 硬件：PA8 -> R27(1K) -> Q4(S8050) 基极，Q4 发射极接 GND，蜂鸣器接 3V3；
 *       PA8 高电平 = 响，低电平 = 不响。
 *
 * 文件划分：
 *   bsp_beep.c/.h        蜂鸣器底层驱动（引脚、开关宏）
 *   bsp_delay.c/.h       SysTick 延时
 *   bsp_beep_state.c/.h  响/不响状态机
 *   main.c               初始化 + 主循环
 */
int main(void)
{
    /* 延时初始化（SysTick 使用 HCLK/8，系统时钟默认 72MHz） */
    Delay_Init();

    /* 蜂鸣器 GPIO 初始化，默认不响 */
    BEEP_GPIO_Config();

    /* 状态机初始化 */
    BEEP_StateMachine_Init();

    while (1)
    {
        /* 不断推进状态机：响 500ms -> 不响 500ms -> 循环 */
        BEEP_StateMachine_Run();
    }
}
