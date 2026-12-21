/* ============================================================
 * FreeRTOS 任务层 —— 两页触摸界面（学生信息 + 控制）
 *   Page1 主页   : 姓名(陈杰)/学号/实时温湿度 + [NEXT] 按钮
 *   Page2 控制页 : [LED ON][LED OFF][BEEP ON][BEEP OFF] + [BACK] 按钮
 * 任务：
 *   TaskCmd     串口命令 1/2/3/4/5 分发
 *   TaskLED     红灯 PB5
 *   TaskBeep    蜂鸣器 PA8
 *   TaskDHT11   每 2s 采集温湿度
 *   TaskTouch   XPT2046 触摸检测，判断按钮并通知界面刷新
 *   TaskUI      两页界面绘制与刷新
 * 通信：串口中断->g_cmdQueue->TaskCmd; 触摸->qTouch->TaskUI
 *       TaskDHT11->qDht->TaskUI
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
#include "bsp_mpu6050.h"
#include "bsp_lcd.h"
#include "bsp_xpt2046.h"
#include "freertos_tasks.h"

/* ---------- 学生信息（在此修改） ---------- */
#define STU_ID_STR   "249051191031"      /* 学号 */

/* ---------- 队列句柄 ---------- */
static QueueHandle_t qLed;
static QueueHandle_t qBeep;
static QueueHandle_t qDht;

/* ---------- 任务句柄 ---------- */
static TaskHandle_t hCmd, hLed, hBeep, hDht, hMpu, hTouch, hUI;

/* ---------- 界面全局状态 ---------- */
static volatile uint8_t g_page = 0;      /* 0=主页 1=控制页 */
static volatile uint8_t g_led_on = 0;
static volatile uint8_t g_beep_on = 0;
static volatile uint32_t g_steps = 0;    /* 当前步数（MPU6050 任务更新） */

/* ---------- 按钮定义 ----------
 * 屏幕逻辑坐标：x ∈ [0,239]（字符横向），y ∈ [0,319]（字符纵向），
 * 与 XPT2046 触摸映射一致（ReadXY 已把 x 映射到 0..239、y 到 0..319）。
 */
typedef struct {
    uint16_t x0, y0, x1, y1;
    uint8_t  id;
} Button_TypeDef;

/* 按钮 ID */
#define BTN_NONE      0
#define BTN_NEXT      1
#define BTN_LED_ON    2
#define BTN_LED_OFF   3
#define BTN_BEEP_ON   4
#define BTN_BEEP_OFF  5
#define BTN_BACK      6

/* Page1 按钮：NEXT（底部） */
static const Button_TypeDef btn_page1[] = {
    { 150, 260, 230, 296, BTN_NEXT },
};
#define BTN_PAGE1_N  (sizeof(btn_page1) / sizeof(btn_page1[0]))

/* Page2 按钮：4个控制 + BACK */
static const Button_TypeDef btn_page2[] = {
    {  10,  60, 115,  96, BTN_LED_ON   },
    { 125,  60, 230,  96, BTN_LED_OFF  },
    {  10, 120, 115, 156, BTN_BEEP_ON  },
    { 125, 120, 230, 156, BTN_BEEP_OFF },
    {  70, 250, 170, 286, BTN_BACK     },
};
#define BTN_PAGE2_N  (sizeof(btn_page2) / sizeof(btn_page2[0]))

/* ---------- 画一个按钮（矩形 + 文字） ---------- */
static void UI_DrawButton(const Button_TypeDef *b, const char *label,
                          uint16_t bg, uint16_t fg)
{
    uint8_t len = 0;
    uint16_t tx, ty;
    const char *p = label;

    LCD_FillRect(b->x0, b->y0, b->x1, b->y1, bg);
    while (*p++) len++;
    /* 字符宽8、高16，居中 */
    tx = b->x0 + (uint16_t)(((b->x1 - b->x0 + 1) - len * 8) / 2);
    ty = b->y0 + (uint16_t)(((b->y1 - b->y0 + 1) - 16) / 2);
    LCD_DisplayString(tx, ty, label, fg);
}

/* ---------- 命中检测：坐标落在哪个按钮 ---------- */
static uint8_t UI_HitButton(uint8_t page, uint16_t x, uint16_t y)
{
    uint8_t i;
    const Button_TypeDef *arr;
    uint8_t n;

    if (page == 0)
    {
        arr = btn_page1;
        n = BTN_PAGE1_N;
    }
    else
    {
        arr = btn_page2;
        n = BTN_PAGE2_N;
    }

    for (i = 0; i < n; i++)
    {
        if (x >= arr[i].x0 && x <= arr[i].x1 &&
            y >= arr[i].y0 && y <= arr[i].y1)
        {
            return arr[i].id;
        }
    }
    return BTN_NONE;
}

