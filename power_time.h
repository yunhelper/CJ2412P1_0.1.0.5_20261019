#include<stdio.h>

//累计上电时间
#define		ACCU_TIME_FILE		"/sata/powertime_file/accumulative.dat"
//本次上电时间
#define		TSTIME_FILE			"/sata/powertime_file/thistime.dat"
//临时上电时间
#define     TEMP_TIME_FILE      "/sata/powertime_file/temptime.dat"

void thistime_init(void);
int recv_power_time(void);



