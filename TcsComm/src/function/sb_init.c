/****************************************************************
 * FileName :sb_init.c
 * Description:系统管理组件
 *
 * Modify Log:
 * 
    frame_no 和 frame_num使用更改：
	frame_no：高8位表示总帧数。低8位表示第几帧。不分帧为0。
	frame_num：低8位表示序列号（每个板卡单独记录）。bit15：主备标志，bit14，13，12，11，9798地址低四位，
	bit10，9，8表示板卡地址。
 ****************************************************************/


#include "../../include/softbus.h"
#include "../../include/os_func.h"
#include "../../include/sys_extern.h"
#include "../../include/sys_func.h"
#include "fbufcircle.h"
#include "ipcs.h"

#undef	_MY_DEBUG_
#define	_SB_ERR_PRINT_

/***********************************************/
#define		SBAPP_MAX_APPID_NUM			32
#define		SBAPP_SOFT_BUS_HEAD_LENGTH  12
#define		SB_SEND_REPEAT_NUM			3

struct  SBAPP_CHAIN_BUF
{
	struct	SBAPP_CHAIN_BUF * prev;
	struct	SBAPP_CHAIN_BUF * next;
	int		length;
	u_char	data[1];
};
struct	SBAPP_RECV_DATA
{
	struct	SBAPP_RECV_DATA	*prev;
	struct	SBAPP_RECV_DATA	*next;		
	int		task_id;		
	int		msg_type;
	FBufCircle	*msg_cc;
//	int		pipe_num;
//	int		msg_length;	
//	int		data_length;	
	char    taskName[MAX_TASKNAME_LEN];
	struct  	SBAPP_CHAIN_BUF		*head;
	struct  	SBAPP_CHAIN_BUF		*end;
};
struct	SBAPP_RECV_DATA_INDEX
{	
	pthread_mutex_t	semaphore;
	u_char	valid_flag;
	int		source_app_id;		
	int		source_group_id;	
	int		recv_task_num;		
	struct		SBAPP_RECV_DATA	*head;	
};
/***********************************************/

struct	SBAPP_DATA_STR 
{
    u_int sbapp_appid_segment;
    struct	SBAPP_RECV_DATA_INDEX   sbapp_recv_index[SBAPP_MAX_APPID_NUM];
};

struct	SBAPP_DATA_STR  *Sbapp_data_p;


static	int	SBAPP_init_recv_index();

static void Sdb_printf(const char *format,...);
extern	void	my_printf(const char *format,...);


extern	void	SB_init_soft_bus(u_int interface_ip)
{	
	int	state;
	
	Sbapp_data_p=(struct SBAPP_DATA_STR *)malloc(sizeof(struct SBAPP_DATA_STR));
	if (Sbapp_data_p==NULL)
	{
	    Sdb_printf("[软总线]: sb_data memory malloc err.");
	    sys_exitpro();
	}
	memset(Sbapp_data_p, 0, sizeof(struct SBAPP_DATA_STR));
	
	state=sys_get_master_slave_state();   
	if(state==1) Sbapp_data_p->sbapp_appid_segment=sys_factory_addr*0x1000000+sys_9798_addr*0x10000+(1<<15); 
	else Sbapp_data_p->sbapp_appid_segment=sys_factory_addr*0x1000000+sys_9798_addr*0x10000;  
	
	SBAPP_init_recv_index();  	
}

static	int	SBAPP_init_recv_index()
{
	int		i;
	for(i=0;i<SBAPP_MAX_APPID_NUM;i++) {		
		Sbapp_data_p->sbapp_recv_index[i].valid_flag=CM_NO;
		Sbapp_data_p->sbapp_recv_index[i].head=NULL;
		Sbapp_data_p->sbapp_recv_index[i].recv_task_num=0;									
	}			
	return 0;
}

//static	struct SBAPP_RECV_DATA *SBAPP_insert_recv_pool(struct SBAPP_RECV_DATA_INDEX *index,int task_id,int msg_type,int msg_id,int pipe_num,int msg_length)
static	struct SBAPP_RECV_DATA *SBAPP_insert_recv_pool(struct SBAPP_RECV_DATA_INDEX *index,int task_id,int msg_type, FBufCircle *msgcc,char *taskName)
{
    struct  SBAPP_RECV_DATA *linker_p;
    int     NameLen;
    
