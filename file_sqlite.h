#ifndef _FILE_SQLITE_H_
#define _FILE_SQLITE_H_
#include <sqlite3.h>
#include <pthread.h>

/* SQLite 数据库文件路径。 */
#define FILE_INFO		"/sata/sqlite/test.db"

/* 文件目录缓存可容纳的最大记录数。 */
#define MAX_FILE_NUM	40960

/* 文件名缓冲区长度，单位为字节。 */
#define NAME_SIZE 		64

/* 日期和时间字段。 */
typedef struct file_times
{
	unsigned char   year;  /* 年。 */
	unsigned char   month; /* 月。 */
	unsigned char   day;   /* 日。 */
	unsigned char   hour;  /* 时。 */
	unsigned char   min;   /* 分。 */
	unsigned char   sec;   /* 秒。 */
}times_t;

/* 文件元数据记录。 */
/* 使用紧凑布局，避免字段间产生填充字节。 */
 #pragma pack(push)
 #pragma pack(1)
typedef struct file_info
{
	unsigned int file_id; /* 文件记录编号。 */
	char file_name[NAME_SIZE];						/* 文件名。 */
	unsigned long long file_size;	          		/* 文件大小，单位为字节。 */
	char file_time[24];		  						/* 文件时间字符串。 */
}file_info_t;
#pragma pack(pop)

/* 用于文件目录列表的元数据记录，采用紧凑布局。 */
#pragma pack(push)
#pragma pack(1)
typedef struct file_table_info
{
	unsigned int file_id; /* 文件记录编号。 */
	
	char file_name[NAME_SIZE];						/* 文件名。 */
	unsigned long long file_size;	          		/* 文件大小，单位为字节。 */
	char file_time[24];		  						/* 文件时间字符串。 */
}file_table_info_t;
#pragma pack(pop)

extern file_table_info_t file_table_info_s[MAX_FILE_NUM];

/* 数据库查询结果及记录总数。 */
extern unsigned int req_file_count;
extern file_info_t reqlast_msg;

/* 打开数据库；首次使用时创建文件信息表。 */
int sqlite_init(void);

/* 关闭数据库连接。 */
void sqlite_close(void);

/* 新增一条文件元数据记录。 */
int file_sqlite_add(file_info_t* info);

/* 删除一条文件元数据记录。 */
int file_sqlite_delete(file_info_t* info);

/* 查询数据库中的文件记录总数。 */
int sqlite_file_count(void);

/* 查询文件目录并填充 file_table_info_s。 */
int file_sqlite_request(void);

/* 查询时间最早的一条记录并保存到 reqlast_msg。 */
int sqlite_request_last(void);

/* 删除指定路径对应的数据库文件。 */
void delete_sqlite(char *file_name);

/* 写入测试用文件记录。 */
void sqlite_test(void);

/* 扫描文件目录并补齐数据库中缺失的文件记录。 */
int check_file(void);

/* 查询指定文件的元数据；数据库中无记录时尝试补录。 */
int sqlite_getfile(char *FileName);

#endif
