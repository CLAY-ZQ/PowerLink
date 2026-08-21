/****************************************************************
 * FileName :mdl_board_manage.c
 * Description:板卡管理组件
 *
 *				1.接收组态组件mdl_console.c来的通信监视命令、复位命令等(以DSDU1 DSDU2下发），打开或关闭通信口监视
 *	 			2.提供发送监视报文的网口与串口extern函数,用来给规约等组件调用。然后用组态组件的接口函数发往组态
 ****************************************************************/
 
//#include "vxWorks.h"
//#include "stdio.h"
//#include "string.h"
//#include "stdlib.h"
//#include "ioLib.h"
//#include "dirent.h"
//#include "sys/stat.h"
//#include "netinet/in.h"
//#include "dosFsLib.h"
//#include "time.h"
//#include "dirent.h"
//#include "netDrv.h"
//#include "stat.h"
//#include "private/funcBindP.h"
//#include "msgQLib.h"
//#include "string.h"
//#include "blkIo.h"
//#include "usrLib.h"
//#include "shelllib.h"
//#include "version.h"
//
//#include "../sys_function/sys_define.h"
//#include "../sys_function/sys_extern.h"
//#include "../sys_function/sys_function.h"
//#include "../sys_function/sys_asdu.h"
//#include "../mdl_softbus/softbus.h"
//#include "../mdl_console/mdl_console_itf.h"
//#include "../mdl_console/dsdu.h"
//#include "../mdl_rdb/mdl_rdb_itf.h"
//#include "../mdl_rdb/mdl_rdb_dispatch.h"
//#include "../mdl_dccu/mdl_dccu.h"
//#include "mdl_board_manage_itf.h"
//#include "../mdl_htdb/mdl_htdb_itf.h"

#ifndef _WIN32
#include <arpa/inet.h>
#endif
#include "os_func.h"
#include "log.h"
#include "sys_dir.h"
#include "sys_extern.h"
#include "sys_func.h"
#include "sys_asdu.h"
#include "softbus.h"
#include "rdb_itf.h"
#include "sys_stream.h"
#include "board_manage_itf.h"

#include "console_itf.h"
#include "dsdu.h"
#include "fbufcircle.h"

#undef	 _PORT_DATA_DEBUG_
#define	 INCLUDE_SHELL
#define  BROADCAST_IP	  		0xffffffff
#define  WATCH_OPEN   			0/*打开报文监视，给组态工具通信的DSDU匹配用*/
#define  WATCH_CLOSE  			1/*关闭报文监视，给组态工具通信的DSDU匹配用*/
#define  CON_NUM				32
/*#define  COM_NUM				12*/	/*arm自身两个,一个扩展板扩了8个*/
#define  MAX_DATE_STRING		21
#define  FDATABLOCKLENGTH       10204       /*读文件操作时，向组态工具发送的每帧中文件数据块的长度字节数*/
#define  PRINTF_BUF_MSGS		30000
enum	head_tag{TIMER_MSG};																											
enum	back_tag
{
	PERIOD_CHECK_TIMER,
};																											
enum	file_anser_result{ACK,NAK};
enum	board_file_op_sta
{
	READING_READY=1,
	READING,READING_BUSY,WRITING,
	RAD_READY_CLOSE,WRT_READY_CLOSE
};
enum	FILE_MES_TYPE{
	MY_FOPEN=4,
	MY_READY,
	MY_FDATA,
	MY_FCLOSE
};

/******************** 对时源结构 start **************/
struct BOARD_TIME_SOURCE
{
  u_int app_id;     
  int time_out;                       /*超时时间*/
  int time_remain;                    /*剩余时间*/              
  u_char priority;                    /*对时源的优先级*//* 0-255  0优先级最高*/
  u_char flag;                        /*有效标志*/
  u_char active;                      /*活动标志*/
  u_char diff_count;
};

struct BOARD_TIME_SOURCES
{
  u_char num;
  struct BOARD_TIME_SOURCE sources[1];
};
/******************** 对时源结构 end **************/


struct NET_WATCH 
{
	struct NET_WATCH *prev;
	struct NET_WATCH *next;
 	u_char  command;
 	u_int	app_id;
 	u_char  dat_direction;	/*报文方向，0:接收，1：发送，2：全部*/
 	u_char  port_type;		/*通信口类型，0：WF和串口，1：UDP，2：TCP，3：UDP/TCP*/     
 	u_char  port_no;		/*通信口号*/
 	u_short dev_addr;
 	u_int  	local_ip;		/*指规范中的“远动机IP地址”*/
 	u_int  	remote_ip;		/*指规范中的“需要监视数据目的IP地址”*/
 	u_int	return_id;
};

struct COM_WATCH 
{
	struct COM_WATCH *prev;
	struct COM_WATCH *next;
	u_char  command;		/*命令,0:打开，1：关闭*/
	u_int	app_id;
	u_char  dat_direction;	/*报文监视的方向，0：接收，1：发送*/
	u_char  port_type;		/*通信口类型，0：WF和串口，1：UDP，2：TCP，3：UDP/TCP*/     
	u_char  port_no;			/*通信口号*/
	u_short dev_addr;
	u_int	return_id;
};
struct PROTOCOL_WATCH 
{
	struct PROTOCOL_WATCH *prev;
	struct PROTOCOL_WATCH *next;
	u_char	command;
	u_int	app_id;
	u_char  port_type;
	u_char  port_no;
	u_short dev_addr;
};

struct  BOARD_MON_FILE
{
    FILE    *fp;
    u_char   frm_no[2];
    int frsm;               /*文件的ID，就是文件指针 */
    int size;
    fpos_t* current_fpos;   /*存放当前操作的文件位置指针  */
    u_char op_sta;          /*文件操作状态标识，CM_NO:没有文件操作，READING_READY:文件已经打开，等待接收组态工具的读就绪命令，READING:正在被组态工具读文件，WRITING:正在被组态工具写文件 */
    u_char file_timeout_count;
};

struct BOARD_MANAGE_DATA
{
	u_int		app_id;
	u_int		group_id;
	u_int		task_id;
	//MSG_Q_ID  	msg_id;
	FBufCircle	msg_cc;
	//int			str_pipe_id;
	//int			timer_id;
	u_char      boardcard_addr;
	struct    	BOARD_MON_FILE  file;
	int   		FileLenForDebug;
	char    	file_name[100];			/*用于存放真正的文件名*/
	char    	file_name_new[100];		/*临时文件名，用于写文件时文件备份用*/
	
};

struct BOARD_DATA_STR
{
	sem_t       board_watch_net_SEM;
	sem_t       board_watch_com_SEM;
	sem_t       board_watch_protocol_SEM;
	struct 		NET_WATCH  *board_watch_net_head; 					/* 全局变量;通信口监视情况 */
	struct 		COM_WATCH  *board_watch_com_head;
	struct 		PROTOCOL_WATCH *board_watch_protocol_head;			/* 规约监视*/
	struct    	BOARD_TIME_SOURCES* board_time_ptr;             /*对时源*/
	
	char    prog_path[40];
	char    ini_path[40];
	char    set_path[40];
	
	u_int	register_console_appid[4];
};

struct SYS_PRINTF_STR
{
	struct	PRINT_CHAIN_BUF	*sys_send_buf_head;
	int	  	sys_unsend_bytes_count;
	sem_t	sys_debug_printf_SEM;
	u_char	sys_print_level;
};

/**********************************/
//static  void    Init_printf(const char *format,...);
static 	void 	Board_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern  int   mdl_rdb_get_item_prop(u_short addr,u_char group_no,u_char entry_no,char *back_msg);
static	void	mdl_board_deal_printf_task(void);
//static void		board_get_global_variable(struct BOARD_MANAGE_DATA *ndp);
static void		deal_DSDU_msg(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,u_int return_id_1,u_char *mes,int length);
static	void	mdl_board_deal_req_task(struct BOARD_MANAGE_DATA *ndp);
static  void    deal_str_cmd(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,char * cmdbuf,u_int len);
static	void	send_to_mdl_console(u_int app_id,u_int return_id,u_char dsdu_type,u_char *buf,int len);
//static	void 	board_manage_send_port_inf(struct BOARD_MANAGE_DATA *ndp,struct  SOFT_BUS_HEAD   *recvp);
static	void 	board_manage_send_port_decs(struct BOARD_MANAGE_DATA *ndp,struct  SOFT_BUS_HEAD   *recvp);
//static 	int 	deal_dir_cmd(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,char * str_buf,u_int len);
static 	void   	log_protocol_msg(int fig,u_int app_id,u_char port_type,u_char port_no);     /* 登记dsdu1报文监视 */
static	void 	log_watch_com_msg(int fig,u_int app_id,u_char dir,u_char port_type,u_char port_no,u_short dev_addr);     /* 登记dsdu1报文监视 */
static 	void 	log_watch_net_msg(int fig,u_int app_id,u_char dir,u_char port_type,u_char port_no,u_short dev_addr,u_int local_ip,u_int remote_ip);     /* 登记dsdu1报文监视 */
//static 	int 	dir_to_console(u_int app_id,u_int return_id,char  *dirName, int	doLong );

/******************** 对时 start *****************************/
static  void  	create_timersource(struct SYS_STRSTREAM * strp);
static  void  	check_timesource(void);
static  void  	active_timesource(u_int app_id,int period);
static  u_char  check_valid_timesource(u_int app_id);

//static  struct 	BOARD_TIME_SOURCE* search_timesource(u_int app_id);
static 	void 	deal_dsdu28(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_char *mes,int length,u_int return_id,u_int return_id_1);
/******************** 对时 end *******************************/

/******************** 文件操作 start *************************/
static 	void 	ClearFileOPStatus(struct BOARD_MANAGE_DATA *ndp);
static  void    deal_dsdu4(struct BOARD_MANAGE_DATA *ndp,u_char *mes,u_short length,u_int app_id,u_int return_id,u_int return_id_1);
static 	void 	deal_dsdu5(struct BOARD_MANAGE_DATA *ndp,u_char *buf,u_int length,u_int app_id,u_int return_id,u_int return_id_1);
static 	void 	deal_dsdu6(struct BOARD_MANAGE_DATA *ndp,u_char *buf,u_int length,u_int app_id,u_int return_id,u_int return_id_1);
static 	void 	deal_dsdu7(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,u_int return_id_1);
static 	void 	SendFileDataToConsole(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,u_int return_id_1);

/******************** 文件操作 end  *************************/
extern	int	mdl_console_itf_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_char  *data,int length,int *result);/*data指向dsdu，data_length为dsdu 的长度*/
//extern int SBAPP_msg_read(MSG_Q_ID queue,u_char *msg_buf,int maxlen,int timeout);
extern int mdl_first_board_group_cast_time(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,struct SYS_TIME *t);
extern void regiseter_set_time_msg(u_int app_id,u_int task_id,int  msg_type,int  msg_id,int pipe_num,int  max_msg_length);

struct BOARD_DATA_STR	*Board_data_p;
struct SYS_PRINTF_STR	*Sys_printf_p;

