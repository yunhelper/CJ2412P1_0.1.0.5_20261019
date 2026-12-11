/* 本地总线模块：控制 FPGA 采集、处理 CAN 帧并写入记录文件。 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <errno.h>
#include <time.h>
#include <sys/time.h>
#include <pthread.h>

#include "temp_rtc_i2c.h"
#include "local_bus.h"
#include "file_manage.h"
#include "power_detect.h"
//#include "protocol.h"
#include "ringBuffer.h"
#include "time_handle.h"

#define AKNW_PARAM			0x02

#define HARDWARE_INQUIRE	0x70
#define SOFT_INQUIRE		0x71
#define ERROR_INQUIRE		0x72
#define WORKSTATE_INQUIRE	0x73
#define SET_DATA_INQUIRE	0x74
#define WORKDATA_INQUIRE	0x75

#define TIME_SET1			0x80
#define TIME_SET2			0x85
#define TIME_SET3			0xB0
#define TIME_SET4			0xB7

unsigned char CanImportContent[RECV_BUFFER_MAXLEN] = {0};
RING_BUFFER_INFO CanImportRingBuffer;

extern unsigned char can_send_flag;
// 帧类型标记：远程帧或数据帧。
int soy_num=0;  
// 帧格式标记：扩展帧或标准帧。
int bot_num=0;  

unsigned char g_start_flag=0;

long long start_second=0;



pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
extern int time_now_power;

int g_write_block_size=0;
unsigned char can_buff[1][CAN_BUFF_SIZE]={0};
unsigned char all_write_flag=0;

unsigned char can_head[10][3]=
{
	{0x11,0x11,0x11},
	{0x22,0x22,0x22},
	{0x33,0x33,0x33},
	{0x44,0x44,0x44},
	{0x55,0x55,0x55},

	{0x66,0x66,0x66},
	{0x77,0x77,0x77},
	{0x88,0x88,0x88},
	{0x99,0x99,0x99},
	{0xaa,0xaa,0xaa}
};

can_recv_id_t can_recv_id = {0};
can_send_id_t can_send_id = {0};

device_error_t device_err = {0};

#pragma pack(1)
struct can_frame
{
	unsigned int time_s; /* CAN 时间戳的秒部分。 */
	unsigned int time_ms; /* CAN 时间戳的子秒部分。 */
	
	unsigned char channel; /* CAN 通道号。 */
	unsigned int frame_id; /* CAN 帧标识符。 */
	unsigned char frame_x; /* 扩展帧标记。 */
	unsigned char frame_Rx[2]; /* 接收方向标记。 */
	unsigned char frame_d; /* 数据帧或远程帧标记。 */
	
	unsigned char frame_lenth; /* 数据域长度。 */
    long data; /* CAN 数据域。 */
	
};
#pragma pack()

long long recv_time_s = 0;
//unsigned short recv_time_ms = 0;
unsigned char time_set_flag = 0;


/* 寄存器映射参数访问的互斥量。 */
pthread_mutex_t map_mutex = PTHREAD_MUTEX_INITIALIZER;

static map_param_t map_param_data = {
		0,
		PTHREAD_MUTEX_INITIALIZER,
		PTHREAD_MUTEX_INITIALIZER,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		0,
		0,
};

/* 全局寄存器映射控制参数。 */
map_param_t map_param_ctrl = {
		0,
		PTHREAD_MUTEX_INITIALIZER,
		PTHREAD_MUTEX_INITIALIZER,
		{NULL},
		0,
		0,
};

/* 函数声明。 */
int map_open(map_param_t *map_param, unsigned int phy_address, unsigned int length);

/* 初始化物理内存映射和各通道寄存器地址。 */
void map_init(void)
{
	pthread_mutex_init(&map_param_data.read_mutex, NULL);
	pthread_mutex_init(&map_param_data.write_mutex, NULL);


	if(access("/dev/mem", F_OK) != 0)
	{
		printf("/dev/mem file not exit! File:%s, Line:%d \n", __FILE__, __LINE__);
		return;
	}
	/* 打开物理内存设备，以访问 FPGA 寄存器。 */

	map_param_data.map_fd = open("/dev/mem", O_RDWR | O_SYNC);
	if(map_param_data.map_fd < 0)
	{
		sleep(3);
		map_param_data.map_fd = open("/dev/mem", O_RDWR | O_SYNC);
		if(map_param_data.map_fd < 0)
		{
			printf("open /dev/mem error! File:%s, Line:%d \n", __FILE__, __LINE__);
			return;
		}
	}
	map_open(&map_param_data, BASE_ADDRESS, ADDRESS_LEN);
	map_param_data.map_address[1]  = map_param_data.map_address[0] + 1*CHANNEL_SIZE;
	map_param_data.map_address[2]  = map_param_data.map_address[0] + 2*CHANNEL_SIZE;
	map_param_data.map_address[3]  = map_param_data.map_address[0] + 3*CHANNEL_SIZE;
	map_param_data.map_address[4]  = map_param_data.map_address[0] + 4*CHANNEL_SIZE;
	map_param_data.map_address[5]  = map_param_data.map_address[0] + 5*CHANNEL_SIZE;
	map_param_data.map_address[6]  = map_param_data.map_address[0] + 6*CHANNEL_SIZE;
	map_param_data.map_address[7]  = map_param_data.map_address[0] + 7*CHANNEL_SIZE;
	map_param_data.map_address[8]  = map_param_data.map_address[0] + 8*CHANNEL_SIZE;
	map_param_data.map_address[9]  = map_param_data.map_address[0] + 9*CHANNEL_SIZE;
	map_param_data.map_address[10]  = map_param_data.map_address[0] + 10*CHANNEL_SIZE;
	map_param_data.map_address[11]  = map_param_data.map_address[0] + 11*CHANNEL_SIZE;
	map_param_data.map_address[12]  = map_param_data.map_address[0] + 12*CHANNEL_SIZE;
	close(map_param_data.map_fd);

}

