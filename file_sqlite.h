#ifndef _FILE_SQLITE_H_
#define _FILE_SQLITE_H_
#include <sqlite3.h>
#include <pthread.h>

/*
 * 	@brief	SQL file name
 * */
#define FILE_INFO		"/sata/sqlite/test.db"

/*
 * 	@brief	file number
 * */
#define MAX_FILE_NUM	40960

/*
 * 	@brief	name size
 * */
#define NAME_SIZE 		64

/*
 * 	@breif	times
 * */
typedef struct file_times
{
	unsigned char   year;
	unsigned char   month;
	unsigned char   day;
	unsigned char   hour;
	unsigned char   min;
	unsigned char   sec;
}times_t;

/*
 * 	@breif	file_info struct
 * */
 #pragma pack(push)
 #pragma pack(1)
typedef struct file_info
{
	unsigned int file_id;
	char file_name[NAME_SIZE];						//文件名
	unsigned long long file_size;	          		//文件大小
	char file_time[24];		  						//文件时间
}file_info_t;
#pragma pack(pop)

#pragma pack(push)
#pragma pack(1)
typedef struct file_table_info
{
	unsigned int file_id;
	
	char file_name[NAME_SIZE];						//文件名
	unsigned long long file_size;	          		//文件大小
	char file_time[24];		  						//文件时间
}file_table_info_t;
#pragma pack(pop)

extern file_table_info_t file_table_info_s[MAX_FILE_NUM];
/*------EXTERN------*/
extern unsigned int req_file_count;
extern file_info_t reqlast_msg;

/*------FUNCTION------*/
int sqlite_init(void);
void sqlite_close(void);
int file_sqlite_add(file_info_t* info);
int file_sqlite_delete(file_info_t* info);
int sqlite_file_count(void);
int file_sqlite_request(void);
int sqlite_request_last(void);
void delete_sqlite(char *file_name);
void sqlite_test(void);
int check_file(void);
int sqlite_getfile(char *FileName);

#endif