extern int sys_debug_printf_init()
{
	int	ret;
	
    Sys_printf_p=(struct SYS_PRINTF_STR *)malloc(sizeof(struct SYS_PRINTF_STR));
    if (Sys_printf_p==NULL) {
    	log_error("Sys_printf_p err mem");
		sys_exitpro();
		return	-1;
    }
    memset(Sys_printf_p, 0, sizeof(struct SYS_PRINTF_STR));
	
	Sys_printf_p->sys_send_buf_head=NULL;
	Sys_printf_p->sys_unsend_bytes_count=0;
	Sys_printf_p->sys_print_level=5;
	
	ret=sys_sem_create(&(Sys_printf_p->sys_debug_printf_SEM), 1);
    if (-1 == ret)
    {
        log_error("sys_debug_printf_SEM err");
        sys_exitpro();
        return -1;
    }
    
    return (0);
}

extern	int mdl_board_manage_init()
{
	int 	i,errorno,ret;
	struct	BOARD_MANAGE_DATA	*ndp;	
  	struct	SYS_STRSTREAM *strp;
    
    Board_data_p=(struct BOARD_DATA_STR *)malloc(sizeof(struct BOARD_DATA_STR));
    if (Board_data_p==NULL) {
    	log_error("mdl_board Board_data_p err mem");
		sys_exitpro();
		return	-1;
    }
    memset(Board_data_p, 0, sizeof(struct BOARD_DATA_STR));

	ndp=(struct BOARD_MANAGE_DATA *)malloc(sizeof(struct BOARD_MANAGE_DATA));
	if(ndp==NULL){
		log_error("mdl_board ndp err mem");
		sys_exitpro();
		return	-1;
	}
	
	ndp->app_id=MDL_BOARD_MANAGE_APPID;
	ndp->group_id=8;
	ndp->task_id=1;
	
	FBInitCircle(&ndp->msg_cc, 50);
    
	if((ret=SB_register(ndp->app_id,ndp->group_id,&errorno))<0)
	{
		log_error("BOARD MANAGE regist fail err=%d", errorno);
		sys_exitpro();
		return -1;
	}
	ndp->boardcard_addr=sys_board_addr;
	
//	ret=sys_sem_create(&(Board_data_p->board_watch_net_SEM), 0);
    ret=sys_sem_create(&(Board_data_p->board_watch_net_SEM), 1);
    if (-1 == ret)
    {
        log_error("mdl_board board_watch_net_SEM err");
        sys_exitpro();
        return -1;
    }
//	ret=sys_sem_create(&(Board_data_p->board_watch_com_SEM), 0);
    ret=sys_sem_create(&(Board_data_p->board_watch_com_SEM), 1);
    if (-1 == ret)
    {
        log_error("mdl_board board_watch_com_SEM err");
        sys_exitpro();
        return -1;
    }
//    ret=sys_sem_create(&(Board_data_p->board_watch_protocol_SEM), 0);
    ret=sys_sem_create(&(Board_data_p->board_watch_protocol_SEM), 1);
    if (-1 == ret)
    {
        log_error("mdl_board board_watch_protocol_SEM err");
        sys_exitpro();
        return -1;
    }
    
	Board_data_p->board_watch_com_head=NULL;
	Board_data_p->board_watch_net_head=NULL;
	Board_data_p->board_watch_protocol_head=NULL;
	ndp->file.fp=NULL;
	ndp->file.op_sta=CM_NO;	
	ndp->file.file_timeout_count=0;
	sprintf(Board_data_p->prog_path,"%s/",SYS_PROG_PATH);/*仅用来下文件用的地址*/
	sprintf(Board_data_p->ini_path,"%s/",SYS_CCU_PATH);
	sprintf(Board_data_p->set_path,"%s/",SYS_SET_PATH);

  	ret=SB_recv_register(ndp->app_id,ndp->task_id,SYS_MSGQ_BRF_TYPE,&ndp->msg_cc,"BoardTask",&errorno);
  	if (-1 == ret)
    {
        log_error("mdl_board register sb revc err");
        sys_exitpro();
        return -1;
    }
    //tql 用到再改
  	//regiseter_set_time_msg(ndp->app_id,ndp->task_id,SYS_MSGQ_TYPE,(int)ndp->msg_id,0,60);
  	
	memset(Board_data_p->register_console_appid,0,4*sizeof(u_int));
	//for(i=0;i<4;i++){
	for(i=0;i<1;i++){
		u_int iTmpAppid = sys_appid_segment + (i + 1) * 256 + 3 * 64 + 3;
		usleep(100000);										/*等组态初始化*/
		if (mdl_console_itf_register_boardcard_manager(ndp->app_id, 1, iTmpAppid, 1, ndp->boardcard_addr) >= 0) {
			Board_data_p->register_console_appid[i] = iTmpAppid;
			break;
		}
	}
	
    strp=sys_openstream(sys_ccu_ini_path,"r+");
    if(strp!=NULL){	
	    create_timersource(strp);                   		/*创建对时源配置*/
		sys_strclose(strp);
	}
    
	//create thread
    ret=sys_thread_creat((void *)&mdl_board_deal_req_task, ndp, 20000, PTHREAD_PRIORITY);
    if (ret < 0) {
        log_error("mdl_board creat req task err");
        sys_exitpro();
        return -1;
    }
    
	//create thread
    ret=sys_thread_creat((void *)&mdl_board_deal_printf_task, NULL, 10000, PTHREAD_PRIORITY);
    if (ret < 0) {
        log_error("mdl_board creat print task err");
        sys_exitpro();
        return -1;
    }
    
    return (0);
}

static	void	mdl_board_deal_printf_task(void)
{
	int  	ret,i,rpt_num;
	int		app_id,result;
	struct	PRINT_CHAIN_BUF	*buf_p;
	char	send_flag;

	while(1){
		//sleep(1);
		buf_p=Sys_printf_p->sys_send_buf_head;
		if(buf_p==NULL){
			sleep(1);
			continue;
		}
		
		if (sys_print_console_ready == 0) {
			sleep(1);
		    continue;
		}
		
		ret=sys_sem_take(&(Sys_printf_p->sys_debug_printf_SEM), CM_WAIT_TIMEOUT, 100);
		if (ret < 0) {
			#ifdef _PORT_DATA_DEBUG_
			log_warn("wait sys_debug_printf_SEM time_out");
			#endif
			sleep(1);
			continue;
		}
		
		rpt_num=0;
		while(buf_p!=NULL){
			app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
			send_flag=0;
			for(i=0;i<4;i++){
				if(Board_data_p->register_console_appid[i]!=0){
					ret=mdl_console_itf_send_data(app_id,1,Board_data_p->register_console_appid[i],1,0,(buf_p->data+buf_p->start),buf_p->length-buf_p->start,&result);
					if((ret==0)&&(result==0)) 
						send_flag++;
				}
			}
			if(send_flag>0){
				Sys_printf_p->sys_unsend_bytes_count-=buf_p->length;				
				Sys_printf_p->sys_send_buf_head=Sys_printf_p->sys_send_buf_head->next;
				if(buf_p!=NULL)
					free(buf_p);
				buf_p=Sys_printf_p->sys_send_buf_head;
				
				//控制发送速度
				rpt_num++;
				if (rpt_num>=5) {
					break;
				}
			}
			else{	//发送失败send_flag=0,需要暂停 1s
				break;
			}
	    }
		
		sys_sem_give(&(Sys_printf_p->sys_debug_printf_SEM));
		if (send_flag==0) {
			sleep(1);
		}
		else {
			usleep(2000);
		}
	}
}