	linker_p=(struct SBAPP_RECV_DATA * )malloc(sizeof(struct SBAPP_RECV_DATA));
	if(linker_p==NULL) 	{
		Sdb_printf("[软总线]: insert_recv_pool malloc err.");
		return	NULL;
	}	
	else	{
		#ifdef	_MY_DEBUG_2_
		Sdb_printf("[软总线]: SBAPP_insert_recv_pool:linker_p=%d.",sizeof(struct SBAPP_RECV_DATA));
		#endif
	}
	linker_p->task_id=task_id;		
	linker_p->msg_type=msg_type;
	linker_p->msg_cc=msgcc;
//	linker_p->pipe_num=pipe_num;
//	linker_p->msg_length=msg_length;
	NameLen=strlen(taskName);
	if (NameLen >= MAX_TASKNAME_LEN) {
	    memcpy(linker_p->taskName, taskName, MAX_TASKNAME_LEN-1);
	    linker_p->taskName[MAX_TASKNAME_LEN-1]='\0';
	}
	else {
	    memcpy(linker_p->taskName, taskName, NameLen);
	    linker_p->taskName[NameLen]='\0';
	}
	linker_p->head=NULL;
	linker_p->end=NULL;
	linker_p->next=NULL;
	linker_p->prev=NULL;
	if(index->head==NULL){		
		index->head=linker_p;
	}
	else	{
		linker_p->next=index->head;
		index->head->prev=linker_p;
		index->head=linker_p;
	}
	return linker_p;
}
static	struct SBAPP_RECV_DATA *SBAPP_search_recv_pool(struct SBAPP_RECV_DATA *head, int task_id)
{
	struct  SBAPP_RECV_DATA *linker_p;
	linker_p = head;
	while (linker_p != NULL) {
		if (linker_p->task_id == task_id)
			return linker_p;
		linker_p = linker_p->next;
	}
	return NULL;
}

static int SBAPP_recv_deal_polling_data(int  app_id, int	task_id, u_char *data)
{
	int		i, no, ret;
	struct		SBAPP_RECV_DATA	*recvp;
	struct 		SOFT_BUS_HEAD *send_p;
	int		msgs;
	send_p = (struct 	SOFT_BUS_HEAD *)data;

#ifdef	_MY_DEBUG_
	Sdb_printf("[软总线]: recv_deal_polling_data=%d %d %d .", app_id, task_id, data[55]);
#endif
	no = -1;
	for (i = 0; i < SBAPP_MAX_APPID_NUM; i++) {
		if (Sbapp_data_p->sbapp_recv_index[i].valid_flag == CM_NO)
			break;
		if (Sbapp_data_p->sbapp_recv_index[i].source_app_id == app_id) {
			no = i;
			break;
		}
	}
	if (no == -1) {
		return SB_SOURCE_APPID_NOT_REGISTER;
	}
	ret = 0;
	pthread_mutex_take(&Sbapp_data_p->sbapp_recv_index[no].semaphore);
	recvp = SBAPP_search_recv_pool(Sbapp_data_p->sbapp_recv_index[no].head, task_id);
	if (recvp != NULL) {
		switch (recvp->msg_type) {
		case SB_MSGQ_TYPE:     /*消息*/
		case SB_PIPE_TYPE:	   /*管道*/
		case SB_MSGQ_BRF_TYPE: /*消息*/
		case SB_PIPE_BRF_TYPE: /*管道*/
			msgs = FBAppendElement(recvp->msg_cc, (char *)data, send_p->length + 12);
			if (msgs < 0)
			{
				ret = SB_SEND_BUF_OVERFLOW;
				Sdb_printf("[软总线]: the msg lost(num %d) ,src_app_is:%x ,des_app_id:%x taskName=%s.\n"
					, msgs, send_p->source_app_id, send_p->destination.app_id, recvp->taskName);
			}
			else {
				ret = 0;
			}
			break;
		case	3: /*查询*/
			ret = SB_OTHER_ERR;
			break;
		default:
			ret = SB_OTHER_ERR;
			break;
		}
	}
	else
	{
		ret = SB_DESTINATION_APPID_NOT_REGISTER;
	}
	pthread_mutex_give(&Sbapp_data_p->sbapp_recv_index[no].semaphore);

	return	ret;
}

