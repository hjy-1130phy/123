#include "bsp_lcd.h"
#include "bsp_delay_sw.h"
#include "font_8x16.h"
#include "cn_font.h"

/* ---------- 底层：FSMC 读写 ---------- */
static void LCD_WriteCmd(uint16_t cmd)
{
    FSMC_LCD_CMD_ADDR = cmd;
}

static void LCD_WriteData(uint16_t data)
{
    FSMC_LCD_DATA_ADDR = data;
}

/* ---------- FSMC GPIO 初始化 ----------
 * D0~D1 : PD14,PD15    D2~D3 : PD0,PD1
 * D4~D12: PE7~PE15     D13~D15: PD8,PD9,PD10
 * RS(A16): PD11    CS(NE1): PD7    WR(NWE): PD5    RD(NOE): PD4
 * RST: PE1    BLK(背光): PD12
 */
static void LCD_FSMC_Init(void)
{
    GPIO_InitTypeDef gpio;
    FSMC_NORSRAMInitTypeDef fsmc;
    FSMC_NORSRAMTimingInitTypeDef timing;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_AFIO, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);

    /* 数据线 PD0,PD1,PD8,PD9,PD10,PD14,PD15 */
    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_8 | GPIO_Pin_9 |
                    GPIO_Pin_10 | GPIO_Pin_14 | GPIO_Pin_15;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &gpio);

    /* 数据线 PE7~PE15 */
    gpio.GPIO_Pin = GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 |
                    GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOE, &gpio);

    /* 控制线 PD4(RD) PD5(WR) PD7(CS) PD11(RS) */
    gpio.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_7 | GPIO_Pin_11;
    GPIO_Init(GPIOD, &gpio);

    /* 背光 PD12：推挽输出，点亮 */
    gpio.GPIO_Pin  = GPIO_Pin_12;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &gpio);
    GPIO_SetBits(GPIOD, GPIO_Pin_12);

    /* 复位 PE1：推挽输出 */
    gpio.GPIO_Pin  = GPIO_Pin_1;
    GPIO_Init(GPIOE, &gpio);

    /* FSMC 时序（写周期为主，参数按指南者常用值） */
    timing.FSMC_AddressSetupTime      = 0x02;
    timing.FSMC_AddressHoldTime       = 0x00;
    timing.FSMC_DataSetupTime         = 0x05;
    timing.FSMC_BusTurnAroundDuration = 0x00;
    timing.FSMC_CLKDivision           = 0x00;
    timing.FSMC_DataLatency           = 0x00;
    timing.FSMC_AccessMode            = FSMC_AccessMode_B;

    fsmc.FSMC_Bank                 = FSMC_Bank1_NORSRAM1;
    fsmc.FSMC_DataAddressMux       = FSMC_DataAddressMux_Disable;
    fsmc.FSMC_MemoryType           = FSMC_MemoryType_NOR;
    fsmc.FSMC_MemoryDataWidth      = FSMC_MemoryDataWidth_16b;
    fsmc.FSMC_BurstAccessMode      = FSMC_BurstAccessMode_Disable;
    fsmc.FSMC_AsynchronousWait     = FSMC_AsynchronousWait_Disable;
    fsmc.FSMC_WaitSignalPolarity   = FSMC_WaitSignalPolarity_Low;
    fsmc.FSMC_WrapMode             = FSMC_WrapMode_Disable;
    fsmc.FSMC_WaitSignalActive     = FSMC_WaitSignalActive_BeforeWaitState;
    fsmc.FSMC_WriteOperation       = FSMC_WriteOperation_Enable;
    fsmc.FSMC_WaitSignal           = FSMC_WaitSignal_Disable;
    fsmc.FSMC_ExtendedMode         = FSMC_ExtendedMode_Disable;
    fsmc.FSMC_WriteBurst           = FSMC_WriteBurst_Disable;
    fsmc.FSMC_ReadWriteTimingStruct = &timing;
    fsmc.FSMC_WriteTimingStruct     = &timing;

    FSMC_NORSRAMInit(&fsmc);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