static	void	mdl_board_deal_req_task(struct BOARD_MANAGE_DATA *ndp)
{
    int		msg_head_id,app_id,interface_id,length,data_length,return_id,return_id_1;
    u_char	buf[MODULE_BOARD_MANAGE_MAX_MSG_LENGTH];		/*buf存其它组件收发的数据11000*/
    struct  SOFT_BUS_HEAD	*sbp;
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*board_manage_req;		
	u_int	set_time_appid;
	struct 	SYS_TIME t;
	int		set_time_period;
    int     temp,i;
	
	while (1)
	{
		length = FBReadElement(&ndp->msg_cc, (char*)buf, MODULE_BOARD_MANAGE_MAX_MSG_LENGTH);
		for (; length > 0; length = FBReadElement(&ndp->msg_cc, (char*)buf, MODULE_BOARD_MANAGE_MAX_MSG_LENGTH))
		{
			//show_hexmsg("tql 3", buf, length);
			msg_head_id = (u_int)buf[0] * 0x1000000 + (u_int)buf[1] * 0x10000 + (u_int)buf[2] * 0x100 + (u_int)buf[3];
			if (msg_head_id == 0x68686868)
			{
				sbp = (struct  SOFT_BUS_HEAD *)buf;
				app_id = sbp->source_app_id;
				{
					board_manage_req = ((struct MDL_BOARD_MANAGE_REQ_DATA *)&buf[sizeof(struct SOFT_BUS_HEAD)]);
					interface_id = NTOHL(board_manage_req->interface_id);

					switch (interface_id) {
					case	BOARD_GET_PORT_INF_ID:			/*1:向板卡管理组件要端口信息*/
						//board_manage_send_port_inf(ndp,(struct  SOFT_BUS_HEAD *)buf);
						break;
					case	BOARD_GET_PORT_DECS_ID:			/*10:向板卡管理组件要端口描述*/
						board_manage_send_port_decs(ndp, (struct  SOFT_BUS_HEAD *)buf);
						break;
					case	BOARD_FORM_CONSOLE_CMD_ID:		/*2:组态发来的命令*/
						return_id = NTOHL(board_manage_req->req.data.return_id);
						data_length = NTOHL(board_manage_req->req.data.length);
						deal_DSDU_msg(ndp, app_id, return_id, 0, &board_manage_req->req.data.data[0], data_length);
						break;
					case	BOARD_FILE_TRANS_ID:			/*5:与组态文件传输*/
						return_id = NTOHL(board_manage_req->req.file_data.return_id);
						return_id_1 = NTOHL(board_manage_req->req.file_data.return_id_1);
						data_length = NTOHL(board_manage_req->req.file_data.length);
						deal_DSDU_msg(ndp, app_id, return_id, return_id_1, &board_manage_req->req.file_data.data[0], data_length);
						break;
					case	BOARD_PROTOCOL_SET_TIME_ID:		/*3:规约设置系统时间*/
						set_time_appid = NTOHL(board_manage_req->req.set_time.appid);
						t.msecond = NTOHS(board_manage_req->req.set_time.t.msecond);
						t.second = board_manage_req->req.set_time.t.second;
						t.minute = board_manage_req->req.set_time.t.minute;
						t.hour = board_manage_req->req.set_time.t.hour;
						t.day = board_manage_req->req.set_time.t.day;
						t.month = board_manage_req->req.set_time.t.month;
						t.year = NTOHS(board_manage_req->req.set_time.t.year);
						set_time_period = NTOHL(board_manage_req->req.set_time.period);
						board_proc_set_time2(set_time_appid, &t, set_time_period);

						break;
					case	CONSOLE_BROADCAST_BOARD_INF:		/*9: 组态向板卡广播当前板卡地址*/
						for (temp = 0; temp < 4; temp++) {
							if (Board_data_p->register_console_appid[temp] == app_id)
								break;
						}
						if (temp == 4) {
							for (i = 0; i < 4; i++) {
								if (Board_data_p->register_console_appid[i] == 0) {
									Board_data_p->register_console_appid[i] = app_id;
									break;
								}
							}
							mdl_console_itf_register_boardcard_manager(ndp->app_id, 1, app_id, 1, ndp->boardcard_addr);
						}
						break;
					default:
						break;
					}
				}
			}
			
		}

		check_timesource();
		if (ndp->file.op_sta != CM_NO) {
			ndp->file.file_timeout_count++;
			if (ndp->file.file_timeout_count > 30) {
				ClearFileOPStatus(ndp);
				Board_printf("terminate file operation for time out %d(s)", ndp->file.file_timeout_count);
				remove(ndp->file_name_new);
			}
		}
		sleep(1);
	}
}
extern int board_send_net_watch_data(u_char *send_buf,int length,int type,int direction,int con_no,u_int destiantion_ip,u_int source_ip,u_short dev_addr)/*type:UDP_DATA=1*/
{
		u_char	 *buf=NULL;
		int i,len,app_id;
		struct 	DSDU1_UP  *dsdu1_p;
	    struct NET_WATCH *rhp;
	    u_int  send_app_id[4];	
	    int	send_app_id_no;
	    int	malloc_flag=CM_NO;
	    int	send_flag=CM_NO;
	    int	ret;
	    
		if(con_no>CON_NUM) return CM_ERROR;
		if(length>=1124){
			return CM_ERROR;
		}
		
		ret=sys_sem_take(&(Board_data_p->board_watch_net_SEM), WAIT_FOREVER, 0);
		if (ret < 0) {
			#ifdef _PORT_DATA_DEBUG_
			Board_printf("wait board_watch_net_SEM time_out");
			#endif
			return CM_ERROR;
		}
		
		memset(send_app_id,0,4*sizeof(u_int));
		send_app_id_no=0;
		
	    rhp=Board_data_p->board_watch_net_head;
		while(rhp!=NULL){
			if((rhp->dat_direction==TX_ONLY)&&(direction==RX_DIR)){ 		/*检查方向匹配否*/
				rhp=rhp->next;
				continue;
			}
		  	else if((rhp->dat_direction==RX_ONLY)&&(direction==TX_DIR)){ 
				rhp=rhp->next;
				continue;
			}
		  	if((rhp->port_type==TCP_ONLY)&&(type==UDP_DATA)){				/*检查端口类型匹配否*/
				rhp=rhp->next;
				continue;
			}
		  	else if((rhp->port_type==UDP_ONLY)&&(type==TCP_DATA)){
				rhp=rhp->next;
				continue;
			}
			if(rhp->port_no!=con_no){										/*检查连接号匹配否*/
				rhp=rhp->next;
				continue;
			}		
			if(rhp->dev_addr!=0xffff){
				if(direction==RX_DIR){
					if(rhp->dev_addr!=dev_addr){							/*地址匹配 */
						rhp=rhp->next;
						continue;
					}
				}
				else if(direction==TX_DIR){
					if(rhp->dev_addr!=dev_addr){							/*地址匹配 */
						if(dev_addr!=0xffff){								/*如果目的地址是广播地址，则不作地址匹配，送组态工具显示 */
							rhp=rhp->next;
							continue;
						}
					}
				}
			}
	 		if(direction==TX_DIR){
			  	if((rhp->remote_ip!=BROADCAST_IP)&&(rhp->remote_ip!=destiantion_ip)&&(destiantion_ip!=BROADCAST_IP)){
					rhp=rhp->next;
					continue;
				}
			  	if((rhp->local_ip!=source_ip)&&(rhp->local_ip!=BROADCAST_IP)&&(source_ip!=BROADCAST_IP)){
					rhp=rhp->next;
					continue;
				}
			}
		  	else if(direction==RX_DIR){ 
		  		if((rhp->remote_ip!=BROADCAST_IP)&&(rhp->remote_ip!=source_ip)&&(source_ip!=BROADCAST_IP)) {
					rhp=rhp->next;
					continue;
				}
		        if((rhp->local_ip!=destiantion_ip)&&(destiantion_ip!=BROADCAST_IP)&&(rhp->local_ip!=BROADCAST_IP)) {
					rhp=rhp->next;
					continue;
				}
		  	}
			if(rhp==NULL){
				sys_sem_give(&(Board_data_p->board_watch_net_SEM));
				return CM_ERROR;
			}
			if(malloc_flag==CM_NO){
				buf=(u_char *)malloc(length+18);
				if(buf==NULL){
					Board_printf("board_send_net_watch_data malloc err");
					sys_sem_give(&(Board_data_p->board_watch_net_SEM));
					return CM_ERROR;
				}
				malloc_flag=CM_YES;
				dsdu1_p=(struct DSDU1_UP *)buf;
				dsdu1_p->dsdu_type=1;
				dsdu1_p->vsq[0]=1;
				dsdu1_p->vsq[1]=0;
				dsdu1_p->port_type=type;										/*通讯口类型 0:串口;1:UDP;2:TCP;3:UDP and TCP*/
				dsdu1_p->port_no=con_no;
				dsdu1_p->dev_addr[0]=LSB(dev_addr);
				dsdu1_p->dev_addr[1]=MSB(dev_addr);
				dsdu1_p->dir=direction;
				if(direction==TX_DIR){
				     dsdu1_p->local_ip[0]=LSB(LSW(source_ip));
				     dsdu1_p->local_ip[1]=MSB(LSW(source_ip));
				     dsdu1_p->local_ip[2]=LSB(MSW(source_ip));
				     dsdu1_p->local_ip[3]=MSB(MSW(source_ip));
				     dsdu1_p->remote_ip[0]=LSB(LSW(destiantion_ip));
				     dsdu1_p->remote_ip[1]=MSB(LSW(destiantion_ip));
				     dsdu1_p->remote_ip[2]=LSB(MSW(destiantion_ip));
				     dsdu1_p->remote_ip[3]=MSB(MSW(destiantion_ip));
			    }
			    else{
			         dsdu1_p->local_ip[0]=LSB(LSW(destiantion_ip));
				     dsdu1_p->local_ip[1]=MSB(LSW(destiantion_ip));
				     dsdu1_p->local_ip[2]=LSB(MSW(destiantion_ip));
				     dsdu1_p->local_ip[3]=MSB(MSW(destiantion_ip));
				     dsdu1_p->remote_ip[0]=LSB(LSW(source_ip));
				     dsdu1_p->remote_ip[1]=MSB(LSW(source_ip));
				     dsdu1_p->remote_ip[2]=LSB(MSW(source_ip));
				     dsdu1_p->remote_ip[3]=MSB(MSW(source_ip));
			    }
				dsdu1_p->len[0]=(u_char)length;
				dsdu1_p->len[1]=(u_char)(length>>8);
				memcpy(&(dsdu1_p->data),send_buf,length);
			}
			len=length+18;	
			app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
			
			for(i=0;i<4;i++){
				if(send_app_id[i]==rhp->app_id){
					send_flag=CM_YES;
					break;
				}
			}
			if(send_flag==CM_NO){
				mdl_console_itf_a_send_data(app_id,1,rhp->app_id,1,rhp->return_id,buf,len);		/*调用组态组件接口函数发送网口的原始数据*/
				send_app_id[send_app_id_no++]=rhp->app_id;
				if(send_app_id_no>=4) break;
			}
			rhp=rhp->next;
		}
		if(buf!=NULL){
			free(buf);
		}
		sys_sem_give(&(Board_data_p->board_watch_net_SEM));
		return CM_OK;
}

extern int board_send_com_watch_data(u_char *send_buf, int length, int direction, u_char com_no, u_short src_devaddr, u_short des_devaddr)
{
	u_char	 buf[1024];
	int i, len, app_id;
	u_short dev_addr;
	struct 	DSDU1_UP  *dsdu1_p;
	struct COM_WATCH *rhp;
	u_int	send_app_id[4];
	int		send_flag = CM_NO;
	int		send_app_id_no;
	int		ret;

	if (com_no > SYS_COM_NUM) return CM_ERROR;
	if (length + 18 >= 1024) {
		Board_printf("com_watch_data len:%d is to long", length);
		return CM_ERROR;
	}

	ret = sys_sem_take(&(Board_data_p->board_watch_com_SEM), WAIT_FOREVER, 0);
	if (ret < 0) {
#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait board_watch_com_SEM time_out");
#endif
		return CM_ERROR;
	}

	dsdu1_p = (struct DSDU1_UP *)buf;
	dsdu1_p->dsdu_type = 1;
	dsdu1_p->vsq[0] = 1;
	dsdu1_p->vsq[1] = 0;
	dsdu1_p->port_type = 0;
	dsdu1_p->port_no = com_no;
	if (direction == RX_DIR)
		dev_addr = src_devaddr;
	else
		dev_addr = des_devaddr;
	dsdu1_p->dev_addr[0] = LSB(dev_addr);
	dsdu1_p->dev_addr[1] = MSB(dev_addr);
	dsdu1_p->dir = direction;
	dsdu1_p->len[0] = (u_char)length;
	dsdu1_p->len[1] = (u_char)(length >> 8);
	memcpy(&(dsdu1_p->data), send_buf, length);
	len = length + 18;													/*18是DSDU中的除去监视到的数据的DSDU头的长度 */
	app_id = sys_appid_segment + sys_board_addr * 256 + 2 * 64 + 1;
	memset(send_app_id, 0, 4 * sizeof(u_int));
	send_app_id_no = 0;

	rhp = Board_data_p->board_watch_com_head;
	while (rhp != NULL) {
		if ((rhp->dat_direction == TX_ONLY) && (direction == RX_DIR)) { 		/*检查方向匹配否*/
			rhp = rhp->next;
			continue;
		}
		else if ((rhp->dat_direction == RX_ONLY) && (direction == TX_DIR)) {
			rhp = rhp->next;
			continue;
		}
		if (rhp->dev_addr != 0xffff) {
			if (direction == RX_DIR) {
				if (rhp->dev_addr != src_devaddr) {							/*地址匹配 */
					rhp = rhp->next;
					continue;
				}
			}
			else if (direction == TX_DIR) {
				if (rhp->dev_addr != des_devaddr) {							/*地址匹配 */
					if (des_devaddr != 0xffff) {							/*如果目的地址是广播地址，则不作地址匹配，送组态工具显示 */
						rhp = rhp->next;
						continue;
					}
				}
			}
		}
		if (rhp != NULL) {
			send_flag = CM_NO;
			for (i = 0; i < 4; i++) {/*每个app_id只发一次;由组态组件再分发给多个连接*/
				if (send_app_id[i] == rhp->app_id) {
					send_flag = CM_YES;
					break;
				}
			}
			if (send_flag == CM_NO) {
				mdl_console_itf_a_send_data(app_id, 1, rhp->app_id, 1, rhp->return_id, buf, len);		/*调用组态组件接口函数发送网口的原始数据*/
				send_app_id[send_app_id_no++] = rhp->app_id;
				if (send_app_id_no >= 4)
					break;
			}
			rhp = rhp->next;
		}
	}
	sys_sem_give(&(Board_data_p->board_watch_com_SEM));
	return 0;
}

