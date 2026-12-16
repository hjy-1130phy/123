/* ============================================================
 * FreeRTOS 任务层：把原来的功能模块拆成独立子任务
 *   TaskCmd     : 接收串口命令(1/2/3/4/5)并分发
 *   TaskLED     : 控制红灯 PB5
 *   TaskBeep    : 控制蜂鸣器 PA8
 *   TaskDHT11   : 每 2s 采集温湿度
 *   TaskLCD     : 接收温湿度并显示到 ILI9341
 * 通信：串口中断 -> cmdQueue -> TaskCmd -> LED/Beep 直接控制 + DHT11 触发
 *       TaskDHT11 -> dhtQueue -> TaskLCD
 * ============================================================ */
#include "stm32f10x.h"
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"
#include "bsp_lcd.h"
#include "freertos_tasks.h"

/* ---------- 队列句柄 ---------- */
static QueueHandle_t qLed;     /* LED 命令：1 亮 / 0 灭 */
static QueueHandle_t qBeep;    /* 蜂鸣器命令：1 响 / 0 停 */
static QueueHandle_t qDht;     /* DHT11 数据 */

/* ---------- 任务句柄 ---------- */
static TaskHandle_t hCmd, hLed, hBeep, hDht, hLcd;

/* ============================================================
 * 任务1：命令任务 —— 从 g_cmdQueue 取串口字节并分发
 * ============================================================ */
static void TaskCmd(void *arg)
{
    uint8_t cmd;
    uint8_t on;
    (void)arg;

    while (1)
    {
        if (xQueueReceive(g_cmdQueue, &cmd, portMAX_DELAY) == pdTRUE)
        {
            switch (cmd)
            {
                case '1':                       /* 红灯亮 */
                    on = 1;
                    xQueueSend(qLed, &on, 0);
                    break;
                case '2':                       /* 红灯灭 */
                    on = 0;
                    xQueueSend(qLed, &on, 0);
                    break;
                case '3':                       /* 蜂鸣器响 */
                    on = 1;
                    xQueueSend(qBeep, &on, 0);
                    break;
                case '4':                       /* 蜂鸣器停 */
                    on = 0;
                    xQueueSend(qBeep, &on, 0);
                    break;
                case '5':                       /* 立即采集一次温湿度 */
                    xTaskNotifyGive(hDht);
                    break;
                default:
                    break;
            }
        }
    }
}

/* ============================================================
 * 任务2：LED 任务 —— 阻塞等待 LED 命令
 * ============================================================ */
static void TaskLED(void *arg)
{
    uint8_t on;
    (void)arg;

    while (1)
    {
        if (xQueueReceive(qLed, &on, portMAX_DELAY) == pdTRUE)
        {
            if (on)
            {
                LED_RED_ON();
            }
            else
            {
                LED_RED_OFF();
            }
        }
    }
}

/* ============================================================
 * 任务3：蜂鸣器任务 —— 阻塞等待蜂鸣器命令
 * ============================================================ */
static void TaskBeep(void *arg)
{
    uint8_t on;
    (void)arg;

    while (1)
    {
        if (xQueueReceive(qBeep, &on, portMAX_DELAY) == pdTRUE)
        {
            if (on)
            {
                BEEP_ON();
            }
            else
            {
                BEEP_OFF();
            }
        }
    }
}

/* ============================================================
 * 任务4：DHT11 任务 —— 每 2s 自动采集；收到通知则立即采集
 * ============================================================ */
static void TaskDHT11(void *arg)
{
    DHT11_Data_TypeDef dht;
    (void)arg;

    /* DHT11 上电后需等 2s 稳定 */
    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1)
    {
        if (DHT11_ReadData(&dht) == 0)
        {
            /* 把最近一次数据发给屏幕任务（覆盖旧数据） */
            xQueueOverwrite(qDht, &dht);
        }
        else
        {
            USART_SendString("DHT11 read error\r\n");
        }

        /* 等 2s，或收到命令 '5' 的通知后立即重写 */
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2000));
    }
}

/* ============================================================
 * 任务5：屏幕任务 —— 从队列收温湿度并显示，同时打到串口
 * ============================================================ */
static void TaskLCD(void *arg)
{
    DHT11_Data_TypeDef dht;
    char line1[32];
    char line2[32];
    int16_t temp;
    (void)arg;

    while (1)
    {
        if (xQueueReceive(qDht, &dht, portMAX_DELAY) == pdTRUE)
        {
            temp = dht.temp_int;
            if (dht.temp_dec & 0x80)
            {
                temp = -temp;               /* Bit7=1 为负温 */
            }

            sprintf(line1, "TEMP: %d C", temp);
            sprintf(line2, "HUMI: %d %%", dht.humi_int);

            USART_SendString(line1);
            USART_SendString("\r\n");
            USART_SendString(line2);
            USART_SendString("\r\n\r\n");

            LCD_DisplayString(10, 40,  "DHT11 Monitor", LCD_COLOR_CYAN);
            LCD_DisplayString(10, 80,  line1,           LCD_COLOR_YELLOW);
            LCD_DisplayString(10, 110, line2,           LCD_COLOR_GREEN);
        }
    }
}

/* ============================================================
 * 启动：创建队列 -> 初始化外设 -> 创建任务 -> 启动调度器
 * ============================================================ */
void FreeRTOS_Tasks_Start(void)
{
    /* FreeRTOS Cortex-M3 要求 4 位全作抢占优先级（Group 4） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    /* 外设初始化（在调度器启动前做一次） */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    USART_Config();
    DHT11_Init();
    LCD_Init();

    /* 创建队列 */
    g_cmdQueue = xQueueCreate(8, sizeof(uint8_t));
    qLed       = xQueueCreate(2, sizeof(uint8_t));
    qBeep      = xQueueCreate(2, sizeof(uint8_t));
    qDht       = xQueueCreate(1, sizeof(DHT11_Data_TypeDef));

    /* 创建任务（优先级：命令 4 > DHT11 3 > LCD 2 > LED/蜂鸣器 1） */
    xTaskCreate(TaskCmd,  "Cmd",   128, NULL, 4, &hCmd);
    xTaskCreate(TaskDHT11,"DHT11", 192, NULL, 3, &hDht);
    xTaskCreate(TaskLCD,  "LCD",   192, NULL, 2, &hLcd);
    xTaskCreate(TaskLED,  "LED",   128, NULL, 1, &hLed);
    xTaskCreate(TaskBeep, "Beep",  128, NULL, 1, &hBeep);

    USART_SendString("reset\r\n");
    LCD_DisplayString(10, 10, "FreeRTOS Ready", LCD_COLOR_WHITE);

    /* 启动调度器，不再返回 */
    vTaskStartScheduler();

    /* 若堆空间不足导致调度器启动失败，会到这里 */
    while (1)
    {
    }
}