/* ---------- ILI9341 初始化序列 ---------- */
static void LCD_Reset(void)
{
    GPIO_ResetBits(GPIOE, GPIO_Pin_1);
    Delay_ms_sw(50);
    GPIO_SetBits(GPIOE, GPIO_Pin_1);
    Delay_ms_sw(120);
}

static void LCD_ILI9341_Init(void)
{
    LCD_WriteCmd(0xCF); LCD_WriteData(0x00); LCD_WriteData(0x83); LCD_WriteData(0x30);
    LCD_WriteCmd(0xED); LCD_WriteData(0x64); LCD_WriteData(0x03); LCD_WriteData(0x12); LCD_WriteData(0x81);
    LCD_WriteCmd(0xE8); LCD_WriteData(0x85); LCD_WriteData(0x01); LCD_WriteData(0x00);
    LCD_WriteCmd(0xCB); LCD_WriteData(0x39); LCD_WriteData(0x2C); LCD_WriteData(0x00); LCD_WriteData(0x34); LCD_WriteData(0x02);
    LCD_WriteCmd(0xF7); LCD_WriteData(0x20);
    LCD_WriteCmd(0xEA); LCD_WriteData(0x00); LCD_WriteData(0x00);

    LCD_WriteCmd(0xC0); LCD_WriteData(0x1B);          /* Power control VRH[5:0] */
    LCD_WriteCmd(0xC1); LCD_WriteData(0x12);          /* SAPS/BT */
    LCD_WriteCmd(0xC5); LCD_WriteData(0x26); LCD_WriteData(0x36);  /* VCM */
    LCD_WriteCmd(0xC7); LCD_WriteData(0x1E);          /* VCOM offset */

    LCD_WriteCmd(0x36); LCD_WriteData(0x48);          /* 横屏 320x240, BGR */
    LCD_WriteCmd(0x3A); LCD_WriteData(0x55);          /* 16bit/pixel */

    LCD_WriteCmd(0xB1); LCD_WriteData(0x00); LCD_WriteData(0x18);
    LCD_WriteCmd(0xF2); LCD_WriteData(0x08);          /* 3Gamma enable */
    LCD_WriteCmd(0x26); LCD_WriteData(0x01);          /* gamma curve */

    /* 正 gamma */
    LCD_WriteCmd(0xE0);
    LCD_WriteData(0x1F); LCD_WriteData(0x1A); LCD_WriteData(0x18); LCD_WriteData(0x0A);
    LCD_WriteData(0x0F); LCD_WriteData(0x0B); LCD_WriteData(0x08); LCD_WriteData(0x21);
    LCD_WriteData(0xA4); LCD_WriteData(0xA3); LCD_WriteData(0xA0); LCD_WriteData(0xA4);
    LCD_WriteData(0xA7); LCD_WriteData(0xB3); LCD_WriteData(0xB5); LCD_WriteData(0x1F);
    /* 负 gamma */
    LCD_WriteCmd(0xE1);
    LCD_WriteData(0x00); LCD_WriteData(0x07); LCD_WriteData(0x09); LCD_WriteData(0x04);
    LCD_WriteData(0x0B); LCD_WriteData(0x0C); LCD_WriteData(0x12); LCD_WriteData(0x1E);
    LCD_WriteData(0x5B); LCD_WriteData(0x5C); LCD_WriteData(0x5F); LCD_WriteData(0x5B);
    LCD_WriteData(0x58); LCD_WriteData(0x4C); LCD_WriteData(0x4A); LCD_WriteData(0x00);

    LCD_WriteCmd(0x11); Delay_ms_sw(120);                /* Sleep out */
    LCD_WriteCmd(0x29);                               /* Display on */
}

