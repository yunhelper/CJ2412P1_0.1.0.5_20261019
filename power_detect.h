#ifndef POWER_DETECT_H_
#define POWER_DETECT_H_

//发一次200ms高电平脉冲，通知fpga开启开门狗
//每2秒喂一次狗，喂狗持续200ms高电平脉冲
//高电平保持200ms______|--200ms--|______
#define GPIO20 20
#define GPIO22 22

#define WDG_EN     GPIO20
#define WDG_FEED  GPIO22


#define GPIO_BASE_ADDRESS 0x1fe10000
#define GPIO_ADDRESS_LEN 0x1000
void GPIO_map_init(void);
void power_detect_init(void);

#endif