static void	deal_DSDU_msg(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,u_int return_id_1,u_char *mes,int length)/*mes中为dsdux报文*/
{
	//u_char buf[20];
	struct DSDU1_DOWN  *dsdu1_p;
	struct DSDU16_DOWN *dsdu16_p;
	u_int local_ip,remote_ip;
	int fig;
	u_short dev_addr;
	char  decs[50];
	struct  SYS_TIME t;
	
	switch(mes[0]){														/* dsdu_type */
		case	1:	
			dsdu1_p=(struct DSDU1_DOWN *)mes;
			dev_addr=dsdu1_p->dev_addr[0]+dsdu1_p->dev_addr[1]*256;
			if(dsdu1_p->command==0) fig=1;
			if(dsdu1_p->command==1) fig=-1;			/*关闭 释放*/
			if(dsdu1_p->port_type==0){									/*通信口类型，＝0：串口*/
				log_watch_com_msg(fig,app_id,dsdu1_p->dir,dsdu1_p->port_type,dsdu1_p->port_no,dev_addr);
			}
			else{														/*网口*/
	  			local_ip=dsdu1_p->local_ip[0]+(((u_int)(dsdu1_p->local_ip[1]))<<8)
 		    		 +(((u_int)(dsdu1_p->local_ip[2]))<<16)+(((u_int)(dsdu1_p->local_ip[3]))<<24);
	  			
	  			remote_ip=dsdu1_p->remote_ip[0]+(((u_int)(dsdu1_p->remote_ip[1]))<<8)
 		    		 +(((u_int)(dsdu1_p->remote_ip[2]))<<16)+(((u_int)(dsdu1_p->remote_ip[3]))<<24);
 				
 				log_watch_net_msg(fig,app_id,dsdu1_p->dir,dsdu1_p->port_type,dsdu1_p->port_no,dev_addr,local_ip,remote_ip);
			}
			break;
		case	2:				/* 组态来的复位命令 */
			Board_printf("sys_reset the board_addr:%d",sys_board_addr);
			sprintf(decs,"config too restart ");
			sys_get_time(&t);
			sys_record_boot_inf(1,&t,decs);
			sleep(1);
			sys_reset();
			break;
		case	3:				/*字符串命令*/
			deal_str_cmd(ndp,app_id,return_id,(char *)&mes[1],length-1);
			break;
		case	4:				/*文件打开*/
			deal_dsdu4(ndp,mes,length,app_id,return_id,return_id_1);
			break;
		case	5:
			deal_dsdu5(ndp,mes,length,app_id,return_id,return_id_1);
			break;
		case	6:
			deal_dsdu6(ndp,mes,length,app_id,return_id,return_id_1);		
			break;
        case    7:  			/*关闭文件命令:dsdu7*/
            deal_dsdu7(ndp,app_id,return_id,return_id_1);
            break;
		case	8:				/*文件目录显示*/
			//deal_dir_cmd(ndp,app_id,return_id,(char *)&mes[1],length-1);
			break;
		case	16:
			dsdu16_p=(struct DSDU16_DOWN *)mes;
			if(dsdu16_p->command==0) 
				fig=1;
			if(dsdu16_p->command==1)
				fig=-1;			/*关闭 释放*/
			log_protocol_msg(fig,app_id,dsdu16_p->port_type,dsdu16_p->port_no);
			break;
		case	28:
        	deal_dsdu28(ndp,app_id,mes,length,return_id,return_id_1);			/*28 读取装置当前时间*/        				
			break;
		case	255:
			log_watch_net_msg(2,app_id,1,2,3,4,5,6);/*释放此组态所有监视*/
			log_watch_com_msg(2,app_id,1,2,3,4);
			log_protocol_msg(2,app_id,1,2);
			Sys_printf_p->sys_print_level=5;
			break;
		default:
			break;
	}
}
static void log_watch_net_msg(int fig,u_int app_id,u_char dir,u_char port_type,u_char port_no,u_short dev_addr,u_int local_ip,u_int remote_ip)     /* 登记dsdu1报文监视 */
{
    struct NET_WATCH *rhp;
    int	ret;
    
	ret=sys_sem_take(&(Board_data_p->board_watch_net_SEM), WAIT_FOREVER, 0);
	if (ret < 0) {
		#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait board_watch_net_SEM time_out 1");
		#endif
		return;
	}
	log_info("@@net message@@ fig=%d, app_id=%d, port_type=%d, port_no=%d", fig, app_id, port_type, port_no);
    rhp=Board_data_p->board_watch_net_head;
    switch(fig){
        case    1:
            while(rhp!=NULL){
                if((rhp->app_id==app_id)&&(rhp->dat_direction==dir)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)
                &&(rhp->dev_addr==dev_addr)&&(rhp->local_ip==local_ip)&&(rhp->remote_ip==remote_ip)){		/* 全匹配 */
                    rhp->app_id=app_id;
                    rhp->dat_direction=dir;
                    rhp->port_type=port_type;
                    rhp->port_no=port_no;
                    rhp->dev_addr=dev_addr;
                    rhp->local_ip=local_ip;
                    rhp->remote_ip=remote_ip;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
                rhp=(struct NET_WATCH *)malloc(sizeof(struct NET_WATCH));
                if(rhp==NULL)
				{
					Board_printf("NET_WATCH malloc err");
					break;
				}
                rhp->prev=NULL;
                rhp->next=NULL;
                rhp->app_id=app_id;
                rhp->dat_direction=dir;
                rhp->port_type=port_type;
                rhp->port_no=port_no;
                rhp->dev_addr=dev_addr;
                rhp->local_ip=local_ip;
                rhp->remote_ip=remote_ip;
                if(Board_data_p->board_watch_net_head==NULL) Board_data_p->board_watch_net_head=rhp;
			 	else{
					rhp->next=Board_data_p->board_watch_net_head;
					Board_data_p->board_watch_net_head->prev=rhp;
					Board_data_p->board_watch_net_head=rhp;		/*加到链头 最快*/
				}
            }
            break;
        case    -1:		/*释放掉内存*/
            while(rhp!=NULL){
                if((rhp->app_id==app_id)&&(rhp->dat_direction==dir)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)
                &&(rhp->dev_addr==dev_addr)&&(rhp->local_ip==local_ip)&&(rhp->remote_ip==remote_ip)){		/* 全匹配 */
					if(rhp->next==NULL){
						if(rhp==Board_data_p->board_watch_net_head) Board_data_p->board_watch_net_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==Board_data_p->board_watch_net_head){
						      rhp->next->prev=NULL;
						      Board_data_p->board_watch_net_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					free(rhp);
					break;
                }
                rhp=rhp->next;
            }
            break;
        case    0:
            while(rhp!=NULL){			/* 释放掉所有*/
            	Board_data_p->board_watch_net_head=rhp->next;
                free(rhp);
                rhp=Board_data_p->board_watch_net_head;
            }
            break;
        case	2:
            while(rhp!=NULL){
                if(rhp->app_id==app_id){		/* 全匹配 */
					if(rhp->next==NULL){
						if(rhp==Board_data_p->board_watch_net_head) Board_data_p->board_watch_net_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==Board_data_p->board_watch_net_head){
						      rhp->next->prev=NULL;
						      Board_data_p->board_watch_net_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					free(rhp);
					break;
                }
                rhp=rhp->next;
            }
        	break;
        default:
            break;  
    }
    sys_sem_give(&(Board_data_p->board_watch_net_SEM));
    return;	
}
static void log_watch_com_msg(int fig,u_int app_id,u_char dir,u_char port_type,u_char port_no,u_short dev_addr)     /* 登记dsdu1报文监视 */
{
    struct COM_WATCH *rhp;
    int	ret;
    
	ret=sys_sem_take(&(Board_data_p->board_watch_com_SEM), WAIT_FOREVER, 0);
	if (ret < 0) {
		#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait board_watch_com_SEM time_out 1");
		#endif
		return;
	}
	log_info("##serial message## fig=%d, app_id=%d, port_type=%d, port_no=%d", fig, app_id, port_type, port_no);
    rhp=Board_data_p->board_watch_com_head;
    switch(fig){
        case    1:
            while(rhp!=NULL){
                if((rhp->app_id==app_id)&&(rhp->dat_direction==dir)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)&&(rhp->dev_addr==dev_addr)){		/* 全匹配 */
                    rhp->app_id=app_id;
                    rhp->dat_direction=dir;
                    rhp->port_type=port_type;
                    rhp->port_no=port_no;
                    rhp->dev_addr=dev_addr;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
                rhp=(struct COM_WATCH *)malloc(sizeof(struct COM_WATCH));
                rhp->prev=NULL;
                rhp->next=NULL;
                rhp->app_id=app_id;
                rhp->dat_direction=dir;
                rhp->port_type=port_type;
                rhp->port_no=port_no;
                rhp->dev_addr=dev_addr;
                if(Board_data_p->board_watch_com_head==NULL) Board_data_p->board_watch_com_head=rhp;
			 	else	{
					rhp->next=Board_data_p->board_watch_com_head;
					Board_data_p->board_watch_com_head->prev=rhp;
					Board_data_p->board_watch_com_head=rhp;		/*加到链头 最快*/
				}
            }
            break;
        case    -1:		/*释放掉内存*/
            while(rhp!=NULL){
                if((rhp->app_id==app_id)&&(rhp->dat_direction==dir)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)&&(rhp->dev_addr==dev_addr)){		/* 全匹配 */
					if(rhp->next==NULL){
						if(rhp==Board_data_p->board_watch_com_head) Board_data_p->board_watch_com_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==Board_data_p->board_watch_com_head){
						      rhp->next->prev=NULL;
						      Board_data_p->board_watch_com_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					free(rhp);
					break;
                }
                rhp=rhp->next;
            }
            break;
        case    0:
            while(rhp!=NULL){			/* 释放掉所有*/
            	Board_data_p->board_watch_com_head=rhp->next;
                free(rhp);
                rhp=Board_data_p->board_watch_com_head;
            }
            break;
       	case	2:
            while(rhp!=NULL){
                if(rhp->app_id==app_id){		/* 全匹配 */
					if(rhp->next==NULL){
						if(rhp==Board_data_p->board_watch_com_head) Board_data_p->board_watch_com_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==Board_data_p->board_watch_com_head){
						      rhp->next->prev=NULL;
						      Board_data_p->board_watch_com_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					free(rhp);
					break;
                }
                rhp=rhp->next;
            }
        default:
            break;  
    }
	sys_sem_give(&(Board_data_p->board_watch_com_SEM));
    return;	
}

static void log_protocol_msg(int fig,u_int app_id,u_char port_type,u_char port_no)     /* 登记dsdu1报文监视 */
{
    struct PROTOCOL_WATCH *rhp;
    int	ret;
    
	ret=sys_sem_take(&(Board_data_p->board_watch_protocol_SEM), WAIT_FOREVER, 0);
	if (ret < 0) {
		#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait board_watch_protocol_SEM time_out");
		#endif
		return;
	}
	log_info("**protocol print message** fig=%d, app_id=%d, port_type=%d, port_no=%d", fig, app_id, port_type, port_no);
    rhp=Board_data_p->board_watch_protocol_head;
    switch(fig){
        case    -1:		/*释放掉内存*/
            while(rhp!=NULL){
                if((rhp->app_id==app_id)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)){		/* 全匹配 */
					if(rhp->next==NULL){
						if(rhp==Board_data_p->board_watch_protocol_head) 
							Board_data_p->board_watch_protocol_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==Board_data_p->board_watch_protocol_head){
						      rhp->next->prev=NULL;
						      Board_data_p->board_watch_protocol_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					free(rhp);
					break;
                }
                rhp=rhp->next;
            }
            break;
        case    0:
            while(rhp!=NULL){			/* 释放掉所有*/
            	Board_data_p->board_watch_protocol_head=rhp->next;
                free(rhp);
                rhp=Board_data_p->board_watch_protocol_head;
            }
            break;
		case    1:
			while (rhp != NULL) {
				if ((rhp->app_id == app_id) && (rhp->port_type == port_type) && (rhp->port_no == port_no)) {		/* 全匹配 */
					rhp->app_id = app_id;
					rhp->port_type = port_type;
					rhp->port_no = port_no;
					break;
				}
				rhp = rhp->next;
			}
			if (rhp == NULL) {
				rhp = (struct PROTOCOL_WATCH *)malloc(sizeof(struct PROTOCOL_WATCH));
				rhp->prev = NULL;
				rhp->next = NULL;
				rhp->app_id = app_id;
				rhp->port_type = port_type;
				rhp->port_no = port_no;
				if (Board_data_p->board_watch_protocol_head == NULL) Board_data_p->board_watch_protocol_head = rhp;
				else {
					rhp->next = Board_data_p->board_watch_protocol_head;
					Board_data_p->board_watch_protocol_head->prev = rhp;
					Board_data_p->board_watch_protocol_head = rhp;		/*加到链头 最快*/
				}
			}
			break;
        case    2:		/*释放掉内存*/
            while(rhp!=NULL){
                if(rhp->app_id==app_id){		/* 全匹配 */
					if(rhp->next==NULL){
						if(rhp==Board_data_p->board_watch_protocol_head) 
							Board_data_p->board_watch_protocol_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==Board_data_p->board_watch_protocol_head){
						      rhp->next->prev=NULL;
						      Board_data_p->board_watch_protocol_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					free(rhp);
					break;
                }
                rhp=rhp->next;
            }
            break;
        default:
            break;  
    }
	sys_sem_give(&(Board_data_p->board_watch_protocol_SEM));
    return;	
}

static void send_to_mdl_console(u_int app_id,u_int return_id,u_char dsdu_type,u_char *buf,int len)
{
	u_char *send_buf;
	int source_app_id,length;
	struct DSDU3 *dsdu3_p;
	
	send_buf=(u_char*)malloc(len+1);
	if(send_buf==NULL){
		Board_printf("send_to_mdl_console malloc err");
		return;	
	}
	dsdu3_p=(struct DSDU3*)send_buf;
	dsdu3_p->dsdu_type=dsdu_type;
	memcpy(&dsdu3_p->data,buf,len);
	length=len+1;			/* 前面加一个dsdu_type  整个dsdu3的长度 */
	source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
	if(mdl_console_itf_a_send_data(source_app_id,1,app_id,1,return_id,send_buf,length)<0){
		usleep(1000);
	}	
	if(send_buf!=NULL){
		free(send_buf);
	}
}

static void deal_str_cmd(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,char * str_buf,u_int len)				/*字符串命令处理模块 */
{
	char answer_buf[100],cmdbuf[200];
	u_int  answer_len;
	char str[1024];
	int     temp[20];//,num,print_level;
	static u_char	str_debug_flag=CM_NO;
	u_short dev_addr;
	u_char group_no,entry_no;
	
	if(len>=200){
		Board_printf("string cmd len is too long");
		return;
	}
	memcpy(cmdbuf,str_buf,len);
	cmdbuf[len]='\0';
	if(strcmp(cmdbuf,"debug")==0) {
		sprintf(answer_buf,"Now,You enter CPU%01d debug directly!\n",sys_board_addr);
		answer_len=strlen(answer_buf);
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);
		str_debug_flag=CM_YES;
		return;
	}
 	if(sscanf(cmdbuf,"debug cpu%d",temp)==1) {
		sprintf(answer_buf,"Now,You enter CPU%01d debug!\n",sys_board_addr);
		answer_len=strlen(answer_buf);
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);
		str_debug_flag=CM_YES;
		return;		
 	}
	if(str_debug_flag==CM_NO) return;
	
	if(strstr(cmdbuf,"exit")!=NULL) {
		str_debug_flag=CM_NO;
		sprintf(answer_buf,"Now,You exit CPU%1d debug shell!\n",sys_board_addr);
		answer_len=strlen(answer_buf);
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);
		return;
	}
	
//	if((i=strncmp(cmdbuf,"dir ",4))==0){							/*匹配"dir "*/
//		if(len>50) return;
//		i=sscanf(cmdbuf,"dir %s",temp_buf);
//		if(i>0){
//			dir_to_console(app_id,return_id,temp_buf,1);								/* "c1:/other" */					     			
//			return;
//		}
//	}
//	if((i=strncmp(cmdbuf,"del ",4))==0){
//		i=sscanf(cmdbuf,"del %s",temp_buf);
//		if(i>0) {
//			if(sys_del(temp_buf)==CM_OK){
//				sprintf(answer_buf,"del %s successed\n",temp_buf);
//				answer_len=strlen(answer_buf);
//				send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);
//			}
//			else{
//				sprintf(answer_buf,"del %s failed\n",temp_buf);
//				answer_len=strlen(answer_buf);
//				send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);
////			}
//			return;				
//		}
//	}
	if(strstr(cmdbuf,"help")!=NULL) {
		strcpy(answer_buf,"command                  description\n");
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,strlen(answer_buf));
		strcpy(answer_buf,"debug                enable to debug\n");
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,strlen(answer_buf));
		strcpy(answer_buf,"exit                 disable to debug\n");
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,strlen(answer_buf));
		strcpy(answer_buf,"watch addr,grp,entry check item perporty in real time database\n");
		send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,strlen(answer_buf));
		return;
	}
 	if(sscanf(cmdbuf,"watch %d,%d,%d",&temp[0],&temp[1],&temp[2])==3) 
 	{
 		dev_addr=(u_short)temp[0];
 		group_no=(u_char)temp[1];
 		entry_no=(u_char)temp[2];
		if(sys_board_addr==1)
		{
			mdl_rdb_get_item_prop(dev_addr,group_no,entry_no,str);
			answer_len=strlen(str);
			send_to_mdl_console(app_id,return_id,3,(u_char *)str,answer_len);	
		}
		else
		{
			sprintf(answer_buf,"only support board 1\n");
			answer_len=strlen(answer_buf);
			send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);	
		}
		return;
 	} 	
 	
 	sprintf(answer_buf,"no this command\n");
	answer_len=strlen(answer_buf);
	send_to_mdl_console(app_id,return_id,3,(u_char *)answer_buf,answer_len);				
}

