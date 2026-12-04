/*
 * file_manage.c
 *
 *  Created on: 2022年11月26日
 *      Author: Administrator
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/time.h>
#include <time.h>
#include <pthread.h>
#include <sys/statfs.h>
#include <sys/vfs.h>
#include "file_sqlite.h"
//#include "protocol.h"
#include "file_manage.h"
#include "time_handle.h"
#include "power_detect.h"
//#include "watch_dog.h"
#include "local_bus.h"
#include <string.h>
int g_file_size_save =0;
extern device_error_t device_err;

/*
 * 	@brief	next package
 * */
int next_package_flag = 0;
int name_num=0;

 /*
 2023 -2 -22
 int put_to_file(unsigned char channel, unsigned char *buf, unsigned int length, unsigned char data_off)
 
 function: 文件写入 函数
 unsigned char channel ：CAN 频道号
 unsigned char *buf ：要写入的数据指针
 unsigned int length：写入大小
 unsigned char data_off：检测数据大小5S小于写入大小阈值
 返回值：正常 返回0  失败返回 -1
 */
int put_to_file(unsigned char channel, unsigned char *buf, unsigned int length, unsigned char data_off)
{
		static FILE* file_fd[10] = {NULL,NULL,NULL,NULL,NULL,  NULL,NULL,NULL,NULL,NULL};
		static int file_count[10] = {0};
		unsigned long  file_second;
		//int ms_time;
		sys_time_t sys_time;
		sys_time_t sys_time2;
		file_info_t file_info[10];
		char path[100] = {0};
#if 1

		if(file_fd[channel] == NULL)
		{
			auto_delete_ssd();
		
			memset(path, 0, sizeof(path));
			memset(file_info[channel].file_name, 0, sizeof(file_info[channel].file_name));
			memset(file_info[channel].file_time, 0, sizeof(file_info[channel].file_time));
			file_info[channel].file_size = 0;
			
		    get_system_time(&sys_time);			
			sec_to_sys_time(start_second, &sys_time2);
			//printf("system second:%d start_second=%lld\n ", time(NULL), start_second);
			
			sprintf(file_info[channel].file_name, "'%04d%02d%02d%02d%02d%02d.asc'",(sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			sprintf(file_info[channel].file_time, "'%04d-%02d-%02d %02d:%02d:%02d'", (sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			sprintf(path, "/sata/files/%04d%02d%02d%02d%02d%02d.asc",(sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			//printf("create %s, channel:%d\n",path, channel);
			file_fd[channel]=fopen(path, "wb");
			/*写入规定要求文件头*/
			fwrite("date ",5,1,file_fd[channel]);
			char result[100];
			time_t curtime;
 
   			time(&curtime);			
			memset(result,'\0',sizeof(result));
			sprintf(result,"%s",ctime(&curtime));
			
			fwrite(result,strlen(result),1,file_fd[channel]);
			fwrite("base hex timestamps absolute\n/// version 0.1.0.5 \n",50,1,file_fd[channel]);

			if(file_fd[channel] == NULL)
			{
				printf("open file error File:%s, Line:%d", __FILE__, __LINE__);
				return (-1);
			}
			else
			{
				printf("open file ok\n", __FILE__, __LINE__);
			}
			file_count[channel] = g_file_size_save;//50M
		}
#else
		if(file_fd[channel] == NULL)
		{
			auto_delete_ssd();
			memset(path, 0, sizeof(path));
			memset(file_info[channel].file_name, 0, sizeof(file_info[channel].file_name));
			memset(file_info[channel].file_time, 0, sizeof(file_info[channel].file_time));
			file_info[channel].file_size = 0;
			
		    get_system_time(&sys_time);			
			sec_to_sys_time(start_second, &sys_time2);			

			sprintf(file_info[channel].file_name, "'%04d%02d%02d%02d%02d%02d.dat'",(sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			sprintf(file_info[channel].file_time, "'%04d-%02d-%02d %02d:%02d:%02d'", (sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			sprintf(path, "/sata/files/%04d%02d%02d%02d%02d%02d.dat",(sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);

			file_fd[channel]=fopen(path, "wb");
			
			if(file_fd[channel] == NULL)
			{
				printf("open file error File:%s, Line:%d", __FILE__, __LINE__);
				return (-1);
			}
			else
			{
				printf("open file ok\n", __FILE__, __LINE__);
			}
			file_count[channel] = g_file_size_save;//50M			
		}

#endif
		/* write data to file */
		if(file_info[channel].file_size < g_file_size_save)
		{
			fwrite((unsigned char *)buf, length,1,file_fd[channel]);
			fflush(file_fd[channel]);
			//sync();
			file_info[channel].file_size += length;
			file_count[channel] -= length;

			if((file_info[channel].file_size >=g_file_size_save) || data_off)
			{
				fclose(file_fd[channel]);
				file_fd[channel] = NULL;

				/* sqlite3 */
				file_info[channel].file_id = name_num++;
				file_sqlite_add(&file_info[channel]);
				if(data_off)
				{
					sync();
				}
				//printf("store file name:%s, size:%lld \n", file_info[channel].file_name, file_info[channel].file_size);				
			}
		}
		else	/* write file name to sqlite3 */
		{
		}

	return 0;
}

/*
 * 	@brief	delete file
 	文件删除函数
 	输入：文件名
 	输出：删除结果 0正常 
 				  -1异常
 * */
int delete_file(char * file_name)
{
	char file_path[64] = {0};
	int ret;

	if(NULL == file_name)
	{
		return -1;
	}

	memset(file_path, 0, sizeof(file_path));
	strcpy(file_path, FILE_STORE_PATH);				// /media/ssd/files
	strcat(file_path, file_name);					// /media/ssd/files/20190506122439.raw

	//printf("file path:%s \n", file_path);
	if(access(file_path, F_OK) != 0)
	{
		printf("file not exist \n");
		return -1;
	}

	ret = remove(file_path);
	if(ret == 0)
	{
		printf("delete file OK\n");
		return 0;
	}
	return -1;
}


/*
	自动删除函数
	输入：无
	输出：无
*/
void auto_delete_ssd(void)
{
	int delete_num;
	char path[100] = {0};
	char temp_path[100] = {0};
	
	ssd_info_t ssd_info;
	int rst = 0,i;
	float pecent;

	//printf("get_ssd_info \n");
	rst = get_ssd_info((char *)"/sata", &ssd_info);

	if(ssd_info.sum_capacity > 0)
	{
		pecent=(((float)ssd_info.avi_capacity)/((float)ssd_info.sum_capacity))*100;
	}
	sqlite_file_count();
	printf("ssd pecent have %f  file_count %d\n",pecent,req_file_count);
	
	if(pecent<33 || req_file_count>AUTO_DELETE_THRESHOLD)
	{
						
		memset(reqlast_msg.file_name, 0, sizeof(reqlast_msg.file_name));
		rst=sqlite_request_last();
		if((rst==-1) || (reqlast_msg.file_name[0]==0))
		{
			printf("##########no file !!!\n");
			return;
		}
		memset(temp_path, 0, sizeof(temp_path));
		memcpy(temp_path, reqlast_msg.file_name, strlen(reqlast_msg.file_name));
		memset(reqlast_msg.file_name, 0, sizeof(reqlast_msg.file_name));
		strcpy(reqlast_msg.file_name, "'");
		strcat(reqlast_msg.file_name, temp_path);
		strcat(reqlast_msg.file_name, "'");
		rst = file_sqlite_delete(&reqlast_msg);
		device_err.operate_error = rst;
		if(rst == 0)
		{
			memset(path, 0, sizeof(path));
			strcat(path, temp_path);
			delete_file(path);
		}					
	}

}

/*
 * 	@brief	get SSD information
 	获取容量信息
 	输入：路径，容量结构体
 	输出：0 获取正常 
 		 -1 获取失败
 * */
int get_ssd_info(char *path, ssd_info_t *ssd_info)
{
	int ret;
	struct statfs disk_info;

	if ((ret = statfs(path, &disk_info)) == -1)
	{
		printf("Failed to get file disk information, File:%s, Line:%d\n", __FILE__, __LINE__);
		return -1;
	}

	ssd_info->sum_capacity = (unsigned long long)disk_info.f_blocks * (unsigned long long)disk_info.f_bsize;
	ssd_info->avi_capacity = (unsigned long long)disk_info.f_bavail * (unsigned long long)disk_info.f_bsize;

	//printf("SSD sum capacity:%lld, available capacity:%lld \n", ssd_info->sum_capacity, ssd_info->avi_capacity);
	return 0;
}

