/* ============================================================
 * FreeRTOS 任务层 —— 智能环境监测站
 *   Page1 主页  : 姓名/学号 + 实时温湿度 + 阈值 + 状态 + [SET>] 按钮
 *   Page2 设置页: 温度上限 +/-、湿度上限 +/-、[BACK] 按钮
 * 功能：
 *   - DHT11 每 2s 采集温湿度
 *   - 超阈值 -> RGB 状态灯变色 + 蜂鸣器间歇报警
 *   - 触摸按钮调节阈值（温度 0~50℃，湿度 0~90%）
 *   - 串口 115200 每 2s 上报数据，命令 1/2/3/4/5 保留
 * 任务：
 *   TaskCmd     串口命令分发
 *   TaskLED     红灯 PB5（保留手动命令）
 *   TaskBeep    蜂鸣器 PA8（手动 + 自动报警）
 *   TaskDHT11   每 2s 采集温湿度并做阈值判断
 *   TaskTouch   XPT2046 触摸检测 + 按钮处理
 *   TaskUI      两页界面绘制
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

/* ---------- 学生信息 ---------- */
#define STU_ID_STR   "249051191031"

/* ---------- 阈值（可在设置页调节） ---------- */
#define TEMP_LIMIT_MAX   50
#define TEMP_LIMIT_MIN   0
#define HUMI_LIMIT_MAX   90
#define HUMI_LIMIT_MIN   0

static volatile int16_t g_temp_limit = 30;   /* 温度上限，默认 30℃ */
static volatile uint8_t g_humi_limit = 70;   /* 湿度上限，默认 70% */

/* ---------- 队列句柄 ---------- */
static QueueHandle_t qLed;
static QueueHandle_t qBeep;
static QueueHandle_t qDht;

/* ---------- 任务句柄 ---------- */
static TaskHandle_t hCmd, hLed, hBeep, hDht, hTouch, hUI;

/* ---------- 界面全局状态 ---------- */
static volatile uint8_t g_page = 0;      /* 0=主页 1=设置页 */
static volatile uint8_t g_led_on = 0;
static volatile uint8_t g_beep_on = 0;
static volatile uint8_t g_alarm = 0;     /* 0=正常 1=超限报警 */
static volatile int16_t g_temp = 0;      /* 当前温度 */
static volatile uint8_t g_humi = 0;      /* 当前湿度 */

/* ---------- 按钮定义 ----------
 * 屏幕逻辑坐标：x ∈ [0,239], y ∈ [0,319]
 */
typedef struct {
    uint16_t x0, y0, x1, y1;
    uint8_t  id;
} Button_TypeDef;

#define BTN_NONE      0
#define BTN_SET       1
#define BTN_BACK      2
#define BTN_TEMP_UP   3
#define BTN_TEMP_DOWN 4
#define BTN_HUMI_UP   5
#define BTN_HUMI_DOWN 6

/* 主页：SET 按钮 */
static const Button_TypeDef btn_page1[] = {
    { 150, 260, 230, 296, BTN_SET },
};
#define BTN_PAGE1_N  (sizeof(btn_page1) / sizeof(btn_page1[0]))

/* 设置页：温度 +/-、湿度 +/-、BACK */
static const Button_TypeDef btn_page2[] = {
    {  10,  70, 110, 106, BTN_TEMP_UP   },   /* TEMP + */
    { 130,  70, 230, 106, BTN_TEMP_DOWN },   /* TEMP - */
    {  10, 140, 110, 176, BTN_HUMI_UP   },   /* HUMI + */
    { 130, 140, 230, 176, BTN_HUMI_DOWN },   /* HUMI - */
    {  70, 250, 170, 286, BTN_BACK      },   /* BACK */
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
    tx = b->x0 + (uint16_t)(((b->x1 - b->x0 + 1) - len * 8) / 2);
    ty = b->y0 + (uint16_t)(((b->y1 - b->y0 + 1) - 16) / 2);
    LCD_DisplayString(tx, ty, label, fg);
}

