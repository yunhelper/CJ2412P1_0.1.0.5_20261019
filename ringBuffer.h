#ifndef _RING_BUFFER_H_
#define _RING_BUFFER_H_

typedef int BOOL;

#ifndef TRUE
#define TRUE	1
#endif

#ifndef FALSE
#define FALSE	0
#endif

/* 环形缓冲区结构体 */
typedef struct _tag_ringBuffer_
{
	unsigned int m_BufferSize;

	/* offset from start of buffer where to write next */
	unsigned int m_WritePos;

	/* offset from start of buffer where to read next */
	unsigned int m_ReadPos;
	
	unsigned char* m_pBuffer;
}RING_BUFFER_INFO, *P_RING_BUFFER_INFO;


#ifdef __cplusplus
extern "C"{
#endif

/*
	创建环形缓冲区
参数:
	pRngBuf -- 待创建的环形缓冲区句柄
	pRingBufferInfo -- 环形缓冲区结构体指针
	pDataBuffer -- 数据缓冲区地址
	size -- 待创建的环形缓冲区的尺寸
返回值:
	0  成功
	-1 失败
*/
int rngBufInit(P_RING_BUFFER_INFO pRingBufferInfo,
	unsigned char *pDataBuffer,
	int size);


/*
	判断环形缓冲区是否为空
参数:
	pRngBuffer -- 环形缓冲区句柄
返回值:
	0 非空
	1 空
*/
BOOL IsEmpty(P_RING_BUFFER_INFO pRngBuffer);


/*
	判断环形缓冲区是否填满
参数:
	pRngBuffer -- 环形缓冲区句柄
返回值:
	0 非满
	1 满
*/
BOOL IsFull(P_RING_BUFFER_INFO pRngBuffer);


/*
	从环形缓冲区中提取数据
参数:
	pRngBuffer -- 环形缓冲区句柄
	buffer -- 提取数据存储的地址
	nbytes -- 提取数据的长度
返回值:
	>=0  成功提取的数据长度
	-1 参数错误
*/
int rngBufGet (P_RING_BUFFER_INFO pRngBuffer, unsigned char *buffer, unsigned int nbytes);


/*
	从环形缓冲区中提取数据
参数:
	pRngBuffer -- 环形缓冲区句柄
	buffer -- 提取数据存储的地址
	nbytes -- 提取数据的长度
返回值:
	>=0  成功提取的数据长度
	-1 参数错误
*/
int rngBufPut (P_RING_BUFFER_INFO pRngBuffer, unsigned char *buffer, unsigned int nbytes);


/*
	获取环形缓冲区中的剩余空间
参数:
	pRngBuffer -- 环形缓冲区句柄
返回值:
	>=0  剩余空间长度
	-1   参数错误
*/
int rngFreeBytes(P_RING_BUFFER_INFO pRngBuffer);


/*
	获取环形缓冲区中的空间大小
参数:
	pRngBuffer -- 环形缓冲区句柄
返回值:
	>=0  存储空间大小
	-1   参数错误
*/
int rngNBytes(P_RING_BUFFER_INFO pRngBuffer);



#ifdef __cplusplus
}
#endif


#endif