//
//static int dir_to_console(u_int app_id,u_int return_id,char  *dirName, int	doLong )/*e.g. : *dirName="/c:";doLong==0为简单方式，==1为全方式，包括目录的大小时间等*/
//{    	
//	DIR		*pDir;		
//	struct dirent	*pDirEnt;	
//	struct stat		fileStat;	    		
//	int			status,firstFile,statResult;	
//	struct tm 	        fileDate;     	
//	char 			dateString [MAX_DATE_STRING],*pDirComment,fileName [MAX_FILENAME_LENGTH];
//	//u_char answer_buf[100];
//	u_int  answer_len;
//	char str[1024];
//	char *return_ptr;
//	int num=0;
//
//	if (dirName == NULL)	dirName = ".";
//	if (_func_netLsByName != NULL) {
//		if ((*_func_netLsByName) (dirName) == CM_OK)	    return (CM_OK);
//		else if (errno != S_netDrv_UNKNOWN_REQUEST)	    return (CM_ERROR);
//	}	    
//	if ((pDir = opendir (dirName)) == NULL) {
//		sprintf (str,"Can't open \"%s\".\n", dirName);
//		send_to_mdl_console(app_id,return_id,3,(u_char *)str,strlen(str));
//		return (CM_ERROR);
//    }
//	status = CM_OK;
//	firstFile = CM_TRUE;
//	while (CM_TRUE) {
//		errno = CM_OK;
//		pDirComment = "";
//    	pDirEnt = readdir (pDir);							/*读一行目录*/
//		if (pDirEnt == NULL) {
//    		if (errno != CM_OK) {
//				sprintf(str,"error reading entry (errno=%#x)\n", errno);
//				send_to_mdl_console(app_id,return_id,3,(u_char *)str,strlen(str)+1);		/*后面加一个'\0'*/
//				status = CM_ERROR;
//			}
//	    	break;
//	    }
//		if (!doLong){
//			sprintf ("str,%s\n", pDirEnt->d_name);				/*目录此行的子目录名或文件名*/
//			send_to_mdl_console(app_id,return_id,3,(u_char *)str,strlen(str)+1);
//		}
//		else {
//    		if(firstFile){
//				strcpy(str, "    size          date        time          name\n");
//				strcat(str, "   ------       --------    --------       --------\n");
//				send_to_mdl_console(app_id,return_id,3,(u_char *)str,strlen(str)+1);
//    			firstFile = CM_FALSE;
//			}
//    		(void) pathCat (dirName, pDirEnt->d_name, fileName);
//			if ((statResult = (stat (fileName, &fileStat))) != CM_OK) {
//				memset (&fileStat, 0, sizeof (fileStat));
//				perror ("IO Error - can\'t stat file");
//				pDirComment = "<IO Error>";
//			}
//    		else if (S_ISDIR (fileStat.st_mode))        pDirComment = "<DIR>";
//    		memset (&fileDate, 0, sizeof (fileDate));
//    		localtime_r (&fileStat.st_mtime, &fileDate);/*time_t时间转换为tm时间*/
//    		if (statResult == CM_OK) 	        strftime (dateString, MAX_DATE_STRING, "%b-%d-%Y  %H:%M:%S", &fileDate);
//    		else {
//	        	memset (dateString, ' ', MAX_DATE_STRING);
//				dateString [MAX_DATE_STRING] = CM_EOS;
//			}
//    		sprintf(str,"%8d      %s      %-16s    %s\n",fileStat.st_size,dateString,pDirEnt->d_name, pDirComment);
//			send_to_mdl_console(app_id,return_id,3,(u_char *)str,strlen(str)+1);		/*后面加一个'\0'*/
//    	}
//	}
//	status |= closedir (pDir);
//	return (status);
//}

extern u_char can_protocol_printf(u_char watch_type, u_char watch_no)
{
	struct PROTOCOL_WATCH *p_head ;
	int	ret;
	
	ret=sys_sem_take(&(Board_data_p->board_watch_protocol_SEM), WAIT_FOREVER, 0);
	if (ret < 0) {
		#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait board_watch_protocol_SEM time_out 1");
		#endif
		return CM_NO ;
	}
	
	p_head = Board_data_p->board_watch_protocol_head ;
	while(p_head != NULL)
	{
		if (p_head->port_type == watch_type && p_head->port_no == watch_no)
		{
			sys_sem_give(&(Board_data_p->board_watch_protocol_SEM));
			return CM_YES ;
		}
		p_head = p_head->next ;
	}
	sys_sem_give(&(Board_data_p->board_watch_protocol_SEM));
	return CM_NO ;
}
/*规约打印信息函数*/
extern	void	protocol_printf(u_char watch_type,u_char watch_no,const char *format,...)
{
	int	app_id,chars;
	u_int return_id;
	char	buf[300];
	va_list _ap;	
    struct PROTOCOL_WATCH *rhp;
    int	ret;
    
	ret=sys_sem_take(&(Board_data_p->board_watch_protocol_SEM), WAIT_FOREVER, 0);
	if (ret < 0) {
		#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait board_watch_protocol_SEM time_out 2");
		#endif
		return;
	}
	
    rhp=Board_data_p->board_watch_protocol_head;
	while(rhp!=	NULL){
		if((rhp->port_type==watch_type)&&(rhp->port_no==watch_no)){	
			buf[0]=16;				/*dsdu_tyep*/
			buf[1]=watch_type;		/*通讯口类型*/
			buf[2]=watch_no;		/*通讯口号*/
			va_start(_ap, format);
			chars = vsprintf(&buf[3],format, _ap);
			va_end(_ap);
			chars++;				/*多算一个'\0'*/
			chars=chars+3;
			if(chars>=250){
				sys_sem_give(&(Board_data_p->board_watch_protocol_SEM));
				return;
			}
			app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
			return_id=1;
			mdl_console_itf_a_send_data(app_id,1,rhp->app_id,1,return_id,(u_char *)buf,chars);		/*调用组态组件接口函数发送网口的原始数据*/
		}
		rhp=rhp->next;
	}
	sys_sem_give(&(Board_data_p->board_watch_protocol_SEM));
}