extern	int	SB_register(u_int  app_id,u_int   group_id,int *error_no)
{
	int     i,num;
	
	num=0;
	for(i=0;i<SBAPP_MAX_APPID_NUM;i++) {
		if(Sbapp_data_p->sbapp_recv_index[i].valid_flag==CM_NO) {
			//Sdb_printf(">>>>[软总线]: SB_register appid=0x%x .",app_id);	
			
			Sbapp_data_p->sbapp_recv_index[i].source_app_id=app_id;
			Sbapp_data_p->sbapp_recv_index[i].source_group_id=group_id;
			Sbapp_data_p->sbapp_recv_index[i].head=NULL;
			Sbapp_data_p->sbapp_recv_index[i].recv_task_num=0;			
			pthread_mutex_create(&Sbapp_data_p->sbapp_recv_index[i].semaphore);
			Sbapp_data_p->sbapp_recv_index[i].valid_flag=CM_YES;
			break;						
		}
		else if(Sbapp_data_p->sbapp_recv_index[i].source_app_id==app_id) {	
			*error_no=SB_APPID_REGISTER_IS_EXIST;
			return -1;
		}		
		num++;
	}				
	if(num>=SBAPP_MAX_APPID_NUM) {
		*error_no=SB_MEM_ERR;
		return -1;
	}
	return 0;
}

//extern	int	SB_recv_register(u_int  app_id,u_int  task_id,int  msg_type,int  msg_id,int pipe_num,int  max_msg_length,int	*error_no)
extern	int	SB_recv_register(u_int  app_id,u_int  task_id,int  msg_type, FBufCircle *msgcc,char *taskName,int	*error_no)
{
	int		i,no;
	int iRet = 0;
	struct	SBAPP_RECV_DATA	*head_entry_p;	
	
/*	htdb_register_funcall(app_id,task_id,&i);*/
	no=-1;
	for(i=0;i<SBAPP_MAX_APPID_NUM;i++) {	
		if(Sbapp_data_p->sbapp_recv_index[i].valid_flag==CM_NO) break;
		else 	{			
			if(Sbapp_data_p->sbapp_recv_index[i].source_app_id==app_id){				 
				 no=i;
				 break;
			}	 
		}
	}	
	if(no==-1) {
		*error_no=SB_SOURCE_APPID_NOT_REGISTER;
		return -1;
	}
	
	pthread_mutex_take(&Sbapp_data_p->sbapp_recv_index[no].semaphore);
	do
	{
		head_entry_p=SBAPP_search_recv_pool(Sbapp_data_p->sbapp_recv_index[no].head,task_id);						
		if(head_entry_p!=NULL) {		
			*error_no=SB_SOURCE_TASKID_IS_REGISTER;
			iRet = -1;
			break;
		}
		else 	{
			//if(SBAPP_insert_recv_pool(&Sbapp_data_p->sbapp_recv_index[no],task_id,msg_type,msg_id,pipe_num,max_msg_length)==NULL) {
			if(SBAPP_insert_recv_pool(&Sbapp_data_p->sbapp_recv_index[no],task_id,msg_type,msgcc,taskName)==NULL) {
				*error_no=SB_MEM_ERR;
				iRet = -1;
				break;
			}
		}
	} while (0);
	pthread_mutex_give(&Sbapp_data_p->sbapp_recv_index[no].semaphore);
	return iRet;
}

/*
将发向软总线的报文直接分成若干个长度小于最大长度（1024）的报文，并放到
软总线内存池中。软总线发送过程不再分包和组包，只是在向目标组件是组包。
*/

static	int SBAPP_hton_appid(struct  SOFT_BUS_HEAD  *send_data,int  *type,u_int *taskID,u_int *invokId)
{
	int		app_id;
	
	app_id=send_data->destination.app_id;
	*invokId=send_data->invoke_id;
	if((app_id&0xffff8000)==Sbapp_data_p->sbapp_appid_segment) 
	{
		*type=0;
		*taskID=send_data->destination_task_id;
	}
	else	
	{
		*taskID=send_data->destination_task_id;
		*type=1;
	}
	return 	app_id;
}

