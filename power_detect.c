/* GPIO 电源检测相关的物理内存映射初始化。 */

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

/* 打开 /dev/mem 并映射 GPIO 寄存器区域。 */
void GPIO_map_init(void)
{

	if(access("/dev/mem", F_OK) != 0)
	{
		printf("/dev/mem file not exit! File:%s, Line:%d \n", __FILE__, __LINE__);
		return;
	}
	/* 打开物理内存设备，以访问 GPIO 寄存器。 */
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
 * 旧版 GPIO 初始化实现，当前未启用。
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

	system("devmem 0x1fe10500 64 0xFFFFFFFFFF8FFFFC");//将 GPIO03 配置为输出
}*/
