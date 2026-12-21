#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

#include "stm32f10x.h"

/* ============================================================
 * MPU6050 驱动（模拟 IIC）
 *   SCL -> PB6
 *   SDA -> PB7
 *   板上 I2C1 有上拉电阻到 3V3，GPIO 用开漏输出即可。
 *
 * 功能：
 *   - 初始化 MPU6050（±2g / ±250dps / DLPF）
 *   - 读取三轴加速度原始值
 *   - 晃动计步（基础效果，非严格步态识别）：
 *     以合成加速度偏离 1g 的程度做峰值检测，带滞回与最小间隔防重复。
 * ============================================================ */

/* 计步参数（可按手感微调） */
#define STEP_MAG_BASE       16384    /* ±2g 量程下 1g ≈ 16384 LSB */
#define STEP_SHAKE_TH        5000    /* 偏离 1g 超过此值视为一次晃动峰 */
#define STEP_RELEASE_TH      2500    /* 回落低于此值才允许下一轮（滞回） */
#define STEP_MIN_INTERVAL     250    /* 两次计步最小间隔 ms，防重复计数 */

/* 返回：0=WHO_AM_I 正确(0x68)，1=未应答（仍已写入配置） */
uint8_t  MPU6050_Init(void);

/* 读三轴加速度原始值（±2g 量程，约 ±16384 LSB/g） */
void     MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);

/* 读器件 ID，正常应返回 0x68 */
uint8_t  MPU6050_ReadID(void);

/* 计步处理：每个采样周期调用一次（建议 20ms / 50Hz）
 * now_ms：当前毫秒时间戳（用 xTaskGetTickCount() 传入）
 * 返回：1=本次计了一步，0=没有 */
uint8_t  MPU6050_StepProcess(int16_t ax, int16_t ay, int16_t az, uint32_t now_ms);

/* 步数存取 */
uint32_t MPU6050_GetSteps(void);
void     MPU6050_ResetSteps(void);

#endif /* __BSP_MPU6050_H */