static	struct	PRINT_CHAIN_BUF * NET_createbuf(int length)
{
	struct	PRINT_CHAIN_BUF * buf_p;
	buf_p=(struct PRINT_CHAIN_BUF *)malloc(sizeof(struct PRINT_CHAIN_BUF)+length);
	if(buf_p==NULL)
		return 	buf_p;
	buf_p->next=NULL;
	buf_p->length=length+sizeof(short);
	buf_p->start=2;
	*(u_short *)&(buf_p->data[0])=LSW(length);
	return	buf_p;
}
//打印消息加入 Sys_printf_p->sys_send_buf_head队列
static	int	NET_sendbuf(struct PRINT_CHAIN_BUF * buf_p)
{
	struct	PRINT_CHAIN_BUF * buf_last;
	int	ret;
	
	ret=sys_sem_take(&(Sys_printf_p->sys_debug_printf_SEM), CM_WAIT_TIMEOUT, 100);
	if (ret < 0) {
		#ifdef _PORT_DATA_DEBUG_
		Board_printf("wait sys_debug_printf_SEM time_out 1");
		#endif
	}
	
	buf_p->start=2;
	if(Sys_printf_p->sys_unsend_bytes_count+buf_p->length>=PRINTF_BUF_MSGS){/*20k*/
		sys_sem_give(&(Sys_printf_p->sys_debug_printf_SEM));
		return	-1;
	}
	else {
		if(Sys_printf_p->sys_send_buf_head==NULL)
			Sys_printf_p->sys_send_buf_head=buf_p;
		else{
			buf_last=Sys_printf_p->sys_send_buf_head;
			while(buf_last->next!=NULL)
				buf_last=buf_last->next;
			buf_last->next=buf_p;
		}
		Sys_printf_p->sys_unsend_bytes_count+=buf_p->length;
		sys_sem_give(&(Sys_printf_p->sys_debug_printf_SEM));
		return	0;
	}
}

static	u_char	board_get_alarm_level(int level)
{
		if(level==0) return 250;
		else if(level==1) return 110;
		else if(level==2) return 70;
		else if(level==3) return 90;
		else if(level==4) return 130;
		else if(level==5) return 210;
		else if(level==6) return 230;
		else if(level==7) return 250;
		else if(level==8) return 30;
		else if(level==9) return 10;
		else	return 50;
}
extern	void	my_printf(const char *format,...)					/*调试信息打印*/
{
	int	i,chars;
	char	buf[400];
	va_list _ap;
	struct	PRINT_CHAIN_BUF	*buf_p;
	u_char	print_level;
	
	buf[0]=2;

	va_start(_ap, format);
	chars = vsprintf(&buf[3],format, _ap);
	va_end(_ap);
	if(chars>=250){
		Board_printf("my_printf message too long.");
		return;
	}
	print_level=5;
	if((chars==1)&&(buf[3]==0x0a)){
		for(i=0;i<chars;i++) buf[2+i]=buf[3+i];
		chars+=3;/*dsdu[0] [1] '\0' */
		buf[chars-1]='\0';
	}
	else if(buf[3]!=0x0a){
		for(i=0;i<chars;i++) buf[2+i]=buf[3+i];
		chars+=3;
		buf[chars-1]='\0';
	}
	else if(( buf[3]==0x0a) && (buf[4]>0x39 || buf[4]<0x30 || buf[5]!=0x08) ){
		for(i=0;i<chars;i++) buf[chars-i+2+3]=buf[chars-i+3];
		buf[2]=0x0a;
		buf[3]=0x30+sys_board_addr;
		buf[4]='>';
		buf[5]='>';
		chars+=6;
		buf[chars-1]='\0';
	}
	else{
		print_level=buf[4]-0x30;
		buf[2]=0x0a;
		buf[3]=0x30+sys_board_addr;
		buf[4]='>';
		buf[5]='>';
		chars+=4;
		buf[chars-1]='\0';
	}
	if(print_level>Sys_printf_p->sys_print_level) 
		return;
	buf[1]=board_get_alarm_level(print_level);
	if(Sys_printf_p->sys_unsend_bytes_count+chars+2>=PRINTF_BUF_MSGS){/*judge total len first*/
		return;
	}
	buf_p=NET_createbuf(chars);
	if(buf_p!=NULL){
		memcpy(&(buf_p->data[buf_p->start]),buf,chars);
		buf_p->start+=chars;
		if(NET_sendbuf(buf_p)!=0){
			free(buf_p);
		}
	}
}

static	void board_manage_send_port_decs(struct BOARD_MANAGE_DATA *ndp,struct  SOFT_BUS_HEAD   *recvp)
{
	int i,j,k,error_no,head_length;
    struct  SOFT_BUS_HEAD   *send_p;
    struct  MDL_BOARD_MANAGE_RESP_DATA   *resp_p;
    struct  MDL_BOARD_MANAGE_REQ_DATA    *req_p;  
    char  send_buf[2048];				/*可别超长了1024*/
 	
 	j=0;
 	k=0;
 	send_p=(struct  SOFT_BUS_HEAD *)send_buf;
 	board_resp_softbus_head(send_p,recvp);
    req_p=(struct    MDL_BOARD_MANAGE_REQ_DATA *)((u_char *)recvp+sizeof(struct SOFT_BUS_HEAD));  
 	resp_p=(struct  MDL_BOARD_MANAGE_RESP_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
 	resp_p->interface_id=req_p->interface_id;
 	resp_p->result=HTONL(0);
 	head_length=sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_RESP_DATA)-1;

	send_buf[head_length+j]=0;
	j++;
 	for(i=0;i<SYS_COM_NUM;i++){
 		if((com_init_p[i].protocol_type!=0)||(com_init_p[i].addr_num!=0)){/*组了对上规约或对下规约*/
			send_buf[head_length+j]=sys_board_addr-1;							/*板卡号 从0开始*/
		 	j++;
		 	send_buf[head_length+j]=0;													/*串口*/
		 	j++;
 			send_buf[head_length+j]=com_init_p[i].com_no;				/*串口号*/
 			j++;
 			strcpy(&send_buf[head_length+j],(char *)com_init_p[i].protocol_name);
 			j=j+40;
 			k++;
 		}
 	}
 	if(j>=2048){
 		Board_printf("message length overflow1");
 		return ;
 	}

 	if(sys_config_data[sys_board_addr-1].con_num>SYS_CON_NUM){
 		Board_printf("too many linker port");
 		return;
 	}
 	for(i=0;i<sys_config_data[sys_board_addr-1].con_num;i++){
 		send_buf[head_length+j]=sys_board_addr-1;							/*板卡号 从0开始*/
	 	j++;
	 	send_buf[head_length+j]=1;													/*网络*/
	 	j++;
 		send_buf[head_length+j]=con_init_p[i].con_no;				/*连接号*/
 		j++;
 		strcpy(&send_buf[head_length+j],(char *)con_init_p[i].protocol_name);
 		j=j+40;
 		k++;
 	}
 	if(j>=2048){
 		Board_printf("message length overflow 2");
 		return ;
 	}
 	send_buf[head_length]=k;
 	resp_p->resp.port_data.length=HTONL(j);
 	send_p->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_RESP_DATA)-1+j;
 	SBA_send(send_p,&error_no);
}

/*******************************************************************************
* Description: 对时源配置     
* RETURNS: 
*/ 
static  void  create_timersource(struct SYS_STRSTREAM * strp)
{
	int tmp[10];
	int num;
	int i;
	if (sys_language_flag == 1) {
		do
		{
			sys_strseeknext(strp);
		} while ((sys_strfind(strp, &(strp->buf[strp->pos]), "[Clock Source]")) == CM_ERROR);
	}
	else {
		do
		{
			sys_strseeknext(strp);
		} while ((sys_strfind(strp, &(strp->buf[strp->pos]), "[对时配置]")) == CM_ERROR);
	}
	sys_checkLBrkt(strp);
	sys_strseeknext(strp);
	if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &num);
	else sscanf(&(strp->buf[strp->pos]), "数目=%d", &num);
	if (num <= 0 || num > 4)
		return;
	Board_data_p->board_time_ptr = (struct BOARD_TIME_SOURCES *)malloc(sizeof(struct BOARD_TIME_SOURCES) + sizeof(struct BOARD_TIME_SOURCE)*(num - 1));
	if (Board_data_p->board_time_ptr == NULL) {
		Board_printf("[create_timersource]:allocate memory failed!");
		return;
	}
	Board_data_p->board_time_ptr->num = num;
	for (i = 0; i < num; i++)
	{
		sys_strseeknext(strp);
		/*序号，板卡地址，串口（或网络标识，串口=1，网络=2），串口号（或连接号），对时优选级*/
		if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Source=%d,%d,%d,%d,%d", &tmp[4], &tmp[3], &tmp[2], &tmp[1], &tmp[0]);
		else sscanf(&(strp->buf[strp->pos]), "对时源=%d,%d,%d,%d,%d", &tmp[4], &tmp[3], &tmp[2], &tmp[1], &tmp[0]);
		Board_data_p->board_time_ptr->sources[i].app_id = sys_appid_segment + (tmp[3] + 1) * 256 + (tmp[2] - 1) * 64 + tmp[1] + 1;
		Board_data_p->board_time_ptr->sources[i].time_out = 600;                       /*超时时间*/
		Board_data_p->board_time_ptr->sources[i].time_remain = 600;                    /*剩余时间*/
		Board_data_p->board_time_ptr->sources[i].priority = tmp[0];                    /*对时源的优先级*//* 0-255  0优先级最高*/
		Board_data_p->board_time_ptr->sources[i].flag = CM_YES;                           /*有效标志*/
		Board_data_p->board_time_ptr->sources[i].active = CM_NO;                          /*活动标志*/
		Board_data_p->board_time_ptr->sources[i].diff_count = 0;
	}
	sys_checkRBrkt(strp);
}

/*******************************************************************************
* Description: 查找对时源
* RETURNS: 
*/ 
//static  struct BOARD_TIME_SOURCE* search_timesource(u_int app_id)
//{
//  int i;
//  for(i=0;i<Board_data_p->board_time_ptr->num;i++)
//  {
//    if(Board_data_p->board_time_ptr->sources[i].app_id==app_id)
//    {
//      return &(Board_data_p->board_time_ptr->sources[i]);
//    }
//  }
//  return NULL;
//}