/* 将指定物理地址范围映射到进程地址空间。 */
int map_open(map_param_t *map_param, unsigned int phy_address, unsigned int length)
{
	unsigned int page_size;

	if(length == 0)
	{
		return -1;
	}



	if(map_param->map_fd <= 0)
	{
		map_param->map_fd = open("/dev/mem", O_RDWR | O_SYNC);
		if(map_param->map_fd < 0)
		{
			printf("open /dev/mem error! File:%s, Line:%d \n", __FILE__, __LINE__);
			return -1;
		}
	}

	/* 将映射长度按 DDR 页大小向上对齐。 */
	
	if(map_param->page_size == 0)
	{
		page_size = getpagesize();
		map_param->page_size = page_size;
	}
	else
	{
		page_size = map_param->page_size;
	}

	if(length%page_size && page_size)
	{
		map_param->map_size = (length/page_size + 1)*page_size;
	}
	else
	{
		map_param->map_size = length;
	}
	map_param->map_address[0] = mmap(NULL, map_param->map_size, PROT_READ|PROT_WRITE, MAP_SHARED|MAP_LOCKED|MAP_FILE, map_param->map_fd, phy_address);
	//MAP_SHARED
	if(map_param->map_address[0] == MAP_FAILED)
	{
		sleep(3);
		close(map_param->map_fd);

		map_init();
		map_param->map_address[0] = mmap(NULL, map_param->map_size, PROT_READ|PROT_WRITE, MAP_SHARED|MAP_LOCKED|MAP_FILE, map_param->map_fd, phy_address);

		if(map_param->map_address[0] == MAP_FAILED)
		{
			printf("mmap error��File:%s, Line:%d \n", __FILE__, __LINE__);
			close(map_param->map_fd);
			return -1;
		}
	}

    usleep(100);
	return 0;
}



/* 从寄存器映射地址读取一个 16 位数值。 */
unsigned short read_reg_single(unsigned int reg)
{
	unsigned short val;
	volatile unsigned short *point = NULL;
	int rst;

	point = (volatile unsigned short *)(map_param_data.map_address[0]+reg);
	val = *point;
	return val;
}


/* 上电初始化采集逻辑，并按配置设置 CAN 波特率。 */
void StartCapture_power_on(int set_bps)
{
	unsigned short status_reg,count = 1000;
	g_start_flag=1;
    // 等待 LIO 初始化完成后再配置并启动 CAN 采集。
    while(count--)
    {
	    if(0x2401 == read_reg_single(LIO_STATUS))
	    {
            printf("LIO init success!\n");
            break;
	    }
    }
    read_reg_single(RESET_REG_OFFSET);
	//pjx,20261008
	#if 1
	//usleep(5000);
	// 配置 CAN 波特率。
	printf(" ---------------------------set_bps=%d ",set_bps);
	switch(set_bps)
		{
			// 1000、800、666 和 500 kbit/s 均配置为 500 kbit/s。
			case 1000:
			case 800:
			case 666:
			case 500:
				read_reg_single(SET_BPS_500);
				device_err.can_param_error = 0;
				break;
			// 250 和 200 kbit/s 均配置为 250 kbit/s。
			case 250:
			case 200:
				read_reg_single(SET_BPS_250);
				device_err.can_param_error = 0;
				break;
			// 其他未列出的波特率使用默认值 250 kbit/s。
			default :
    			printf("set bps error  use default bps 250\n");
				device_err.can_param_error = 1;
    			read_reg_single(SET_BPS_250);
				break;
		}
	#endif
	usleep(100000);
	// 读取启动寄存器以开始采集。
	read_reg_single(START_REG_OFFSET);
	device_err.can_channel_error = 0;
	
	//return;
}


/* 启动采集。读取启动寄存器后开始 FPGA 数据采集。 */
void StartCapture(void)
{
	unsigned short status_reg;
	g_start_flag=1;
	// 读取启动寄存器以触发采集。
	status_reg=read_reg_single(START_REG_OFFSET);
	return;
}