/* ---------- 命中检测 ---------- */
static uint8_t UI_HitButton(uint8_t page, uint16_t x, uint16_t y)
{
    uint8_t i;
    const Button_TypeDef *arr;
    uint8_t n;

    if (page == 0) { arr = btn_page1; n = BTN_PAGE1_N; }
    else           { arr = btn_page2; n = BTN_PAGE2_N; }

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

/* ---------- 绘制主页 ---------- */
static void UI_DrawPage1(int16_t temp, uint8_t humi, uint8_t alarm)
{
    char line[40];
    uint16_t color = alarm ? LCD_COLOR_RED : LCD_COLOR_GREEN;

    LCD_Clear(LCD_COLOR_BLACK);

    /* 姓名 + 学号 */
    LCD_DisplayString(10, 8,  "NAME:", LCD_COLOR_CYAN);
    LCD_DisplayChinese(70, 6, 0, LCD_COLOR_WHITE);   /* 陈 */
    LCD_DisplayChinese(88, 6, 1, LCD_COLOR_WHITE);   /* 杰 */
    LCD_DisplayString(10, 28, "ID:", LCD_COLOR_CYAN);
    LCD_DisplayString(10, 46, STU_ID_STR, LCD_COLOR_WHITE);

    LCD_DisplayString(10, 74, "ENV MONITOR", LCD_COLOR_CYAN);

    /* 温湿度 */
    sprintf(line, "TEMP: %d C", temp);
    LCD_DisplayString(10, 98, line, LCD_COLOR_YELLOW);
    sprintf(line, "HUMI: %d %%", humi);
    LCD_DisplayString(10, 122, line, LCD_COLOR_GREEN);

    /* 阈值 */
    sprintf(line, "LIMIT: T=%d H=%d", (int)g_temp_limit, g_humi_limit);
    LCD_DisplayString(10, 152, line, LCD_COLOR_CYAN);

    /* 状态 */
    LCD_DisplayString(10, 178, "STATUS:", LCD_COLOR_CYAN);
    LCD_DisplayString(10, 196, alarm ? "ALARM !!" : "NORMAL", color);

    /* SET 按钮 */
    UI_DrawButton(&btn_page1[0], "SET>", LCD_COLOR_BLUE, LCD_COLOR_WHITE);
}

/* ---------- 绘制设置页 ---------- */
static void UI_DrawPage2(void)
{
    char line[40];

    LCD_Clear(LCD_COLOR_BLACK);
    LCD_DisplayString(10, 8, "SET LIMITS", LCD_COLOR_CYAN);

    sprintf(line, "TEMP MAX: %d C", (int)g_temp_limit);
    LCD_DisplayString(10, 38, line, LCD_COLOR_YELLOW);
    sprintf(line, "HUMI MAX: %d %%", g_humi_limit);
    LCD_DisplayString(10, 112, line, LCD_COLOR_GREEN);

    UI_DrawButton(&btn_page2[0], "TEMP+", LCD_COLOR_GREEN, LCD_COLOR_BLACK);
    UI_DrawButton(&btn_page2[1], "TEMP-", LCD_COLOR_RED,   LCD_COLOR_WHITE);
    UI_DrawButton(&btn_page2[2], "HUMI+", LCD_COLOR_GREEN, LCD_COLOR_BLACK);
    UI_DrawButton(&btn_page2[3], "HUMI-", LCD_COLOR_RED,   LCD_COLOR_WHITE);
    UI_DrawButton(&btn_page2[4], "BACK",  LCD_COLOR_BLUE,  LCD_COLOR_WHITE);

    LCD_DisplayString(10, 210, "T:0~50  H:0~90", LCD_COLOR_CYAN);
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
 * 任务2：LED 任务（手动红灯）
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
 * 任务3：蜂鸣器任务（手动 + 自动报警脉冲）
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
 * 任务4：DHT11 采集 + 阈值判断 + 串口上报
 * ============================================================ */
static void TaskDHT11(void *arg)
{
    DHT11_Data_TypeDef dht;
    char line[64];
    uint8_t alarm;
    (void)arg;

    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1)
    {
        if (DHT11_ReadData(&dht) == 0)
        {
            int16_t temp = dht.temp_int;
            uint8_t humi = dht.humi_int;
            if (dht.temp_dec & 0x80) temp = -temp;

            g_temp = temp;
            g_humi = humi;

            /* 阈值判断：温度或湿度超限即报警 */
            alarm = (temp > g_temp_limit) || (humi > g_humi_limit);
            g_alarm = alarm;

            /* RGB 状态灯 */
            if (!alarm)
            {
                LED_SetStatus(LED_STATUS_NORMAL);           /* 正常：绿 */
                LED_RED_OFF();                              /* 让手动红灯优先恢复 */
            }
            else if (temp > g_temp_limit && humi > g_humi_limit)
            {
                LED_SetStatus(LED_STATUS_DANGER);           /* 双超：品红 */
            }
            else if (temp > g_temp_limit)
            {
                LED_SetStatus(LED_STATUS_TEMP_ALARM);       /* 温度超：红 */
            }
            else
            {
                LED_SetStatus(LED_STATUS_HUMI_ALARM);       /* 湿度超：蓝 */
            }

            /* 蜂鸣器脉冲报警：响 100ms 停 900ms，循环 3 次 */
            if (alarm)
            {
                uint8_t k;
                for (k = 0; k < 3; k++)
                {
                    BEEP_ON();
                    vTaskDelay(pdMS_TO_TICKS(100));
                    BEEP_OFF();
                    vTaskDelay(pdMS_TO_TICKS(150));
                }
            }

            xQueueOverwrite(qDht, &dht);
            xTaskNotifyGive(hUI);

            sprintf(line, "TEMP:%d C  HUMI:%d %%  LIMIT:T%d/H%d  %s\r\n",
                    temp, humi, (int)g_temp_limit, g_humi_limit,
                    alarm ? "ALARM" : "NORMAL");
            USART_SendString(line);
        }
        else
        {
            USART_SendString("DHT11 read error\r\n");
        }

        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2000));
    }
}