/*******************************************************************************
* Description: 检查对时源
* RETURNS: 
*/ 
static  void  check_timesource(void)
{
	int i;
	if (Board_data_p->board_time_ptr == NULL)
		return;
	for (i = 0; i < Board_data_p->board_time_ptr->num; i++)
	{
		Board_data_p->board_time_ptr->sources[i].time_remain--;
		if (Board_data_p->board_time_ptr->sources[i].time_remain < 0)
		{
			Board_data_p->board_time_ptr->sources[i].time_remain = 0;
			Board_data_p->board_time_ptr->sources[i].active = CM_NO;
		}
	}
}

/*******************************************************************************
* Description: 激活对时源
* RETURNS: 
*/ 
static  void  active_timesource(u_int app_id, int period)
{
	int i;
	if (Board_data_p->board_time_ptr == NULL)
		return;
	for (i = 0; i < Board_data_p->board_time_ptr->num; i++)
	{
		if (Board_data_p->board_time_ptr->sources[i].app_id == app_id)
		{
			Board_data_p->board_time_ptr->sources[i].active = CM_YES;
			Board_data_p->board_time_ptr->sources[i].time_out = period;
			Board_data_p->board_time_ptr->sources[i].time_remain = Board_data_p->board_time_ptr->sources[i].time_out;
			return;
		}

	}
}

/*******************************************************************************
* Description: 查找对时源的有效性(优先级最高,有效,并且处于活动状态)
* RETURNS: 
*/ 
static  u_char  check_valid_timesource(u_int app_id)
{
	int i;
	u_char flag;
	u_char priority, priority_temp;

	flag = CM_NO;
	priority = 0;
	priority_temp = 255;
	if (Board_data_p->board_time_ptr == NULL)
		return CM_NO;
	for (i = 0; i < Board_data_p->board_time_ptr->num; i++)
	{
		if (priority_temp > Board_data_p->board_time_ptr->sources[i].priority)
		{
			if ((Board_data_p->board_time_ptr->sources[i].flag == CM_YES) && (Board_data_p->board_time_ptr->sources[i].active == CM_YES))
			{
				priority_temp = Board_data_p->board_time_ptr->sources[i].priority;
			}
		}

		if (Board_data_p->board_time_ptr->sources[i].app_id == app_id)
		{
			flag = CM_YES;
			if (Board_data_p->board_time_ptr->sources[i].flag == CM_NO)
			{
				return CM_NO;
			}
			priority = Board_data_p->board_time_ptr->sources[i].priority;
		}
		if (priority_temp < priority)
		{
			return CM_NO;
		}
	}
	return flag;
}

/*******************************************************************************
* Description: 设置当前时间
* RETURNS: 
*/
extern int board_proc_set_time2
(
/*in*/u_int   appid,                      /*时间源的appid*/
/*in*/struct SYS_TIME *t,
/*in*/int period
)
{
    struct SYS_TIME time;
  
  time.msecond=t->msecond;
  time.second=t->second;
  time.minute=t->minute;
  time.hour=t->hour;
  time.day=t->day;
  time.month=t->month;
  time.year=t->year;
	
  if(check_valid_timesource(appid)==CM_YES)
  {
    sys_set_time(&time);
  }
  active_timesource(appid,period);
  return 0;
}

/*******************************************************************************
* Description: 获取当前时间
* RETURNS: 
*/
extern int board_proc_get_time2
(
/*out*/struct SYS_TIME *t
)
{
  struct SYS_TIME time;
  
  sys_get_time(&time);
  t->msecond=time.msecond;
  t->second=time.second;
  t->minute=time.minute;
  t->hour=time.hour;
  t->day=time.day;
  t->month=time.month;
  t->year=time.year;
  return 0;
}   


/********************* 文件传输 start ***********************************/
static void ClearFileOPStatus(struct BOARD_MANAGE_DATA *ndp)/*清除文件操作的标志，恢复到初始状态 */
{

 	if(ndp->file.fp!=NULL){
 		fclose(ndp->file.fp);
 		ndp->file.fp=NULL;
 	}
    ndp->file.frm_no[0]=0;
    ndp->file.frm_no[1]=0;
    ndp->file.frsm=0;
    ndp->file.size=0;
    ndp->file.current_fpos=NULL;
    ndp->file.op_sta=CM_NO;
    ndp->FileLenForDebug=0;
}

static  void    deal_dsdu4(struct BOARD_MANAGE_DATA *ndp,u_char *mes,u_short length,u_int app_id,u_int return_id,u_int return_id_1)/*dsdu4*/
{
    char temp_buf[15],temp_name[100],temp_name1[100],name[100],dir_name[100],file_name[100];
    u_int i;
    char *strptr,*name_ptr;
  	u_int source_app_id;
  	u_char flag;

	ClearFileOPStatus(ndp);		/* 清文件状态*/
    if(length>=100){
    	Board_printf("the file name is too long");
    	return;
    }
    strcpy(temp_name,(char *)&mes[6]);
	for(i=0;i<strlen(temp_name);i++){
		if(temp_name[i]>=0x41 && temp_name[i]<=0x5a){
			name[i]=temp_name[i]+32;
		}
		else name[i]=temp_name[i];
	}
	name[strlen(temp_name)]='\0';

	strptr=strrchr(name,'/');
	if(strptr!=NULL) {											/* 含路径 */
		/******** 去掉rcs9798/c1:/other 去掉前8或9个字母***/
		for(i=0;i<7;i++){
			temp_name[i]=name[i];
		}
		temp_name[7]='\0';
		if(strcmp(temp_name,"rcs9798")==0){/* rcs9798//c2: rcs9798/c2:/other */
			name_ptr=temp_name1;
			for(i=0;i<strlen(temp_name1)-7;i++){
				if(temp_name1[7+i]!='/'){
					name_ptr=&temp_name1[7+i];
					break;
				}
			}
			strcpy(name,name_ptr);			/*去掉rcs9798/*/
		}
		for(i=0;i<6;i++){
			temp_name[i]=name[i];
		}
		temp_name[6]='\0';
		if(strcmp(temp_name,"<root>")==0){/* <root>/c2: <root>/c2:/other */
			name_ptr=temp_name1;
			for(i=0;i<strlen(temp_name1)-6;i++){
				if(temp_name1[6+i]!='/'){
					name_ptr=&temp_name1[6+i];
					break;
				}
			}
			strcpy(name,name_ptr);			/* 去掉<root>/ */
		}
		/***********/
	    strcpy(ndp->file_name,name);       	  					/* c1:/other/12_56789.dat */
	}
	else{														/*不含路径*/
	    //if((strcmp(name,"vxworks")==0)||(strcmp(name,"vxdll.dll")==0)){							/* vxworks */
	    if(strcmp(name,SYS_PROG_FILE_NAME)==0) {
	    	strcpy(ndp->file_name,Board_data_p->prog_path);					/* tffs%d:/bin/ */
	        strcat(ndp->file_name,name);       					/* tffs%d:/bin/vxworks */
		}
	    //else if(strcmp(name,"ipaddr.ini")==0){					/* ipaddr.ini */
	    else if(strcmp(name,SYS_IP_FILE_NAME)==0){					/* ipaddr.ini */
	    	strcpy(ndp->file_name,Board_data_p->set_path);					/* tffs%d:/set/ */
	        strcat(ndp->file_name,name);       					/* tffs%d:/set/ipaddr.ini */
		}
		//else if(strstr(name,".ini")!=NULL){						/* .ini 文件 */
	    else if(strstr(name,SYS_INI_FILE_NAME)!=NULL){
	    	strcpy(ndp->file_name,Board_data_p->ini_path);					/* tffs%d:/ccu/ */
	        strcat(ndp->file_name,name);       					/* tffs%d:/ccu/rcs9798.ini */
		}
		//else if(strstr(name,".cfg")!=NULL){						/* .cfg 文件 */
	    else if(strstr(name,SYS_CFG_FILE_NAME)!=NULL){
	    	strcpy(ndp->file_name,Board_data_p->ini_path);					/* tffs%d:/ccu/ */
	        strcat(ndp->file_name,name);       					/* tffs%d:/ccu/ccu_工程间隔.cfg.cfg */
		}
		else{													/*不含路径 则默认为c%d:/other/*/
			sprintf(ndp->file_name,"%s/",SYS_OTHER_PATH);
			strcat(ndp->file_name,name);
		}
	}
    if(mes[1]==0){/*DSDU4的命令类型：写文件 */
    	strcpy(name,ndp->file_name);							/* 对写tffs%d:的文件匹配 */
		strptr=strrchr(name,'/');
        strcpy(file_name,strptr+1);
        *(strptr+1)='\0';										/* tffs%d:/prog/ */
        strcpy(dir_name,name);									/* vxworks */
        Board_printf("dir_name :%s\tfile_name:%s",dir_name,file_name);

    	flag=CM_YES;
//    	sprintf(temp_dir,"%s",SYS_HOME_PATH);				/*tffs%d:/目录下不可以存文件*/
//    	if(strcmp(dir_name,temp_dir)==0){
//    		flag=CM_NO;
//    	}

//    	sprintf(temp_dir,"%s/",SYS_PROG_PATH);		/*tffs%d:/prog/下只可以存vxworks文件*/
//    	if(strcmp(dir_name,temp_dir)==0){
//    		if( strcmp(file_name,SYS_PROG_FILE_NAME)!=0 )
//    			flag=CM_NO;
//    	}
//    	sprintf(temp_dir,"%s/",SYS_CCU_PATH);		/*tffs%d:/ccu/下只可以存.ini .cfg文件*/
//    	if(strcmp(dir_name,temp_dir)==0){
//    		if( (strstr(file_name,SYS_INI_FILE_NAME)==NULL)&&(strstr(file_name,SYS_CFG_FILE_NAME)==NULL)&&(strstr(file_name,SYS_CID_FILE_NAME)==NULL)){
//    			flag=CM_NO;
//    		} 
//    	}
//    	sprintf(temp_dir,"%s/",SYS_SET_PATH);		/*tffs%d/set/下只可以存ipaddr.ini文件*/
//    	if(strcmp(dir_name,temp_dir)==0){
//    		if(strcmp(file_name,SYS_IP_FILE_NAME)!=0){
//    			flag=CM_NO;
//    		}
//    	}		
		if(flag==CM_YES){
	        if(ndp->file.fp!=NULL){
	        	fclose(ndp->file.fp);
	        	ndp->file.fp=NULL;
	        }	        
	        ndp->file.fp=fopen(ndp->file_name,"wb");
	        if(ndp->file.fp==NULL){
	             Board_printf("open '%s' fail ",ndp->file_name);
	        }
	        else{
	             ndp->file.size=mes[2]+(((u_int)mes[3])<<8)+(((u_int)mes[4])<<16)+(((u_int)mes[5])<<24);
	             ndp->file.op_sta=WRITING; 
	             ndp->file.frm_no[0]=0;
	             ndp->file.frm_no[1]=0;
	             ndp->file.frsm=(int)(ndp->file.fp);	/*文件状态积*/
	        }
    	}
    	else{
             Board_printf("unexpect write file '%s' ",ndp->file_name);    	
    	}
    }
    else if(mes[1]==1){/*DSDU4的命令类型：读文件 */
        ndp->file.size=sys_get_fileLen(ndp->file_name);
        if(ndp->file.fp!=NULL){
        	fclose(ndp->file.fp);
        	ndp->file.fp=NULL;
        }
        ndp->file.fp=fopen(ndp->file_name,"r");
        if(ndp->file.fp==NULL){
             Board_printf("read file '%s' fail ",ndp->file_name);
        }
        else {
             ndp->file.op_sta=READING_READY;/*接下来准备接收组态下行的读就绪命令，然后再进入READING状态 */
             ndp->file.frm_no[0]=0;
             ndp->file.frm_no[1]=0;
             ndp->file.frsm=(int)(ndp->file.fp);
        }
    }
    temp_buf[0]=MY_FOPEN;                   /*dsdu_type=4*/
    if(ndp->file.op_sta>0) {
        temp_buf[1]=1;  					/*文件打开成功*/
        ndp->file.file_timeout_count=0;
    }
    else    temp_buf[1]=0;                  /*文件打开失败*/
    temp_buf[2]=(u_char)(ndp->file.size);
    temp_buf[3]=(u_char)((ndp->file.size)>>8);
    temp_buf[4]=(u_char)((ndp->file.size)>>16);
    temp_buf[5]=(u_char)((ndp->file.size)>>24);
    temp_buf[6]=(u_char)(ndp->file.frsm);
    temp_buf[7]=(u_char)((ndp->file.frsm)>>8);
    temp_buf[8]=(u_char)((ndp->file.frsm)>>16);
    temp_buf[9]=(u_char)((ndp->file.frsm)>>24);

	source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
	mdl_console_itf_send_file_data(source_app_id,1,app_id,2,return_id,return_id_1,(u_char *)temp_buf,10);
}