/* 停止采集，并等待 FPGA 将 FIFO 中的数据推送完成。 */

void StopCapture(void)
{
	unsigned short status_reg;
	status_reg=read_reg_single(STOP_REG_OFFSET);
	usleep(20000);		/* 等待 FPGA 推送 FIFO 中的数据。 */
	g_start_flag=0;
	printf("STOP_REG_OFFSET:0x%04x \n", status_reg);
	return;
}


/* 将 32 位数据的字节顺序反转。 */
unsigned int big_to_litter(unsigned int big)
{
	unsigned int data;

	data = ((big & 0xFF000000) >> 24) 	|	\
			((big & 0x00FF0000) >> 8) 	|	\
			((big & 0x0000FF00) << 8) 	|	\
			((big & 0x000000FF) << 24);

	return data;
}


can_send_frame_t can_frame_s = {0};
struct can_frame send_can_frame = {0};

/* 初始化 CAN 数据上报帧的默认字段。 */
void send_can_init()
{
    can_frame_s.information      = 0x88;
    can_frame_s.can_data_s.data1 = 1;
    can_frame_s.can_data_s.data2 = 2;
    can_frame_s.can_data_s.data3 = 3;
    can_frame_s.can_data_s.data4 = 4;
    can_frame_s.can_data_s.data5 = 5;
    can_frame_s.can_data_s.data6 = 6;
    can_frame_s.can_data_s.data7 = 7;
    can_frame_s.can_data_s.data8 = 8;
    can_frame_s.check            = 0xaa;

	send_can_frame.frame_x = 'x';
	send_can_frame.frame_d  = 'd';
}
extern unsigned char send_data[50];
extern unsigned char send_data2[50];
unsigned char power_flag = 0;

