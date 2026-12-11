/* 文件管理模块的路径配置、数据结构及接口声明。 */

#ifndef FILE_MANAGE_H_
#define FILE_MANAGE_H_

/* 文件存储、导出和 SATA 根目录。 */
#define FILE_STORE_PATH			"/sata/files/"
#define FILE_OUT_PATH			"/mnt/usb/"
#define FILE_SATA 				"/sata/"

/* 文件数量超过该阈值时触发存储清理。 */
#define AUTO_DELETE_THRESHOLD		3500

/* 文件名和时间字符串缓冲区的长度。 */
#define  MAX_STRING_LEN        (64)

/* 文件大小常量，单位为字节。 */
#define FILE_SIZE 49400000

/* 文件系统容量信息，单位为字节。 */
typedef struct ssd_information
{
	unsigned long long sum_capacity; /* 总容量。 */
	unsigned long long avi_capacity; /* 当前可用容量。 */
}ssd_info_t;

/* 文件目录项。 */
typedef struct stFlCat
{
	unsigned char             fileName[MAX_STRING_LEN]; /* 文件名。 */
	unsigned char             fileTime[MAX_STRING_LEN]; /* 文件时间。 */
	unsigned long long            fileSize;               /* 文件大小，单位为字节。 */
} stFlCat_t;

/* 文件管理模块共享状态。 */
extern int next_package_flag;
extern int stop_export_flag;
extern int g_file_size_save;
extern int file_export_flag ;

/* 启动导出指定文件。 */
int start_file_export(char *file_name);

/* 删除指定文件；成功返回 0，失败返回 -1。 */
int delete_file(char * file_name);

/* 查询指定路径所在文件系统的总容量和可用容量。 */
int get_ssd_info(char *path, ssd_info_t *ssd_info);

/* 存储空间不足或文件数量超限时清理旧文件。 */
void auto_delete_ssd(void);

/*
 * 将数据写入指定通道的记录文件。
 * power_off 非零时结束当前文件并登记文件信息。
 */
int put_to_file(unsigned char channel, unsigned char *buf, unsigned int length,unsigned char power_off);

#endif /* FILE_MANAGE_H_ */
