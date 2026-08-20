//液晶、IP设置接口
//双机，多板卡
#ifndef _WIN32
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#endif

#include "os_func.h"
#include "sys_define.h"
#include "thread.h"

static void OsFunc_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

/*线程接口
    func：函数名称
    arg：函数带入参数
    stack_size：堆栈大小
    priority：优先级：-1 ~ 99,值越小优先级越高
*/
extern int sys_thread_creat(void* (*func)(void*), void* arg, int stack_size, int priority)
{
#ifndef _WIN32
    pthread_t		sysThreadId;
    pthread_attr_t 	sysThreadAttr;
    struct          sched_param param;
    int             ret;
    
    param.sched_priority = priority;                                    //priority:99
    pthread_attr_init(&sysThreadAttr);
    pthread_attr_setscope(&sysThreadAttr,PTHREAD_SCOPE_SYSTEM);
    pthread_attr_setdetachstate(&sysThreadAttr,PTHREAD_CREATE_DETACHED);// PTHREAD_CREATE_DETACHED PTHREAD_CREATE_JOINABLE
    pthread_attr_setschedpolicy(&sysThreadAttr,SCHED_RR);
    pthread_attr_setstacksize(&sysThreadAttr,stack_size);                //stack_size:1024*1024
    pthread_attr_setinheritsched(&sysThreadAttr,PTHREAD_EXPLICIT_SCHED);	
    pthread_attr_setschedparam(&sysThreadAttr,&param);
    
    ret = pthread_create(&sysThreadId,&sysThreadAttr,(void*(*)(void*))func,arg);
    if(ret != 0)
    {
        OsFunc_printf("pthread_create err[ret=%d,%s].",ret,strerror(ret)) ;
        return -1;
    }
#else
	CM_THREAD_ID	   id = -1;
	CM_THREAD_HANDLE threadHandle = (CM_THREAD_HANDLE)CreateThread(NULL, stack_size,
		(LPTHREAD_START_ROUTINE)func, (LPVOID)arg, 0, (LPDWORD)&id);
	CloseHandle((HANDLE)(threadHandle));

	//SetThreadPriority(threadHandle, prio);
#endif
    
    return 0;
}


/*mq消息队列接口(msgQCreate)
    mqName: 消息管道名称(各个模块不能重复) "/nr103HT_socket_pipe"
    mqSize: 消息的长度
    mqMaxNum: 消息的最大数据
    
    注意,mqName文件不删除，进程重启后上次的信息会残留
*/
extern int sys_msgq_creat(char *mqName, int mqMsgNum, int mqMsgSize)
{
#ifndef _WIN32
#ifdef _XILINX_PLF
    struct  mq_attr msgq_attr ;
    int     mqFd;
    memset(&msgq_attr,0,sizeof(msgq_attr));
	msgq_attr.mq_msgsize = mqMsgSize ;
	msgq_attr.mq_maxmsg  = mqMsgNum ;
	msgq_attr.mq_flags   = O_NONBLOCK ;
	
	mqFd = mq_open(mqName, O_RDWR|O_CREAT|O_NONBLOCK, 0664, &msgq_attr);
	if(mqFd < 0)
	{
		OsFunc_printf("mq_open failed  err[%s].",strerror(errno)) ;
		return -1 ;
	}
	return(mqFd);
#else
	key_t key;
	int iMsgid;
	{
		FILE *fd=fopen(mqName, "ab"); //保证消息对于的文件在
		if (fd)
			fclose(fd);
	}
	if ((key = ftok(mqName, 'a')) == -1)
		return -1;
	iMsgid = msgget(key,  IPC_CREAT);
	printf("key=%d, iMsgid=%d, mqName=%s\n", key, iMsgid, mqName);
	return(iMsgid);
#endif
#else
	return 0;
#endif
}

