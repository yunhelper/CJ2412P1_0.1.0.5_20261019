#ifndef POWER_DETECT_H_
#define POWER_DETECT_H_

/*
 * FPGA 看门狗控制：GPIO20 为使能脚，GPIO22 为喂狗信号。
 * 约每 2 秒输出一次约 200 ms 的高电平脉冲。
 */
#define GPIO20 20 /* GPIO 编号 20。 */
#define GPIO22 22 /* GPIO 编号 22。 */

#define WDG_EN     GPIO20 /* 看门狗使能 GPIO。 */
#define WDG_FEED  GPIO22 /* 看门狗喂狗脉冲 GPIO。 */


/* GPIO 寄存器映射的物理基地址和映射长度。 */
#define GPIO_BASE_ADDRESS 0x1fe10000
#define GPIO_ADDRESS_LEN 0x1000

/* 初始化 GPIO 寄存器映射。 */
void GPIO_map_init(void);

/* 初始化电源检测逻辑。 */
void power_detect_init(void);

#endif
