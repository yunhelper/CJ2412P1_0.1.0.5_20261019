/*
 * time_handle.h
 *
 *  Created on: 2018Äê11ÔÂ26ÈÕ
 *      Author: Administrator
 */


#ifndef __TIME_HANDLE_H
#define __TIME_HANDLE_H

/*
 * 	@brief	system time
 * */
typedef	struct system_time
{
	unsigned char year;
	unsigned char month;
	unsigned char day;
	unsigned char hour;
	unsigned char minute;
	unsigned char second;
}sys_time_t;

/*------EXTERN------*/
extern sys_time_t record_time;

/*------FUNCTION------*/
unsigned long long get_time_ms(void);
unsigned long long get_time_sub(unsigned long long time_ms1, unsigned long long time_ms2);
int set_system_time(sys_time_t *time);
int get_system_time(sys_time_t *time);
int sec_to_sys_time(unsigned long  second, sys_time_t *dst_time);

#endif
