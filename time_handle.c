/*
 * time_handle.c
 *
 *  Created on: 2018年11月26日
 *      Author: Administrator
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include "time_handle.h"
#include "local_bus.h"
 
/*
 * 	@brief
 * */
sys_time_t record_time = {0};
extern device_error_t device_err;


/*
 * 	@brief	获取时间
 * */
unsigned long long get_time_ms(void)
{
	unsigned long long time_ms;

	struct timeval temp_time;
	gettimeofday(&temp_time, NULL);

	time_ms = temp_time.tv_sec*1000;
	time_ms += temp_time.tv_usec/1000;

	return time_ms;
}

/*
 * 	@brief	获取时间差
 * */
unsigned long long get_time_sub(unsigned long long time_ms1, unsigned long long time_ms2)
{
	unsigned long long value;

	if(time_ms1 >= time_ms2)
	{
		value = time_ms1-time_ms2;
	}
	else
	{
		value = time_ms2-time_ms1;
	}
	return value;
}

/*
 * 	@brief	设置系统时间
 * */
int set_system_time(sys_time_t *src_time)
{
	time_t time_second;	
	struct tm time_tmp;
	device_err.battery_error = 0;

	if(NULL == src_time)
	{
		return -1;
	}

	time_tmp.tm_year = src_time->year+2000-1900;
	time_tmp.tm_mon = src_time->month-1;
	time_tmp.tm_mday =src_time->day;
	time_tmp.tm_hour = src_time->hour;
	time_tmp.tm_min = src_time->minute;
	time_tmp.tm_sec = src_time->second;
	//printf("time_tmp.tm_year=%d ,src_time->year =%d ",time_tmp.tm_year,src_time->year);
	time_second = mktime(&time_tmp);
	stime(&time_second);
	if(time_tmp.tm_year < 124)
	{
		device_err.battery_error = 1;
	}

	return 0;
}

/*
 * 	@brief	获取系统时间
 * */
int get_system_time(sys_time_t *dst_time)
{
	time_t time_second;
	struct tm *time_tmp;

	if(NULL == dst_time)
	{
		return -1;
	}

	time_second = time(NULL);
	time_tmp = localtime(&time_second);

	dst_time->year = (unsigned char)(time_tmp->tm_year+1900-2000);
	dst_time->month = (unsigned char)time_tmp->tm_mon+1;
	dst_time->day = (unsigned char)time_tmp->tm_mday;
	dst_time->hour = (unsigned char)time_tmp->tm_hour;
	dst_time->minute = (unsigned char)time_tmp->tm_min;
	dst_time->second =(unsigned char) time_tmp->tm_sec;

	return 0;
}

/*
 * 	@brief	将秒转换成系统时间
 * */
int sec_to_sys_time(unsigned long  second, sys_time_t *dst_time)
{
 	struct tm *time_tmp;
	time_tmp = localtime(&second);

	dst_time->year = time_tmp->tm_year+1900-2000;
	dst_time->month = time_tmp->tm_mon+1;
	dst_time->day = time_tmp->tm_mday;
	dst_time->hour = time_tmp->tm_hour;
	dst_time->minute = time_tmp->tm_min;
	dst_time->second = time_tmp->tm_sec;
   
	return 0;
}

