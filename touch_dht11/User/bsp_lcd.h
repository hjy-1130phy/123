#ifndef __BSP_LCD_H
#define __BSP_LCD_H

#include "stm32f10x.h"

/* ILI9341 3.2寸屏，FSMC-NE1(Bank1)，16位并口，RS 接 FSMC_A16(PD11)
 * 命令地址：HADDR[25:1] = 0x6000 0000 >> 1 ；RS(A16)=0
 * 数据地址：A16=1 -> 0x6002 0000
 */
#define FSMC_LCD_CMD_ADDR   (*(volatile uint16_t *)0x60000000)
#define FSMC_LCD_DATA_ADDR  (*(volatile uint16_t *)0x60020000)

#define LCD_WIDTH   240
#define LCD_HEIGHT  320

/* RGB565 常用颜色 */
#define LCD_COLOR_BLACK   0x0000
#define LCD_COLOR_WHITE   0xFFFF
#define LCD_COLOR_RED     0xF800
#define LCD_COLOR_GREEN   0x07E0
#define LCD_COLOR_BLUE    0x001F
#define LCD_COLOR_YELLOW  0xFFE0
#define LCD_COLOR_CYAN    0x07FF
#define LCD_COLOR_MAGENTA 0xF81F

void LCD_Init(void);
void LCD_Clear(uint16_t color);
void LCD_DisplayString(uint16_t x, uint16_t y, const char *str, uint16_t color);
void LCD_DisplayChar(uint16_t x, uint16_t y, char ch, uint16_t color);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void LCD_FillRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawCross(uint16_t x, uint16_t y, uint16_t color);
/* index: 0=陈, 1=杰 */
void LCD_DisplayChinese(uint16_t x, uint16_t y, uint8_t index, uint16_t color);

#endif /* __BSP_LCD_H */
