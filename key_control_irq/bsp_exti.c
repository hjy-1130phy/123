#include "bsp_exti.h"
#include "bsp_key.h"
#include "bsp_delay.h"

/* 按键事件标志：中断服务函数里置 1，主循环消费后清零 */
volatile uint8_t g_key1Event = 0;
volatile uint8_t g_key2Event = 0;

/*
 * 外部中断初始化：
 * KEY1 = PA0 -> EXTI_Line0 -> EXTI0_IRQn
 * KEY2 = PC13 -> EXTI_Line13 -> EXTI15_10_IRQn
 * 按键按下为高电平，故用上升沿触发。
 */
void EXTI_Key_Config(void)
{
    EXTI_InitTypeDef   EXTI_InitStructure;
    NVIC_InitTypeDef   NVIC_InitStructure;

    /* 1. 先配置按键 GPIO 为输入 */
    KEY_GPIO_Config();

    /* 2. 打开 AFIO 时钟（EXTI 线映射必须） */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    /* 3. 把 GPIO 引脚映射到对应的 EXTI 线 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);   /* PA0 -> EXTI0 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);  /* PC13 -> EXTI13 */

    /* 4. EXTI0：KEY1，上升沿触发 */
    EXTI_InitStructure.EXTI_Line    = EXTI_Line0;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* 5. EXTI13：KEY2，上升沿触发 */
    EXTI_InitStructure.EXTI_Line    = EXTI_Line13;
    EXTI_Init(&EXTI_InitStructure);

    /* 6. NVIC 使能两个中断通道 */
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;

    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/*
 * KEY1 中断服务函数：软件消抖后置事件标志。
 * 中断里不等待松开，只记录"按下一次"，主循环立即响应。
 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line0) != RESET)
    {
        Delay_ms(20);                                     /* 消抖 */
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_PIN) == KEY_PRESSED)
        {
            g_key1Event = 1;
        }
        EXTI_ClearITPendingBit(EXTI_Line0);               /* 清中断标志 */
    }
}

/*
 * KEY2(PC13) 与 EXTI10~15 共用一个中断向量。
 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line13) != RESET)
    {
        Delay_ms(20);                                     /* 消抖 */
        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_PIN) == KEY_PRESSED)
        {
            g_key2Event = 1;
        }
        EXTI_ClearITPendingBit(EXTI_Line13);              /* 清中断标志 */
    }
}
