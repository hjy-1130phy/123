#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/*
 * 基于 SysTick 的延时，SysTick 时钟取 HCLK/8。
 * 使用前需保证 SystemCoreClock 已被 system_stm32f10x.c 正确设置（指南者默认 72MHz）。
 * 注意：这是阻塞式延时，占用 SysTick；若工程中用了 RTOS，请改用系统自带的延时接口。
 */
void Delay_Init(void);
void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);

#endif /* __BSP_DELAY_H */
