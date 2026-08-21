
#include <stdarg.h>
#include <stdio.h>
#ifndef _WIN32
#include <unistd.h>
#ifndef _MT6816
#include <execinfo.h>
#endif
#include <sys/time.h>
#include <wait.h>
#include <pthread.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include "runstat.h"

int AlreadyRunning(const char *pLockFile)
{
#ifndef _WIN32
	int fdLockFile;
	char aPid[32];
	struct flock fl;
	fdLockFile = open(pLockFile, O_RDWR | O_CREAT, 666);
	if (fdLockFile<0)
	{
		printf("open %s  failed.\n", pLockFile);
		return 1;
	}
	fl.l_type = F_WRLCK;
	fl.l_whence = SEEK_SET;
	fl.l_start = 0;
	fl.l_len = 0;
	if (fcntl(fdLockFile, F_SETLK, &fl)<0)
	{
		close(fdLockFile);
		return 1;
	}

	ftruncate(fdLockFile, 0);
	sprintf(aPid, "%d", (int)getpid());
	write(fdLockFile, aPid, strlen(aPid) + 1);
#endif
	return 0;

}

// ============================================================================
// 函数功能：检查进程是否在运行，通过文件为锁定认为在运行
// 输入参数：无
// 输出参数：无
// 返回值：  0
// ============================================================================
int FindRunning(const char *pLockFile)
{
#ifndef _WIN32
	int fdLockFile;
	struct flock fl;
	fdLockFile = open(pLockFile, O_RDWR, 666);
	if (fdLockFile<0)
	{
		return 0;
	}
	fl.l_type = 0;
	fl.l_whence = 0;
	fl.l_start = 0;
	fl.l_len = 0;
	if (fcntl(fdLockFile, F_GETLK, &fl)<0)
	{
		close(fdLockFile);
		return 0;
	}
	else
	{
		close(fdLockFile);
		if (fl.l_type == F_WRLCK)
		{
			return 1;
		}
		else
		{
			return 0;
		}
	}
#endif
	return 0;
}

// ============================================================================
// 函数功能：以16进制打印内存
//
// 输入参数：p 内存指针，len内存长度
// 输出参数：无
// 返回值：  无
// ============================================================================
void PrintHex(char *p, int len)
{
	int i;
	char *pDst=(char *)malloc(len*3+2);
	char *pBuf=pDst;

	for(i=0;i<len;i++,p++)
	{
		unsigned char cT=*(unsigned char *)p;
		unsigned char cT1=(cT&0xF0);
		cT1=(cT1>>4);
		if( cT1<10)
		{
			*pBuf=(cT1+'0');
		}
		else
		{
			*pBuf=(cT1-10+'A');
		}
		pBuf++;
		cT1=(cT&0x0F);
		if( cT1<10)
		{
			*pBuf=(cT1+'0');
		}
		else
		{
			*pBuf=(cT1-10+'A');
		}
		pBuf++;
		*pBuf=' ';
		pBuf++;

	}
	*pBuf='\n';
	pBuf++;
	*pBuf=0;
	printf((char *)pDst);
	free(pDst);
}


// ============================================================================
// 函数功能：写程序崩溃日志
// 输入参数：无
// 输出参数：无
// 返回值：  0
// ============================================================================
static void WriteErrorLog(char *pSig)
{
	struct   tm     *timenow;         //实例化tm结构指针
	time_t tCurTime;
	char sLogFile[64];
	FILE *fp;
	void *array[20];
	size_t size;
	char **strings;
	size_t i;
#ifndef _MT6816
#ifndef _WIN32
	size =backtrace(array, 20);
	strings = (char **)backtrace_symbols(array, size);
#else
	char *nosup[] = { "no support" };
	size = 1;
	strings = nosup;
	array[0] = 0;
#endif
	timenow = localtime(&tCurTime);
	if(timenow==0)
	{
		printf("WriteErrorLog failed ! line=%d \n",__LINE__);
		return ;
	}
	sprintf(sLogFile,"./%s%02d.date",pSig,timenow->tm_sec);
	fp=fopen(sLogFile,"w");
	if(fp==0)
	{
		printf("WriteErrorLog failed ! line=%d \n",__LINE__);
		return ;
	}
	fprintf(fp,"%s%04d%02d%02dH%02d%02d%02d",pSig,timenow->tm_year+1900,timenow->tm_mon+1,timenow->tm_mday ,timenow->tm_hour,timenow->tm_min ,timenow->tm_sec);
	fprintf(fp,"addr2line -C -f -e program address\n");
	for (i = 0; i < size; i++) {
		fprintf(fp, "%d %s \n",i,strings[i]);

	}

	free (strings);

	fclose(fp);
#endif

}
// ============================================================================
// 函数功能：处理SIGSEGV信号量
// 输入参数：无
// 输出参数：无
// 返回值：  0
// ============================================================================
void ProcessSIG(int iSig)
{
	switch(iSig)
	{
	case SIGSEGV:
		WriteErrorLog((char *)"segv");
	    exit(1);
		abort();
		break;
#ifndef _WIN32
	case SIGPIPE:
		printf("Pipe break **************\n");
		break;
	case SIGFPE:
		WriteErrorLog((char *)"fpe");
		exit(1);
		abort();
		break;
	case SIGCHLD:
		{
			int stat;
			int pid;
			pid=waitpid(-1,&stat,WNOHANG);
			if(WIFEXITED(stat)){
				 printf("The child %d exit with code %d\n", pid, WEXITSTATUS(stat));   
			}
		}
		break;
#endif
	default:
		break;

	};
}