/* 发送硬件信息查询响应，并将响应帧写入数据队列。 */
void hardware_inquire_send(unsigned int canid,unsigned char channel)
{
	unsigned char all_len,k;
	//unsigned char frame[100]={0};
	unsigned char *frame1 = malloc(80);
	can_frame_s.ID = canid;
	can_frame_s.channel = channel;
    can_frame_s.channel_end = channel;
	send_can_frame.frame_id = canid/8;
	send_can_frame.channel = channel;
	if(send_data2[11] == 124)
	{
		send_data2[11] = 128;
	}
	//SX022(2)-1*F|22401001*
	send_can_frame.frame_lenth = 8;
	sprintf(frame1,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame1);
	sprintf(frame1+k," 71 %02x %02x %02x %02x %02x %02x %02x",send_data2[0],send_data2[1],send_data2[2],send_data2[3],\
																		send_data2[4],send_data2[5],send_data2[6]);
	k=strlen(frame1);
    sprintf(frame1+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame1,strlen(frame1));
	memset(frame1,0,strlen(frame1));
    pthread_mutex_unlock(&count_mutex);
	// 第 1 帧。
	*(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = 0x71<<8 | send_data2[0];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = send_data2[1]<<8 | send_data2[2];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data2[3]<<8 | send_data2[4];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = send_data2[5]<<8 | send_data2[6];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	send_can_frame.time_ms += 10;
	send_can_frame.frame_lenth = 8;
	sprintf(frame1,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame1);
	sprintf(frame1+k," %02x %02x %02x %02x %02x %02x %02x %02x",send_data2[7],send_data2[8],send_data2[9],send_data2[10],\
																send_data2[11],send_data2[12],send_data2[13],send_data2[14]);
	k=strlen(frame1);
    sprintf(frame1+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame1,strlen(frame1));
	memset(frame1,0,strlen(frame1));
    pthread_mutex_unlock(&count_mutex);
	// 第 2 帧。
	*(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = send_data2[7]<<8 | send_data2[8];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = send_data2[9]<<8 | send_data2[10];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data2[11]<<8 | send_data2[12];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = send_data2[13]<<8 | send_data2[14];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	send_can_frame.time_ms += 10;
	send_can_frame.frame_lenth = 7;
	sprintf(frame1,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame1);
	sprintf(frame1+k," %02x %02x %02x %02x %02x %02x %02x",send_data2[15],send_data2[16],send_data2[17],send_data2[18],\
																send_data2[19],send_data2[20],send_data2[21]);
	k=strlen(frame1);
    sprintf(frame1+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame1,strlen(frame1));
	memset(frame1,0,strlen(frame1));
    pthread_mutex_unlock(&count_mutex);
	// 第 3 帧。
	*(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | 0x87;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = send_data2[15]<<8 | send_data2[16];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = send_data2[17]<<8 | send_data2[18];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data2[19]<<8 | send_data2[20];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = send_data2[21]<<8 | 0;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	free(frame1);
}

/* 发送软件信息查询响应，并将响应帧写入数据队列。 */
void soft_inquire_send(unsigned int canid,unsigned char channel)
{
	unsigned char k;
	//unsigned char frame[100]={0};
	unsigned char *frame2 = malloc(80);
	unsigned char count_cansend = 0x3,softwarecount = 0;

    can_frame_s.channel = channel;
    can_frame_s.channel_end = channel;
    can_frame_s.ID = canid;
	send_can_frame.frame_id = canid/8;
	send_can_frame.channel = channel;

	send_can_frame.frame_lenth = 8;
	sprintf(frame2,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame2);
	sprintf(frame2+k," 00 %02x %02x %02x %02x %02x %02x %02x",count_cansend,softwarecount,AKNW_PARAM,send_data[0],\
																		send_data[1],send_data[2],send_data[3]);
	k=strlen(frame2);
	sprintf(frame2+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame2,strlen(frame2));
	memset(frame2,0,strlen(frame2));
	pthread_mutex_unlock(&count_mutex);
	// 第 1 帧。
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = 0x0<<8 | count_cansend;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = softwarecount<<8 | AKNW_PARAM;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data[0]<<8 | send_data[1];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = send_data[2]<<8 | send_data[3];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	send_can_frame.time_ms += 10;
	send_can_frame.frame_lenth = 8;
	sprintf(frame2,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame2);
	sprintf(frame2+k," 01 %02x %02x %02x %02x %02x %02x %02x",send_data[4],send_data[5],send_data[6],send_data[7],\
																		send_data[8],send_data[9],send_data[10]);
	k=strlen(frame2);
	sprintf(frame2+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame2,strlen(frame2));
	memset(frame2,0,strlen(frame2));
	pthread_mutex_unlock(&count_mutex);
	// 第 2 帧。
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = 0x1<<8 | send_data[4];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = send_data[5]<<8 | send_data[6];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data[7]<<8 | send_data[8];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = send_data[9]<<8 | send_data[10];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	send_can_frame.time_ms += 10;
	send_can_frame.frame_lenth = 8;
	sprintf(frame2,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame2);
	sprintf(frame2+k," 02 %02x %02x %02x %02x %02x %02x %02x",send_data[11],send_data[12],send_data[13],send_data[14],\
																		send_data[15],send_data[16],send_data[17]);
	k=strlen(frame2);
	sprintf(frame2+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame2,strlen(frame2));
	memset(frame2,0,strlen(frame2));
	pthread_mutex_unlock(&count_mutex);
	// 第 3 帧。
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = 0x2<<8 | send_data[11];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = send_data[12]<<8 | send_data[13];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data[14]<<8 | send_data[15];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = send_data[16]<<8 | send_data[17];;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	send_can_frame.time_ms += 10;
	send_can_frame.frame_lenth = 6;
	sprintf(frame2,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame2);
	sprintf(frame2+k," 03 %02x %02x %02x %02x %02x",send_data[18],send_data[19],send_data[20],send_data[21],\
																		send_data[22]);
	k=strlen(frame2);
	sprintf(frame2+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame2,strlen(frame2));
	memset(frame2,0,strlen(frame2));
	pthread_mutex_unlock(&count_mutex);
	// 第 4 帧。
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | 0x86;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = 0x3<<8 | send_data[18];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = send_data[19]<<8 | send_data[20];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = send_data[21]<<8 | send_data[22];
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = 0x0000;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	free(frame2);
}

/* 汇总设备错误状态并发送错误信息响应。 */
void error_inquire_send(unsigned int canid,unsigned char channel)
{
	unsigned char k;
	//unsigned char frame[100]={0};	
	unsigned char *frame3 = malloc(80);
	unsigned char senddata1 = 0x01, senddata2 = 0,senddata3 = 0,senddata4 = 0x0f;
	can_frame_s.channel = channel;
    can_frame_s.channel_end = channel;
	can_frame_s.ID = canid;
	
	if(device_err.time_recv_error)	/* 时间接收异常。 */
	{
		senddata2 = senddata2 | 0x10;
}else if(device_err.operate_error)	/* 文件操作异常。 */
	{
		senddata2 = senddata2 | 0x01;
}else if(device_err.can_param_error)	/* CAN 参数配置异常。 */
	{
		senddata3 = senddata3 | 0x10;
}else if(device_err.can_channel_error)	/* CAN 通道打开异常。 */
	{
		senddata3 = senddata3 | 0x01;
	}else if(device_err.battery_error)
	{
		senddata4 = senddata4 | 0x10;
	}
	
	if(senddata2 != 0 || senddata3 != 0 || senddata4 != 0x0f)
	{
		senddata1 = senddata1 | 0x40;
	}
	send_can_frame.frame_id = canid/8;
	send_can_frame.frame_lenth = 8;
	send_can_frame.channel = channel;
	sprintf(frame3,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame3);
	sprintf(frame3+k," %02x %02x %02x %02x ff ff ff ff",senddata1,senddata2,senddata3,senddata4);
	k=strlen(frame3);
	sprintf(frame3+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame3,strlen(frame3));
	memset(frame3,0,strlen(frame3));
	pthread_mutex_unlock(&count_mutex);
	
	*(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = senddata1<<8 | senddata2;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = senddata3<<8 | senddata4;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	free(frame3);
}

/* 发送当前系统时间信息。 */
void set_data_send(unsigned int canid,unsigned char channel)
{
	unsigned char k;
	long long nowtime;
	//unsigned char frame[100]={0};
	unsigned char *frame4 = malloc(80);
	can_frame_s.channel = channel;
    can_frame_s.channel_end = channel;
	can_frame_s.ID = canid;
	send_can_frame.frame_id = canid/8;
	send_can_frame.frame_lenth = 8;
	send_can_frame.channel = channel;
	nowtime = time(NULL);
	nowtime = nowtime*1000;


	
	sprintf(frame4,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
	k=strlen(frame4);

	sprintf(frame4+k," %02x %02x %02x %02x %02x %02x %02x %02x",nowtime&0xff,(nowtime>>8)&0xff,(nowtime>>16)&0xff, \
								(nowtime>>24)&0xff,(nowtime>>32)&0xff,(nowtime>>40)&0xff,(nowtime>>48)&0xff,(nowtime>>56)&0xff);

	k=strlen(frame4);
	sprintf(frame4+k,"\n");
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame4,strlen(frame4));
	memset(frame4,0,strlen(frame4));
	pthread_mutex_unlock(&count_mutex);
	
	*(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = (nowtime&0xff)<<8 | ((nowtime>>8)&0xff);
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = ((nowtime>>16)&0xff)<<8 | ((nowtime>>24)&0xff);
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = ((nowtime>>32)&0xff)<<8 | ((nowtime>>40)&0xff);
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = ((nowtime>>48)&0xff)<<8 | ((nowtime>>56)&0xff);
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	free(frame4);
}

/* 发送时间设置响应帧。 */
void time_set_send(unsigned int canid,unsigned char channel)
{
	unsigned char k;
	//unsigned char frame[100]={0};
	unsigned char *frame5 = malloc(80);
    can_frame_s.channel = channel;
	send_can_frame.channel = channel;
    can_frame_s.channel_end = channel;
	can_frame_s.ID = canid;
	send_can_frame.frame_id = canid/8;
	send_can_frame.frame_lenth = 8;
//	if(power_flag == 0)
//	{
//		sprintf(frame5,"0.000000 %d %x%c Tx %c %d",send_can_frame.channel,\
//							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
//	}
//	else
//	{
		sprintf(frame5,"%d.%06d %d %x%c Tx %c %d",send_can_frame.time_s,send_can_frame.time_ms,send_can_frame.channel,\
							send_can_frame.frame_id,send_can_frame.frame_x,send_can_frame.frame_d,send_can_frame.frame_lenth);
//	}
	k=strlen(frame5);
	sprintf(frame5+k," 00 ff ff ff ff 00 7B 00");
	k=strlen(frame5);
	sprintf(frame5+k,"\n");
	//printf("data write success : %s\n",frame1);
	pthread_mutex_lock(&count_mutex);
	rngBufPut(&CanImportRingBuffer,frame5,strlen(frame5));
	memset(frame5,0,strlen(frame5));
	pthread_mutex_unlock(&count_mutex);

    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND)    = can_frame_s.channel<<8 | can_frame_s.information;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+2)  = can_frame_s.ID>>16 & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+4)  = can_frame_s.ID & 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+6)  = 0x00ff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+8)  = 0xffff;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+10) = 0xff00;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+12) = 0x7B00;
    *(volatile unsigned short *)(map_param_data.map_address[0]+STATES_SEND+14) = can_frame_s.check<<8 | can_frame_s.channel_end;

	free(frame5);
}

