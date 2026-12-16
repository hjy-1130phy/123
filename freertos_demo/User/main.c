/* 野火指南者：FreeRTOS 版本
 * 原功能全部改为独立子任务（见 freertos_tasks.c）：
 *   命令任务 / LED任务 / 蜂鸣器任务 / DHT11任务 / 屏幕任务
 * SysTick 由 FreeRTOS 接管，周期延时用 vTaskDelay。
 *
 * 串口 115200：1红灯亮 2红灯灭 3蜂鸣器响 4蜂鸣器停 5立即读温湿度
 */
#include "stm32f10x.h"
#include "freertos_tasks.h"

int main(void)
{
    /* 初始化外设、建队列、建任务并启动调度器（不返回） */
    FreeRTOS_Tasks_Start();

    while (1)
    {
    }
}
