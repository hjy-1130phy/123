/* ============================================================
 * FreeRTOS 任务层：把原来的功能模块拆成独立子任务
 *   TaskCmd     : 接收串口命令(1/2/3/4/5)并分发
 *   TaskLED     : 控制红灯 PB5
 *   TaskBeep    : 控制蜂鸣器 PA8
 *   TaskDHT11   : 每 2s 采集温湿度；被触摸/命令通知时立即采集
 *   TaskLCD     : 屏幕显示温湿度 + 触摸位置（纯英文）
 *   TaskTouch   : XPT2046 触摸屏检测，触摸时发坐标并触发采集
 * 通信：
 *   串口中断 -> cmdQueue -> TaskCmd -> LED/Beep/DHT11
 *   触摸屏 -> TaskTouch -> qTouch -> TaskLCD + 通知 DHT11
 *   TaskDHT11 -> qDht -> TaskLCD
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
#include "bsp_xpt2046.h"
#include "freertos_tasks.h"

/* ---------- 队列句柄 ---------- */
static QueueHandle_t qLed;     /* LED 命令：1 亮 / 0 灭 */
static QueueHandle_t qBeep;    /* 蜂鸣器命令：1 响 / 0 停 */
static QueueHandle_t qDht;     /* DHT11 数据 */
static QueueHandle_t qTouch;   /* 触摸坐标 */

/* ---------- 任务句柄 ---------- */
static TaskHandle_t hCmd, hLed, hBeep, hDht, hLcd, hTouch;

/* ---------- 屏幕显示布局（纯英文） ---------- */
#define LCD_TITLE_Y     10
#define LCD_TEMP_Y      45
#define LCD_HUMI_Y      75
#define LCD_TOUCH_Y     110
#define LCD_COORD_Y     140
#define LCD_CURSOR_Y0   180     /* 光标绘制区起始，避开文字 */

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

        /* 等 2s，或收到命令/触摸通知后立即重写 */
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2000));
    }
}

/* ============================================================
 * 任务5：屏幕任务 —— 显示温湿度 + 触摸坐标（纯英文）
 * ============================================================ */
static void TaskLCD(void *arg)
{
    DHT11_Data_TypeDef dht;
    XPT2046_Coord_TypeDef tp;
    char line[40];
    int16_t temp;
    uint8_t have_dht = 0;
    uint8_t have_touch = 0;
    uint16_t last_x = 0, last_y = 0;
    uint8_t cursor_on = 0;
    (void)arg;

    /* 上电静态标题 */
    LCD_DisplayString(8, LCD_TITLE_Y,  "DHT11 + XPT2046",   LCD_COLOR_CYAN);
    LCD_DisplayString(8, LCD_TOUCH_Y,   "TOUCH PANEL DEMO",  LCD_COLOR_WHITE);
    LCD_DisplayString(8, LCD_COORD_Y,   "TP: --",            LCD_COLOR_MAGENTA);

    while (1)
    {
        uint8_t redraw = 0;

        /* 收温湿度数据 */
        if (xQueueReceive(qDht, &dht, 0) == pdTRUE)
        {
            have_dht = 1;
            redraw = 1;
        }

        /* 收触摸坐标 */
        if (xQueueReceive(qTouch, &tp, 0) == pdTRUE)
        {
            have_touch = 1;
            redraw = 1;
            USART_SendString("TOUCH\r\n");
        }

        if (redraw)
        {
            /* 先清除旧光标（用黑色重画十字） */
            if (cursor_on)
            {
                LCD_DrawCross(last_x, last_y, LCD_COLOR_BLACK);
            }

            /* 刷新温湿度文字区 */
            if (have_dht)
            {
                temp = dht.temp_int;
                if (dht.temp_dec & 0x80)
                {
                    temp = -temp;               /* Bit7=1 为负温 */
                }
                sprintf(line, "TEMP: %d C", temp);
                LCD_DisplayString(8, LCD_TEMP_Y, line, LCD_COLOR_YELLOW);
                sprintf(line, "HUMI: %d %%", dht.humi_int);
                LCD_DisplayString(8, LCD_HUMI_Y, line, LCD_COLOR_GREEN);
            }

            /* 刷新坐标文字 */
            if (have_touch)
            {
                sprintf(line, "TP: X=%u Y=%u", (unsigned)tp.x, (unsigned)tp.y);
                LCD_DisplayString(8, LCD_COORD_Y, line, LCD_COLOR_MAGENTA);

                /* 画新光标：限制在光标绘制区，避免盖住文字 */
                last_x = tp.x;
                last_y = tp.y;
                if (last_y < LCD_CURSOR_Y0)
                {
                    last_y = LCD_CURSOR_Y0;
                }
                LCD_DrawCross(last_x, last_y, LCD_COLOR_RED);
                cursor_on = 1;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

/* ============================================================
 * 任务6：触摸任务 —— 检测 XPT2046，按下时读坐标并发给屏幕/触发采集
 * ============================================================ */
static void TaskTouch(void *arg)
{
    XPT2046_Coord_TypeDef tp;
    uint8_t last_state = 0;
    char line[32];
    (void)arg;

    while (1)
    {
        uint8_t pressed = XPT2046_IsTouched();

        /* 下降沿：刚按下 */
        if (pressed && !last_state)
        {
            vTaskDelay(pdMS_TO_TICKS(20));      /* 消抖 */
            XPT2046_ReadXY(&tp);

            /* 发坐标给屏幕任务（覆盖旧值） */
            xQueueOverwrite(qTouch, &tp);

            /* 通知 DHT11 立即采集刷新温湿度 */
            xTaskNotifyGive(hDht);

            sprintf(line, "TP raw X=%u Y=%u\r\n",
                    (unsigned)tp.raw_x, (unsigned)tp.raw_y);
            USART_SendString(line);
        }

        last_state = pressed;
        vTaskDelay(pdMS_TO_TICKS(30));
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
    XPT2046_Init();

    /* 创建队列 */
    g_cmdQueue = xQueueCreate(8, sizeof(uint8_t));
    qLed       = xQueueCreate(2, sizeof(uint8_t));
    qBeep      = xQueueCreate(2, sizeof(uint8_t));
    qDht       = xQueueCreate(1, sizeof(DHT11_Data_TypeDef));
    qTouch     = xQueueCreate(1, sizeof(XPT2046_Coord_TypeDef));

    /* 创建任务（优先级：命令 4 > DHT11/触摸 3 > LCD 2 > LED/蜂鸣器 1） */
    xTaskCreate(TaskCmd,  "Cmd",   128, NULL, 4, &hCmd);
    xTaskCreate(TaskDHT11,"DHT11", 192, NULL, 3, &hDht);
    xTaskCreate(TaskTouch,"Touch", 192, NULL, 3, &hTouch);
    xTaskCreate(TaskLCD,  "LCD",   192, NULL, 2, &hLcd);
    xTaskCreate(TaskLED,  "LED",   128, NULL, 1, &hLed);
    xTaskCreate(TaskBeep, "Beep",  128, NULL, 1, &hBeep);

    USART_SendString("reset\r\n");

    /* 启动调度器，不再返回 */
    vTaskStartScheduler();

    /* 若堆空间不足导致调度器启动失败，会到这里 */
    while (1)
    {
    }
}
