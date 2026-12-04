/*
 * local_bus.h
 *
 *  Created on: 2022年11月16日
 *      Author: Administrator
 */
#ifndef __LOCAL_BUS_H
#define __LOCAL_BUS_H

#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>

typedef unsigned int 		uint32_t;
#define BASE_ADDRESS		0x1C000000
#define ADDRESS_LEN			0x03200000			 //50MB
//#define ADDRESS_LEN			0x00200000			 
#define CHANNEL_SIZE            0x00000100
#define CHNANEL_NUM            10

#define RECV_MAX_SIZE		4096
#define CAN_BUFF_SIZE 		1048576
//#define WRITE_BLOCK_SIZE 98800 //26*19*200


#define MBYTE1 1048576
/*
 * 	@brief	SSD CONFIG
 * */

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

#define STATUS_REG_OFFSET 0xa00
#define START_REG_OFFSET  0xb00
#define STOP_REG_OFFSET    0xc00
#define SET_BPS_1000 0x1e00 
#define SET_BPS_500 0x1b00 
#define SET_BPS_250 0x1900
#define SET_BPS_125 0x1700 

//add,send LIO,pjx,20250411
#define STATES_SEND 0x2000
#define RESET_REG_OFFSET 0xd00
#define LIO_STATUS  0x2100


#define RECV_BUFFER_MAXLEN 49499999

typedef struct SataInfo
{
	uint32_t sata_size_Lo;
	uint32_t sata_size_Hi;
} SataInfo_t;


typedef struct Sata_Register_Map_Param
{
	int map_fd;
	pthread_mutex_t write_mutex;
	pthread_mutex_t read_mutex;
		
	volatile void *map_address[13];

	int map_size;
	int page_size;
}map_param_t;

//故障信息
typedef struct DEVICE_ERROR
{
	unsigned char time_recv_error;
	unsigned char operate_error;
	unsigned char can_param_error;
	unsigned char can_channel_error;
	unsigned char battery_error;
}device_error_t;
//上报数据结构体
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
//上报CAN帧信息
typedef struct CAN_SEND_FRAME
{
    unsigned char   channel;
    unsigned char   information;
    unsigned int    ID;
    can_send_data_t can_data_s;
    unsigned char   check;
    unsigned char   channel_end;
}can_send_frame_t;
//指令类型结构体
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
//上报CANID信息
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


/*------EXTERN------*/
extern unsigned char g_start_flag;
extern long long start_second;

/*------FUNCTION------*/

extern int g_write_block_size;

extern void map_init(void);
int read_ctrl_block(unsigned int start_reg, unsigned int *dst_buf, unsigned int count);
int read_net_data_block(unsigned int start_reg, unsigned char *dst_buf, unsigned int count);
int read_ctrl_single(unsigned int reg);
int send_net_data_to_fpga(unsigned int start_reg, unsigned char *src_buf, unsigned int count);
void local_bus_init(void);
void start_capture(void);
int map_open(map_param_t *map_param, unsigned int phy_address, unsigned int length);
void init_queue_all(void);
void StartCapture(void);
void StopCapture(void);
void StopCaptureAck(void);
void StartCapture_power_on(int set_bps);
void time_set(long long time);
//硬件信息上报
void hardware_inquire_send(unsigned int canid,unsigned char channel);
//软件信息上报
void soft_inquire_send(unsigned int canid,unsigned char channel);
//故障信息上报
void error_inquire_send(unsigned int canid,unsigned char channel);
//设置数据上报
void set_data_send(unsigned int canid,unsigned char channel);
//设置命令上报
void time_set_send(unsigned int canid,unsigned char channel);
//鎸囦护鍝嶅簲
char Command_response(char *buffer, unsigned char channel);

#endif

