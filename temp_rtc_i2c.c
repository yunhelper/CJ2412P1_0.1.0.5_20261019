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

#define I2C_M_WT				0x0000	/* write data, from master to slave */
#define I2C_M_RD				0x0001	/* read data, from slave to master */
#define I2C_ADDR (0x48>>1)
#define I2C_ADDR_16BIT  1  // 1:16bit i2c_addr 0:8bit i2c_addr
#define I2C_RETRIES         0x0701   /*ÉèÖÃÊÕ²»µ½ACKÊ±µÄÖØÊÔ´ÎÊı              */ 
#define I2C_TIMEOUT         0x0702   /*  ÉèÖÃ³¬Ê±Ê±ÏŞµÄjiffies                  */ 
#define I2C_SLAVE           0x0703   /*ÉèÖÃ´Ó»úµØÖ·                           */ 
#define I2C_SLAVE_FORCE     0x0706   /*  Ç¿ÖÆÉèÖÃ´Ó»úµØÖ·                       */ 
#define I2C_TENBIT          0x0704   /*Ñ¡ÔñµØÖ·Î»³¤:=0 for 7bit , != 0 for 10 bit */ 
#define I2C_FUNCS           0x0705   /*»ñÈ¡ÊÊÅäÆ÷Ö§³ÖµÄ¹¦ÄÜ                      */ 
#define I2C_RDWR            0x0707   /*Combined R/W transfer (one STOP only)  */ 
#define I2C_PEC             0x0708   /* != 0 to use PEC with SMBus            */ 
#define I2C_SMBUS           0x0720  /*SMBus transfer                         */ 
#define I2C_SMBUS_BYTE_DATA	    2 
#define I2C_SMBUS_READ				1
#define I2C_SMBUS_WRITE			0
#define I2C_SMBUS_BLOCK_DATA	    5
#define I2C_SMBUS_I2C_BLOCK_DATA	8
#define I2C_SMBUS_BLOCK_MAX	32

// exact-width types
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
	u16 addr;	/* slave address			*/
	u16 flags;
	u16 len;		/* msg length				*/
	u8 *buf;		/* pointer to msg data			*/
} ;

/* In ./include/linux/i2c-dev.h */
struct i2c_rdwr_ioctl_data {   
 /* pointers to i2c_msgs                 */ 
   struct i2c_msg  *msgs;   
 /* number of i2c_msgs                   */
   u32 nmsgs;
};

int Standard_i2c_open(int index)
{
	char dev_name[32];

	sprintf(dev_name, "/dev/i2c-%d", index);

	return open(dev_name, O_RDWR);
}

/*
*è¯»å–8bitå­—èŠ‚
*è¾“å…¥ï¼šæ€»çº¿å‚æ•°ã€è®¾å¤‡åœ°å€ã€å¯„å­˜å™¨åœ°å€ã€å­—èŠ‚å·
*è¾“å‡ºï¼š-1ï¼šå¼‚å¸¸ ï¼Œé0æ•°ï¼šå¼‚å¸¸
*		0ï¼šæ­£å¸¸
*/
unsigned char  read_8bit_i2c(int bus_index, unsigned char device_addr/*8bits*/, unsigned char register_addr, int byte_number)
{
	struct i2c_smbus_ioctl_data ioctl_data;
	union i2c_smbus_data smbus_data;
	int ret_val = -1;
	int i2c_dev_fd = -1;
	int index = 1;



	/**/
	i2c_dev_fd = Standard_i2c_open(bus_index);
	if(i2c_dev_fd < 0)
	{
		printf("standard_i2c_read Standard_i2c_open Failed\n");
		goto _OVER_;
	}
	/*set address*/
	ioctl(i2c_dev_fd, I2C_TENBIT, 0);
	if(ioctl(i2c_dev_fd, I2C_SLAVE_FORCE, (device_addr >> 1) & 0x7f) < 0)
	{
		perror("i2c ioctl:");
		printf("standard_i2c_read ioctl(I2C_SLAVE) Failed\n");
		goto _OVER_;
	}

	/**/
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
*å†™å…¥8bitå­—èŠ‚
*è¾“å…¥ï¼šæ€»çº¿å‚æ•°ã€è®¾å¤‡åœ°å€ã€å¯„å­˜å™¨åœ°å€ã€å­—èŠ‚å·
*è¾“å‡ºï¼š-1ï¼šå¼‚å¸¸ ï¼Œé0æ•°ï¼šå¼‚å¸¸
*		0ï¼šæ­£å¸¸
*/

int write_8bit_i2c(int bus_index, unsigned char device_addr/*8bits*/, unsigned char register_addr, unsigned char data, int byte_number)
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

	/*set address*/
	ioctl(i2c_dev_fd, I2C_TENBIT, 0);
	if(ioctl(i2c_dev_fd, I2C_SLAVE_FORCE, (device_addr >> 1) & 0x7f) < 0)
	{
		perror("i2c ioctl:");
		printf("standard_i2c_write ioctl(I2C_SLAVE) Failed\n");
		goto _OVER_;
	}

	/**/
	smbus_data.block[0] = (unsigned char)byte_number;
	for(index = 0; index < byte_number; index ++)
	{
		smbus_data.block[index + 1] = data;
	}
	/**/
	ioctl_data.read_write = I2C_SMBUS_WRITE;
	ioctl_data.command = register_addr;
	ioctl_data.size = I2C_SMBUS_I2C_BLOCK_DATA;
	ioctl_data.data = &smbus_data;
	/**/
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

int usage(char *pname)
{
	printf("%s <8/16> <dev> <reg> [value]\n", pname);
	return 0;
}

/* read ./iis 16 0x24 0x0111 */
/* write ./iis 16 0x24 0x0111 0x3 */
int HM8563_read(struct RTC_Time *rtc_time)
{
	
	int ret = 0;
	unsigned char value;
	value = (0x7F&read_8bit_i2c(0, ADDR_R,REG_S, 1));
	rtc_time->second = ((value&0x70)>>4)*10 + (value & 0x0F);
	value = (0x7F&read_8bit_i2c(0, ADDR_R,REG_MIN, 1));
	rtc_time->minute = ((value&0x70)>>4)*10 + (value & 0x0F);
	value = (0x3F&read_8bit_i2c(0, ADDR_R,REG_H, 1));

	//24Ğ¡Ê±ÖÆ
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
 * 	@brief	Ğ´Ê±¼äµ½RTC
 * */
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