/* 根据收到的响应类型，分发并发送对应的 CAN 数据帧。 */
unsigned char send_can_dat(unsigned char recvinf, unsigned char channel)
{
	unsigned int can_id = 0;
	printf("recvinf:%x \n",recvinf);
	switch (recvinf)
	{
		case HARDWARE_INQUIRE:
			can_id = 0x18F670A6*8;
			hardware_inquire_send(can_id,channel);
			break;
		case SOFT_INQUIRE:
			can_id = 0x18F671A6*8;
			soft_inquire_send(can_id,channel);
			break;
		case ERROR_INQUIRE:
			can_id = 0x18F672A6*8;
			error_inquire_send(can_id,channel);
			break;
		case WORKSTATE_INQUIRE:
			break;
		case SET_DATA_INQUIRE:
			can_id = 0x18F674A6*8;
			set_data_send(can_id,channel);
			break;
		case WORKDATA_INQUIRE:
			break;
		case TIME_SET1:
			can_id = 0x18E880A6*8;
			time_set_send(can_id,channel);
			break;
		case TIME_SET2:
			can_id = 0x18E885A6*8;
			time_set_send(can_id,channel);
			break;
		case TIME_SET3:
			can_id = 0x18E8B0A6*8;
			time_set_send(can_id,channel);
			break;
		case TIME_SET4:
			can_id = 0x18E8B7A6*8;
			time_set_send(can_id,channel);
			break;
		default:
			break;
	}

	return 0;
}

