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
#include "power_time.h"

unsigned char can_send_flag = 0;
int time_accu_power = 0 , time_now_power = 0 , time_temp_power = 0;

/*
 * 	@brief	 
 	上电累加工作时间
 	输入：无
 	输出： 1正常 
 		   0异常
 * */
int recv_power_time(void)
{
	FILE *file;
    FILE *tfile;
    FILE *afile;
    FILE *wfile;
	int ch1=0;
	int ch2=0;
    int ch3=0;
	int i =0;	
	char data[4]={0};

//打开临时上电文件
	if(access(TEMP_TIME_FILE, F_OK) != 0)
	{
		if(access("/sata/powertime_file",F_OK)!=0)
		{
			system("mkdir /sata/powertime_file");
			
		}
		tfile = fopen(TEMP_TIME_FILE, "w");
		if(tfile == NULL)
		{
			printf("open temptime file error!\n");
			//return 0;
		}
	}
	else
	{
	    tfile = fopen(TEMP_TIME_FILE,"rb");
		if(tfile == NULL)
		{
			printf("open temptime file error!\n");
			//return 0;
		}
	    while(fread(&ch1,sizeof(int),1,tfile) == 1)
	    {
	        printf("temptime : %d *****************\n",ch1);
	    }
	}
	time_temp_power = ch1;
	fclose(tfile);
    //printf("error :%d\n",ferror(tfile));
//获取累计时间,并完成累加
	i=0;
	if(access(ACCU_TIME_FILE, F_OK) != 0)
	{
		if(access("/sata/powertime_file",F_OK)!=0)
		{
			system("mkdir /sata/powertime_file");
		}
		afile = fopen(ACCU_TIME_FILE, "w");
		if(afile == NULL)
		{
			printf("open temptime file error!\n");
			//return 0;
		}
	}
	else
	{
		afile = fopen(ACCU_TIME_FILE,"rb+");
		if(afile == NULL)
		{
			printf("open accutime file error!\n");
			//return 0;
		}
	    while(fread(&ch2,sizeof(int),1,afile) == 1)
	    {
	        printf("accutime : %d *****************\n",ch2);
	    }
	}
    fclose(afile);
    
	time_accu_power = ch2;
	time_accu_power = (time_accu_power + time_temp_power);
    printf("time_accu_power = %d !!!!!!!!!!!!!!!!\n",time_accu_power);
   
#if 1


    wfile = fopen(ACCU_TIME_FILE,"wb");
    if(wfile == NULL)
	{
		printf("open accutime file error!\n");
		return 0;
	}
#endif
	fseek(wfile,0,SEEK_SET);
	fwrite(&time_accu_power,sizeof(int),1,wfile);
	sync();
	fclose(wfile);
	return 1;
}
/*
 * 	@brief	 
 	当前累计上电时间
 	输入：无
 	输出： 1正常 
 		   0异常
 * */

int this_time_add(void * pParam)
{
	time_t time_second;
	FILE *file;
    FILE *tfile;
    time_t time1;
    time_t time2;
	int time3 = 0,i=0;
	int data = 0;
   
    time1 = time(NULL);
    
	while(1)
	{
        tfile = fopen(TEMP_TIME_FILE,"rb+");
        if(tfile == NULL)
        {
            printf("open temptime file error!\n");
            return 0;
        }
        
		//time++;
        time2 = time(NULL);
        time3 = time2 - time1;

        if(0 == time3 % 3)
        {
            time_now_power = time_accu_power + time3;
            can_send_flag = 1;
            
        }
        
        fseek(tfile,0,SEEK_SET);
		fwrite(&time3,4,1,tfile);
		sync();
        fclose(tfile);
        usleep(1000000);
		i++;
		if(i == 1800)
		{
			system("echo 3 > /proc/sys/vm/drop_caches");
			i = 0;
		}
		//printf("start time : %ds \n",time3);

	}
	
}
/*
 * 	@brief	 
 	上电时间累加线程
 	输入：无
 	输出：无 
 * */

void thistime_init(void)
{

	pthread_t threadId1 = 0;
	struct sched_param sched1;

	sched1.sched_priority =8;
	pthread_create(&threadId1, NULL, this_time_add, NULL);
	pthread_setschedparam(threadId1,SCHED_RR,&sched1); 
}


