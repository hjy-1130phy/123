/* ============================================================
 * MPU6050 驱动 —— 软件模拟 IIC（PB6=SCL, PB7=SDA）
 * 不使用硬件 IIC，全部用 GPIO 翻转模拟，避免与板载硬件 IIC 冲突。
 * ============================================================ */
#include "bsp_mpu6050.h"

/* ---------- 引脚定义 ---------- */
#define MPU_IIC_PORT      GPIOB
#define MPU_IIC_SCL_PIN   GPIO_Pin_6
#define MPU_IIC_SDA_PIN   GPIO_Pin_7

#define MPU_SCL_H()   GPIO_SetBits(MPU_IIC_PORT, MPU_IIC_SCL_PIN)
#define MPU_SCL_L()   GPIO_ResetBits(MPU_IIC_PORT, MPU_IIC_SCL_PIN)
#define MPU_SDA_H()   GPIO_SetBits(MPU_IIC_PORT, MPU_IIC_SDA_PIN)
#define MPU_SDA_L()   GPIO_ResetBits(MPU_IIC_PORT, MPU_IIC_SDA_PIN)
#define MPU_SDA_READ() GPIO_ReadInputDataBit(MPU_IIC_PORT, MPU_IIC_SDA_PIN)

/* MPU6050 器件地址：AD0 接地 = 0x68（写 0xD0，读 0xD1） */
#define MPU6050_ADDR_W   0xD0
#define MPU6050_ADDR_R   0xD1

/* 寄存器地址 */
#define MPU_REG_SMPLRT_DIV   0x19
#define MPU_REG_CONFIG       0x1A
#define MPU_REG_GYRO_CONFIG  0x1B
#define MPU_REG_ACCEL_CONFIG 0x1C
#define MPU_REG_ACCEL_XOUT_H 0x3B
#define MPU_REG_PWR_MGMT_1   0x6B
#define MPU_REG_WHO_AM_I     0x75

/* ---------- 计步内部状态 ---------- */
static volatile uint32_t s_steps        = 0;   /* 累计步数 */
static uint8_t           s_in_shake     = 0;   /* 当前是否处于一次晃动峰内 */
static uint32_t          s_last_step_ms = 0;   /* 上次计步时间 */

/* ---------- 简易延时（模拟 IIC 用，约几 us） ---------- */
static void mpu_iic_delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 8; i++)
    {
        /* 空循环 */
    }
}

/* ---------- IIC 引脚初始化：开漏输出，靠板上上拉拉高 ---------- */
static void MPU_IIC_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

    gpio.GPIO_Pin   = MPU_IIC_SCL_PIN | MPU_IIC_SDA_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;      /* 开漏，配合外部上拉 */
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU_IIC_PORT, &gpio);

    MPU_SCL_H();
    MPU_SDA_H();
}

/* ---------- IIC 起始信号 ---------- */
static void MPU_IIC_Start(void)
{
    MPU_SDA_H();
    MPU_SCL_H();
    mpu_iic_delay();
    MPU_SDA_L();
    mpu_iic_delay();
    MPU_SCL_L();
}

/* ---------- IIC 停止信号 ---------- */
static void MPU_IIC_Stop(void)
{
    MPU_SCL_L();
    MPU_SDA_L();
    mpu_iic_delay();
    MPU_SCL_H();
    mpu_iic_delay();
    MPU_SDA_H();
}

/* ---------- 等待应答：0=有应答，1=无应答 ---------- */
static uint8_t MPU_IIC_WaitAck(void)
{
    uint8_t ack;

    MPU_SDA_H();           /* 释放 SDA，由上拉拉高 */
    mpu_iic_delay();
    MPU_SCL_H();
    mpu_iic_delay();
    ack = (uint8_t)MPU_SDA_READ();
    MPU_SCL_L();
    mpu_iic_delay();

    return ack;
}

/* ---------- 发送一个字节 ---------- */
static void MPU_IIC_SendByte(uint8_t dat)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80)
        {
            MPU_SDA_H();
        }
        else
        {
            MPU_SDA_L();
        }
        dat <<= 1;
        mpu_iic_delay();
        MPU_SCL_H();
        mpu_iic_delay();
        MPU_SCL_L();
    }
    MPU_IIC_WaitAck();
}

/* ---------- 接收一个字节 ---------- */
static uint8_t MPU_IIC_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t dat = 0;

    MPU_SDA_H();           /* 释放总线 */
    for (i = 0; i < 8; i++)
    {
        MPU_SCL_H();
        mpu_iic_delay();
        dat <<= 1;
        if (MPU_SDA_READ())
        {
            dat |= 0x01;
        }
        MPU_SCL_L();
        mpu_iic_delay();
    }

    if (ack)
    {
        MPU_SDA_L();       /* ACK */
    }
    else
    {
        MPU_SDA_H();       /* NACK */
    }
    mpu_iic_delay();
    MPU_SCL_H();
    mpu_iic_delay();
    MPU_SCL_L();
    MPU_SDA_H();

    return dat;
}

