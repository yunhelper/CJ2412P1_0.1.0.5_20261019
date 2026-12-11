#ifndef __TEMP_RTC_I2C_H__
#define __TEMP_RTC_I2C_H__


/* HM8563 RTC 的读、写设备地址（8 位地址格式）。 */
#define ADDR_R  0xA3
#define ADDR_W 0xA2

/* 温度传感器的读、写设备地址（8 位地址格式）。 */
#define TEMP_ADDR_R  0x99
#define TEMP_ADDR_W 0x98

/* HM8563 RTC 时间寄存器地址。 */
#define REG_S        0x02
#define REG_MIN     0x03
#define REG_H        0x04
#define REG_D         0x05
#define REG_MOTH  0x07
#define REG_Y        0x08

/* 温度传感器高、低位数据寄存器地址。 */
#define TEMP_H  0x00
#define TEMP_L   0x10

/* RTC 时间字段；读写接口使用十进制字段值，年份为两位数。 */
struct RTC_Time
{
	unsigned char year;
	unsigned char month;
	unsigned char date;

	unsigned char hour;
	unsigned char minute;
	unsigned char second;
};

/* 温度原始数据的高位、低位字节及温度数值。 */
struct TEMP
{
	char temp_h;
	unsigned char temp_l;
	double temp;
};

/* 读取 HM8563 时间；当前实现中年份小于 22 时返回 1，否则返回 0。 */
extern int HM8563_read(struct RTC_Time *rtc_time);

/* 将时间写入 HM8563；当前实现返回 0，不传递底层 I2C 写入错误。 */
extern int HM8563_write(struct RTC_Time *rtc_time);

#endif /* __TEMP_RTC_I2C_H__ */