extern int set_msgq_rlimit()
{
#ifndef _WIN32
	struct rlimit rlim;

	if (getrlimit(RLIMIT_CORE, &rlim) == 0) {
		rlim.rlim_cur = rlim.rlim_max = RLIM_INFINITY;
		if (setrlimit(RLIMIT_CORE, &rlim) != 0) {
			printf("setrlimit setrlimit setrlimit fail \n");
		}
		else
		{
			printf("setrlimit setrlimit setrlimit success \n");
		}
	}

	if (getrlimit(RLIMIT_MSGQUEUE, &rlim) < 0) {
		OsFunc_printf("getrlimit failed  err[%s].", strerror(errno));
		return -1;
	}

	if (rlim.rlim_cur < MQ_RLIMIT_MAX_BYTES ||
		rlim.rlim_max < MQ_RLIMIT_MAX_BYTES) {
		rlim.rlim_max = rlim.rlim_cur = MQ_RLIMIT_MAX_BYTES;
		if (setrlimit(RLIMIT_MSGQUEUE, &rlim) < 0) {
			OsFunc_printf("setrlimit failed  err[%s].", strerror(errno));
			return -1;
		}
	}
#endif
	return 0;
}

/*mq消息队列接口(mq_receive)
    msgId:  mq的ID
    msgBuf: 接收缓存
    msgLen: 缓存最大长度
    msgPri: 消息优先级,一般为NULL
    
    返回接收消息长度
*/
extern int sys_msgq_recv(int msgId, char *msgBuf, int msgLen, unsigned int *msgPri)
{
	int iRecvLen = 0;
#ifndef _WIN32
#ifdef _XILINX_PLF
	iRecvLen=mq_receive(msgId, msgBuf, msgLen, msgPri) ;
	if(iRecvLen<0)
		OsFunc_printf("mq_recv failed  err[%s].", strerror(errno));
#else
	iRecvLen = msgrcv(msgId, msgBuf, msgLen, 0, IPC_NOWAIT);
	if (iRecvLen<0)
		OsFunc_printf("msgrcv failed  err[%s].", strerror(errno));
#endif
#endif
	return iRecvLen;
}

/*mq消息队列接口(mq_send)
    msgId:  mq的ID
    msgBuf: 发送缓存
    msgMaxLen: 发送缓存长度
    msgPri: 消息优先级,一般为NULL
    
    返回接收消息长度
*/
extern int sys_msgq_send(int msgId, char *msgBuf, int msgLen, unsigned int msgPri)
{
#ifndef _WIN32
#ifdef _XILINX_PLF
	struct  mq_attr msgq_attr;
	int     ret, ret1;

	ret = mq_getattr(msgId, &msgq_attr);
	if (ret == 0) {
		if (msgq_attr.mq_curmsgs < msgq_attr.mq_maxmsg) {
			ret1 = mq_send(msgId, msgBuf, msgLen, msgPri);
			if (ret1 != 0) {
				OsFunc_printf("mq_send failed(id=%d,len=%d), send err[%s].", msgId, msgLen, strerror(errno));
				return (-1);
			}
			else {
				return (0);
			}
		}
		else {
			OsFunc_printf("mq_send failed, msg is full(Max=%ld).", msgq_attr.mq_maxmsg);
			return (-1);
		}
	}
	else {
		OsFunc_printf("mq_send failed, get msg attr failed.");
		return (-1);
	}
#else
	return msgsnd(msgId, msgBuf, msgLen, IPC_NOWAIT);
#endif
#else
	return 0;
#endif
}

/*信号量接口(semMCreate)
    semId   信号量变量指针
    InitVal 信号量的初始值 : 0创建后需要先释放, 1创建后可直接获取,
*/
extern int sys_sem_create(sem_t *semId, int InitVal)
{
#ifndef _WIN32
    int     ret,val;
    
    if (InitVal == 0) {
        val=0;  //初始化为不可用, 需要先进行sem_post释放操作
    }
    else {
        val=1;  //初始化为可用, 可以直接sem_wait获取
    }
    
    if (semId == NULL) {
        OsFunc_printf("sys_sem_create failed, semId is NULL");
        return (-1);
    }
    
    ret=sem_init(semId, 0, val);
    if (ret != 0) {
        OsFunc_printf("sys_sem_create failed, sem_init err");
        return (-1);
    }
    else {
        return(0);
    }
#else
	return 0;
#endif
}

