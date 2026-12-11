#ifndef _RING_BUFFER_H_
#define _RING_BUFFER_H_

typedef int BOOL;

#ifndef TRUE
#define TRUE	1
#endif

#ifndef FALSE
#define FALSE	0
#endif

/* 环形缓冲区状态；读写位置均为相对于数据区起点的偏移量。 */
typedef struct _tag_ringBuffer_
{
	unsigned int m_BufferSize;

	/* 下一个写入位置的偏移量。 */
	unsigned int m_WritePos;

	/* 下一个读取位置的偏移量。 */
	unsigned int m_ReadPos;
	
	/* 调用方提供的数据区；环形缓冲区不负责分配或释放该内存。 */
	unsigned char* m_pBuffer;
}RING_BUFFER_INFO, *P_RING_BUFFER_INFO;


#ifdef __cplusplus
extern "C"{
#endif

/*
 * 初始化环形缓冲区。
 * pRingBufferInfo：环形缓冲区状态结构体。
 * pDataBuffer：调用方提供的数据区。
 * size：数据区容量，单位为字节；环形缓冲区可用容量为 size - 1。
 * 返回 0 表示成功；状态结构体或数据区为空、容量为 0 时返回 -1。
 */
int rngBufInit(P_RING_BUFFER_INFO pRingBufferInfo,
	unsigned char *pDataBuffer,
	int size);


/*
 * 判断环形缓冲区是否为空。
 * pRngBuffer：环形缓冲区状态结构体。
 * 返回 TRUE 表示为空或结构体指针为空，FALSE 表示非空。
 */
BOOL IsEmpty(P_RING_BUFFER_INFO pRngBuffer);


/*
 * 判断环形缓冲区是否已满。
 * pRngBuffer：环形缓冲区状态结构体。
 * 返回 TRUE 表示已满或结构体指针为空，FALSE 表示未满。
 */
BOOL IsFull(P_RING_BUFFER_INFO pRngBuffer);


/*
 * 从环形缓冲区读取数据。
 * pRngBuffer：环形缓冲区状态结构体。
 * buffer：接收数据的目标地址。
 * nbytes：请求读取的字节数。
 * 返回实际读取的字节数；环形缓冲区结构体指针为空时返回 -1。
 */
int rngBufGet (P_RING_BUFFER_INFO pRngBuffer, unsigned char *buffer, unsigned int nbytes);


/*
 * 向环形缓冲区写入数据。
 * pRngBuffer：环形缓冲区状态结构体。
 * buffer：待写入数据的地址。
 * nbytes：请求写入的字节数。
 * 返回实际写入的字节数；环形缓冲区结构体指针为空时返回 -1。
 */
int rngBufPut (P_RING_BUFFER_INFO pRngBuffer, unsigned char *buffer, unsigned int nbytes);


/*
 * 查询环形缓冲区当前可写入的字节数。
 * pRngBuffer：环形缓冲区状态结构体。
 * 返回可用空间大小；环形缓冲区结构体指针为空时返回 -1。
 */
int rngFreeBytes(P_RING_BUFFER_INFO pRngBuffer);


/*
 * 查询环形缓冲区当前已存储的字节数。
 * pRngBuffer：环形缓冲区状态结构体。
 * 返回已存储的数据长度；环形缓冲区结构体指针为空时返回 -1。
 */
int rngNBytes(P_RING_BUFFER_INFO pRngBuffer);



#ifdef __cplusplus
}
#endif


#endif



