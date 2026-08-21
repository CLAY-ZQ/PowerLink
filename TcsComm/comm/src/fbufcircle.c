// ============================================================================
//	2012-2026, All Rights Reserved					
//								      	
// 文件名 ： fbufcircle.c				    	      	
// 产品：公共类封装					      	
// 作者：唐庆林
// 日期：							      	
// 文件描述:  环形队列，注意"只限在两个线程之间共享数据。		      	
//
// 修改日志:	(可选)						
//  Date     Who   Rev			Comments			
// ============================================================================/
#include "fbufcircle.h"

void FBInitCircleWR(FBufCircle* pCircle)
{
	pCircle->iReadPtr = 0;
	pCircle->iWritePtr = 0;
}

int FBInitCircle(FBufCircle *pCircle, int iElementCnt)
{
	pCircle->iElementCnt = iElementCnt;
	pCircle->iReadPtr = 0;
	pCircle->iWritePtr = 0;
	pCircle->aDataElm = malloc(sizeof(FBufElement)*iElementCnt);
	if (pCircle->aDataElm == 0)
		return -1;
	else
		return 0;
}
int FBReadElement(FBufCircle *pCircle, char *pReadBuf,int iBufLen)
{
	int iDataLen = 0;
	int iWritePtr = pCircle->iWritePtr;
	int iReadPtr = pCircle->iReadPtr;
	int iAvlCnt = iWritePtr - iReadPtr;
	if (iAvlCnt < 0)
		iAvlCnt += pCircle->iElementCnt;
	if (iAvlCnt<=0)
	{
		return 0;
	}
	else
	{
		iDataLen = pCircle->aDataElm[iReadPtr].iDataLen;
		if (iBufLen >= iDataLen)
		{
			memcpy(pReadBuf, pCircle->aDataElm[iReadPtr].aDataBuf, iDataLen);
		}
		else
		{
			iDataLen = 0;
		}
		free(pCircle->aDataElm[iReadPtr].aDataBuf);
		pCircle->aDataElm[iReadPtr].iDataLen = 0;
		iReadPtr++;
		if (iReadPtr >= pCircle->iElementCnt)
		{
			iReadPtr -= pCircle->iElementCnt;
		}
		pCircle->iReadPtr = iReadPtr;
		return iDataLen;
	}
	
}
int FBAppendElement(FBufCircle *pCircle, char *pDataBuf,int iDataLen)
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
		pCircle->aDataElm[iWritePtr].aDataBuf = NULL;
		pCircle->aDataElm[iWritePtr].aDataBuf = (char*)malloc(iDataLen);
		if(pCircle->aDataElm[iWritePtr].aDataBuf != NULL )
			memcpy(pCircle->aDataElm[iWritePtr].aDataBuf, pDataBuf,iDataLen);
		pCircle->aDataElm[iWritePtr].iDataLen = iDataLen;
		iWritePtr++;
		if (iWritePtr >= pCircle->iElementCnt)
		{
			iWritePtr -= pCircle->iElementCnt;
		}
		pCircle->iWritePtr = iWritePtr;
		return 0;
	}
}
void FBReleaseCircle(FBufCircle *pCircle)
{
	int i;
	for (i = pCircle->iReadPtr;; i++)
	{
		if (i >= pCircle->iElementCnt)
			i -= pCircle->iElementCnt;
		if (i == pCircle->iWritePtr)
			break;
		free(pCircle->aDataElm[i].aDataBuf);
		pCircle->aDataElm[i].iDataLen = 0;
	}
	pCircle->iElementCnt = 0;
	pCircle->iReadPtr = 0;
	pCircle->iWritePtr = 0;
	if (pCircle->aDataElm)
	{
		free(pCircle->aDataElm);
		pCircle->aDataElm = 0;
	}
}

