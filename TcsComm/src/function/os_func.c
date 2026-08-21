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
#include "log.h"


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
        log_error("pthread_create err[ret=%d,%s].", ret, strerror(ret));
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
		log_error("mq_open failed  err[%s].", strerror(errno));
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
	log_info("key=%d, iMsgid=%d, mqName=%s", key, iMsgid, mqName);
	return(iMsgid);
#endif
#else
	return 0;
#endif
}

/*============================================================================
 * 函数功能：调整进程资源限制（rlimit）
 *
 *  1. 核心转储限制(RLIMIT_CORE)设为无限，进程崩溃时生成 core 文件便于排查问题
 *  2. 消息队列字节上限(RLIMIT_MSGQUEUE)提升到 MQ_RLIMIT_MAX_BYTES(20MB)，
 *     避免创建大量 POSIX 消息队列(mq_open)时因资源限制失败
 *
 * 注意：RLIMIT_MSGQUEUE 仅约束 POSIX 消息队列(mq_*)，不影响 SysV 消息队列(msgget)；
 *       提高硬限制(rlim_max)需要 root/CAP_SYS_RESOURCE 权限，权限不足时 setrlimit 会失败
 *
 * 返回值：0 成功；-1 获取或设置 RLIMIT_MSGQUEUE 失败
 *==========================================================================*/
extern int set_msgq_rlimit()
{
	struct rlimit rlim;

	/* 1. 放开核心转储限制 */
	if (getrlimit(RLIMIT_CORE, &rlim) == 0) {
		rlim.rlim_cur = rlim.rlim_max = RLIM_INFINITY;	// 软/硬限制均设为无限
		if (setrlimit(RLIMIT_CORE, &rlim) != 0) {
			log_error("setrlimit fail");
		}
		else
		{
			log_info("setrlimit success");
		}
	}
	/* 注：getrlimit(RLIMIT_CORE) 失败时静默跳过，不中断后续初始化 */

	/* 2. 查询消息队列资源上限 */
	if (getrlimit(RLIMIT_MSGQUEUE, &rlim) < 0) {
		log_error("getrlimit failed  err[%s].", strerror(errno));
		return -1;
	}

	/* 当前软/硬限制任一低于需求值时，将两者均提高到 MQ_RLIMIT_MAX_BYTES(20MB) */
	if (rlim.rlim_cur < MQ_RLIMIT_MAX_BYTES ||
		rlim.rlim_max < MQ_RLIMIT_MAX_BYTES) {
		rlim.rlim_max = rlim.rlim_cur = MQ_RLIMIT_MAX_BYTES;
		if (setrlimit(RLIMIT_MSGQUEUE, &rlim) < 0) {
			log_error("setrlimit failed  err[%s].", strerror(errno));
			return -1;
		}
	}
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
		log_error("mq_recv failed  err[%s].", strerror(errno));
#else
	iRecvLen = msgrcv(msgId, msgBuf, msgLen, 0, IPC_NOWAIT);
	if (iRecvLen<0)
		log_error("msgrcv failed  err[%s].", strerror(errno));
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
				log_error("mq_send failed(id=%d,len=%d), send err[%s].", msgId, msgLen, strerror(errno));
				return (-1);
			}
			else {
				return (0);
			}
		}
		else {
			log_warn("mq_send failed, msg is full(Max=%ld).", msgq_attr.mq_maxmsg);
			return (-1);
		}
	}
	else {
		log_error("mq_send failed, get msg attr failed.");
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
        log_error("sys_sem_create failed, semId is NULL");
        return (-1);
    }
    
    ret=sem_init(semId, 0, val);
    if (ret != 0) {
        log_error("sys_sem_create failed, sem_init err");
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
		log_warn("%s :", prompt);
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
	*pBuf = 0;
	if (prompt != NULL) {
		log_info("%s :", prompt);
	}
	log_info("%s", (char *)pDst);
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
