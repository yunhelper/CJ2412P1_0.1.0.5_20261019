#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "ringBuffer.h"


#ifndef min
#define	min(a,b)	((a) < (b) ? (a) : (b))
#define	max(a,b)	((a) > (b) ? (a) : (b))
#endif

#define bcopy(s, d, n) memcpy((d), (s), (n))





/*
 * 初始化环形缓冲区。
 * pRngBuffer：环形缓冲区状态结构体。
 * pDataBuffer：由调用方提供的缓冲区内存。
 * size：缓冲区容量，单位为字节。
 * 返回 0 表示成功；缓冲区结构体或数据区为空、容量为 0 时返回 -1。
 */
int rngBufInit(P_RING_BUFFER_INFO pRngBuffer,
	unsigned char *pDataBuffer,
	int size)
{
	if(size == 0 
		|| NULL == pRngBuffer
		|| NULL == pDataBuffer)
	{
		return -1;
	}

	pRngBuffer->m_pBuffer = pDataBuffer;
	memset(pRngBuffer->m_pBuffer, 0, size);
	
	pRngBuffer->m_BufferSize = size;
	pRngBuffer->m_WritePos = 0;
	pRngBuffer->m_ReadPos = 0;
	
	return 0;
}


/*
 * 判断环形缓冲区是否为空。
 * 缓冲区指针为空时按空缓冲区处理；空返回 1，非空返回 0。
 */
BOOL IsEmpty(P_RING_BUFFER_INFO pRngBuffer)
{
	if(NULL == pRngBuffer)
	{
		return 1;
	}
	
	return (pRngBuffer->m_WritePos == pRngBuffer->m_ReadPos);
}


/*
 * 判断环形缓冲区是否已满。
 * 缓冲区指针为空时返回 1；已满返回 1，未满返回 0。
 */
BOOL IsFull(P_RING_BUFFER_INFO pRngBuffer)
{
	int n;
	if(NULL == pRngBuffer)
	{
		return 1;
	}
	
	n = pRngBuffer->m_WritePos - pRngBuffer->m_ReadPos + 1;

    return ((n == 0) || (n == pRngBuffer->m_BufferSize));
}


/*
 * 从环形缓冲区读取数据。
 * pRngBuffer：环形缓冲区状态结构体。
 * buffer：接收数据的目标地址。
 * nbytes：请求读取的字节数。
 * 返回实际读取的字节数；环形缓冲区指针为空时返回 -1。
 */
int rngBufGet (P_RING_BUFFER_INFO pRngBuffer, unsigned char *buffer, unsigned int nbytes)
{
	int bytesgot;
	int bytes2;
    int posTemp;
	unsigned int writePos;
	
	if(NULL == pRngBuffer)
	{
		return -1;
	}

#if 0
	printf("rngBufGet, m_ReadPos=%d, m_WritePos=%d, nbytes=%d\n", pRngBuffer->m_ReadPos, pRngBuffer->m_WritePos, nbytes);

	return 0;
#endif

    writePos = pRngBuffer->m_WritePos;
	if (writePos >= pRngBuffer->m_ReadPos)
	{
		/* 写位置未回绕，数据位于读位置到写位置之间。 */

		bytesgot = min(nbytes, (writePos - pRngBuffer->m_ReadPos));
		bcopy (&pRngBuffer->m_pBuffer[pRngBuffer->m_ReadPos], buffer, bytesgot);
		pRngBuffer->m_ReadPos += bytesgot;
	}
    else
	{
		/* 写位置已回绕：先读取缓冲区末尾的数据，需要时再从开头继续读取。 */
		
		bytesgot = min(nbytes, pRngBuffer->m_BufferSize - pRngBuffer->m_ReadPos);
		bcopy (&pRngBuffer->m_pBuffer[pRngBuffer->m_ReadPos], buffer, bytesgot);
		posTemp = pRngBuffer->m_ReadPos + bytesgot;

		/* 读到缓冲区末尾时回绕到开头，并在请求长度未满足时继续读取。 */

		if (posTemp == pRngBuffer->m_BufferSize)
	    {
		    bytes2 = min(nbytes - bytesgot, writePos);
		    bcopy (pRngBuffer->m_pBuffer, buffer + bytesgot, bytes2);
		    pRngBuffer->m_ReadPos = bytes2;
		    bytesgot += bytes2;
	    }
		else
		    pRngBuffer->m_ReadPos = posTemp;
	}
	
    return (bytesgot);
}