/* 设置窗口（横屏：X 0~319，Y 0~239） */
static void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    LCD_WriteCmd(0x2A);
    LCD_WriteData(x0 >> 8); LCD_WriteData(x0 & 0xFF);
    LCD_WriteData(x1 >> 8); LCD_WriteData(x1 & 0xFF);

    LCD_WriteCmd(0x2B);
    LCD_WriteData(y0 >> 8); LCD_WriteData(y0 & 0xFF);
    LCD_WriteData(y1 >> 8); LCD_WriteData(y1 & 0xFF);

    LCD_WriteCmd(0x2C);
}

void LCD_Init(void)
{
    LCD_FSMC_Init();
    LCD_Reset();
    LCD_ILI9341_Init();
    LCD_Clear(LCD_COLOR_BLACK);
}

void LCD_Clear(uint16_t color)
{
    uint32_t i;
    LCD_SetWindow(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
    for (i = 0; i < (uint32_t)LCD_WIDTH * LCD_HEIGHT; i++)
    {
        LCD_WriteData(color);
    }
}

/* 显示单个 8x16 字符 */
void LCD_DisplayChar(uint16_t x, uint16_t y, char ch, uint16_t color)
{
    uint8_t row, col;
    const unsigned char *p;

    if (ch < 0x20 || ch > 0x7E)
    {
        ch = ' ';
    }
    p = g_font_8x16[(uint8_t)(ch - 0x20)];

    LCD_SetWindow(x, y, x + 7, y + 15);
    for (row = 0; row < 16; row++)
    {
        for (col = 0; col < 8; col++)
        {
            if (p[row] & (0x80 >> col))
            {
                LCD_WriteData(color);
            }
            else
            {
                LCD_WriteData(LCD_COLOR_BLACK);
            }
        }
    }
}

/* 显示字符串，字符宽 8、高 16 */
void LCD_DisplayString(uint16_t x, uint16_t y, const char *str, uint16_t color)
{
    while (*str != '\0')
    {
        LCD_DisplayChar(x, y, *str, color);
        x += 8;
        if (x + 8 > LCD_WIDTH)
        {
            x = 0;
            y += 16;
        }
        str++;
    }
}

/* 显示一个 16x16 汉字（index: 0=陈, 1=杰） */
void LCD_DisplayChinese(uint16_t x, uint16_t y, uint8_t index, uint16_t color)
{
    uint8_t row, col;
    const unsigned char *p;

    if (index > 1)
    {
        return;
    }
    p = g_cn_font[index];

    LCD_SetWindow(x, y, x + 15, y + 15);
    for (row = 0; row < 16; row++)
    {
        for (col = 0; col < 16; col++)
        {
            if (p[row * 2 + (col >> 3)] & (0x80 >> (col & 0x07)))
            {
                LCD_WriteData(color);
            }
            else
            {
                LCD_WriteData(LCD_COLOR_BLACK);
            }
        }
    }
}

/* 画一个点 */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_SetWindow(x, y, x, y);
    LCD_WriteData(color);
}

/* 填充矩形 */
void LCD_FillRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    uint32_t i;
    uint32_t n;
    if (x0 > x1) { uint16_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { uint16_t t = y0; y0 = y1; y1 = t; }
    LCD_SetWindow(x0, y0, x1, y1);
    n = (uint32_t)(x1 - x0 + 1) * (uint32_t)(y1 - y0 + 1);
    for (i = 0; i < n; i++)
    {
        LCD_WriteData(color);
    }
}

/* 画十字光标（用于触摸位置指示） */
void LCD_DrawCross(uint16_t x, uint16_t y, uint16_t color)
{
    const uint16_t len = 8;
    uint16_t x0 = (x > len) ? (x - len) : 0;
    uint16_t x1 = (x + len < LCD_WIDTH)  ? (x + len)  : (LCD_WIDTH - 1);
    uint16_t y0 = (y > len) ? (y - len) : 0;
    uint16_t y1 = (y + len < LCD_HEIGHT) ? (y + len) : (LCD_HEIGHT - 1);
    LCD_FillRect(x0, y, x1, y, color);
    LCD_FillRect(x, y0, x, y1, color);
}
