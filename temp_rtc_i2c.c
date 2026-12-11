#include "temp_rtc_i2c.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define I2C_M_WT				0x0000	/* 主机向从机写入数据。 */
#define I2C_M_RD				0x0001	/* 主机从从机读取数据。 */
#define I2C_ADDR (0x48>>1)
#define I2C_ADDR_16BIT  1  // 地址宽度配置：1 表示 16 位，0 表示 8 位。
#define I2C_RETRIES         0x0701   /* 设置无应答时的重试次数。 */
#define I2C_TIMEOUT         0x0702   /* 设置 I2C 超时时间（内核 jiffies）。 */
#define I2C_SLAVE           0x0703   /* 设置从设备地址。 */
#define I2C_SLAVE_FORCE     0x0706   /* 强制设置从设备地址。 */
#define I2C_TENBIT          0x0704   /* 选择 7 位或 10 位从设备地址模式。 */
#define I2C_FUNCS           0x0705   /* 查询适配器支持的功能。 */
#define I2C_RDWR            0x0707   /* 执行组合读写传输，可在结束时产生一次 STOP。 */
#define I2C_PEC             0x0708   /* 启用 SMBus 数据包错误校验。 */
#define I2C_SMBUS           0x0720   /* 执行 SMBus 传输。 */
#define I2C_SMBUS_BYTE_DATA	    2 
#define I2C_SMBUS_READ				1
#define I2C_SMBUS_WRITE			0
#define I2C_SMBUS_BLOCK_DATA	    5
#define I2C_SMBUS_I2C_BLOCK_DATA	8
#define I2C_SMBUS_BLOCK_MAX	32

/* 常用整数和浮点类型别名。 */
typedef char			s8;
typedef short			s16;
typedef int				s32;
typedef unsigned char	u8;
typedef unsigned short	u16;
typedef unsigned int	u32;
typedef float			f32;
typedef double			f64;

union i2c_smbus_data {
	unsigned char byte;
	unsigned short word;
	unsigned char block[I2C_SMBUS_BLOCK_MAX + 2];
};

struct i2c_smbus_ioctl_data {
	char read_write;
	unsigned char command;
	int size;
	union i2c_smbus_data *data;
};

struct i2c_msg {
	u16 addr;	/* 从设备地址。 */
	u16 flags;
	u16 len;		/* 消息数据长度。 */
	u8 *buf;		/* 消息数据缓冲区。 */
} ;

/* 与 Linux i2c-dev 接口兼容的组合传输请求结构。 */
struct i2c_rdwr_ioctl_data {   
 /* i2c_msg 消息数组。 */
   struct i2c_msg  *msgs;   
 /* 消息数组中的元素数量。 */
   u32 nmsgs;
};

/* 以读写方式打开指定编号的 I2C 设备节点；成功返回文件描述符，失败返回 -1。 */
int Standard_i2c_open(int index)
{
	char dev_name[32];

	sprintf(dev_name, "/dev/i2c-%d", index);

	return open(dev_name, O_RDWR);
}

/*
 * 从指定 I2C 设备的寄存器读取数据。
 * bus_index：I2C 总线编号；device_addr：8 位格式的设备地址；
 * register_addr：寄存器地址；byte_number：请求读取的字节数。
 * 返回读取结果的第一个字节。当前接口未单独返回传输错误码。
 */
unsigned char  read_8bit_i2c(int bus_index, unsigned char device_addr/*8 位格式的设备地址*/, unsigned char register_addr, int byte_number)
{
	struct i2c_smbus_ioctl_data ioctl_data;
	union i2c_smbus_data smbus_data;
	int ret_val = -1;
	int i2c_dev_fd = -1;
	int index = 1;



	/* 打开指定的 I2C 总线设备。 */
	i2c_dev_fd = Standard_i2c_open(bus_index);
	if(i2c_dev_fd < 0)
	{
		printf("standard_i2c_read Standard_i2c_open Failed\n");
		goto _OVER_;
	}
	/* 配置从设备地址。 */
	ioctl(i2c_dev_fd, I2C_TENBIT, 0);
	if(ioctl(i2c_dev_fd, I2C_SLAVE_FORCE, (device_addr >> 1) & 0x7f) < 0)
	{
		perror("i2c ioctl:");
		printf("standard_i2c_read ioctl(I2C_SLAVE) Failed\n");
		goto _OVER_;
	}

	/* 设置 SMBus I2C 块读取请求。 */
	smbus_data.block[0] = (unsigned char)byte_number;

	ioctl_data.read_write = I2C_SMBUS_READ;
	ioctl_data.command = register_addr;
	ioctl_data.size = I2C_SMBUS_I2C_BLOCK_DATA;
	ioctl_data.data = &smbus_data;
	if(ioctl(i2c_dev_fd, I2C_SMBUS, &ioctl_data) != 0)
	{
		printf("standard_i2c_read ioctl(I2C_SMBUS) Failed(%d)\n", bus_index);
		goto _OVER_;
	}

	if(smbus_data.block[0] != byte_number)
	{
		printf("standard_i2c_read ioctl read Failed(%d)(%d)\n", smbus_data.block[0], byte_number);
		goto _OVER_;
	}
	#if 0
	for(index = 0; index < byte_number; index ++)
	{
		pBuffer[index] = smbus_data.block[index + 1];
	}
	#endif

_OVER_:
	if(i2c_dev_fd >= 0)
	{
		close(i2c_dev_fd);
	}
	
	return smbus_data.block[1];
}

