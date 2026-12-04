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
	判断环形缓冲区是否为空
参数:
	rngBuf -- 环形缓冲区句柄
返回值:
	0 非空
	1 空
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
	判断环形缓冲区是否填满
参数:
	rngBuf -- 环形缓冲区句柄
返回值:
	0 非满
	1 满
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
	从环形缓冲区中提取数据
参数:
	rngBuf -- 环形缓冲区句柄
	buffer -- 提取数据存储的地址
	nbytes -- 提取数据的长度
返回值:
	>=0  成功提取的数据长度
	-1 参数错误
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
		/* writePos has not wrapped around */
		/*写位置没有回绕*/

		bytesgot = min(nbytes, (writePos - pRngBuffer->m_ReadPos));
		bcopy (&pRngBuffer->m_pBuffer[pRngBuffer->m_ReadPos], buffer, bytesgot);
		pRngBuffer->m_ReadPos += bytesgot;
	}
    else
	{
		/* writePos has wrapped around.  Grab chars up to the end of the
		 * buffer, then wrap around if we need to. */
		/*写位置回绕，先读取尾部数据，然后根据需要回绕*/
		
		bytesgot = min(nbytes, pRngBuffer->m_BufferSize - pRngBuffer->m_ReadPos);
		bcopy (&pRngBuffer->m_pBuffer[pRngBuffer->m_ReadPos], buffer, bytesgot);
		posTemp = pRngBuffer->m_ReadPos + bytesgot;

		/* If pFromBuf is equal to bufSize, we've read the entire buffer,
		 * and need to wrap now.  If bytesgot < maxbytes, copy some more chars
		 * in now. */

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
	从环形缓冲区中提取数据
参数:
	rngBuf -- 环形缓冲区句柄
	buffer -- 提取数据存储的地址
	nbytes -- 提取数据的长度
返回值:
	>=0  成功提取的数据长度
	-1 参数错误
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
		/* readPos is ahead of writePos.  We can fill up to two bytes
		 * before it */

		bytesput = min(nbytes, readPos - pRngBuffer->m_WritePos - 1);
		bcopy (buffer, &pRngBuffer->m_pBuffer[pRngBuffer->m_WritePos], bytesput);
		pRngBuffer->m_WritePos += bytesput;
	}
    else if (readPos == 0)
	{
		/* readPos is at the beginning of the buffer.  We can fill till
		 * the next-to-last element */

		bytesput = min(nbytes, pRngBuffer->m_BufferSize-pRngBuffer->m_WritePos-1);
		bcopy (buffer, &pRngBuffer->m_pBuffer[pRngBuffer->m_WritePos], bytesput);
		pRngBuffer->m_WritePos += bytesput;
	}
    else
	{
		/* readPos has wrapped around, and its not 0, so we can fill
		 * at least to the end of the ring buffer.  Do so, then see if
		 * we need to wrap and put more at the beginning of the buffer. */

		bytesput = min(nbytes, pRngBuffer->m_BufferSize - pRngBuffer->m_WritePos);
		bcopy (buffer, &pRngBuffer->m_pBuffer[pRngBuffer->m_WritePos], bytesput);
		posTemp = pRngBuffer->m_WritePos + bytesput;

		if (posTemp == pRngBuffer->m_BufferSize)
	    {
		    /* We need to wrap, and perhaps put some more chars */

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
	获取环形缓冲区中的剩余空间
参数:
	rngBuf -- 环形缓冲区句柄
返回值:
	>=0  剩余空间长度
	-1   参数错误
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
	获取环形缓冲区中的空间大小
参数:
	rngBuf -- 环形缓冲区句柄
返回值:
	>=0  存储空间大小
	-1   参数错误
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




