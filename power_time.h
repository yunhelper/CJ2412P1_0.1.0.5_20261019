#include<stdio.h>

/* 保存设备累计运行时长的文件。 */
#define		ACCU_TIME_FILE		"/sata/powertime_file/accumulative.dat"
/* 保存本次上电运行时长的文件。 */
#define		TSTIME_FILE			"/sata/powertime_file/thistime.dat"
/* 暂存本次运行时长的文件。 */
#define     TEMP_TIME_FILE      "/sata/powertime_file/temptime.dat"

/* 启动本次运行时长计时线程。 */
void thistime_init(void);

/* 合并暂存的本次运行时长与历史累计时长；成功返回 1，失败返回 0。 */
int recv_power_time(void);