/* 处理授时数据：保存队列中剩余数据并设置系统时间。 */
void time_set(long long time)
{
	unsigned char i=0;
	unsigned int nread=0;
	unsigned char queue_read_buf[512000]={0};
	unsigned short data;
	int length = 0;
	struct RTC_Time set_time;

	// 授时前需要停止采集；当前函数未调用停止采集函数。
	
	// 将当前队列中的剩余数据写入文件并结束文件。
	length = rngNBytes(&CanImportRingBuffer);
	if(length>0)
	{
		nread = length;
		pthread_mutex_lock(&count_mutex);
		rngBufGet(&CanImportRingBuffer,queue_read_buf,nread);
		pthread_mutex_unlock(&count_mutex);
		put_to_file(i, queue_read_buf, nread,1);
	}
	else
	{
		put_to_file(i, queue_read_buf, nread,1);
	}
	// 处理 FPGA 上报的时间设置指令。
	//if(0 == time_set_flag)
	//{
		// 将指令中的毫秒时间戳转换为本地时间。
		time = (time<<56&0xff00000000000000 | time<<40&0xff000000000000 | time<<24&0xff0000000000 | time<<8&0xff00000000 | \
			 							time>>8&0xff000000 | time>>24&0xff0000 | time>>40&0xff00 | time>>56&0xff); 
		time = time/1000;
		printf("get time : %lld ",time);
		if(sec_to_sys_time((unsigned long)time, &set_time) != 0)
		{
			printf("convert timestamp to local time failed: %lld\n", time);
			return;
		}
		HM8563_write(&set_time);
		set_system_time((sys_time_t *)&set_time);
		time_set_flag = 1;
		// 如需重新开始采集，可在此复位 FPGA 时间戳。
		//read_reg_single(RESET_REG_OFFSET);
	//}

}


static int can_check_time = 0;
static char recv_inf = 0;

/* 解析 CAN 帧标志，更新帧格式和帧类型状态，并返回数据长度。 */
char parse_time_frame(char *buffer, unsigned char channel)
{

	//unsigned long *file_second=malloc(sizeof(unsigned long));
	char tmp=0;
	
	tmp=(buffer[12] & 0x0f);

	if(NULL == buffer)
	{
		return 0;
	}

	//memcpy(file_second,&buffer[13],5);
	//send_can_frame.time_s  = (*file_second/10000);
	//send_can_frame.time_ms = (*file_second%10000)*100;
	// 根据帧标志位判断是否为扩展帧。
	if((buffer[12] & 0x80) == 0x80)
	{
		bot_num = 1;
	}
	else 
	{
		bot_num = 0;	
	}
	// 根据帧标志位判断是数据帧还是远程帧。
    if((buffer[12] & 0x40) == 0x40)
    {
        soy_num = 1;
    }
    else
    {
        soy_num = 0;
    }
	//free(file_second);
	
	return tmp;
}

/* 解析 CAN 指令响应，并处理查询或授时命令。 */
char Command_response(char *buffer, unsigned char channel)
{
    unsigned int id = 0;
    char tmp=0;

    tmp=(buffer[12] & 0x0f);
	
    if(tmp == 3)
    {
     	if((buffer[12] & 0x80) == 0x80) /* 根据标志位判断是否为扩展帧。 */
		{
	        memcpy(&id,&buffer[8],sizeof(int));
	        id = id/8;
		}
        if(id == can_recv_id.id_inquire1 || id == can_recv_id.id_inquire2 || id == can_recv_id.id_inquire3 || id == can_recv_id.id_inquire4)
        {
        	printf("recv_inquire_data!!!!!!!!!!!!!!!!!!\n");
			recv_inf = buffer[7];
			send_can_dat(recv_inf,channel);
        }
    }
	else if(tmp == 8)
	{
		if((buffer[12] & 0x80) == 0x80) /* 根据标志位判断是否为扩展帧。 */
		{
	        memcpy(&id,&buffer[8],sizeof(int));
	        id = id/8;
		}
		if(id == can_recv_id.id_time_set1 || id == can_recv_id.id_time_set2 || id == can_recv_id.id_time_set3 || id == can_recv_id.id_time_set4)
		{
			//printf("recv_timeset_data!!!!!!!!!!!!!!!!!!\n");
			memcpy(&recv_time_s,&buffer[0],8);
			if(power_flag == 0)
			{
				time_set(recv_time_s);
			}
			recv_inf = (unsigned char)(id & 0xff);
			send_can_dat(recv_inf,channel);	
			// 单次上电期间仅执行一次授时操作。
			power_flag=1;
			
		}
	}
	return tmp;
}


