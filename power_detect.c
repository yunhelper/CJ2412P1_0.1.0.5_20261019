/*
*	GPIO映射初始化
*   power_detect.c
* 
*   Created on: 2022年11月26日
*      Author: Administrator
*/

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

#include "local_bus.h"
#include "power_detect.h"


static map_param_t GPIO_map_param_data = {
		0,
		PTHREAD_MUTEX_INITIALIZER,
		PTHREAD_MUTEX_INITIALIZER,
		NULL,
		NULL,
		NULL,
		NULL,

		NULL,
		NULL,
		NULL,
		NULL,
		NULL,


		0,
		0,
};

/*
*GPIO映射初始化
*输入：无
*输出：无
*/

void GPIO_map_init(void)
{

	if(access("/dev/mem", F_OK) != 0)
	{
		printf("/dev/mem file not exit! File:%s, Line:%d \n", __FILE__, __LINE__);
		return;
	}
	/*open /dev/mem*/
#if 1
	GPIO_map_param_data.map_fd = open("/dev/mem", O_RDWR | O_SYNC);
	if(GPIO_map_param_data.map_fd < 0)
	{
		sleep(3);
		GPIO_map_param_data.map_fd = open("/dev/mem", O_RDWR | O_SYNC);
		if(GPIO_map_param_data.map_fd < 0)
		{
			printf("open /dev/mem error! File:%s, Line:%d \n", __FILE__, __LINE__);
			return;
		} 
	}
	map_open(&GPIO_map_param_data, GPIO_BASE_ADDRESS, GPIO_ADDRESS_LEN);


	//memset(map_param_data.map_address, 0 ,1*MBYTE1);

	close(GPIO_map_param_data.map_fd);
#endif

}

 /*
*GPIO初始化
*输入：无
*输出：无
*/
/*
void power_detect_init(void)
{
	int i=0;
	unsigned long long reg;

	reg=*(volatile unsigned long long *)(GPIO_map_param_data.map_address[0]+0x500);
	printf("1reg500=0x%llx\n",reg);
	*(volatile unsigned long long *)(GPIO_map_param_data.map_address[0]+0x500) = reg | (0x1<<3);
	reg=*(volatile unsigned long long *)(GPIO_map_param_data.map_address[0]+0x500);
	printf("1reg500=0x%llx\n",reg);

	system("devmem 0x1fe10500 64 0xFFFFFFFFFF8FFFFC");//GPIO03 杈揷hu	
}*/
