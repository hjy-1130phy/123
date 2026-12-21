/* ============================================================
 * XPT2046 电阻触摸屏驱动（软件模拟 SPI）
 * 接线（原理图第5页 JP8 液晶接口 23~27 脚）：
 *   DCLK->PE0  CS#->PE2  DIN->PE3  DOUT->PE4  PENIRQ->PE5
 * ============================================================ */
#include "bsp_xpt2046.h"

/* ---------- 引脚操作宏 ---------- */
#define XPT_CLK_PORT   GPIOE
#define XPT_CLK_PIN    GPIO_Pin_0
#define XPT_CS_PORT    GPIOE
#define XPT_CS_PIN     GPIO_Pin_2
#define XPT_DIN_PORT   GPIOE
#define XPT_DIN_PIN    GPIO_Pin_3
#define XPT_DOUT_PORT  GPIOE
#define XPT_DOUT_PIN   GPIO_Pin_4
#define XPT_IRQ_PORT   GPIOE
#define XPT_IRQ_PIN    GPIO_Pin_5

#define XPT_CLK_H()  GPIO_SetBits(XPT_CLK_PORT, XPT_CLK_PIN)
#define XPT_CLK_L()  GPIO_ResetBits(XPT_CLK_PORT, XPT_CLK_PIN)
#define XPT_CS_H()   GPIO_SetBits(XPT_CS_PORT, XPT_CS_PIN)
#define XPT_CS_L()   GPIO_ResetBits(XPT_CS_PORT, XPT_CS_PIN)
#define XPT_DIN_H()  GPIO_SetBits(XPT_DIN_PORT, XPT_DIN_PIN)
#define XPT_DIN_L()  GPIO_ResetBits(XPT_DIN_PORT, XPT_DIN_PIN)
#define XPT_DOUT()   GPIO_ReadInputDataBit(XPT_DOUT_PORT, XPT_DOUT_PIN)
#define XPT_PEN()    GPIO_ReadInputDataBit(XPT_IRQ_PORT, XPT_IRQ_PIN)

/* XPT2046 控制字：
 *   bit7=1 起始位
 *   bit6..4 通道：101=测X(YP), 001=测Y(XP)
 *   bit3=0 12位精度, bit2=0 差分, bit1..0=00 断电
 */
#define CMD_READ_X   0xD0      /* 读 X：101 + 12bit 差分 */
#define CMD_READ_Y   0x90      /* 读 Y：001 + 12bit 差分 */

/* 原始值 -> 屏幕像素的校准范围（横屏 240x320）
 * 若触摸位置偏差，微调下面 4 个值（用串口打印的 raw 值来定标）。 */
#define XPT_X_RAW_MIN   380
#define XPT_X_RAW_MAX   3750
#define XPT_Y_RAW_MIN   280
#define XPT_Y_RAW_MAX   3800

/* ---------- 软件 SPI 发送一个字节 ---------- */
static void XPT_WriteByte(uint8_t byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        if (byte & 0x80)
        {
            XPT_DIN_H();
        }
        else
        {
            XPT_DIN_L();
        }
        byte <<= 1;

        XPT_CLK_L();
        XPT_CLK_H();          /* 上升沿锁存 */
    }
}

/* ---------- 读 12 位转换结果 ---------- */
static uint16_t XPT_Read12(void)
{
    uint16_t value = 0;
    uint8_t i;
    /* 先给 1 个时钟丢弃 BUSY 位 */
    XPT_CLK_L();
    XPT_CLK_H();
    for (i = 0; i < 12; i++)
    {
        XPT_CLK_L();
        XPT_CLK_H();          /* 上升沿读数据 */
        value <<= 1;
        if (XPT_DOUT())
        {
            value |= 0x01;
        }
    }
    return value;
}

/* ---------- 按命令读一次 ADC ---------- */
static uint16_t XPT_ReadADC(uint8_t cmd)
{
    uint16_t value;
    XPT_CS_L();
    XPT_WriteByte(cmd);
    value = XPT_Read12();
    XPT_CS_H();
    return value;
}

/* ---------- 初始化 ---------- */
void XPT2046_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);

    /* CLK / CS / DIN 推挽输出 */
    gpio.GPIO_Pin = XPT_CLK_PIN | XPT_CS_PIN | XPT_DIN_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOE, &gpio);

    /* DOUT / PENIRQ 上拉输入 */
    gpio.GPIO_Pin  = XPT_DOUT_PIN | XPT_IRQ_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOE, &gpio);

    XPT_CS_H();
    XPT_CLK_L();
    XPT_DIN_L();
}

/* ---------- 检测触摸：PENIRQ 低电平表示按下 ---------- */
uint8_t XPT2046_IsTouched(void)
{
    return (XPT_PEN() == 0) ? 1 : 0;
}

/* ---------- 线性映射并限幅 ---------- */
static uint16_t XPT_Map(uint16_t raw, uint16_t in_min, uint16_t in_max, uint16_t out_max)
{
    int32_t v;
    if (raw <= in_min)
    {
        return 0;
    }
    if (raw >= in_max)
    {
        return out_max;
    }
    v = (int32_t)(raw - in_min) * out_max / (int32_t)(in_max - in_min);
    if (v < 0)
    {
        v = 0;
    }
    if (v > out_max)
    {
        v = out_max;
    }
    return (uint16_t)v;
}

/* ---------- 读取坐标（连续 5 次取中值，抗抖动） ---------- */
void XPT2046_ReadXY(XPT2046_Coord_TypeDef *coord)
{
    uint16_t xs[5], ys[5];
    uint16_t tmp;
    uint8_t i, j;

    for (i = 0; i < 5; i++)
    {
        xs[i] = XPT_ReadADC(CMD_READ_X);
        ys[i] = XPT_ReadADC(CMD_READ_Y);
    }

    /* 冒泡排序取中值 */
    for (i = 0; i < 5; i++)
    {
        for (j = i + 1; j < 5; j++)
        {
            if (xs[i] > xs[j])
            {
                tmp = xs[i]; xs[i] = xs[j]; xs[j] = tmp;
            }
            if (ys[i] > ys[j])
            {
                tmp = ys[i]; ys[i] = ys[j]; ys[j] = tmp;
            }
        }
    }

    coord->raw_x = xs[2];
    coord->raw_y = ys[2];
    coord->x = XPT_Map(coord->raw_x, XPT_X_RAW_MIN, XPT_X_RAW_MAX, 239);
    coord->y = XPT_Map(coord->raw_y, XPT_Y_RAW_MIN, XPT_Y_RAW_MAX, 319);
}
