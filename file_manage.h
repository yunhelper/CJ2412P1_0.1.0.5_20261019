/*
 * file_manage.h
 *
 *  Created on: 2019年5月6日
 *      Author: Administrator
 */

#ifndef FILE_MANAGE_H_
#define FILE_MANAGE_H_

/*
 * 	@brief	file store path
 * */

#define FILE_STORE_PATH			"/sata/files/"
#define FILE_OUT_PATH			"/mnt/usb/"
#define FILE_SATA 				"/sata/"


/*
 * 	@breif	启动时自动删除文件限值
 * */
#define AUTO_DELETE_THRESHOLD		3500


/*最大字符串长度*/
#define  MAX_STRING_LEN        (64)
#define FILE_SIZE 49400000 //2600000*19
/*
 * 	@brief	SSD information
 * */
typedef struct ssd_information
{
	unsigned long long sum_capacity;
	unsigned long long avi_capacity;
}ssd_info_t;

/* File Catalogue Table 文件目录表*/
typedef struct stFlCat
{
	unsigned char             fileName[MAX_STRING_LEN];   //文件名
	unsigned char             fileTime[MAX_STRING_LEN];   //文件创建时间
	unsigned long long            fileSize;                   //文件大小（扇区）
} stFlCat_t;


/*------EXTERN------*/
extern int next_package_flag;
extern int stop_export_flag;
extern int g_file_size_save;
extern int file_export_flag ;
/*------FUNCTION------*/
int start_file_export(char *file_name);
int delete_file(char * file_name);
int get_ssd_info(char *path, ssd_info_t *ssd_info);
void auto_delete_ssd(void);

int put_to_file(unsigned char channel, unsigned char *buf, unsigned int length,unsigned char power_off);
#endif /* FILE_MANAGE_H_ */
