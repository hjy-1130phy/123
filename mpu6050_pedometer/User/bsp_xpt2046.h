#ifndef __BSP_XPT2046_H
#define __BSP_XPT2046_H

#include "stm32f10x.h"

/* 野火指南者 3.2 寸电阻触摸屏（XPT2046），原理图第 5 页 JP8 液晶接口：
 *   23 DCLK   -> PE0
 *   24 CS#    -> PE2
 *   25 DIN    -> PE3  (MCU -> XPT2046)
 *   26 DOUT   -> PE4  (XPT2046 -> MCU)
 *   27 PENIRQ -> PE5  (触摸时低电平)
 * 用软件模拟 SPI，不占用硬件 SPI1。
 */
typedef struct {
    uint16_t raw_x;   /* 原始 X 值 (0~4095) */
    uint16_t raw_y;   /* 原始 Y 值 (0~4095) */
    uint16_t x;       /* 映射后屏幕 X 像素 (0~239) */
    uint16_t y;       /* 映射后屏幕 Y 像素 (0~319) */
} XPT2046_Coord_TypeDef;

void XPT2046_Init(void);
uint8_t XPT2046_IsTouched(void);              /* 1=按下, 0=松开 */
void XPT2046_ReadXY(XPT2046_Coord_TypeDef *coord);

#endif /* __BSP_XPT2046_H */
