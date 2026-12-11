/*
 * 文件管理：写入记录文件、删除文件、管理存储空间并查询磁盘容量。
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

/* 标记是否进入下一数据包处理阶段。 */
int next_package_flag = 0;
int name_num=0;

/*
 * 将数据写入指定通道的记录文件。
 * channel 为通道号，buf 和 length 指定待写入的数据；data_off 非零时结束当前文件。
 * 返回 0 表示处理完成，打开文件失败时返回 -1。
 */
int put_to_file(unsigned char channel, unsigned char *buf, unsigned int length, unsigned char data_off)
{
		static FILE* file_fd[10] = {NULL,NULL,NULL,NULL,NULL,  NULL,NULL,NULL,NULL,NULL};
		static int file_count[10] = {0};
		unsigned long  file_second;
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
			
			sprintf(file_info[channel].file_name, "'%04d%02d%02d%02d%02d%02d.asc'",(sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			sprintf(file_info[channel].file_time, "'%04d-%02d-%02d %02d:%02d:%02d'", (sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			sprintf(path, "/sata/files/%04d%02d%02d%02d%02d%02d.asc",(sys_time.year+2000), sys_time.month, sys_time.day, sys_time.hour, sys_time.minute, sys_time.second);
			//printf("create %s, channel:%d\n",path, channel);
			file_fd[channel]=fopen(path, "wb");
			/* 写入 ASC 记录文件头。 */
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
			file_count[channel] = g_file_size_save; /* 初始化该通道的文件容量计数。 */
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
			file_count[channel] = g_file_size_save; /* 初始化该通道的文件容量计数。 */
		}

#endif
		/* 将当前数据块写入记录文件。 */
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

				/* 将已完成文件的信息写入 SQLite。 */
				file_info[channel].file_id = name_num++;
				file_sqlite_add(&file_info[channel]);
				if(data_off)
				{
					sync();
				}
				//printf("store file name:%s, size:%lld \n", file_info[channel].file_name, file_info[channel].file_size);				
			}
		}
		else	/* 文件达到配置容量上限时暂不继续写入。 */
		{
		}

	return 0;
}

/*
 * 删除存储目录中的指定文件。
 * file_name 为文件名；成功返回 0，参数无效、文件不存在或删除失败时返回 -1。
 */
int delete_file(char * file_name)
{
	char file_path[64] = {0};
	int ret;

	if(NULL == file_name)
	{
		return -1;
	}

	memset(file_path, 0, sizeof(file_path));
	strcpy(file_path, FILE_STORE_PATH);
	strcat(file_path, file_name);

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


/* 存储空间不足或文件数量超过阈值时，删除最早的记录文件。 */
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
 * 获取指定路径所在文件系统的总容量和可用容量。
 * 成功返回 0，查询失败返回 -1。
 */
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