/*
 * 向指定 I2C 设备的寄存器写入数据。
 * bus_index：I2C 总线编号；device_addr：8 位格式的设备地址；
 * register_addr：寄存器地址；data：待写入的字节；byte_number：写入字节数。
 * 返回 0 表示传输成功，-1 表示打开设备、设置地址或传输失败。
 */
int write_8bit_i2c(int bus_index, unsigned char device_addr/*8 位格式的设备地址*/, unsigned char register_addr, unsigned char data, int byte_number)
{
	struct i2c_smbus_ioctl_data ioctl_data;
	union i2c_smbus_data smbus_data;
	int ret_val = -1;
	int i2c_dev_fd = -1;
	int index = 0;



	i2c_dev_fd = Standard_i2c_open(bus_index);
	if(i2c_dev_fd < 0)
	{
		printf("standard_i2c_write Standard_i2c_open Failed\n");
		goto _OVER_;
	}

	/* 配置从设备地址。 */
	ioctl(i2c_dev_fd, I2C_TENBIT, 0);
	if(ioctl(i2c_dev_fd, I2C_SLAVE_FORCE, (device_addr >> 1) & 0x7f) < 0)
	{
		perror("i2c ioctl:");
		printf("standard_i2c_write ioctl(I2C_SLAVE) Failed\n");
		goto _OVER_;
	}

	/* 按请求长度填充待写入的数据块。 */
	smbus_data.block[0] = (unsigned char)byte_number;
	for(index = 0; index < byte_number; index ++)
	{
		smbus_data.block[index + 1] = data;
	}
	/* 设置 SMBus I2C 块写入请求。 */
	ioctl_data.read_write = I2C_SMBUS_WRITE;
	ioctl_data.command = register_addr;
	ioctl_data.size = I2C_SMBUS_I2C_BLOCK_DATA;
	ioctl_data.data = &smbus_data;
	if(ioctl(i2c_dev_fd, I2C_SMBUS, &ioctl_data) != 0)
	{
		printf("standard_i2c_write ioctl(I2C_SMBUS) Failed(%d)\n", index);
		goto _OVER_;
	}

	ret_val = 0;

_OVER_:
	if(i2c_dev_fd >= 0)
	{
		close(i2c_dev_fd);
	}
	
	return ret_val;
}

/* 输出命令行参数格式。 */
int usage(char *pname)
{
	printf("%s <8/16> <dev> <reg> [value]\n", pname);
	return 0;
}

/* 命令行示例：读取寄存器 ./iis 16 0x24 0x0111；写入寄存器 ./iis 16 0x24 0x0111 0x3。 */
/*
 * 从 HM8563 RTC 读取时间寄存器并将 BCD 值转换为十进制。
 * RTC 年份小于 22 时返回 1，否则返回 0。
 */
int HM8563_read(struct RTC_Time *rtc_time)
{
	
	int ret = 0;
	unsigned char value;
	value = (0x7F&read_8bit_i2c(0, ADDR_R,REG_S, 1));
	rtc_time->second = ((value&0x70)>>4)*10 + (value & 0x0F);
	value = (0x7F&read_8bit_i2c(0, ADDR_R,REG_MIN, 1));
	rtc_time->minute = ((value&0x70)>>4)*10 + (value & 0x0F);
	value = (0x3F&read_8bit_i2c(0, ADDR_R,REG_H, 1));

	// 按 24 小时制解码小时寄存器。
	{

		rtc_time->hour = 10*((value&0x30)>>4) + (value & 0x0F);
	}
	value = (0x3F&read_8bit_i2c(0, ADDR_R,REG_D, 1));
	rtc_time->date = 10*((value&0x30)>>4) + (value&0x0F);
	value = (0x1F&read_8bit_i2c(0, ADDR_R,REG_MOTH, 1));
	rtc_time->month = 10*((value&0x10)>>4) + (value&0x0F);
	value = (read_8bit_i2c(0, ADDR_R, REG_Y, 1));
	rtc_time->year = 10*((value&0xF0)>>4) + (value&0x0F);

	if(rtc_time->year < 22)
	{
		ret = 1;
	}
		
	printf("read rtc time:\n %02d-%02d-%02d %02d:%02d:%02d \n",
			rtc_time->year, rtc_time->month, rtc_time->date, rtc_time->hour, rtc_time->minute, rtc_time->second);

	return ret;
}

/*
 * 将 RTC_Time 中的年月日时分秒按 BCD 格式写入 HM8563 RTC。
 * 当前实现返回 0，未传递底层 I2C 写入操作的错误状态。
 */
int HM8563_write(struct RTC_Time *rtc_time)
{
	
	int ret = 0;
	unsigned char value;
	//printf("write rtc time \n");

	value = ((((rtc_time->second/10) << 4) | (rtc_time->second%10)) & 0x7F);
	write_8bit_i2c(0, ADDR_W,REG_S,value, 1);

	value = ((((rtc_time->minute/10) << 4) | (rtc_time->minute%10)) & 0x7F);
	write_8bit_i2c(0, ADDR_W,REG_MIN,value, 1);

	value = ((((rtc_time->hour/10) << 4) | (rtc_time->hour%10)) & 0x3F);
	write_8bit_i2c(0, ADDR_W,REG_H,value, 1);

	value = ((((rtc_time->date/10) << 4) | (rtc_time->date%10)) & 0x3F);
	write_8bit_i2c(0, ADDR_W,REG_D,value, 1);

	value = ((((rtc_time->month/10) << 4) | (rtc_time->month%10)) & 0x1F);
	write_8bit_i2c(0, ADDR_W,REG_MOTH,value, 1);

	value = ((rtc_time->year/10) << 4) | (rtc_time->year%10);
	write_8bit_i2c(0, ADDR_W,REG_Y,value, 1);


	return ret;
}



