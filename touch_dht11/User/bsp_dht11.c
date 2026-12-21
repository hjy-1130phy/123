#include "bsp_dht11.h"
#include "bsp_delay_sw.h"   /* Delay_ms 产生 >=18ms 起始信号 */

/*
 * PA4 没有板载上拉电阻，所以采用"输出低 / 输入上拉"切换来模拟单总线：
 *   拉低      -> 推挽输出 0
 *   释放总线  -> 上拉输入（内部 ~40k 上拉把线拉高，同时可读电平）
 *
 * 若读数不稳定，请在 PA4 与 3V3 之间外焊 4.7kΩ 上拉电阻。
 */
static void DHT11_Mode_Out(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;      /* 推挽，能强拉低 */
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

static void DHT11_Mode_In(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = DHT11_GPIO_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;          /* 上拉输入：释放总线并读电平 */
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

#define DHT11_LOW()   GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_READ()  GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/* 微秒延时：72MHz 下约 1us；DHT11 时序容差较大，够用 */
static void DHT11_Delay_us(uint32_t us)
{
    uint32_t i;
    const uint32_t loops = (SystemCoreClock / 1000000UL) / 4UL;
    while (us--)
    {
        for (i = 0; i < loops; i++)
        {
            __NOP();
        }
    }
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DHT11_Mode_In();       /* 空闲：上拉输入，总线保持高 */
}

/* 读 1 字节，高位先到 */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i;
    uint8_t byte = 0;
    uint32_t timeout;

    for (i = 0; i < 8; i++)
    {
        /* 每位以约 50us 低电平开始，等待其结束（变高） */
        timeout = 0;
        while (DHT11_READ() == 0)
        {
            if (++timeout > 200000UL) break;   /* 防传感器未接时死等 */
        }

        /* 高电平后 40us 采样："0"约24us已变低，"1"约71us仍为高 */
        DHT11_Delay_us(40);
        byte <<= 1;
        if (DHT11_READ() != 0)
        {
            byte |= 1;
        }
    }
    return byte;
}

/*
 * 读一次温湿度，返回 0 成功 / 1 失败。
 * DHT11 要求两次通信间隔 >=2s，且上电后等 2s 才稳定（由主循环保证）。
 */
uint8_t DHT11_ReadData(DHT11_Data_TypeDef *dht)
{
    uint8_t buf[5] = {0, 0, 0, 0, 0};
    uint8_t i;
    uint32_t timeout;

    /* 起始信号：输出低 >=18ms（取 20ms），然后释放 20~40us */
    DHT11_Mode_Out();
    DHT11_LOW();
    Delay_ms_sw(20);
    DHT11_Mode_In();       /* 释放总线，由上拉拉高 */
    DHT11_Delay_us(30);

    /* 等传感器应答：先 ~83us 低，再 ~87us 高 */
    timeout = 0;
    while (DHT11_READ() != 0)   /* 等变低 */
    {
        if (++timeout > 200000UL) return 1;
    }
    timeout = 0;
    while (DHT11_READ() == 0)   /* 等变高 */
    {
        if (++timeout > 200000UL) return 1;
    }

    /* 读 40bit = 5 字节 */
    for (i = 0; i < 5; i++)
    {
        buf[i] = DHT11_ReadByte();
    }

    /* 校验：buf[4] = 前 4 字节和的低 8 位 */
    if (buf[4] != (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]))
    {
        return 1;
    }

    dht->humi_int = buf[0];
    dht->humi_dec = buf[1];
    dht->temp_int = buf[2];
    dht->temp_dec = buf[3];
    dht->check    = buf[4];
    return 0;
}