static void SendFileDataToConsole(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,u_int return_id_1)
{
    u_int i;
    u_char * temp_buf;
	u_int source_app_id;

    if(ndp->file.op_sta==READING){
        temp_buf=(u_char*)malloc(FDATABLOCKLENGTH+10);
        if(temp_buf==NULL)	{
        	Board_printf("SendFileDataToConsole malloc err");
        	return;
        }
        fgetpos((FILE*)(ndp->file.frsm),(ndp->file.current_fpos));/*保存发送前的指针，如果此帧收不到确认，则用此指针恢复文件读的位置 */
        temp_buf[5]=1;
        for(i=0;i<FDATABLOCKLENGTH;i++){
            temp_buf[8+i]=(u_char)fgetc((FILE*)(ndp->file.frsm));
            if(feof((FILE*)(ndp->file.frsm))){/*到达文件尾部 */
                temp_buf[5]=0;
                break;
            }
        }
        temp_buf[0]=6;
        temp_buf[1]=(u_char)((ndp->file.frsm));
        temp_buf[2]=(u_char)((ndp->file.frsm)>>8);
        temp_buf[3]=(u_char)((ndp->file.frsm)>>16);
        temp_buf[4]=(u_char)((ndp->file.frsm)>>24);
        temp_buf[6]=ndp->file.frm_no[0];
        temp_buf[7]=ndp->file.frm_no[1];

		source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
		mdl_console_itf_send_file_data(source_app_id,1,app_id,2,return_id,return_id_1,temp_buf,8+i);
        ndp->FileLenForDebug=ndp->FileLenForDebug+i;
        if(temp_buf!=NULL){
        	free(temp_buf);
        }
        ndp->file.op_sta=READING_BUSY;
    }
}

static void deal_dsdu5(struct BOARD_MANAGE_DATA *ndp,u_char *buf,u_int length,u_int app_id,u_int return_id,u_int return_id_1)/*dsdu5*/
{
    int frsm;
    //u_char *answer_debug;
  
    frsm=buf[1]+(((int)buf[2])<<8)+(((int)buf[3])<<16)+(((int)buf[4])<<24);
    if(ndp->file.frsm!=frsm){
        Board_printf("read file err ");
        return;
    }
    if(buf[5]==1){/*准备就绪*/
        ndp->file.file_timeout_count=0;
        if(ndp->file.op_sta==READING_READY){
            ndp->file.op_sta=READING;
            SendFileDataToConsole(ndp,app_id,return_id,return_id_1);     /* 上装文件*/
        }
    }
    return;
}

static void deal_dsdu6(struct BOARD_MANAGE_DATA *ndp,u_char *buf,u_int length,u_int app_id,u_int return_id,u_int return_id_1)/*组态写给装置文件(下装)dsdu6*/
{
    int frsm;
    //u_int filelen1,filelen2,answerlen;
    //u_char result;
    u_char* temp_buf;
    u_int buf_len=10;   
	u_int source_app_id;

    if(ndp->file.op_sta==CM_NO) return;
    if(ndp->file.op_sta==WRITING){												/*文件写操作 说明下来的此dsdu6为文件传帧*/
	    frsm=buf[1]+(((int)buf[2])<<8)+(((int)buf[3])<<16)+(((int)buf[4])<<24);
	    if(ndp->file.frsm!=frsm){												/*检查文件状态积*/
	        Board_printf("download file err: frame No. ");
	        return;
	    }
	    temp_buf=(u_char *)malloc(buf_len);
	    if(temp_buf==NULL){
	    	Board_printf("deal_dsdu6 malloc err");
	    	return;
	    }
	    if((ndp->file.frm_no[0]==buf[6])&&(ndp->file.frm_no[1]==buf[7])){		/*检查数据段号 */
			fgetpos((FILE*)frsm,(ndp->file.current_fpos));						/*把当前文件指针位置存一下*/
			if(fwrite(&buf[8],1,(length-8),ndp->file.fp)==(length-8)){
				temp_buf[5]=1;
				ndp->file.frm_no[0]++;											/*数据段号加1*/
				if(ndp->file.frm_no[0]==0){
				    ndp->file.frm_no[1]++;
				}
				ndp->FileLenForDebug=ndp->FileLenForDebug+(length-8);
				ndp->file.file_timeout_count=0;
			}
			else{
		        fsetpos((FILE*)frsm,(ndp->file.current_fpos));	/*如果接收失败，则保持写入本帧数据前的指针，等待组态重传 */
		        temp_buf[5]=0;
		        Board_printf("download file err, frame data block %d err !",(buf[6]+(((u_short)buf[7])<<8)));
			}
		}
	    else{
	        temp_buf[5]=0;											/*如果接受到的数据段号和本机记录的数据段号不一致，则回传输失败 */
	        Board_printf("download file err: CMU No.%d debug No.%d",(ndp->file.frm_no[0]+(((u_short)ndp->file.frm_no[1])<<8)),(buf[6]+(((u_short)buf[7])<<8)));        
	    }
        temp_buf[0]=6;
        temp_buf[1]=(char)frsm;
        temp_buf[2]=(char)(frsm>>8);
        temp_buf[3]=(char)(frsm>>16);
        temp_buf[4]=(char)(frsm>>24);
        temp_buf[6]=buf[6];
        temp_buf[7]=buf[7];
		source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
		mdl_console_itf_send_file_data(source_app_id,1,app_id,2,return_id,return_id_1,temp_buf,8);
        if((buf[5]==0)&&(temp_buf[5]==1)){							/*没有后续，并且最后一帧数据接受正确 */
           	ndp->file.op_sta=WRT_READY_CLOSE;
        }
        if(temp_buf!=NULL){
        	free(temp_buf);
        }
    }
    else if(ndp->file.op_sta==READING_BUSY){						/*已经将文件数据发出，处理组态工具的确认 */
        frsm=buf[1]+(((int)buf[2])<<8)+(((int)buf[3])<<16)+(((int)buf[4])<<24);
        if(ndp->file.frsm!=frsm){
            Board_printf("read file err "); /*是否需要关闭文件重新再传  hu*/
            return;
        }
        if((ndp->file.frm_no[0]==buf[6])&&(ndp->file.frm_no[1]==buf[7])){
            if(buf[5]==1){
                if(feof((FILE*)(ndp->file.frsm))){			/*已经收到读文件的最后一帧确认回答 */
                    ndp->file.op_sta=RAD_READY_CLOSE;
                    return;
                }
                ndp->file.frm_no[0]++;
                if(ndp->file.frm_no[0]==0)  ndp->file.frm_no[1]++;
                ndp->file.file_timeout_count=0;
            }
            else{                               			/*上一帧没发成功，文件指针移还原到上帧*/
                fsetpos((FILE*)frsm,(ndp->file.current_fpos));
            }
            ndp->file.op_sta=READING;           			/*READING_BUSY=>READING*/
        }
        else{
            Board_printf("read file err! CMU No.%d debug No.%d",(ndp->file.frm_no[0]+(((u_short)ndp->file.frm_no[1])<<8)),(buf[6]+(((u_short)buf[7])<<8)));
        }
		SendFileDataToConsole(ndp,app_id,return_id,return_id_1);    /* 上装文件*/
    }
}

static void AnswerACKNAK(struct BOARD_MANAGE_DATA *ndp,u_char fig,u_int app_id,u_int return_id,u_int return_id_1)/*发送ACK、NACK回答 */
{
    u_char temp_buf[2];
	u_int source_app_id;

    temp_buf[0]=11;
    temp_buf[1]=fig;
	source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
	mdl_console_itf_send_file_data(source_app_id,1,app_id,2,return_id,return_id_1,temp_buf,2);
}

static void deal_dsdu7(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_int return_id,u_int return_id_1)/*回答“文件关闭”命令 */
{
	//char	name_temp_1[100],name_temp[100];
	//FILE	*fp;

    if(ndp->file.op_sta==WRT_READY_CLOSE){
        ClearFileOPStatus(ndp);
    	ndp->file.file_timeout_count=0;
        AnswerACKNAK(ndp,ACK,app_id,return_id,return_id_1);
    }
    else if(ndp->file.op_sta==RAD_READY_CLOSE){
        ClearFileOPStatus(ndp);
        ndp->file.file_timeout_count=0;
        AnswerACKNAK(ndp,ACK,app_id,return_id,return_id_1);
    }
    else{
		AnswerACKNAK(ndp,ACK,app_id,return_id,return_id_1);
    }
}

/********************* 文件传输 end ***********************************/
static void deal_dsdu28(struct BOARD_MANAGE_DATA *ndp,u_int app_id,u_char *mes,int length,u_int return_id,u_int return_id_1)
{
	char	answer_buf[100];
	int len;
	struct  SYS_TIME t;
	//u_char boardcard_addr;
  	u_short temp;
	u_int source_app_id;
  
	len=0;
	answer_buf[len++]=28;
	sys_get_time(&t);
	temp=t.msecond+t.second*1000;
	answer_buf[len++]=LSB(temp);
	answer_buf[len++]=MSB(temp);
	answer_buf[len++]=t.minute;
	answer_buf[len++]=t.hour;
	answer_buf[len++]=t.day;
	answer_buf[len++]=t.month;
	answer_buf[len++]=LSB(t.year-1900);
	source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;
	mdl_console_itf_send_file_data(source_app_id,1,app_id,2,return_id,return_id_1,(u_char *)answer_buf,len);
}


static void Board_printf(const char *format,...)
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
    
    my_printf("[board]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        log_info("[board]: %s", str);
    #endif
    
    return;
}

