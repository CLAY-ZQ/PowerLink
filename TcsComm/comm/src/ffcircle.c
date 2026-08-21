// ============================================================================
//	2012-2026, All Rights Reserved					
//								      	
// 文件名 ： ffcircle.c				    	      	
// 产品：公共类封装					      	
// 作者：唐庆林
// 日期：							      	
// 文件描述:  环形队列，注意"只限在两个线程之间共享数据。		      	
//
// 修改日志:	(可选)						
//  Date     Who   Rev			Comments			
// ============================================================================/
#include "ffcircle.h"

int FCInitCircle(FFCircle *pCircle, int iElemenSize, int iElementCnt)
{
	pCircle->iAllSize = iElemenSize*iElementCnt;
	pCircle->iElementCnt = iElementCnt;
	pCircle->iElementSize = iElemenSize;
	pCircle->iReadPtr = 0;
	pCircle->iWritePtr = 0;
	pCircle->pDataBuf = malloc(pCircle->iAllSize);
	if (pCircle->pDataBuf == 0)
		return -1;
	else
		return 0;
}
int FCReadElement(FFCircle *pCircle, void *pElement)
{
	int iWritePtr = pCircle->iWritePtr;
	int iReadPtr = pCircle->iReadPtr;
	int iAvlCnt = iWritePtr - iReadPtr;
	if (iAvlCnt < 0)
		iAvlCnt += pCircle->iElementCnt;
	if (iAvlCnt==0)
	{
		return -1;
	}
	else
	{
		void *pBuf = pCircle->pDataBuf + iReadPtr*pCircle->iElementSize;
		memcpy(pElement, pBuf, pCircle->iElementSize);
		iReadPtr++;
		if (iReadPtr>= pCircle->iElementCnt)
		{
			iReadPtr -= pCircle->iElementCnt;
		}
		pCircle->iReadPtr = iReadPtr;
		return 0;
	}
	
}
int FCAppendElement(FFCircle *pCircle, void *pElement)
{
	int iReadPtr = pCircle->iReadPtr;
	int iWritePtr = pCircle->iWritePtr;
	int iAvlCnt = iReadPtr-iWritePtr ;
	if (iAvlCnt <= 0)
		iAvlCnt += pCircle->iElementCnt;
	if (iAvlCnt <= 1) //没有空间
	{
		return -1;
	}
	else
	{
		void *pBuf = pCircle->pDataBuf + iWritePtr*pCircle->iElementSize;
		memcpy(pBuf, pElement, pCircle->iElementSize);
		iWritePtr++;
		if (iWritePtr >= pCircle->iElementCnt)
		{
			iWritePtr -= pCircle->iElementCnt;
		}
		pCircle->iWritePtr = iWritePtr;
		return 0;
	}
}
void FCReleaseCircle(FFCircle *pCircle)
{
	pCircle->iAllSize = 0;
	pCircle->iElementCnt = 0;
	pCircle->iElementSize = 0;
	pCircle->iReadPtr = 0;
	pCircle->iWritePtr = 0;
	if (pCircle->pDataBuf)
	{
		free(pCircle->pDataBuf);
		pCircle->pDataBuf = 0;
	}
}

