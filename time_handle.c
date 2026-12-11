/*
 * 时间处理工具：提供毫秒计时、系统时间读写和 Unix 时间戳转换。
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <limits.h>
#include "time_handle.h"
#include "local_bus.h"
 
/* 当前记录时间，供其他模块共享。 */
sys_time_t record_time = {0};
extern device_error_t device_err;


/* 获取当前系统时间，单位为毫秒。 */
unsigned long long get_time_ms(void)
{
	unsigned long long time_ms;

	struct timeval temp_time;
	gettimeofday(&temp_time, NULL);

	time_ms = temp_time.tv_sec*1000;
	time_ms += temp_time.tv_usec/1000;

	return time_ms;
}

/* 返回两个毫秒计数之间的绝对差值。 */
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
 * 根据本地时间设置系统时钟。
 * src_time->year 使用相对 2000 年的偏移值。
 */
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
	time_second = mktime(&time_tmp);
	stime(&time_second);
	if(time_tmp.tm_year < 124)
	{
		device_err.battery_error = 1;
	}

	return 0;
}

/*
 * 获取本地系统时间。
 * dst_time->year 保存实际年份减去 2000 后的值。
 */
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
 * 将 Unix 时间戳（秒）转换为本地时间。
 * 成功返回 0；参数无效、时间不可转换或年份超出字段范围时返回 -1。
 */
int sec_to_sys_time(unsigned long  second, sys_time_t *dst_time)
{
	time_t timestamp = (time_t)second;
	struct tm time_tmp;
	int year;

	if(NULL == dst_time)
	{
		return -1;
	}

	if(timestamp < 0 || (unsigned long)timestamp != second)
	{
		return -1;
	}

	if(NULL == localtime_r(&timestamp, &time_tmp))
	{
		return -1;
	}

	year = time_tmp.tm_year + 1900;
	if(year < 2000 || year - 2000 > UCHAR_MAX)
	{
		return -1;
	}

	dst_time->year = (unsigned char)(year - 2000);
	dst_time->month = (unsigned char)(time_tmp.tm_mon + 1);
	dst_time->day = (unsigned char)time_tmp.tm_mday;
	dst_time->hour = (unsigned char)time_tmp.tm_hour;
	dst_time->minute = (unsigned char)time_tmp.tm_min;
	dst_time->second = (unsigned char)time_tmp.tm_sec;

	return 0;
}