/*信号量接口(semTake)
    semId       信号量变量指针
    blockType   阻塞类型：
                    WAIT_FOREVER : 一致阻塞
                    WAIT_NO      : 不阻塞立即返回
                    WAIT_TIMEOUT : 等待超时
    //timeout     超时时限
    msecond		超时毫秒数
*/
extern int sys_sem_take(sem_t *semId, int blockType, int msecond)
{
#ifndef _WIN32
    struct  timespec ts;
    struct  timeval  tv;
    int     ret;
    int     second,ms;
    
    if (semId == NULL) {
        return (-1);
    }
    
    if (blockType == WAIT_NO) {
        ret = sem_trywait(semId);
        return (ret);
    }
    else if (blockType == CM_WAIT_TIMEOUT) {
        gettimeofday(&tv, NULL);
        
        second=msecond/1000;
        ms=msecond/1000;
        
        ts.tv_sec = tv.tv_sec + second;
        ts.tv_nsec = tv.tv_usec*1000 + ms*1000000;
        
        ret = sem_timedwait(semId, &ts);
        return (ret);
    }
    else {
        ret = sem_wait(semId);
        return (ret);
    }
#endif
    return 1;
}

/*信号量接口(semGive)
    semId       信号量变量指针
*/
extern int sys_sem_give(sem_t *semId)
{
    int ret =0;
#ifndef _WIN32
    ret=sem_post(semId);
#endif
    return (ret);
}

/*信号量接口(semDelete)
    semId       信号量变量指针
*/
extern int sys_sem_delete(sem_t *semId)
{
    int ret=0;
#ifndef _WIN32   
    ret=sem_destroy(semId);
#endif
    return (ret);
}


static void OsFunc_printf(const char *format,...)
{
    char    str[MAX_DEBUG_LEN];
    va_list _ap;
    int     len;
    
    memset(str,0,MAX_DEBUG_LEN);
    va_start(_ap, format);
    len=vsnprintf(str,MAX_DEBUG_LEN,format, _ap);
    va_end(_ap);
    if(len==0) {
        return;
    }
    
    //my_printf("[board]: %s \n",str);
    printf("[os_Func]: %s \n",str);
    
    return;
}

// ============================================================================
// 函数功能：以16进制打印内存
//
// 输入参数：buf 内存指针，len内存长度
// 输出参数：无
// 返回值： 
// ============================================================================
int show_hexmsg(char * prompt, unsigned char buf[], int len)
{
	int i;
	char *pDst;
	char *pBuf;
	unsigned char *p = buf;
	if (buf == NULL || len <= 0) {
		if(prompt)
		printf("%s :\n", prompt);
		return -1;
	}
	pDst = (char *)malloc(len * 3 + 2);
	pBuf = pDst;
	for (i = 0; i<len; i++, p++)
	{
		unsigned char cT = *(unsigned char *)p;
		unsigned char cT1 = (cT & 0xF0);
		cT1 = (cT1 >> 4);
		if (cT1<10)
		{
			*pBuf = (cT1 + '0');
		}
		else
		{
			*pBuf = (cT1 - 10 + 'A');
		}
		pBuf++;
		cT1 = (cT & 0x0F);
		if (cT1<10)
		{
			*pBuf = (cT1 + '0');
		}
		else
		{
			*pBuf = (cT1 - 10 + 'A');
		}
		pBuf++;
		*pBuf = ' ';
		pBuf++;

	}
	*pBuf = '\n';
	pBuf++;
	*pBuf = 0;
	if (prompt != NULL) {
		printf("%s :", prompt);
	}
	printf((char *)pDst);
	free(pDst);

	return 0;
}

ppComTime ComGetTime()
{
	ppComTime tTimeUTC;
#ifdef _WIN32
	SYSTEMTIME st;
	GetLocalTime(&st);
	tTimeUTC.iSec = (u_int)time(NULL);
	tTimeUTC.iUSec = st.wMilliseconds * 1000;
#else
	struct timeval  tCurTime;
	gettimeofday(&tCurTime, 0);
	tTimeUTC.iSec = tCurTime.tv_sec;
	tTimeUTC.iUSec = tCurTime.tv_usec;
#endif
	return tTimeUTC;
}
