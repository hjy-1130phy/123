#ifndef __BSP_DELAY_SW_H
#define __BSP_DELAY_SW_H

#include <stdint.h>

/* 裸毫秒延时（忙等，不依赖 SysTick，供 DHT11/LCD 驱动在任务/初始化中使用）。
 * 注意：这是粗延时，仅用于驱动时序；任务级周期延时请用 vTaskDelay()。 */
void Delay_ms_sw(uint32_t ms);

#endif /* __BSP_DELAY_SW_H */