/* ---------- 绘制主页：温湿度 + 步数 ---------- */
static void UI_DrawPage1(int16_t temp, uint8_t humi, uint32_t steps)
{
    char line[32];

    LCD_Clear(LCD_COLOR_BLACK);

    /* 姓名：陈杰（中文），学号 */
    LCD_DisplayString(10, 10, "NAME:", LCD_COLOR_CYAN);
    LCD_DisplayChinese(70, 8, 0, LCD_COLOR_WHITE);   /* 陈 */
    LCD_DisplayChinese(88, 8, 1, LCD_COLOR_WHITE);   /* 杰 */
    LCD_DisplayString(10, 32, "ID:", LCD_COLOR_CYAN);
    LCD_DisplayString(10, 50, STU_ID_STR, LCD_COLOR_WHITE);

    /* 温湿度 */
    sprintf(line, "TEMP: %d C", temp);
    LCD_DisplayString(10, 88, line, LCD_COLOR_YELLOW);
    sprintf(line, "HUMI: %d %%", humi);
    LCD_DisplayString(10, 114, line, LCD_COLOR_GREEN);

    /* 步数 */
    sprintf(line, "STEP: %u", (unsigned int)steps);
    LCD_DisplayString(10, 140, line, LCD_COLOR_MAGENTA);

    LCD_DisplayString(10, 172, "DHT11 + MPU6050", LCD_COLOR_CYAN);

    /* NEXT 按钮 */
    UI_DrawButton(&btn_page1[0], "NEXT>", LCD_COLOR_BLUE, LCD_COLOR_WHITE);
}

/* ---------- 绘制控制页 ---------- */
static void UI_DrawPage2(void)
{
    LCD_Clear(LCD_COLOR_BLACK);

    LCD_DisplayString(10, 8, "CONTROL PANEL", LCD_COLOR_CYAN);

    UI_DrawButton(&btn_page2[0], "LED ON",  LCD_COLOR_GREEN, LCD_COLOR_BLACK);
    UI_DrawButton(&btn_page2[1], "LED OFF", LCD_COLOR_RED,   LCD_COLOR_WHITE);
    UI_DrawButton(&btn_page2[2], "BEEP ON", LCD_COLOR_GREEN, LCD_COLOR_BLACK);
    UI_DrawButton(&btn_page2[3], "BEEP OFF",LCD_COLOR_RED,   LCD_COLOR_WHITE);
    UI_DrawButton(&btn_page2[4], "BACK",    LCD_COLOR_BLUE,  LCD_COLOR_WHITE);

    /* 当前状态 */
    LCD_DisplayString(10, 145, g_led_on  ? "LED:ON"  : "LED:OFF",  LCD_COLOR_YELLOW);
    LCD_DisplayString(10, 163, g_beep_on ? "BEEP:ON" : "BEEP:OFF", LCD_COLOR_YELLOW);
}

/* ============================================================
 * 任务1：命令任务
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
                case '1':
                    on = 1; xQueueSend(qLed, &on, 0); g_led_on = 1;
                    break;
                case '2':
                    on = 0; xQueueSend(qLed, &on, 0); g_led_on = 0;
                    break;
                case '3':
                    on = 1; xQueueSend(qBeep, &on, 0); g_beep_on = 1;
                    break;
                case '4':
                    on = 0; xQueueSend(qBeep, &on, 0); g_beep_on = 0;
                    break;
                case '5':
                    xTaskNotifyGive(hDht);
                    break;
                default:
                    break;
            }
        }
    }
}

/* ============================================================
 * 任务2：LED 任务
 * ============================================================ */
static void TaskLED(void *arg)
{
    uint8_t on;
    (void)arg;

    while (1)
    {
        if (xQueueReceive(qLed, &on, portMAX_DELAY) == pdTRUE)
        {
            if (on) LED_RED_ON(); else LED_RED_OFF();
        }
    }
}

/* ============================================================
 * 任务3：蜂鸣器任务
 * ============================================================ */
static void TaskBeep(void *arg)
{
    uint8_t on;
    (void)arg;

    while (1)
    {
        if (xQueueReceive(qBeep, &on, portMAX_DELAY) == pdTRUE)
        {
            if (on) BEEP_ON(); else BEEP_OFF();
        }
    }
}

/* ============================================================
 * 任务4：DHT11 任务
 * ============================================================ */
static void TaskDHT11(void *arg)
{
    DHT11_Data_TypeDef dht;
    (void)arg;

    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1)
    {
        if (DHT11_ReadData(&dht) == 0)
        {
            xQueueOverwrite(qDht, &dht);
        }
        else
        {
            USART_SendString("DHT11 read error\r\n");
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2000));
    }
}

/* ============================================================
 * 任务5：MPU6050 计步任务 —— 20ms 采样三轴加速度，晃动计步
 * ============================================================ */
static void TaskMPU6050(void *arg)
{
    int16_t ax, ay, az;
    uint32_t now_ms;
    uint32_t last_steps = 0;
    char line[32];
    (void)arg;

    while (1)
    {
        MPU6050_ReadAccel(&ax, &ay, &az);

        /* 用 FreeRTOS 节拍换算毫秒作为时间戳 */
        now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

        if (MPU6050_StepProcess(ax, ay, az, now_ms))
        {
            g_steps = MPU6050_GetSteps();
            xTaskNotifyGive(hUI);              /* 通知界面刷新步数 */

            sprintf(line, "STEP: %u\r\n", (unsigned int)g_steps);
            USART_SendString(line);
        }

        (void)last_steps;
        vTaskDelay(pdMS_TO_TICKS(20));         /* 50Hz 采样 */
    }
}