/* ---------- 写寄存器 ---------- */
static void MPU6050_WriteReg(uint8_t reg, uint8_t dat)
{
    MPU_IIC_Start();
    MPU_IIC_SendByte(MPU6050_ADDR_W);
    MPU_IIC_SendByte(reg);
    MPU_IIC_SendByte(dat);
    MPU_IIC_Stop();
}

/* ---------- 读寄存器 ---------- */
static uint8_t MPU6050_ReadReg(uint8_t reg)
{
    uint8_t dat;

    MPU_IIC_Start();
    MPU_IIC_SendByte(MPU6050_ADDR_W);
    MPU_IIC_SendByte(reg);

    MPU_IIC_Start();
    MPU_IIC_SendByte(MPU6050_ADDR_R);
    dat = MPU_IIC_ReadByte(0);   /* NACK */
    MPU_IIC_Stop();

    return dat;
}

/* ---------- 连续读多个寄存器 ---------- */
static void MPU6050_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    MPU_IIC_Start();
    MPU_IIC_SendByte(MPU6050_ADDR_W);
    MPU_IIC_SendByte(reg);

    MPU_IIC_Start();
    MPU_IIC_SendByte(MPU6050_ADDR_R);
    for (i = 0; i < len; i++)
    {
        buf[i] = MPU_IIC_ReadByte(i == (len - 1) ? 0 : 1);
    }
    MPU_IIC_Stop();
}

/* ============================================================
 * 对外接口
 * ============================================================ */

uint8_t MPU6050_ReadID(void)
{
    return MPU6050_ReadReg(MPU_REG_WHO_AM_I);
}

uint8_t MPU6050_Init(void)
{
    uint8_t id;

    MPU_IIC_Init();

    /* 上电后延时等待晶振稳定（粗略延时） */
    {
        volatile uint32_t d;
        for (d = 0; d < 200000; d++)
        {
        }
    }

    id = MPU6050_ReadID();

    /* 唤醒并配置：
     * PWR_MGMT_1 = 0x00  唤醒，使用内部 8MHz 振荡器
     * SMPLRT_DIV = 0x07  采样率 1kHz/(1+7) = 125Hz
     * CONFIG     = 0x06  DLPF 带宽 5Hz（抗抖）
     * GYRO_CONFIG= 0x00  ±250dps（本工程不用陀螺，给默认值）
     * ACCEL_CONFIG=0x00  ±2g
     */
    MPU6050_WriteReg(MPU_REG_PWR_MGMT_1,   0x00);
    MPU6050_WriteReg(MPU_REG_SMPLRT_DIV,   0x07);
    MPU6050_WriteReg(MPU_REG_CONFIG,       0x06);
    MPU6050_WriteReg(MPU_REG_GYRO_CONFIG,  0x00);
    MPU6050_WriteReg(MPU_REG_ACCEL_CONFIG, 0x00);

    /* 复位计步状态 */
    s_steps = 0;
    s_in_shake = 0;
    s_last_step_ms = 0;

    return (id == 0x68) ? 0 : 1;
}

void MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];

    MPU6050_ReadBytes(MPU_REG_ACCEL_XOUT_H, buf, 6);

    *ax = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    *ay = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    *az = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
}

/* ---------- 晃动计步：合成加速度偏离 1g 的峰值检测 ----------
 * 原理：静止时三轴合成加速度 ≈ 1g（16384 LSB）。晃动开发板时
 * 合成加速度会明显偏离 1g。检测"偏离超过阈值 -> 回落到阈值以下"
 * 的完整过程算一步，并加滞回 + 最小间隔防止一次晃动重复计数。
 *
 * 用整数运算求幅值，避免浮点 sqrt：
 *   mag ≈ (|ax| + |ay| + |az|) 的近似 —— 更准确应开方，但对计步
 *   而言曼哈顿距离足够，且方向无关。
 * ------------------------------------------------------------ */
uint8_t MPU6050_StepProcess(int16_t ax, int16_t ay, int16_t az, uint32_t now_ms)
{
    int32_t mag;
    int32_t dev;
    uint8_t stepped = 0;

    /* 曼哈顿幅值（静止约等于 16384） */
    mag = (int32_t)((ax >= 0 ? ax : -ax) +
                    (ay >= 0 ? ay : -ay) +
                    (az >= 0 ? az : -az));

    dev = mag - STEP_MAG_BASE;
    if (dev < 0)
    {
        dev = -dev;
    }

    if (!s_in_shake)
    {
        /* 偏离超过高阈值 -> 进入一次晃动 */
        if (dev > STEP_SHAKE_TH)
        {
            s_in_shake = 1;
            if ((now_ms - s_last_step_ms) >= STEP_MIN_INTERVAL)
            {
                s_steps++;
                s_last_step_ms = now_ms;
                stepped = 1;
            }
        }
    }
    else
    {
        /* 回落到低阈值以下 -> 结束本次晃动，允许下次计数 */
        if (dev < STEP_RELEASE_TH)
        {
            s_in_shake = 0;
        }
    }

    return stepped;
}

uint32_t MPU6050_GetSteps(void)
{
    return s_steps;
}

void MPU6050_ResetSteps(void)
{
    s_steps = 0;
    s_in_shake = 0;
    s_last_step_ms = 0;
}