/*
 * 向环形缓冲区写入数据。
 * pRngBuffer：环形缓冲区状态结构体。
 * buffer：待写入数据的地址。
 * nbytes：请求写入的字节数。
 * 返回实际写入的字节数；环形缓冲区指针为空时返回 -1。
 */
int rngBufPut (P_RING_BUFFER_INFO pRngBuffer, unsigned char *buffer, unsigned int nbytes)
{
	unsigned int bytesput;
    int bytes2;
    int posTemp;
	unsigned int readPos;

	if(NULL == pRngBuffer)
	{
		return -1;
	}

#if 0
	printf("rngBufGet, m_ReadPos=%d, m_WritePos=%d, nbytes=%d\n", pRngBuffer->m_ReadPos, pRngBuffer->m_WritePos, nbytes);
#endif

	readPos = pRngBuffer->m_ReadPos;

    if (readPos > pRngBuffer->m_WritePos)
	{
		/* 读位置在写位置之后，可写入到读位置前一个字节为止。 */

		bytesput = min(nbytes, readPos - pRngBuffer->m_WritePos - 1);
		bcopy (buffer, &pRngBuffer->m_pBuffer[pRngBuffer->m_WritePos], bytesput);
		pRngBuffer->m_WritePos += bytesput;
	}
    else if (readPos == 0)
	{
		/* 读位置位于缓冲区开头，可写入到缓冲区末尾前一个字节。 */

		bytesput = min(nbytes, pRngBuffer->m_BufferSize-pRngBuffer->m_WritePos-1);
		bcopy (buffer, &pRngBuffer->m_pBuffer[pRngBuffer->m_WritePos], bytesput);
		pRngBuffer->m_WritePos += bytesput;
	}
    else
	{
		/* 读位置已回绕且不在开头：先写到缓冲区末尾，需要时再回绕到开头继续写入。 */

		bytesput = min(nbytes, pRngBuffer->m_BufferSize - pRngBuffer->m_WritePos);
		bcopy (buffer, &pRngBuffer->m_pBuffer[pRngBuffer->m_WritePos], bytesput);
		posTemp = pRngBuffer->m_WritePos + bytesput;

		if (posTemp == pRngBuffer->m_BufferSize)
	    {
		    /* 到达缓冲区末尾后回绕；若仍有可用空间，则继续写入。 */

		    bytes2 = min(nbytes-bytesput, readPos-1);
		    bcopy (buffer+bytesput, pRngBuffer->m_pBuffer, bytes2);
		    pRngBuffer->m_WritePos = bytes2;
		    bytesput += bytes2;
	    }
		else
		{
			pRngBuffer->m_WritePos = posTemp;
		}
	}
	
    return (bytesput);
}


/*
 * 查询环形缓冲区当前可写入的字节数。
 * 返回可用空间大小；环形缓冲区指针为空时返回 -1。
 */
int rngFreeBytes(P_RING_BUFFER_INFO pRngBuffer)
{
	int n;

	if(NULL == pRngBuffer)
	{
		return -1;
	}

	n = pRngBuffer->m_ReadPos - pRngBuffer->m_WritePos - 1;
    if (n < 0)
	{
		n += pRngBuffer->m_BufferSize;
    }

    return (n);
}


/*
 * 查询环形缓冲区当前已存储的字节数。
 * 返回已存储的数据长度；环形缓冲区指针为空时返回 -1。
 */
int rngNBytes(P_RING_BUFFER_INFO pRngBuffer)
{
	int n;

	if(NULL == pRngBuffer)
	{
		return -1;
	}

	n = pRngBuffer->m_WritePos - pRngBuffer->m_ReadPos;
    if (n < 0)
	{
		n += pRngBuffer->m_BufferSize;
    }

    return (n);
}