int g_count=0;
#define FPGA_FRAME_SIZE		18
/* 读取并解析 FPGA 中的 CAN 帧，将结果放入文件写入队列。 */
void * local_bus_data_read_thread(void * pParam)
{
	unsigned char i=0,j=0,k=0;
	unsigned int nread=0;
	unsigned char queue_read_buf[512000];
	unsigned short status_reg;
	unsigned short data;    
	unsigned char count_save[CHNANEL_NUM]={0};	
	unsigned short test_count = 0;
	//unsigned char can_temp_buf[CHNANEL_NUM][FPGA_FRAME_SIZE]={0};
    unsigned char **can_temp_buf = NULL;
	unsigned char dData[18]={0};
	unsigned char test_flg_bps = 0;

    can_temp_buf = (char**)malloc(CHNANEL_NUM * sizeof(char*));
    for(i = 0; i < CHNANEL_NUM; i++)
	{	
		if(can_temp_buf[i] == NULL)
		{	
			can_temp_buf[i] = (char * )malloc(FPGA_FRAME_SIZE * sizeof(char ));
			//printf("success!\n");
		}
    }
    
	unsigned char can_temp_buf_pos[CHNANEL_NUM]={0};
	struct can_frame my_can_frame;
	int flag_num=0;  /* 当前 CAN 帧的数据长度。 */
    unsigned char *frame = malloc(100);
    unsigned long *file_second=malloc(sizeof(unsigned long));
	memset(&my_can_frame,0,sizeof(my_can_frame));
	
	while(1)
	{
#if 1
		if(g_start_flag )
		{	
			status_reg=*(volatile unsigned short *)(map_param_data.map_address[0]+STATUS_REG_OFFSET);
			
			if(0x3FF==(status_reg&0x3FF))
			{	
				usleep(100);
			}else
			{
            }
           
			for(i=0; i<10; i++) /* 依次检查 10 个 CAN 通道。 */
			{				
				if(0 == ((status_reg >> i) & 0x01))
				{					
					memcpy(&can_temp_buf[i][0],(void *)(map_param_data.map_address[i]),18);
					//data= *(volatile unsigned short *)(map_param_data.map_address[i]);
					//(can_temp_buf[i][can_temp_buf_pos[i]])=data;
					//(can_temp_buf[i][can_temp_buf_pos[i]+1])=data>>8; 

					//can_temp_buf_pos[i]+=2;

					//if(FPGA_FRAME_SIZE == can_temp_buf_pos[i]) //32 bytes 1 package
					//{			
					// 解析帧格式和帧类型标志。
						flag_num= parse_time_frame(&can_temp_buf[i][0],i+1);
						memcpy(file_second,&can_temp_buf[i][13],5);
						send_can_frame.time_s  = (*file_second/10000);
						send_can_frame.time_ms = (*file_second%10000)*100;
						can_temp_buf_pos[i]	= 0;						
						
					// 将时间戳的子秒部分转换为 6 位小数格式。
						//memcpy(file_second,&can_temp_buf[i][13],5);
                        if(*file_second < 0)
                        {
                            printf("timestamp error\n");
                        }
						my_can_frame.time_s=(*file_second/10000);
						my_can_frame.time_ms=(*file_second%10000)*100;					
						switch (i)
						{
						// 根据通道索引设置对应的 CAN 通道号。
						 	case 0:
									my_can_frame.channel=1;	
								 	break;
							case 1:
									my_can_frame.channel=2;	
								 	break;
							case 2:
									my_can_frame.channel=3;	
								 	break;
							case 3:
									my_can_frame.channel=4;	
								 	break;
							case 4:
									my_can_frame.channel=5;	
								 	break;
							case 5:
									my_can_frame.channel=6;	
								 	break;
							default :
									my_can_frame.channel=i;
								break;
						}
												
						memcpy(&my_can_frame.frame_id,&can_temp_buf[i][8],sizeof(int));
																						
						my_can_frame.frame_lenth=flag_num;	
						
						memcpy(&my_can_frame.data,&can_temp_buf[i][0],8);
                        // 扩展帧。
                        if(bot_num == 1)
                        {
                            my_can_frame.frame_x = 'x';
                            my_can_frame.frame_id =my_can_frame.frame_id/8;
                        }
						// 标准帧。
						else if(bot_num == 0)
                        {
                            my_can_frame.frame_x = ' ';
                            my_can_frame.frame_id =my_can_frame.frame_id>>21;
                        }else
                        {
                            printf("frame_x error \n");
                            continue;
                        }
                        // 远程帧。
                        if(soy_num == 1)
                        {
                            my_can_frame.frame_d = 'r';
                        }else if(soy_num == 0)
                        {
                            my_can_frame.frame_d = 'd';
                        }else
                        {
                            printf("frame_d error \n");
                            continue;
                        }
                        
/* 以文本格式记录接收帧，包含时间、通道、CAN 标识符、帧标志、数据长度和数据内容。 */
						sprintf(frame,"%d.%06d %d %x%c Rx %c %d",my_can_frame.time_s,my_can_frame.time_ms,my_can_frame.channel,\
							my_can_frame.frame_id,my_can_frame.frame_x,my_can_frame.frame_d,my_can_frame.frame_lenth);
                        
						k=0;
                        
                        if(soy_num == 0)
                        {
                            if(bot_num == 1)
                            {
                                j=7; /* 扩展帧数据的起始索引。 */
                            }else
        					{
                                j=9;
                            }
                            while(flag_num)
    						{
    							k=strlen(frame);
    							sprintf(frame+k," %02x",can_temp_buf[i][j]);
    							flag_num--;
    							j--;
    						}
                        }
                        k=strlen(frame);
                        sprintf(frame+k,"\n");

                        pthread_mutex_lock(&count_mutex);
						rngBufPut(&CanImportRingBuffer,frame,strlen(frame));
						memset(&my_can_frame,'0',sizeof(my_can_frame));						
                        pthread_mutex_unlock(&count_mutex);
						Command_response(&can_temp_buf[i][0],i+1);
						usleep(50);
						
					//}					
				}
				//usleep(50);
			}
            usleep(50);
		}
		else
		{
            usleep(50);
		}
#else
		if(g_start_flag )
		{	
			status_reg=*(volatile unsigned short *)(map_param_data.map_address[0]+STATUS_REG_OFFSET);
			
			if(0x3FF==(status_reg&0x3FF))
			{	
				usleep(100);
			}else
			{
            }
           
			for(i=0; i<10; i++) /* 依次检查 10 个 CAN 通道。 */
			{   			
    			if(0 == ((status_reg >> i) & 0x01))
    			{
    				data= *(volatile unsigned short *)(map_param_data.map_address[i]);
    				(can_temp_buf[i][can_temp_buf_pos[i]])=data;
    				(can_temp_buf[i][can_temp_buf_pos[i]+1])=data>>8;
					//printf("step1 recv data: %d \n",data);
					can_temp_buf_pos[i]+=2;
					if(2 == can_temp_buf_pos[i] && 0 == test_flg_bps)
					{
						read_reg_single(SET_BPS_250);
						test_flg_bps = 1;
					}
					
					if(FPGA_FRAME_SIZE == can_temp_buf_pos[i] ) /* 缓冲区累计到一帧的 18 字节。 */
    				{
    					pthread_mutex_lock(&count_mutex);
						rngBufPut(&CanImportRingBuffer,&can_temp_buf[i][0],18);
						//printf("recv data: %d \n",&can_temp_buf[i][0]);
						memset(&can_temp_buf[i][0],0,18);						
                        pthread_mutex_unlock(&count_mutex);
						can_temp_buf_pos[i]	= 0;
						usleep(50);
    				}
    			}
			}
			
		}
#endif
	}
}
/* 从接收队列取出 CAN 数据并写入记录文件。 */
void * local_bus_data_write_thread(void * pParam)
{
	unsigned char i=0;
	unsigned int nread=0;
	unsigned char queue_read_buf[512000]={0};
    unsigned short status_reg;
	unsigned short data;
	int length = 0;
	unsigned char count_save[10]={0};
	unsigned char sync_count=0;
	
	printf("local_bus_data_write_thread!\n");
	while(1)
	{
		length = rngNBytes(&CanImportRingBuffer);
		if(length>0)
		{
            pthread_mutex_lock(&count_mutex);
			nread = length;
			
			rngBufGet(&CanImportRingBuffer,queue_read_buf,nread);
            pthread_mutex_unlock(&count_mutex);
			//printf("data length:%d \n ",length);
			put_to_file(i, queue_read_buf, nread,0);
			sync_count++;
			if(20 == sync_count)
			{
				sync();
				sync_count = 0;
			}
			usleep(1000);
		}
		else
		{
			usleep(1000);
		}
		
	}
	
}
/* 初始化 LIO 硬件寄存器。 */
void local_bus_init(void)
{
	system("devmem 0x1fe10420 64 0xBFBE211700009FC9"); /* 写入 LIO 初始化配置值。 */
	usleep(10000);
	system("devmem 0x1fe10428 64 0x0444224400F1011F");
	usleep(10000);
	system("devmem 0x1fe10430 64 0xF90300DC");
	usleep(10000);	

	return;
}
/* 初始化线程和互斥量，启动 CAN 数据读写线程。 */
void start_capture(void)
{
    pthread_t threadId = 0;
	struct sched_param sched;

    pthread_mutex_init(&count_mutex, NULL);

	sched.sched_priority =8;
	pthread_create(&threadId, NULL, local_bus_data_read_thread, NULL);
	pthread_setschedparam(threadId,SCHED_RR,&sched);    

	sched.sched_priority = 7;
	pthread_create(&threadId, NULL, local_bus_data_write_thread, NULL);
	pthread_setschedparam(threadId,SCHED_RR,&sched); 

    printf("start_capture OK!\n");
}
/* 初始化 CAN 数据接收环形队列。 */
void init_queue_all(void)
{
	rngBufInit(&CanImportRingBuffer,CanImportContent,RECV_BUFFER_MAXLEN);
}
