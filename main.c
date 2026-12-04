#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include "local_bus.h"
#include "time_handle.h"
//#include "protocol.h"
#include "temp_rtc_i2c.h"
//#include "param_config.h"
#include "file_sqlite.h"
#include "power_detect.h"
//#include "watch_dog.h"
#include "file_manage.h"
#include "xml_param_config.h"
#include <sys/vfs.h> 
#include <string.h>
#include "power_time.h"

//#define CAN_RECORD_VERSION		"CJ2412P1-RQ-01-V0.1.0.4-test-20261014"

#define CAN_RECORD_VERSION		"CJ2412P1-RQ-01-V0.1.0.5-18date1count-20261019"
//extern device_param_t config_param; 
extern void InitUdpServer();
extern unsigned char all_write_flag;
extern can_send_frame_t can_frame_s;
extern can_recv_id_t can_recv_id;
extern can_send_id_t can_send_id;
extern device_error_t device_err;

void HandleSig(int signo)
{
	if(SIGCHLD == signo)
	{
		printf("%s(line=%d):get a SIGCHID signal!\n",__func__,__LINE__);
	}
	if((SIGKILL == signo) ||(SIGTERM == signo))
	{
		printf("%s(line=%d):get a SIGKILL signal!\n",__func__,__LINE__);
		system("umount /mnt/usb");
		exit(-1);
	}
	if (SIGINT == signo || SIGTSTP == signo)
      {
        	printf("\n\033[0;31mprogram termination abnormally!\033[0;39m\n");
		system("umount /mnt/usb");
        	exit(-1);
       }
	if(SIGTERM == signo)
	{
		printf("%s(line=%d):get a SIGKILL signal!\n",__func__,__LINE__);
		system("umount /mnt/usb");
	}
}

/*
 * 	@brief	MAIN
 * */
unsigned char send_data[50]={0};
unsigned char send_data2[50]={0};

int main(int argc, char *argv[])
{
	int i=0,j=0;
	int set_bps;
	unsigned long time_test = 0;
        
	struct IP_INFO  info;
	struct RTC_Time rtc_time;
	signal(SIGINT, HandleSig);
	signal(SIGTERM, HandleSig);
	signal(SIGPIPE, SIG_IGN);
	signal(SIGCHLD, HandleSig);
	signal(SIGKILL, HandleSig);
	signal(SIGKILL, HandleSig);//kill
	printf("Program version:%s\n", CAN_RECORD_VERSION);

	if(access(SET_FILE_PATH, F_OK) != 0)
	{
		printf("config_file no exists creat config file \n");
		if(access("/sata/files/config/",F_OK)!=0)
		{
			if(access("/sata/files/",F_OK)!=0)
			{
				system("mkdir /sata/files");
			}
			system("mkdir /sata/files/config");
		}
		write_xml();
		read_xml(&info);
	}
	else
	{
		read_xml(&info);
	}	
	char version[80];

	sprintf(version,"echo > /sata/files/config/APP_version %s",CAN_RECORD_VERSION);
	system(version);	
	//传入参数
	g_file_size_save=atoi(info.g_file_size_save);
	g_write_block_size=atoi(info.g_write_block_size);
	set_bps=atoi(info.can_bps);
    can_recv_id.id_time_set1 = atoi(info.can_recv_id_time_set1);
    can_recv_id.id_time_set2 = atoi(info.can_recv_id_time_set2);
    can_recv_id.id_time_set3 = atoi(info.can_recv_id_time_set3);
    can_recv_id.id_time_set4 = atoi(info.can_recv_id_time_set4);
	
	can_recv_id.id_inquire1 = atoi(info.can_recv_id_inquire1);
    can_recv_id.id_inquire2 = atoi(info.can_recv_id_inquire2);
    can_recv_id.id_inquire3 = atoi(info.can_recv_id_inquire3);
    can_recv_id.id_inquire4 = atoi(info.can_recv_id_inquire4);

	can_send_id.id_time_set1 = atoi(info.can_send_id_time_set1);
    can_send_id.id_time_set2 = atoi(info.can_send_id_time_set2);
    can_send_id.id_time_set3 = atoi(info.can_send_id_time_set3);
    can_send_id.id_time_set4 = atoi(info.can_send_id_time_set4);

	can_send_id.id_hardwareinf = atoi(info.can_send_id_hardwareinf);
    can_send_id.id_softinf = atoi(info.can_send_id_softinf);
    can_send_id.id_faultinf = atoi(info.can_send_id_faultinf);
    can_send_id.id_setdata = atoi(info.can_send_id_setdata);

	printf("recv_time_set: %x , %x , %x , %x \n",can_recv_id.id_time_set1,can_recv_id.id_time_set2,can_recv_id.id_time_set3,can_recv_id.id_time_set4);
	printf("inquire: %x , %x , %x , %x \n",can_recv_id.id_inquire1,can_recv_id.id_inquire2,can_recv_id.id_inquire3,can_recv_id.id_inquire4);
	printf("send_time_set: %x , %x , %x , %x \n",can_send_id.id_time_set1,can_send_id.id_time_set2,can_send_id.id_time_set3,can_send_id.id_time_set4);
	printf("other: %x , %x , %x , %x \n",can_send_id.id_faultinf,can_send_id.id_hardwareinf,can_send_id.id_setdata,can_send_id.id_softinf);
    
	/*IP配置*/
	
	char  eth1_ip[50]={0};
	char  eth0_ip[50]={0};
    
    sprintf(send_data,"%s",info.version);
    printf("%s\n",send_data);

	sprintf(send_data2,"%s",info.hardware_version);
    printf("%s\n",send_data2);

	sprintf(eth0_ip,"ifconfig eth0 %s",info.eth0_ip);
	sprintf(eth1_ip,"ifconfig eth1 %s",info.eth1_ip);
	
	printf("eth0_ip config =%s \n",eth0_ip);
	printf("eth1_ip config =%s \n",eth1_ip);
	system(eth0_ip);
	system(eth1_ip);
	//system("export TZ=UTC-16:00");

	if(g_file_size_save > 52428800)
	{
		g_file_size_save = 20971520;
	}
	else
	{
		printf("\ng_file_size_save =%d \n",g_file_size_save);
		printf("\ng_write_block_size =%d\n",g_write_block_size);
	}
	

	/*初始化配置*/
	map_init();
	//watch_dog_init();	
	device_err.time_recv_error = HM8563_read(&rtc_time); 
	set_system_time((sys_time_t *)&rtc_time);
	local_bus_init();
	GPIO_map_init();
	send_can_init();
	//recv_power_time();
  	//thistime_init();	
	/*初始化队列*/
	init_queue_all();
	/*数据库配置*/
	system("mkdir /sata/sqlite/");
	sqlite_init();
	/*上电查看文件数量*/
	check_file();
	/*自动回删*/
	auto_delete_ssd();
	start_second = time(NULL);
	printf("now time : %ld \n",start_second);
	/*波特率配置*/
	StartCapture_power_on(set_bps);
	start_capture();
	
	while(1)
	{
		sleep(5);
	}
}