/* ============================================================
 * 任务5：触摸任务
 * ============================================================ */
static void TaskTouch(void *arg)
{
    XPT2046_Coord_TypeDef tp;
    uint8_t last_state = 0;
    uint8_t btn;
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
                case BTN_SET:
                    g_page = 1;
                    USART_SendString("PAGE: SETTINGS\r\n");
                    break;
                case BTN_BACK:
                    g_page = 0;
                    USART_SendString("PAGE: MAIN\r\n");
                    break;
                case BTN_TEMP_UP:
                    if (g_temp_limit < TEMP_LIMIT_MAX) g_temp_limit++;
                    USART_SendString("TEMP LIMIT +\r\n");
                    break;
                case BTN_TEMP_DOWN:
                    if (g_temp_limit > TEMP_LIMIT_MIN) g_temp_limit--;
                    USART_SendString("TEMP LIMIT -\r\n");
                    break;
                case BTN_HUMI_UP:
                    if (g_humi_limit < HUMI_LIMIT_MAX) g_humi_limit++;
                    USART_SendString("HUMI LIMIT +\r\n");
                    break;
                case BTN_HUMI_DOWN:
                    if (g_humi_limit > HUMI_LIMIT_MIN) g_humi_limit--;
                    USART_SendString("HUMI LIMIT -\r\n");
                    break;
                default:
                    break;
            }

            xTaskNotifyGive(hUI);
        }

        last_state = pressed;
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

/* ============================================================
 * 任务6：界面任务
 * ============================================================ */
static void TaskUI(void *arg)
{
    DHT11_Data_TypeDef dht;
    int16_t temp = 0;
    uint8_t humi = 0;
    uint8_t last_page = 0xFF;
    int16_t last_tlimit = -1;
    uint8_t last_hlimit = 0xFF;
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

        if (g_page != last_page)
        {
            last_page = g_page;
            redraw = 1;
        }
        if (g_temp_limit != last_tlimit)
        {
            last_tlimit = g_temp_limit;
            redraw = 1;
        }
        if (g_humi_limit != last_hlimit)
        {
            last_hlimit = g_humi_limit;
            redraw = 1;
        }

        if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)) > 0)
        {
            redraw = 1;
        }

        if (redraw)
        {
            if (g_page == 0)
                UI_DrawPage1(temp, humi, g_alarm);
            else
                UI_DrawPage2();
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

    g_cmdQueue = xQueueCreate(8, sizeof(uint8_t));
    qLed       = xQueueCreate(2, sizeof(uint8_t));
    qBeep      = xQueueCreate(2, sizeof(uint8_t));
    qDht       = xQueueCreate(1, sizeof(DHT11_Data_TypeDef));

    /* 优先级：命令4 > DHT11/触摸3 > UI2 > LED/蜂鸣器1 */
    xTaskCreate(TaskCmd,    "Cmd",     128, NULL, 4, &hCmd);
    xTaskCreate(TaskDHT11,  "DHT11",   256, NULL, 3, &hDht);
    xTaskCreate(TaskTouch,  "Touch",   192, NULL, 3, &hTouch);
    xTaskCreate(TaskUI,     "UI",      256, NULL, 2, &hUI);
    xTaskCreate(TaskLED,    "LED",     128, NULL, 1, &hLed);
    xTaskCreate(TaskBeep,   "Beep",    128, NULL, 1, &hBeep);

    USART_SendString("reset\r\n");
    USART_SendString("ENV MONITOR ready\r\n");

    vTaskStartScheduler();

    while (1)
    {
    }
}
