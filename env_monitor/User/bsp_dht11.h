#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/* DHT11 数据脚：PA4（用户接在 JP4 的 CS/A4 孔）
 *
 * 注意：PA4 不像板载 DHT11 接口 PE6 那样有场效应上拉电阻 R37。
 * 本驱动在"释放总线"时把 PA4 切到内部上拉输入(GPIO_Mode_IPU)，
 * 依靠 STM32 内部约 40kΩ 上拉维持空闲高电平，短线可以工作。
 * 若读数不稳，请在 PA4 与 3V3 之间外接一个 4.7kΩ 上拉电阻。
 */
#define DHT11_GPIO_PORT   GPIOA
#define DHT11_GPIO_PIN    GPIO_Pin_4
#define DHT11_GPIO_CLK    RCC_APB2Periph_GPIOA

typedef struct {
    uint8_t humi_int;   /* 湿度整数 */
    uint8_t humi_dec;   /* 湿度小数（DHT11 一般为 0） */
    uint8_t temp_int;   /* 温度整数 */
    uint8_t temp_dec;   /* 温度小数，Bit7=1 表示负温 */
    uint8_t check;      /* 校验字节 */
} DHT11_Data_TypeDef;

void DHT11_Init(void);
uint8_t DHT11_ReadData(DHT11_Data_TypeDef *dht);  /* 0 成功，1 失败 */

#endif /* __BSP_DHT11_H */