extern	int  SBA_send(struct  SOFT_BUS_HEAD  *send_data,int  *error_no)
{
	//u_char *dp;
	int type;
	u_int sendappid,taskId,invoke_id;
	
	sendappid=SBAPP_hton_appid(send_data,&type,&taskId,&invoke_id);	
	{
	    send_data->frame_num=0;
	    send_data->frame_no=0;
	    *error_no=SBAPP_recv_deal_polling_data(sendappid,taskId,(u_char *)send_data);
	    if(*error_no==0) 
	    {
	        return 0;
	    }
	    else
	    {
	        return -1;
	    }
	}
	return -1;
}

extern	int  SBA_send_repeat(struct  SOFT_BUS_HEAD  *send_data,int  *error_no)
{
	//int i,ret;
	//
	//for(i=0;i<SB_SEND_REPEAT_NUM;i++)
	//{
	//	ret=SBA_send(send_data,error_no);
	//	if(ret<0)
	//	{
	//		if(*error_no==SB_SEND_BUF_OVERFLOW||*error_no==SB_MEM_ERR)
	//		{
	//			usleep(100000);
	//		}
	//		else
	//		{
	//			return ret;
	//		}
	//	}
	//	else
	//	{
	//		return ret;
	//	}
	//}
	//return ret;
	return SBA_send(send_data, error_no);
}

extern void SB_print_error(int error_no)
{
#ifdef	_SB_ERR_PRINT_
  	switch(error_no) {
    		case 	SB_OTHER_ERR:                                /*其他错误*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"其他错误");
      			break;
    		case 	SB_MEM_ERR:                                  /*软总线内存错误*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线内存错误");
      			break;
    		case 	SB_APPID_REGISTER_IS_EXIST:                  /*此APP_ID已经注册过*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"此APP_ID已经注册过");
      			break;
    		case 	SB_SEND_BUF_OVERFLOW:                        /*发送数据区溢出*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"发送数据区溢出");
      			break;
    		case 	SB_RECV_BUF_OVERFLOW:                        /*接收数据区溢出*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"接收数据区溢出");
      			break;
    		case 	SB_SOURCE_APPID_NOT_REGISTER:                /*软总线源APP_ID没有注册*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线源APP_ID没有注册");
      			break;
    		case 	SB_DESTINATION_APPID_NOT_REGISTER:           /*软总线目标APP_ID没有注册*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线目标APP_ID没有注册"); 			
      			break;
    		case 	SB_DESTINATION_APPID_IS_REGISTER:            /*软总线目标APP_ID已经注册*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线目标APP_ID已经注册");
      			break;
    		case 	SB_SOURCE_TASKID_NOT_REGISTER:               /*软总线源TASKID没有注册*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线源TASKID没有注册");
      			break;
    		case 	SB_SOURCE_TASKID_IS_REGISTER:                /*软总线源TASKID已经注册*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线源TASKID已经注册");
      			break;
    		case 	SB_TIMEOUT:                                  /*超时*/  
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"超时");
      			break;
    		case 	SB_RECV_TYPE_ERR:                            /*接收类型错误*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"接收类型错误");
      			break;
    		case 	SB_SEMAPHORE_ERR:                            /*软总线锁错误*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线锁错误");
      			break;
    		case 	SB_NOT_ACTIVE:                               /*软总线不活动*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线不活动");
      			break;
    		case 	SB_NO_RECV_DATA:                             /*没有接收数据*/
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"没有接收数据");
      			break;
    		case 	SB_SERVERCE_TYPE_ERR:                        /*服务类型错误*/  
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"服务类型错误");
      			break;
      		case 	SB_GATEWAY_NOT_ACTIVE:                        /*软总线网关不活动*/  
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线网关不活动");
      			break;
      		case	SB_SENDDATALENGTH_OVERFLOW:
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线数据长度溢出");
      			break;		
      		case	SB_MSG_TYPE_ERR:
			    Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线消息(管道)类型错误");
      			break;
      		case	SB_MSG_ID_ERR:
			    Sdb_printf("softbus error: error_no=%d  %s .",error_no,"软总线消息(管道)ID错误");
      			break;
    		default:
      			Sdb_printf("softbus error: error_no=%d  %s .",error_no,"未知错误");
      			break;                  
  	}    	
#endif
  	return;
}

static void Sdb_printf(const char *format,...)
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
    
    my_printf("[sdb]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[sdb]: %s \n",str);
    #endif
    
    return;
}