/* ============================================================
 * 任务6：触摸任务 —— 检测按下，判断按钮，执行动作
 * ============================================================ */
static void TaskTouch(void *arg)
{
    XPT2046_Coord_TypeDef tp;
    uint8_t last_state = 0;
    uint8_t btn;
    uint8_t on;
    (void)arg;

    while (1)
    {
        uint8_t pressed = XPT2046_IsTouched();

        if (pressed && !last_state)
        {
            vTaskDelay(pdMS_TO_TICKS(20));      /* 消抖 */
            XPT2046_ReadXY(&tp);

            btn = UI_HitButton(g_page, tp.x, tp.y);
            switch (btn)
            {
                case BTN_NEXT:
                    g_page = 1;
                    USART_SendString("PAGE: CONTROL\r\n");
                    break;
                case BTN_BACK:
                    g_page = 0;
                    USART_SendString("PAGE: MAIN\r\n");
                    break;
                case BTN_LED_ON:
                    on = 1; xQueueSend(qLed, &on, 0); g_led_on = 1;
                    USART_SendString("LED ON\r\n");
                    break;
                case BTN_LED_OFF:
                    on = 0; xQueueSend(qLed, &on, 0); g_led_on = 0;
                    USART_SendString("LED OFF\r\n");
                    break;
                case BTN_BEEP_ON:
                    on = 1; xQueueSend(qBeep, &on, 0); g_beep_on = 1;
                    USART_SendString("BEEP ON\r\n");
                    break;
                case BTN_BEEP_OFF:
                    on = 0; xQueueSend(qBeep, &on, 0); g_beep_on = 0;
                    USART_SendString("BEEP OFF\r\n");
                    break;
                default:
                    break;
            }

            /* 通知界面任务刷新 */
            xTaskNotifyGive(hUI);
        }

        last_state = pressed;
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

/* ============================================================
 * 任务7：界面任务 —— 维护两页显示（主页含温湿度 + 步数）
 * ============================================================ */
static void TaskUI(void *arg)
{
    DHT11_Data_TypeDef dht;
    int16_t temp = 0;
    uint8_t humi = 0;
    uint32_t steps = 0;
    uint8_t last_page = 0xFF;   /* 强制首次绘制 */
    (void)arg;

    while (1)
    {
        uint8_t redraw = 0;

        if (xQueueReceive(qDht, &dht, 0) == pdTRUE)
        {
            temp = dht.temp_int;
            if (dht.temp_dec & 0x80) temp = -temp;
            humi = dht.humi_int;
            redraw = 1;
        }

        /* 步数变化（MPU6050 任务通知）时刷新 */
        if (steps != g_steps)
        {
            steps = g_steps;
            redraw = 1;
        }

        /* 等待通知（最多 100ms 轮询一次） */
        if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)) > 0)
        {
            redraw = 1;
        }

        if (g_page != last_page)
        {
            last_page = g_page;
            redraw = 1;
        }

        if (redraw)
        {
            if (g_page == 0)
            {
                UI_DrawPage1(temp, humi, steps);
            }
            else
            {
                UI_DrawPage2();
            }
        }
    }
}

/* ============================================================
 * 启动
 * ============================================================ */
void FreeRTOS_Tasks_Start(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    LED_GPIO_Config();
    BEEP_GPIO_Config();
    USART_Config();
    DHT11_Init();
    LCD_Init();
    XPT2046_Init();
    MPU6050_Init();

    g_cmdQueue = xQueueCreate(8, sizeof(uint8_t));
    qLed       = xQueueCreate(2, sizeof(uint8_t));
    qBeep      = xQueueCreate(2, sizeof(uint8_t));
    qDht       = xQueueCreate(1, sizeof(DHT11_Data_TypeDef));

    /* 优先级：命令4 > DHT11/MPU6050/触摸3 > UI2 > LED/蜂鸣器1 */
    xTaskCreate(TaskCmd,    "Cmd",     128, NULL, 4, &hCmd);
    xTaskCreate(TaskDHT11,  "DHT11",   192, NULL, 3, &hDht);
    xTaskCreate(TaskMPU6050,"MPU6050", 256, NULL, 3, &hMpu);
    xTaskCreate(TaskTouch,  "Touch",   192, NULL, 3, &hTouch);
    xTaskCreate(TaskUI,     "UI",      256, NULL, 2, &hUI);
    xTaskCreate(TaskLED,    "LED",     128, NULL, 1, &hLed);
    xTaskCreate(TaskBeep,   "Beep",    128, NULL, 1, &hBeep);

    USART_SendString("reset\r\n");
    USART_SendString("DHT11+MPU6050 ready\r\n");

    vTaskStartScheduler();

    while (1)
    {
    }
}
