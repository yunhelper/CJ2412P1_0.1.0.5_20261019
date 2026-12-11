/* 本地总线模块的硬件配置、数据结构及接口声明。 */
#ifndef __LOCAL_BUS_H
#define __LOCAL_BUS_H

#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>

typedef unsigned int 		uint32_t;
#define BASE_ADDRESS		0x1C000000 /* FPGA 寄存器映射的物理基地址。 */
#define ADDRESS_LEN			0x03200000 /* 映射区域长度：50 MiB。 */
//#define ADDRESS_LEN			0x00200000			 
#define CHANNEL_SIZE            0x00000100 /* 每个通道的寄存器区域大小。 */
#define CHNANEL_NUM            10 /* CAN 通道数量。 */

#define RECV_MAX_SIZE		4096 /* 单次接收数据的最大长度。 */
#define CAN_BUFF_SIZE 		1048576 /* CAN 数据缓冲区大小，单位为字节。 */
//#define WRITE_BLOCK_SIZE 98800 //26*19*200


#define MBYTE1 1048576 /* 1 MiB 对应的字节数。 */

/* CAN 通道编号，从 0 开始。 */
#define CAN_CHANNEL1 0
#define CAN_CHANNEL2 1
#define CAN_CHANNEL3 2
#define CAN_CHANNEL4 3
#define CAN_CHANNEL5 4
#define CAN_CHANNEL6 5
#define CAN_CHANNEL7 6
#define CAN_CHANNEL8 7
#define CAN_CHANNEL9 8
#define CAN_CHANNEL10 9

/* FPGA 控制寄存器和波特率配置寄存器偏移。 */
#define STATUS_REG_OFFSET 0xa00
#define START_REG_OFFSET  0xb00
#define STOP_REG_OFFSET    0xc00
#define SET_BPS_1000 0x1e00 
#define SET_BPS_500 0x1b00 
#define SET_BPS_250 0x1900
#define SET_BPS_125 0x1700 

/* FPGA 状态发送和复位寄存器偏移。 */
#define STATES_SEND 0x2000
#define RESET_REG_OFFSET 0xd00
#define LIO_STATUS  0x2100


#define RECV_BUFFER_MAXLEN 49499999 /* CAN 接收环形缓冲区容量，单位为字节。 */

/* SATA 容量寄存器的高低 32 位。 */
typedef struct SataInfo
{
	uint32_t sata_size_Lo; /* 容量低 32 位。 */
	uint32_t sata_size_Hi; /* 容量高 32 位。 */
} SataInfo_t;

/* 物理寄存器映射及其访问同步信息。 */
typedef struct Sata_Register_Map_Param
{
	int map_fd;
	pthread_mutex_t write_mutex;
	pthread_mutex_t read_mutex;
		
	volatile void *map_address[13];

	int map_size;
	int page_size;
}map_param_t;

/* 设备运行错误状态。 */
typedef struct DEVICE_ERROR
{
	unsigned char time_recv_error; /* 时间接收异常。 */
	unsigned char operate_error; /* 文件操作异常。 */
	unsigned char can_param_error; /* CAN 参数配置异常。 */
	unsigned char can_channel_error; /* CAN 通道打开异常。 */
	unsigned char battery_error; /* 电池或 RTC 状态异常。 */
}device_error_t;

/* CAN 上报数据的 8 字节负载。 */
typedef struct CAN_SEND_DATA
{
    unsigned char data1;
    unsigned char data2;
    unsigned char data3;
    unsigned char data4;
    unsigned char data5;
    unsigned char data6;
    unsigned char data7;
    unsigned char data8;
}can_send_data_t;
/* CAN 发送帧的控制字段和数据负载。 */
typedef struct CAN_SEND_FRAME
{
    unsigned char   channel; /* 起始通道号。 */
    unsigned char   information; /* 帧控制信息。 */
    unsigned int    ID; /* CAN 标识符。 */
    can_send_data_t can_data_s; /* 8 字节 CAN 负载。 */
    unsigned char   check; /* 校验字段。 */
    unsigned char   channel_end; /* 结束通道号。 */
}can_send_frame_t;

/* 主机侧接收的授时和查询命令 CAN 标识符。 */
typedef struct CAN_RECV_ID
{
    unsigned int id_time_set1;
    unsigned int id_time_set2;
    unsigned int id_time_set3;
    unsigned int id_time_set4;
	unsigned int id_inquire1;
	unsigned int id_inquire2;
	unsigned int id_inquire3;
	unsigned int id_inquire4;
}can_recv_id_t;
/* 设备上报的 CAN 响应标识符。 */
typedef struct CAN_SEND_ID
{
    unsigned int id_time_set1;
    unsigned int id_time_set2;
    unsigned int id_time_set3;
    unsigned int id_time_set4;
	unsigned int id_hardwareinf;
	unsigned int id_softinf;
	unsigned int id_faultinf;
	unsigned int id_setdata;
}can_send_id_t;


/* 采集状态和当前记录起始时间。 */
extern unsigned char g_start_flag;
extern long long start_second;

/* 当前写入块大小配置。 */
extern int g_write_block_size;

/* 初始化物理寄存器映射。 */
extern void map_init(void);

/* 读取 FPGA 控制寄存器数据块。 */
int read_ctrl_block(unsigned int start_reg, unsigned int *dst_buf, unsigned int count);

/* 读取 FPGA 网络数据块。 */
int read_net_data_block(unsigned int start_reg, unsigned char *dst_buf, unsigned int count);

/* 读取单个 FPGA 控制寄存器。 */
int read_ctrl_single(unsigned int reg);

/* 向 FPGA 写入网络数据块。 */
int send_net_data_to_fpga(unsigned int start_reg, unsigned char *src_buf, unsigned int count);

/* 初始化本地总线硬件。 */
void local_bus_init(void);

/* 创建 CAN 数据读写线程并启动采集。 */
void start_capture(void);

/* 映射指定物理地址范围。 */
int map_open(map_param_t *map_param, unsigned int phy_address, unsigned int length);

/* 初始化 CAN 接收环形队列。 */
void init_queue_all(void);

/* 启动 FPGA 数据采集。 */
void StartCapture(void);

/* 停止 FPGA 数据采集。 */
void StopCapture(void);

/* 发送停止采集确认。 */
void StopCaptureAck(void);

/* 上电时初始化采集逻辑并配置 CAN 波特率。 */
void StartCapture_power_on(int set_bps);

/* 处理 FPGA 授时数据，更新 RTC 和系统时间。 */
void time_set(long long time);

/* 发送硬件信息查询响应。 */
void hardware_inquire_send(unsigned int canid,unsigned char channel);

/* 发送软件信息查询响应。 */
void soft_inquire_send(unsigned int canid,unsigned char channel);

/* 发送设备错误信息响应。 */
void error_inquire_send(unsigned int canid,unsigned char channel);

/* 发送系统时间信息。 */
void set_data_send(unsigned int canid,unsigned char channel);

/* 发送授时响应帧。 */
void time_set_send(unsigned int canid,unsigned char channel);

/* 解析收到的 CAN 指令并执行相应响应。 */
char Command_response(char *buffer, unsigned char channel);

#endif

