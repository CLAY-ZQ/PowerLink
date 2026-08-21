/****************************************************************
 * FileName :mdl_console.c
 * Description:组态组件
 ****************************************************************/
#ifndef _WIN32
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <netinet/tcp.h>
#endif
#include "os_func.h"
#include "sys_dir.h"
#include "sys_extern.h"
#include "sys_func.h"
#include "sys_asdu.h"
#include "softbus.h"
#include "rdb_itf.h"
#include "board_manage_itf.h"

#include "console_itf.h"
#include "dsdu.h"
#include "fbufcircle.h"

#define  _MY_DEBUG_
#define  PORT_NO_DEBUG          7501
#define  PORT_NO_CCU            7500
#define  BROADCAST_IP           0xffffffff
#define  CONSOLE_MAX_MSG_LEN    11000   	/*>10240*,10k*/
#define  TCP_SEND_ERR_NUM       5       	/*TCP连接失败的次数 */
#define  WATCH_OPEN   			0           /*打开报文监视，给组态工具通信的DSDU匹配用 */
#define  WATCH_CLOSE  			1           /*关闭报文监视，给组态工具通信的DSDU匹配用 */
#define  READY        			1           /*监视方向的DSDU5中的命令结果，表明被读文件是否准备就绪 */
#define  UNREADY     			0
#define  MAX_DATE_STRING        21
#define  FDATABLOCKLENGTH       1024       /*读文件操作时，向组态工具发送的每帧中文件数据块的长度字节数*/
#define  NET_MAX_SEND_MSGS      200         /*ndp->send_id管道中的最大消息数*/
#define  NET_PACKET_LEN         28
#define  WATCH_DEV_USER_ID      0xbabababa  /*注册所有装置的变位遥信的user_id*/
#define  CON_NUM                4
#define  SYS_TICKS              60  
#define  ASDU_DATA              0x80		/*用于在报文中APCI的保留字段中区别ASDU和DSDU数据 */
#define  DSDU_DATA              0x81
#define  CONS0LE_NET_CON_NUM	5
#define  CONSOLE_PIPE_NUM		2000/*from 50->500*/
#define  ESPACIAL_PIPE_NUM		5
#define  MAX_DEV_NUM			500
#define  CONSOLE_TCP_TIMEOUT_PERIOD     	10  /*seconds*/
#define	 FILE_READ_STATE		1
#define	 FILE_WRITE_STATE		2
//static  SEM_ID          console_watch_list_SEM;

#define PERIOD_CHECK_SET    1
#define PERIOD_CALLDEV_SET  1
#define PERIOD_CALLLIST_SET 8
#define TCP_HEARTBEAT_SET   10
#define TCP_TIMEOUT_SET     CONSOLE_TCP_TIMEOUT_PERIOD

enum    head_tag{TIMER_MSG,ESPACIAL_MSG_ID};
enum	back_tag
{
    PERIOD_CHECK,
    PERIOD_CALL_DEV,
    TCP_HEARTBEAT_ID,
    CONSOLE_TCP_TIMEOUT_ID,
    PERIOD_CALL_LIST
};
enum	anser_result{ACK,NAK};
enum	file_op_sta
{
    READING_READY=1,
    READING,
    READING_BUSY,
    WRITING,
    RAD_READY_CLOSE,
    WRT_READY_CLOSE
};
/*
     READING_BUSY               正在读，即已经取出数据发送，但未收到组态的确认
     READY_CLOSE                已经接收到最后一帧数据或者发出最后一帧数据，等待组态工具的关闭文件命令
*/
enum     MES_TYPE
{
    MY_WATCH_DATA=1,
    MY_RESET,
    MY_STRCMD,
    MY_FOPEN,
    MY_READY,
    MY_FDATA,
    MY_FCLOSE,
    MY_DIR ,
    MY_RENAME,
    MY_DELETE,
    MY_ACK,
    MY_WATCH_INDEX,
    MY_INDEXSET,
    MY_PASS=14,
    MY_WATCH_PROTOCOL=16,
    MY_PORT_INF,
    MY_QUERY_RMCMD_RECORD,
    MY_QUERY_EVENT,
    MY_MANUAL_SET,
    MY_CLEAR_MANUAL_SET,
    MY_CLEAR_ALL_MANUAL_SET,
    MY_CLEAR_DEV_MANUAL_SET,
    MY_CLEAR_LIST_MANUAL_SET=24,/*清引用表人工置数*/
    MY_CALL_ALL_DEV_STATE=25,
    MY_CALL_ALL_LINK_STATE=26,
    MY_QUERY_WAVE_REPORT=27,
    MY_READ_TIME=28,
    MY_DEVICE_INFO=29,
    MY_PORT_DECS=30,
    MY_READ_LOG=31
};

struct  NEW_NET_PACKET
{
    u_char   first_flag[2];
    u_char   length[4];
    u_char   second_flag[2];
    u_char   source_factory_addr[2];
    u_char   source_dev_addr[2];
    u_char   destination_factory_addr[2];
    u_char   destination_dev_addr[2];
    u_char   data_number[2];
    u_char   device_type[2];
    u_char   device_state[2];
    u_char   first_route_addr[2];
    u_char   last_route_addr[2];
    u_char   reservel[2];/*板卡地址+数据类型*/
};

struct  SAVE_DATA
{
    u_char     data[CONSOLE_MAX_MSG_LEN];       /*存文件的缓冲区 10k*/
    u_char     syn_head_rece_flag;
    u_short    recv_count;
    u_short    recv_bytes;
};
struct  MON_FILE
{
    FILE    *fp;
    u_char   frm_no[2];
    int frsm;               /*文件的ID，就是文件指针 */
    int size;
    //fpos_t* current_fpos;   /*存放当前操作的文件位置指针  */
    fpos_t current_fpos;   /*存放当前操作的文件位置指针  */
    u_char op_sta;          /*文件操作状态标识，CM_NO:没有文件操作，READING_READY:文件已经打开，等待接收组态工具的读就绪命令，READING:正在被组态工具读文件，WRITING:正在被组态工具写文件 */
    u_char file_timeout_count;
};
struct  MUL_BOARDCARD_STRUCT
{
    struct    MUL_BOARDCARD_STRUCT * next;
    u_int     app_id;
    u_int     task_id;
    u_char    boardcard_addr;
};
struct	WATCH_DEV_STATE
{
    struct WATCH_DEV_STATE *prev;
    struct WATCH_DEV_STATE *next;
    u_int  ip;
    u_int  port;	
    u_char  on_watch_flag;
};
struct WATCH_DB_DEV
{
    struct WATCH_DB_DEV *prev;
    struct WATCH_DB_DEV *next;
    u_short dev_addr;
    u_int  ip;
    u_int  port;
    u_char  on_watch_flag;
    u_char	group[256];
    u_char	group_type[256];
    u_char  group_num;
	u_char		sixY_group[6];				/*记住6遥的组号 按数据库的顺序YC,YX,YM,YK,YT,YP*/
};

struct WATCH_INDEX_LIST_DATA
{
    struct WATCH_INDEX_LIST_DATA    *prev;
    struct WATCH_INDEX_LIST_DATA    *next;
    int    return_id;
    int    return_id_1;
    u_char boardcard_addr;
    u_char port_type;
    u_char port_no;
    u_char list_no;
    u_short start_no;
    u_short point_num;
    u_int  ip;
    u_int  port;
    u_char on_watch_flag;
};

struct		WATCH_PORT_MSG_DATA
{
    struct 	WATCH_PORT_MSG_DATA    *prev;
    struct 	WATCH_PORT_MSG_DATA    *next;
    u_char 	boardcard_addr;
    u_char port_type;
    u_char port_no;
    u_short dev_addr;
    u_int  	ip;
    u_int  	port;
    u_char 	on_watch_flag;
};
struct		WATCH_PROTOCOL_MSG_DATA
{
    struct 	WATCH_PROTOCOL_MSG_DATA    *prev;
    struct 	WATCH_PROTOCOL_MSG_DATA    *next;
    u_char 	boardcard_addr;
    u_char 	port_type;
    u_char 	port_no;
    u_int  	ip;
    u_int  	port;
    u_char 	on_watch_flag;
};

struct   NET_DATA 
{
	struct      NET_DATA * prev;
	struct      NET_DATA * next;
	u_int		port;
	u_int       f_ip;
	u_char      state;						/*本socket状态*/
	int         socket_id;
	u_char      socket_valid_flag;
	int         timeout;  
	u_short     factory_addr;
	u_short     dev_addr;
  	u_short     tcp_send_dataNumber;
  	u_char      tcp_send_dataNumber_flag;
	u_short     data_number;
	u_char      dataNumber_flag;
	u_char      dev_addr_flag;
	int     	tcp_send_err;
	struct      SAVE_DATA   net_data;
	u_char    	console_net_sta;          /*网络连接与否状态*/
	u_char    	console_pass_ok;          /*口令验证正确与否状态:CM_YES则可进行文件传输等操作*/
	u_int     	console_pass;
	u_int     	pass_time_count;          /*口令验证次数*/
	struct    	MON_FILE  file;
	int   		FileLenForDebug;
	char    	file_name[100];			/*用于存放真正的文件名*/
	char    	file_name_old[100];		/*临时文件名，用于写文件时文件备份用*/
	int			time_out;
    u_char		file_RW_state;
};

typedef struct
{
	int iSocketId;
	int iIP;
	int iPort;
}SocketCCInfo;
struct  MDL_CONSOLE_DATA
{
	u_int		app_id;
	u_int       group_id;
	u_int       task_id;
	u_int       file_task_id;
	u_char      boardcard_addr;
	u_short     sys_dev_addr;
	u_char		register_board_num;
	
	struct      NET_DATA  * socket_first;
	u_char      socket_num; 
	u_char      socket_flag_num; 
  	int			data_pipe_num;
	FBufCircle	pipe_cc;      			/*本组注册到软总线的管道，用于其他组件传递数据*/
	FBufCircle  espacial_cc;
	FBufCircle	socket_cc;  			/*accept中建立连接后把socket_id和ip写入此管道*/
	FBufCircle	file_cc;
	u_int		send_count;           	/*用于记录上一帧给组态工具传输的文件数据的字节数，便于在组态下行“接收失败”时候重传 */
	u_int		con_no;
	struct    	MUL_BOARDCARD_STRUCT	*mul_boardcard_head;        /*维护各板卡的管理组件向本组件注册*/
	struct    	WATCH_DB_DEV			*watch_db_dev_head;         /*维护装置在不在监视状态*/
	struct    	WATCH_INDEX_LIST_DATA	*watch_index_list_head; 	/*维护监视引用表的结构，主要登记user_id便于数据库回发时区别*/
	struct		WATCH_PORT_MSG_DATA		*watch_port_msg_head;
	struct		WATCH_PROTOCOL_MSG_DATA	*watch_protocol_msg_head;
	struct		WATCH_DEV_STATE			*watch_dev_state_head;
	u_short     register_dev_addr[MAX_DEV_NUM];
	u_short		register_dev_num;		/*实时库临视过的装置*/
	
	sem_t       console_watch_list_SEM;
	
	int         timerId;
	int         period_check_count;
	int         period_callDev_count;
	int         period_callList_count;
	int         tcp_heartBeat_count;
	int         tcp_timeOut_count;
	
	char    prog_path[40];
	char    ini_path[40];
	char    set_path[40];
	int		str_cmd_current_board;
};

static  int 	NET_tcp_recv(struct MDL_CONSOLE_DATA *ndp,struct  NET_DATA  *socket_p,u_char *buf,int len,u_int ip,u_int port);
static  void    console_check_dataNumber(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int len, struct NET_DATA  *socket_p);
static  void 	console_clear_dataNumber(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port);
static  void    send_to_console(struct MDL_CONSOLE_DATA *ndp,u_char datatype,u_short addr,u_char * mes,int length,u_int ip,u_int port);
static  void    console_deal_ASDU_msg(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length, struct NET_DATA *socket_p);
static  void    console_deal_DSDU_msg(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length, struct NET_DATA *socket_p);
static  void 	console_send_tcp(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int length, struct NET_DATA  *socket_p);
static 	void 	console_send_heartbeat(struct MDL_CONSOLE_DATA *ndp);
static  void    deal_console_recv_msg_task(struct MDL_CONSOLE_DATA *ndp);
//static  void    deal_console_especial_msg_task(struct MDL_CONSOLE_DATA *ndp);
static  void    console_accept_task(struct  MDL_CONSOLE_DATA *ndp);
static  void    console_accept_7001_task(struct  MDL_CONSOLE_DATA *ndp);
//static 	void  	deal_console_file_msg_task(struct MDL_CONSOLE_DATA *ndp);
static  void    SendDebugInfToConsole(struct MDL_CONSOLE_DATA *ndp,u_char alarmlevel,u_char * buf,int len,u_int ip,u_int port);/*将调试数据发送到组态工具 */
static  void    AnswerACKNAK(struct MDL_CONSOLE_DATA *ndp,u_char fig,u_int ip,u_int port);										/*发送ACK、NACK回答,fig=ACK/NAK, */
static  void    ClearFileOPStatus(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port);											/*清楚文件操作的标志，恢复到初始状态 */
static  void    SendFileDataToConsole(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port);										/*负责组态工具要求上装文件时候发送文件数据 */
static  void    Csl_DeleteFile(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port);							/*删除文件 */
static  void    RenameFile(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port);							/*文件更名 */
static  void    CloseConsoleConnection(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port);										/*关闭和组态工具的连接，并初始化相关参数 */
static  void    SendPassword(struct MDL_CONSOLE_DATA *ndp, struct NET_DATA *socket_p);													/*组态工具建立TCP连接后RCS9798主动发送口令*/
static  void    CheckPassword(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int ip,u_int port);									/*验证组态工具发来的的口令*/

/************ log list start *****************************/
static void     register_mdl_boardcard_inf(struct MDL_CONSOLE_DATA *ndp,u_int source_app_id,u_int source_task_id,u_char boardcard_addr);    /*各板卡管理组件向本组态注册后用此函数登记*/
static struct   MUL_BOARDCARD_STRUCT  * search_mdl_boardcard_with_app_id(struct MDL_CONSOLE_DATA *ndp,u_int source_app_id);                 /*用于管理组件上传dsdu1用app_id找对就的板卡地址上发*/
static struct   MUL_BOARDCARD_STRUCT  * search_mdl_boardcard_with_boardcard_addr(struct MDL_CONSOLE_DATA *ndp,u_short boardcard_addr);      /*用于下发dsdu1时找对应组件的app_id*/
static void     log_watch_index_list(struct MDL_CONSOLE_DATA *ndp,int fig,u_int return_id,u_int return_id_1,u_short boardcard_addr,u_char port_type,u_char port_no,
				u_char list_no,u_short start_no,u_short point_num,u_int ip,u_int port);
static struct   WATCH_INDEX_LIST_DATA *search_watch_index_list_with_user_id(struct MDL_CONSOLE_DATA *ndp,u_int return_id,u_int return_id_1);
static void     log_watch_db_dev_inf(struct MDL_CONSOLE_DATA *ndp,int fig,u_short addr,u_int ip,u_int port);                    /*登记组态按装置监视实时库*/
static void 	log_watch_protocol_msg(struct MDL_CONSOLE_DATA *ndp,int fig,u_char board_addr,u_char port_type,u_char port_no,u_int ip,u_int port);     /* dsdu16规约信息打印 */
static void 	log_watch_port_msg(struct MDL_CONSOLE_DATA *ndp,int fig,u_char board_addr,u_char port_type,u_char port_no,u_short dev_addr,u_int ip,u_int port);     /* 登记dsdu1报文监视 */
//static struct   WATCH_DB_DEV    *search_watch_dev_with_addr(struct MDL_CONSOLE_DATA *ndp,u_short addr,u_int ip,u_int port);     /*在组态监视数据库的装置索引中检索当前地址是否在其中 */
/************ log list end *****************************/

static void		SendPortInfToConsole(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port);/*调用每个板卡同步接口*/
static  void    deal_dsdu3(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static  void    deal_dsdu4(struct MDL_CONSOLE_DATA *ndp,u_char *mes,u_short length,u_int ip,u_int port);
static  void    deal_dsdu5(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port);
static  void    deal_dsdu6(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port);
static  void    deal_dsdu7(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port);											/*回答"文件关闭"命令 */
static  void    deal_dsdu8(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu12(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
//static void 	deal_dsdu18(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
//static void 	deal_dsdu19(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu20(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu21(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu22(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu23(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu24(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu25(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void 	deal_dsdu26(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
//static void 	deal_dsdu27(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void   deal_dsdu28(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void   deal_dsdu29(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static void   deal_dsdu30(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
//static void   deal_dsdu31(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port);
static  struct  NET_DATA  *NET_search_socket(struct MDL_CONSOLE_DATA *ndp,u_int f_ip,u_int port);
static  struct  NET_DATA  *NET_search_socket_by_port(struct MDL_CONSOLE_DATA *ndp,u_int port);
static  struct  NET_DATA  *NET_insert_socket(struct MDL_CONSOLE_DATA *ndp,int socket_id,u_int f_ip,u_int port,u_int timeout);
static  void  	console_tcp_timeout_check(struct MDL_CONSOLE_DATA *ndp);
//extern	int sys_insert_task( void *task,int stack_size,int task_priority,void * task_data,enum task_type type,struct SYS_TIME *t,u_char auto_type,int id,u_char msg_type,int pipe_num,int head_id,int back_id);

extern	int	sys_strseeknext(struct SYS_STRSTREAM *strp);
extern	void	sys_strclose(struct SYS_STRSTREAM * strp);

static void Console_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern  int mdl_console_init()
{
        //u_int i,j;
        //struct  SYS_TIME t;
        int     errorno,ret;
        struct  MDL_CONSOLE_DATA    *ndp;   
       
        ndp=(struct MDL_CONSOLE_DATA *)malloc(sizeof(struct MDL_CONSOLE_DATA));
        if(ndp==NULL){
        	Init_printf("malloc MDL_CONSOLE_DATA error");
        	sys_exitpro();
        	return -1;
        }
        ndp->app_id=MDL_CONSOLE_APPID;
        ndp->group_id=4;
        ndp->task_id=1;
        ndp->file_task_id=2;
  		ndp->data_pipe_num=CONSOLE_PIPE_NUM;
        if((ret=SB_register(ndp->app_id,ndp->group_id,&errorno))<0)
        {
            Init_printf("config console moudle regist err:%d ",errorno);
            sys_exitpro();
            return -1;
        }
		
        ret=sys_sem_create(&(ndp->console_watch_list_SEM), 1);
        if (-1 == ret)
        {
            Init_printf("config console moudle init semId failed. ");
            sys_exitpro();
            return -1;
        }
        
        ndp->watch_db_dev_head=NULL;
        ndp->mul_boardcard_head=NULL;
        ndp->watch_index_list_head=NULL;
		ndp->watch_port_msg_head=NULL;
		ndp->watch_protocol_msg_head=NULL;
		ndp->watch_dev_state_head=NULL;
		ndp->socket_first=NULL;
		ndp->socket_num=0; 
		ndp->socket_flag_num=0; 
		ndp->boardcard_addr=sys_board_addr;
		ndp->register_board_num=0;
	    ndp->con_no=10;
	    ndp->register_dev_num=0;
	    ndp->str_cmd_current_board=1;
        
		sprintf(ndp->prog_path, "%s/", SYS_PROG_PATH);
		sprintf(ndp->ini_path, "%s/", SYS_CCU_PATH);
		sprintf(ndp->set_path, "%s/", SYS_SET_PATH);
	    
		FBInitCircle(&ndp->pipe_cc, ndp->data_pipe_num);
		FBInitCircle(&ndp->socket_cc, 8);
		FBInitCircle(&ndp->espacial_cc, 8);
		FBInitCircle(&ndp->file_cc, 4);
 
        //SB_recv_register(ndp->app_id,ndp->task_id,SYS_PIPE_TYPE,(int)ndp->pipe_id,ndp->data_pipe_num-3,CONSOLE_MAX_SOFTBUS_MSG_LENGTH,&errorno);
        ret=SB_recv_register(ndp->app_id,ndp->task_id,SYS_PIPE_TYPE,&ndp->pipe_cc,"console_pipe",&errorno);
  		if (ret < 0) {
	        Init_printf("register SB_RECV pipe_id failed. ");
	        sys_exitpro();
            return -1;
	    } 
  		//SB_recv_register(ndp->app_id,ndp->file_task_id,SYS_PIPE_TYPE,(int)ndp->file_pipe_id,2,CONSOLE_MAX_FILE_MSG_LENGTH,&errorno);
        ret=SB_recv_register(ndp->app_id,ndp->file_task_id,SYS_PIPE_TYPE,&ndp->file_cc,"console_file_pipe",&errorno);
        if (ret < 0) {
	        Init_printf("register SB_RECV file_pipe_id failed. ");
	        sys_exitpro();
            return -1;
	    }
	    
        ndp->period_check_count=0;
        ndp->period_callDev_count=0;
        ndp->period_callList_count=0;
        ndp->tcp_heartBeat_count=0;
        ndp->tcp_timeOut_count=0;
        
        //create thread
        ret=sys_thread_creat((void *)&console_accept_task, ndp, 30000, PTHREAD_PRIORITY);
        if (ret < 0) {
            Init_printf("config console moudle init accept_task failed. ");
            sys_exitpro();
            return -1;
        }
        ret=sys_thread_creat((void *)&console_accept_7001_task, ndp, 30000, PTHREAD_PRIORITY);
        if (ret < 0) {
            Init_printf("config console moudle init 7001_task failed. ");
            sys_exitpro();
            return -1;
        }
        ret=sys_thread_creat((void *)&deal_console_recv_msg_task, ndp, 30000, PTHREAD_PRIORITY);
        if (ret < 0) {
            Init_printf("config console moudle init recv_msg_task failed. ");
            sys_exitpro();
            return -1;
        }
        //ret=sys_thread_creat((void *)&deal_console_especial_msg_task, ndp, 30000, PTHREAD_PRIORITY);
        //if (ret < 0) {
        //    Init_printf("config console moudle init especial_msg_task failed. ");
        //    sys_exitpro();
        //    return -1;
        //}
       return 0;
}

extern void console_regist_list()
{
		u_int       user_id;
        struct  SB_HEAD sb_head;    

/*       if(sys_board_addr!=1) return ;*/
        sb_head.source_app_id=MDL_CONSOLE_APPID;/* console */
        sb_head.source_task_id=1;
        sb_head.destination_app_id=RDB_APP_ID;/* rdb */
        sb_head.destination_task_id=1;
        user_id=WATCH_DEV_USER_ID;
        
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YX,COS_TYPE|ASK_TYPE,0,0,NULL);
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YXYK,COS_TYPE|ASK_TYPE,0,0,NULL);
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YC,ASK_TYPE,0,0,NULL);
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YK,ASK_TYPE,0,0,NULL);
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YM,ASK_TYPE,0,0,NULL);
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YT,ASK_TYPE,0,0,NULL);
        rdb_proc_register_hookA(&sb_head,MDL_CONSOLE_APPID,1,user_id,YP,ASK_TYPE,0,0,NULL);

}
static void    send_to_console(struct MDL_CONSOLE_DATA *ndp,u_char datatype,u_short addr,u_char * mes,int length,u_int ip,u_int port)
{

    int      len;
    struct   NEW_NET_PACKET *p;
    u_char  *send_buf;              /*开一数组10k*/
  	struct    NET_DATA *socket_p;
  	
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_net_sta==CM_NO)  return;/*和组态工具通信中断*/
        if((length+29)>CONSOLE_MAX_MSG_LEN) 
        	len=CONSOLE_MAX_MSG_LEN;
        else
        	len=length+28;

        send_buf=(u_char *)malloc(len);
        if(send_buf==NULL){
        	Init_printf("send_to_console malloc err");
        	return;
        }
        p=(struct NEW_NET_PACKET *)(send_buf);
        p->first_flag[0]=0x90;
        p->first_flag[1]=0xeb;
        p->second_flag[0]=0x90;
        p->second_flag[1]=0xeb; 
        p->source_factory_addr[0]=0;
        p->source_factory_addr[1]=0;
        if(datatype==ASDU_DATA){
            p->source_dev_addr[0]=LSB(addr);
            p->source_dev_addr[1]=MSB(addr);
        }
        else{
            p->source_dev_addr[0]=LSB(sys_9798_addr);
            p->source_dev_addr[1]=MSB(sys_9798_addr);
        }
        p->destination_factory_addr[0]=0;
        p->destination_factory_addr[1]=0;
        p->destination_dev_addr[0]=0;
        p->destination_dev_addr[1]=0;   
	   	p->data_number[0]=LSB(socket_p->tcp_send_dataNumber);
	   	p->data_number[1]=MSB(socket_p->tcp_send_dataNumber);
        p->device_type[0]=43;
        p->device_type[1]=0;
        p->device_state[0]=0;
        p->device_state[1]=0;           
        p->first_route_addr[0]=0;
        p->first_route_addr[1]=0;
        p->last_route_addr[0]=0;
        p->last_route_addr[1]=0;
        if(datatype==ASDU_DATA){
            p->reservel[0]=(u_char)sys_board_addr-1;
        }
        else{
            p->reservel[0]=(u_char)(addr-1);        
        }
        p->reservel[1]=datatype;

        memcpy(send_buf+28,mes,len-28);
        p->length[0]=LSB(LSW(len-8));
        p->length[1]=MSB(LSW(len-8));
        p->length[2]=LSB(MSW(len-8));
        p->length[3]=MSB(MSW(len-8));
        console_send_tcp(ndp,send_buf,len, socket_p);
        
        if(send_buf!=NULL){
        	free(send_buf);
        }
        return;
}

static void    deal_port_msg(struct MDL_CONSOLE_DATA *ndp,u_short boardcard_addr,u_char * mes,int length)
{
    u_char port_type,port_no;
    u_short dev_addr;
    struct WATCH_PORT_MSG_DATA *rhp;
    struct  DSDU1_UP	*dsdu1_p;
	u_int last_ip = 0, last_port = 0;
    //int i;

	dsdu1_p=(struct  DSDU1_UP	*)mes;
	port_type=dsdu1_p->port_type;
	port_no=dsdu1_p->port_no;
    dev_addr=dsdu1_p->dev_addr[0]+dsdu1_p->dev_addr[1]*256;
    rhp=ndp->watch_port_msg_head;

    while(rhp!=NULL){
    	if((rhp->boardcard_addr==boardcard_addr)
    		&&( (rhp->port_type==port_type)||( (rhp->port_type==3)&&(port_type!=0)))
    		&&(rhp->port_no==port_no)){
    		if((rhp->dev_addr==0xffff)||(rhp->dev_addr==dev_addr)){
				if (last_ip == rhp->ip && last_port == rhp->port)
				{
					rhp = rhp->next;
					continue;
				}
				last_ip = rhp->ip;
				last_port = rhp->port;
				send_to_console(ndp,DSDU_DATA,boardcard_addr,mes,length,rhp->ip,rhp->port);
    		}
        }

        rhp=rhp->next;
    }
}

static void    deal_protocol_msg(struct MDL_CONSOLE_DATA *ndp,u_short boardcard_addr,u_char * mes,int length)
{
    u_char port_type,port_no;
    struct WATCH_PROTOCOL_MSG_DATA *rhp;
    struct  DSDU16_UP	*dsdu16_p;
    
	dsdu16_p=(struct  DSDU16_UP	*)mes;
	port_type=dsdu16_p->port_type;
	port_no=dsdu16_p->port_no;
    rhp=ndp->watch_protocol_msg_head;
    while(rhp!=NULL){
    	if((rhp->boardcard_addr==boardcard_addr)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)){
    		send_to_console(ndp,DSDU_DATA,boardcard_addr,mes,length,rhp->ip,rhp->port);
        }
        rhp=rhp->next;
    }
}

static void    deal_dev_msg(struct MDL_CONSOLE_DATA *ndp,u_short dev_addr,u_char * mes,int length,u_int ip,u_int port)
{
    struct    WATCH_DB_DEV  *rhp;         			/*维护装置在不在监视状态*/
	int i,j,len,len_o;
    struct	ASDU10 *asdu10_p;
    struct	ASDU10 *send_asdu10_p;
    u_char  send_buf[2048];							/*最长=8+(gin[2] kod gdd[3] gid[x])*0x3f=1512*/
    u_char  ngd,gin0,gin1,kod,gdd0,gdd1,gdd2;
    u_char	state,entry_num;
    struct  SB_HEAD sb_head;

    sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=ndp->task_id;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;
    asdu10_p=(struct ASDU10 *)mes;
    rhp=ndp->watch_db_dev_head;
	//printf("wwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwdev_addr=%d \n", dev_addr);
	while(rhp!=NULL){
		if((rhp->dev_addr==dev_addr)&&(rhp->ip==ip)){
			asdu10_p=(struct ASDU10 *)mes;
			send_asdu10_p=(struct ASDU10 *)send_buf;
			if((asdu10_p->inf ==0xf0)){				/*响应的读组标题 要记下来周期召唤实际值用此组号*/
				ngd=asdu10_p->NGD&0x3f;
				memcpy(send_buf,mes,8);
				len=8;len_o=8;			
				for(i=0;i<ngd;i++){
					gin0=mes[len_o];
					for(j=0;j<rhp->group_num;j++){	
						if(rhp->group[j]==gin0){	/*有此组号*/
							break;
						}
					}
					if(j==rhp->group_num){			/*没找到这个组号*/
						rhp->group[j]=gin0;
						rhp->group_num++;
						if(rdb_proc_get_group_type(&sb_head,dev_addr,gin0,&state)>=0){
							rhp->group_type[j]=state;
						}
						else rhp->group_type[j]=OTHER;
					}
								len_o++;
					gin1=mes[len_o];				/*gin1*/
								len_o++;
					kod=mes[len_o];					/*kod*/
								len_o++;
					gdd0=mes[len_o];				/*gdd0*/
								len_o++;
					gdd1=mes[len_o];				/*gdd1*/
								len_o++;
					gdd2=mes[len_o];				/*gdd2*/
								len_o++;
					send_buf[len]=gin0;
					len++;
					send_buf[len]=gin1;
					len++;
					send_buf[len]=kod;
					len++;
					send_buf[len]=gdd0;
					len++;
					send_buf[len]=gdd1;
					len++;
					send_buf[len]=gdd2;
					len++;
					switch(rhp->group_type[j]){
						case	YC:
							strcpy((char *)&send_buf[len],"遥测/");
							send_buf[len-2]=gdd1+strlen("遥测/");
							len+=strlen("遥测/");
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
						case	YX:
						case YXYK:
							strcpy((char *)&send_buf[len],"遥信/");
							send_buf[len-2]=gdd1+strlen("遥信/");
							len+=strlen("遥信/");
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
						case	YM:
							strcpy((char *)&send_buf[len],"遥脉/");
							send_buf[len-2]=gdd1+strlen("遥脉/");
							len+=strlen("遥脉/");
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
						case	YK:
							strcpy((char *)&send_buf[len],"遥控/");
							send_buf[len-2]=gdd1+strlen("遥控/");
							len+=strlen("遥控/");
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
						case	YT:
							strcpy((char *)&send_buf[len],"遥调/");
							send_buf[len-2]=gdd1+strlen("遥调/");
							len+=strlen("遥调/");
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
						case	YP:
							strcpy((char *)&send_buf[len],"档位/");
							send_buf[len-2]=gdd1+strlen("档位/");
							len+=strlen("档位/");
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
						default	:
							memcpy(&send_buf[len],&mes[len_o],gdd1);
							break;
					}
					len+=gdd1;		len_o+=gdd1;			/*指向下个gin[0]*/
				}
				send_to_console(ndp,ASDU_DATA,dev_addr,send_buf,len,ip,port);
				return;
			}
			if(length<=8){
				send_to_console(ndp,ASDU_DATA,dev_addr,mes,length,ip,port);
			}
			else if ((asdu10_p->KOD == 0x0a)) {				/*读描述*/
				ngd = asdu10_p->NGD & 0x3f;
				memcpy(send_buf, mes, 8);
				entry_num = 0;
				len = 8; len_o = 8;
				for (i = 0; i < ngd; i++) {
					gin0 = mes[len_o];
					len_o++;
					gin1 = mes[len_o];				/*gin1*/
					len_o++;
					kod = mes[len_o];					/*kod*/
					len_o++;
					gdd0 = mes[len_o];				/*gdd0*/
					len_o++;
					gdd1 = mes[len_o];				/*gdd1*/
					len_o++;
					gdd2 = mes[len_o];				/*gdd2*/
					len_o++;
					send_buf[len] = gin0;
					len++;
					send_buf[len] = gin1;
					len++;
					send_buf[len] = kod;
					len++;
					send_buf[len] = gdd0;
					len++;
					send_buf[len] = gdd1;
					len++;
					send_buf[len] = gdd2;
					len++;
					for (j = 0; j < rhp->group_num; j++) {
						if (rhp->group[j] == gin0) {	/*有此组号*/
							break;
						}
					}
					if (j == rhp->group_num) {
						return;
					}
					if (gin1 == 0 && rhp->group_type[j] == YC) {
						strncpy((char *)&send_buf[len], "遥测/", 5);
						send_buf[len - 2] = gdd1 + 5;
						len += 5;
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					else if ((gin1 == 0 && rhp->group_type[j] == YX) || (gin1 == 0 && rhp->group_type[j] == YXYK)) {
						strncpy((char *)&send_buf[len], "遥信/", 5);
						send_buf[len - 2] = gdd1 + 5;
						len += 5;
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					else if (gin1 == 0 && rhp->group_type[j] == YM) {
						strncpy((char *)&send_buf[len], "遥脉/", 5);
						send_buf[len - 2] = gdd1 + 5;
						len += 5;
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					else if (gin1 == 0 && rhp->group_type[j] == YK) {
						strncpy((char *)&send_buf[len], "遥控/", 5);
						send_buf[len - 2] = gdd1 + 5;
						len += 5;
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					else if (gin1 == 0 && rhp->group_type[j] == YT) {
						strncpy((char *)&send_buf[len], "遥调/", 5);
						send_buf[len - 2] = gdd1 + 5;
						len += 5;
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					else if (gin1 == 0 && rhp->group_type[j] == YP) {
						strncpy((char *)&send_buf[len], "档位/", 5);
						send_buf[len - 2] = gdd1 + 5;
						len += 5;
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					else {
						memcpy(&send_buf[len], &mes[len_o], gdd1);
					}
					len += gdd1;		len_o += gdd1;			/*指向下个gin[0]*/
					//printf("rhp->dev_addr=%d,entry_num =%d\n", rhp->dev_addr, entry_num);
					entry_num++;
					if (len >= 1948) {
						send_asdu10_p->NGD = 0x80 | entry_num;
						send_to_console(ndp, ASDU_DATA, dev_addr, send_buf, len, ip, port);
						entry_num = 0;
						len = 8;
					}
				}
				if (entry_num >= 1) {
					send_asdu10_p->NGD = (asdu10_p->NGD & 0x80) | entry_num;
					send_to_console(ndp, ASDU_DATA, dev_addr, send_buf, len, ip, port);
				}
			}
			else if((asdu10_p->KOD==1)||(asdu10_p->KOD==3)||(asdu10_p->KOD==9)||(asdu10_p->KOD==5)){					/*实际值 都要检查是不是要转*/
				for(j=0;j<rhp->group_num;j++){
					if(rhp->group[j]==asdu10_p->GIN[0]){	/*有此组号*/
						break;
					}
				}
				if(j==rhp->group_num){
					return;
				}
				if( rhp->group_type[j]!=OTHER){					/*6遥实际值以fe f5上送*/
					if(asdu10_p->cot!=1){						/*变位上送cot=1不变*/
						asdu10_p->cot=0x09;
						asdu10_p->inf=0xf5;
					}
				}
				ngd=asdu10_p->NGD&0x3f;
				memcpy(send_buf,mes,8);
				len=8;len_o=8;
				for(i=0;i<ngd;i++){
					memcpy(&send_buf[len],&mes[len_o],3);	/*GIN[0] GIN[1] KOD*/
					len+=3;					len_o+=3;
					gdd0=mes[len_o];
											len_o++;
					gdd1=mes[len_o];
											len_o++;
					gdd2=mes[len_o];
											len_o++;			/*len_o指向gid0*/
					send_buf[len]=gdd0;
					len++;
					send_buf[len]=gdd1;
					len++;
					send_buf[len]=gdd2;
					len++;
					
					if (0x02 == gdd0)
					{
						gdd1 = (gdd1 / 8) + (gdd1 % 8 ? 1 : 0) ;
					}
								
					memcpy(&send_buf[len],&mes[len_o],gdd1*gdd2);/*直接copy gid*/
					len+=gdd1*gdd2;				
					len_o+=gdd1*gdd2;
				}										
				send_to_console(ndp,ASDU_DATA,dev_addr,send_buf,len,ip,port);
			}
			else{
				rhp=rhp->next;
				continue;
			}	
		}
		rhp=rhp->next;
	}
}

static void deal_index_list_msg_1(struct MDL_CONSOLE_DATA *ndp,u_char * mes,int length)
{
	u_char boardcard_addr;
	int len,return_id,return_id_1;
    struct  RDB_RESP_DATA   *rdb_resp_data;
	struct  WATCH_INDEX_LIST_DATA *lhp;
	struct   DSDU12_UP  *dsdu12_p;
	u_char  send_buf[500];									/*引用表变位 只有一个条目*/
	u_short	dev_addr,list_no,no;
	u_int list_app_id;
	
    sys_sem_take(&(ndp->console_watch_list_SEM), WAIT_FOREVER, 0);
	rdb_resp_data=(struct RDB_RESP_DATA *)mes;
	return_id=NTOHL(rdb_resp_data->resp.cos_data_hook_msg.return_id);
	list_app_id=NTOHL(rdb_resp_data->resp.cos_data_hook_msg.list_app_id);
	list_no=NTOHS(rdb_resp_data->resp.cos_data_hook_msg.list_no);
	no=NTOHS(rdb_resp_data->resp.cos_data_hook_msg.no);
	return_id_1=list_no*0x100000+list_app_id;
	dev_addr=NTOHS(rdb_resp_data->resp.cos_data_hook_msg.dev_addr);
	lhp=search_watch_index_list_with_user_id(ndp,return_id,return_id_1);	/*就是ip*/
	if(lhp!=NULL){  										/*此引用表在监视中*/
	    boardcard_addr=lhp->boardcard_addr;
	    dsdu12_p=(struct DSDU12_UP *)send_buf;
	    dsdu12_p->dsdu_type=12;
        dsdu12_p->cont=0;									/*后续位*/
	    dsdu12_p->cot = 1;
	    dsdu12_p->port_type=lhp->port_type;
	    dsdu12_p->port_no=lhp->port_no;
	    dsdu12_p->list_no=lhp->list_no;

	    dsdu12_p->start_no[0]=LSB(no);
	    dsdu12_p->start_no[1]=MSB(no);
	    dsdu12_p->point_num[0]=1;		/*变位上送只有一条*/
	    dsdu12_p->point_num[1]=0;		/*变位上送只有一条*/
	    dsdu12_p->dev_addr[0]=LSB(dev_addr);
	    dsdu12_p->dev_addr[1]=MSB(dev_addr);
	
	    dsdu12_p->group=rdb_resp_data->resp.cos_data_hook_msg.group_no;
	    dsdu12_p->entry=rdb_resp_data->resp.cos_data_hook_msg.entry_no;
	    dsdu12_p->kod=1;
		dsdu12_p->gdd[0]=19;
		dsdu12_p->gdd[1]=10;
		dsdu12_p->gdd[2]=1;
		len=18;
		send_buf[len]=rdb_resp_data->resp.cos_data_hook_msg.dpi;
		len++;
		send_buf[len]=0;				/*RET*/
		len++;
		send_buf[len]=0;				/*RET*/
		len++;
		send_buf[len]=0;				/*FAN*/
		len++;
		send_buf[len]=0;				/*FAB*/
		len++;
		send_buf[len]=rdb_resp_data->resp.cos_data_hook_msg.time[0];/*ms*/
		len++;
		send_buf[len]=rdb_resp_data->resp.cos_data_hook_msg.time[1];/*ms*/
		len++;
		send_buf[len]=rdb_resp_data->resp.cos_data_hook_msg.time[2];/*min*/
		len++;
		send_buf[len]=rdb_resp_data->resp.cos_data_hook_msg.time[3];/*hour*/
		len++;
		send_buf[len]=0;				/*SIN*/
		len++;
		
        send_to_console(ndp,DSDU_DATA,boardcard_addr,&send_buf[0],len,lhp->ip,lhp->port);                   	
	}	
	sys_sem_give(&(ndp->console_watch_list_SEM));
}

static void deal_conn_state_msg(struct MDL_CONSOLE_DATA *ndp,u_char * mes,int length)
{
    int i,num,len,ngd;
    struct  RDB_RESP_DATA   *rdb_resp_data;
  	//struct    NET_DATA *socket_p;
    u_char	send_buf[500];
    struct    WATCH_DEV_STATE  *rhp;
    u_char board_no,conn_state,type,con_no;
	
	rdb_resp_data=(struct RDB_RESP_DATA *)mes;	
	num=NTOHL(rdb_resp_data->resp.conn_sta_msg.conn_sta.num);
	send_buf[0]=26;
	send_buf[1]=0;
	send_buf[2]=2;
	send_buf[3]=LSB(LSW(num));	/*装置个数*/
	len=4;
	ngd=0;
	for(i=0;i<num;i++){
		board_no=rdb_resp_data->resp.conn_sta_msg.conn_sta.conn_sta[i].board_no;
		type=rdb_resp_data->resp.conn_sta_msg.conn_sta.conn_sta[i].type;
		con_no=rdb_resp_data->resp.conn_sta_msg.conn_sta.conn_sta[i].con_no;
		conn_state=rdb_resp_data->resp.conn_sta_msg.conn_sta.conn_sta[i].state;
		send_buf[len]=board_no;
		len++;
		send_buf[len]=type;
		len++;
		send_buf[len]=con_no;
		len++;
		send_buf[len]=conn_state;
		len++;
		ngd++;
		if(len>496){
			if(ngd<num){
				send_buf[1]=1;
			}
			else{
				send_buf[1]=0;
			}
			send_buf[3]=LSB(LSW(ngd));	/*装置个数*/
    		rhp=ndp->watch_dev_state_head;
			while(rhp!=NULL){
				if(rhp->on_watch_flag==CM_YES){
        			send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len,rhp->ip,rhp->port);					
				}
				rhp=rhp->next;
			}
			len=4;
			ngd=0;
		}		
	}	
	if(ngd>0){
		send_buf[1]=0;
		send_buf[3]=LSB(LSW(ngd));	/*装置个数*/
		rhp=ndp->watch_dev_state_head;
		while(rhp!=NULL){
			if(rhp->on_watch_flag==CM_YES){
    			send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len,rhp->ip,rhp->port);					
			}
			rhp=rhp->next;
		}
	}
}
static void deal_dev_state_msg(struct MDL_CONSOLE_DATA *ndp,u_char * mes,int length)
{
    int i,num,len,ngd;
    struct  RDB_RESP_DATA   *rdb_resp_data;
  	//struct    NET_DATA *socket_p;
    u_char	send_buf[500];
    struct    WATCH_DEV_STATE  *rhp;         /*维护装置在不在监视状态*/
	u_short dev_addr;
	u_char dev_state;
    
	rdb_resp_data=(struct RDB_RESP_DATA *)mes;	
	num=NTOHL(rdb_resp_data->resp.dev_sta_msg.devs_sta.num);
	send_buf[0]=25;
	send_buf[1]=0;
	send_buf[2]=2;
	send_buf[3]=LSB(LSW(num));	/*装置个数*/
	send_buf[4]=MSB(LSW(num));
	len=5;
	ngd=0;
	for(i=0;i<num;i++){
		//no=ntohs(rdb_resp_data->resp.dev_sta_msg.devs_sta.dev_sta[i].dev_no);
		dev_addr=NTOHS(rdb_resp_data->resp.dev_sta_msg.devs_sta.dev_sta[i].dev_addr);
		dev_state=rdb_resp_data->resp.dev_sta_msg.devs_sta.dev_sta[i].state;
		send_buf[len]=LSB(LSW(dev_addr));
		len++;
		send_buf[len]=MSB(LSW(dev_addr));
		len++;
		send_buf[len]=dev_state;
		len++;
		ngd++;
		if(len>497){
			if(ngd<num){
				send_buf[1]=1;
			}
			else{
				send_buf[1]=0;
			}
			send_buf[3]=LSB(LSW(ngd));	/*装置个数*/
			send_buf[4]=MSB(LSW(ngd));
    		rhp=ndp->watch_dev_state_head;
			while(rhp!=NULL){
				if(rhp->on_watch_flag==CM_YES){
        			send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len,rhp->ip,rhp->port);					
				}
				rhp=rhp->next;
			}
			len=5;
			ngd=0;
		}
	}
	if(ngd>0){
		send_buf[1]=0;
		send_buf[3]=LSB(LSW(ngd));	/*装置个数*/
		send_buf[4]=MSB(LSW(ngd));
		rhp=ndp->watch_dev_state_head;
		while(rhp!=NULL){
			if(rhp->on_watch_flag==CM_YES){
    			send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len,rhp->ip,rhp->port);					
			}
			rhp=rhp->next;
		}
	}
	
}

static void period_call_index_list(struct MDL_CONSOLE_DATA *ndp)/*对打开引用表周期查询;每次召唤一个引用表*/
{
    int 	i,app_id,num,len,len_o,circle_num;
    u_char 	gdd0,gdd1,gdd2,addr[2];
    u_short start_no,point_num;
    u_char  send_buf[2048];        /*2048*/
    u_char  recv_buf[2048];
    int   	num_flag;
    struct  SB_HEAD sb_head;
    //struct  NEW_NET_PACKET *p;
    struct  DSDU12_UP   *dsdu12_up_p;
    struct  INDEX_GDD_DATA *index_gdd_p;    				/*数据库按引用表读的返回报文结构*/
    struct WATCH_INDEX_LIST_DATA *rhp;
	static int return_id,return_id_1;
	static u_char return_id_flag=CM_NO;
	
   	sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=ndp->task_id;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;
	
 	dsdu12_up_p=(struct DSDU12_UP *)&send_buf[0];
	index_gdd_p=(struct INDEX_GDD_DATA *)recv_buf;

    sys_sem_take(&(ndp->console_watch_list_SEM), WAIT_FOREVER, 0);
   	rhp=ndp->watch_index_list_head;
	while(rhp!=NULL){									/*找不到rhp=rhp->next 找到则return;避免死循环*/
		if(return_id_flag==CM_NO){
			return_id=rhp->return_id;
			return_id_1=rhp->return_id_1;
			return_id_flag=CM_YES;
		}
		if((return_id==rhp->return_id)&&(return_id_1==rhp->return_id_1)){/*上次召唤的引用表*/
			if(rhp->next==NULL){						/*上次召唤的是链表上最后一个*/
				return_id=ndp->watch_index_list_head->return_id;
				return_id_1=ndp->watch_index_list_head->return_id_1;
			}
			else{
				return_id=rhp->next->return_id;
				return_id_1=rhp->next->return_id_1;
			}
		}
		else{
			if(rhp->next==NULL){						/*无此return_id*/
				return_id=ndp->watch_index_list_head->return_id;
				return_id_1=ndp->watch_index_list_head->return_id_1;
				sys_sem_give(&(ndp->console_watch_list_SEM));
				return;
			}
			else{
				rhp=rhp->next;
				continue;
			}
		}
		if(rhp->on_watch_flag==CM_YES){
			dsdu12_up_p->dsdu_type=12;
			dsdu12_up_p->cont=0;							/*后续位*/
			dsdu12_up_p->cot=2;         					/*循环*/
			dsdu12_up_p->port_type=rhp->port_type;
			dsdu12_up_p->port_no=rhp->port_no;
			dsdu12_up_p->list_no=rhp->list_no;		
			start_no=rhp->start_no;
			point_num=rhp->point_num;
	    	app_id=sys_appid_segment+rhp->boardcard_addr*256+rhp->port_type*64+rhp->port_no+1;                               /*计算规约的app_id*/
			circle_num=0;
			while(1){
				if(rdb_proc_read_list(&sb_head,app_id,rhp->list_no,start_no,point_num,1,2048-10,&recv_buf[0])>=0){  /*返回的报文在recv_buf[]中*/
					dsdu12_up_p->start_no[0]=LSB(LSW(index_gdd_p->begin_no));
					dsdu12_up_p->start_no[1]=MSB(LSW(index_gdd_p->begin_no));
					dsdu12_up_p->point_num[0]=LSB((index_gdd_p->num)&0x007f);
					dsdu12_up_p->point_num[1]=MSB((index_gdd_p->num)&0x007f);
					num_flag=index_gdd_p->num;
					len=10;			len_o=18;							/*指向第一条的地址*/
					num=num_flag&0x007f;
					for(i=0;i<num;i++){
						addr[0]=recv_buf[len_o];				/*dev_addr[1]*/
								len_o++;
						addr[1]=recv_buf[len_o];				/*dev_addr[0]*/
								len_o++;
						send_buf[len]=addr[1];
						len++;
						send_buf[len]=addr[0];
						len++;	
						memcpy(&send_buf[len],&recv_buf[len_o],3);		/*gin[2] kod*/
						len+=3;		len_o+=3;
						gdd0=recv_buf[len_o];
							len_o++;
						gdd1=recv_buf[len_o];
							len_o++;
						gdd2=recv_buf[len_o];
							len_o++;	
						send_buf[len]=gdd0;
						len++;
						send_buf[len]=gdd1;
						len++;
						send_buf[len]=gdd2;
						len++;
						memcpy(&send_buf[len],&recv_buf[len_o],gdd1);	/*直接copy gid*/
						len+=gdd1;				len_o+=gdd1;
						if(len>2000){									/*原则上不会超长*/
							dsdu12_up_p->cont=1;
							send_to_console(ndp,DSDU_DATA,rhp->boardcard_addr,send_buf,len,rhp->ip,rhp->port);
							sys_sem_give(&(ndp->console_watch_list_SEM));
							return;										/*只送一部分*/
						} 
					}
					if( (num_flag&0x0080)==0){
						dsdu12_up_p->cont=0;							/*无后续*/
					}
					else{
						dsdu12_up_p->cont=1;
					}
					
					send_to_console(ndp,DSDU_DATA,rhp->boardcard_addr,send_buf,len,rhp->ip,rhp->port);
					if( (num_flag&0x0080)==0 ){
						sys_sem_give(&(ndp->console_watch_list_SEM));
						return;										/*无后续*/
					}
					start_no=index_gdd_p->begin_no+(u_short)(num_flag&0x007f);
					if(point_num<=(u_short)(num_flag&0x007f))
					{
						sys_sem_give(&(ndp->console_watch_list_SEM));
						return;
					}
					point_num-=(u_short)(num_flag&0x007f);
					if(point_num<=0){
						sys_sem_give(&(ndp->console_watch_list_SEM));
						return;
					}
				}
				else{
					sys_sem_give(&(ndp->console_watch_list_SEM));
					return;
				}
				circle_num++;
				if(circle_num>30){
					sys_sem_give(&(ndp->console_watch_list_SEM));
					return;
				}
			}
		}
		else{
			rhp=rhp->next;
		}
	}
	sys_sem_give(&(ndp->console_watch_list_SEM));
	
}

static void period_call_dev(struct MDL_CONSOLE_DATA *ndp)/*对打开总查询的装置周期上送六遥值*/
{
    struct    WATCH_DB_DEV  *rhp;
	static u_char rii=0;
	static u_short dev_ptr=0;
	struct  SB_HEAD sb_head;
    struct  EXT_HEAD    *ext_asdu_p;
	u_char send_buf[500];
	int i,j,len,head_length,return_id;
    u_short dev_addr;
    //static u_char CALL_FLAG=CM_YES;

    sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=ndp->task_id;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;

	for(i=0;i<(ndp->register_dev_num);i++){
		dev_addr=ndp->register_dev_addr[dev_ptr];
    	rhp=ndp->watch_db_dev_head;
		while(rhp!=NULL){
			if((rhp->dev_addr==dev_addr)&&(rhp->on_watch_flag==CM_YES)){
			    for(j=0;j<rhp->group_num;j++){
				    if(rhp->group_type[j]!=OTHER){
					    ext_asdu_p=(struct EXT_HEAD *)send_buf;
					    ext_asdu_p->source_factory_addr[0]=0;
					    ext_asdu_p->source_factory_addr[1]=0;
					    ext_asdu_p->source_dev_addr[0]=0;
					    ext_asdu_p->source_dev_addr[1]=0;
					    ext_asdu_p->destination_factory_addr[0]=0;
					    ext_asdu_p->destination_factory_addr[1]=0;
					    ext_asdu_p->destination_dev_addr[0]=MSB(rhp->dev_addr);
					    ext_asdu_p->destination_dev_addr[1]=LSB(rhp->dev_addr);
						ext_asdu_p->return_id[0]=LSB(LSW(rhp->port));
						ext_asdu_p->return_id[1]=MSB(LSW(rhp->port));
						ext_asdu_p->return_id[2]=LSB(MSW(rhp->port));
						ext_asdu_p->return_id[3]=MSB(MSW(rhp->port));		/*回复是在EXT_HEAD结构头里*/
						ext_asdu_p->cpu_no=0x80;
						ext_asdu_p->sec_no=0x00;
						ext_asdu_p->reserve[0]=0x55;						/*库里要*/
						ext_asdu_p->reserve[1]=0xaa;
						return_id=rhp->ip;									/*回复时在DISPATCH_TOP_RESP结构头里*/
					    head_length=sizeof(struct EXT_HEAD);
					    len=0;
					    send_buf[head_length+len]=0x15;  //asdu_type
					    len++;
					    send_buf[head_length+len]=0x81;  //vsq
					    len++;
					    send_buf[head_length+len]=0x2a;  //cot
					    len++;
					    send_buf[head_length+len]=0x0;  //address
					    len++;
					    send_buf[head_length+len]=0xfe;  //fun
					    len++;
					    send_buf[head_length+len]=0xf1;			/*读条目的属性*/
					    len++;
					    send_buf[head_length+len]=rii++;
					    len++;
					    send_buf[head_length+len]=1;			/*NGD*/
					    len++;
					    send_buf[head_length+len]=rhp->group[j];/*GIN[0]*/
					    len++;
					    send_buf[head_length+len]=0;			/*GIN[1]*/
					    len++;
					    send_buf[head_length+len]=1;			/*KOD=1 实际值*/
					    len++;
					    rdb_proc_dispatch_top(&sb_head,return_id,head_length+len,send_buf);
					}
				}
				if(ndp->register_dev_num!=0){
					dev_ptr=(dev_ptr+1)%(ndp->register_dev_num);
				}
				return;
			}
			rhp=rhp->next;
		}
		if(ndp->register_dev_num!=0){
			dev_ptr=(dev_ptr+1)%(ndp->register_dev_num);
		}
	}
}


//static void  deal_console_especial_msg_task(struct MDL_CONSOLE_DATA *ndp)
//{
//        int  	length;          
//        u_char* msg_buf;
        //struct  fd_set readFds; 
//        u_int 	ip,port;
    
//        msg_buf=(u_char *)malloc(1024);
//        if(msg_buf==NULL) {
//            return;
//        }
//		while (1) {

//			length = FBReadElement(&ndp->espacial_cc, (char*)msg_buf,1024);
//			for (; length > 0; length = FBReadElement(&ndp->espacial_cc, (char*)msg_buf,1024)) {
//				ip = sys_char_to_uint(&msg_buf[0]);
//				port = sys_char_to_uint(&msg_buf[4]);
//				switch (msg_buf[8 + NET_PACKET_LEN])
//				{
//				case    MY_WATCH_INDEX:										/*12 引用表监视*/
//					deal_dsdu12(ndp, &msg_buf[8], length - 8, ip, port);
//					break;
//				case	MY_PORT_INF:										/*17 上送组态信息*/
//					SendPortInfToConsole(ndp, ip, port);
//					break;
//				case	MY_QUERY_RMCMD_RECORD:								/*18 查询远方命令*/
					//deal_dsdu18(ndp,&msg_buf[8],length-8,ip,port);
//					break;
//				case	MY_QUERY_EVENT:										/*19 通用历史数据查询*/
					//deal_dsdu19(ndp,&msg_buf[8],length-8,ip,port);
//					break;
//				case	MY_QUERY_WAVE_REPORT:
					//deal_dsdu27(ndp,&msg_buf[8],length-8,ip,port);			/*27 查询历史波形记录*/        	
//					break;
//				case	MY_DEVICE_INFO:									/*29 上送装置信息*/
//					deal_dsdu29(ndp, &msg_buf[8], length - 8, ip, port);
//					break;
//				case	MY_PORT_DECS:									/*30 上送端口描述信息*/
//					deal_dsdu30(ndp, &msg_buf[8], length - 8, ip, port);
//					break;
//				default:
//					break;

//				}
//			}
//			sleep(1);
//		}
//		free(msg_buf);
//}

static void  deal_console_recv_msg_task(struct MDL_CONSOLE_DATA *ndp)
{
       int  	width,len,my_id[16],id_num,answerlen,length,asdu_length,dsdu_length;          
	u_char 	dsdu_type;        
	u_short dev_addr;
       u_char* msg_buf;
       fd_set readFds; 
       u_int 	return_id,ip,port;
       u_char  send_buf[1024];
       char	*answer_debug;
       u_short boardcard_addr;
	int socket_id;
       int 	app_id,interface_id;
       int 	msg_head_id;
       int  	error_no;
     
       struct  MDL_CONSOLE_REQ_DATA *console_req_data;
       struct  MDL_CONSOLE_RESP_DATA *console_resp_data;
       struct  RDB_RESP_DATA   *rdb_resp_data;
       struct  MUL_BOARDCARD_STRUCT    *rhp;
       struct  SOFT_BUS_HEAD   *sbrp,*sbsp;
       struct  EXT_ASDU    *ext_asdu_p;
       struct	WATCH_DB_DEV  *dhp;
	 struct  NET_DATA *socket_p,*net_dp;

       msg_buf=(u_char *)malloc(CONSOLE_MAX_FILE_MSG_LENGTH);
       if(msg_buf==NULL) {
           Init_printf("console msg_buf err");
           return;
       }
	
	while (1) 
	{
		struct timeval mstime;
		mstime.tv_sec = 1;
		mstime.tv_usec = 0;
		FD_ZERO(&readFds);
		id_num = 0;
		my_id[0] = 0;
		socket_p = ndp->socket_first;
		while (socket_p != NULL)
		{
			if (socket_p->socket_valid_flag == CM_YES) {
				FD_SET(socket_p->socket_id, &readFds);
				my_id[id_num] = socket_p->socket_id;
				id_num++;
				if (id_num > (CONS0LE_NET_CON_NUM + 3)) break;
			}
			socket_p = socket_p->next;
		}

		width = sys_my_max(my_id, id_num);
		width++;
		if (select(width, &readFds, NULL, NULL, &mstime) > 0) {  		/*能够阻塞任务*/
			id_num = 0;
			socket_p = ndp->socket_first;
			while (socket_p != NULL)
			{
				if (socket_p->socket_valid_flag == CM_YES) {
					if (FD_ISSET(socket_p->socket_id, &readFds)) {
						len = recv(socket_p->socket_id, msg_buf, CONSOLE_MAX_MSG_LEN, 0);
						if (len > 0) {
							socket_p->tcp_send_err = 0;
							NET_tcp_recv(ndp, socket_p, msg_buf, len, socket_p->f_ip, socket_p->port);   //网络TCP接收处理
						}
						else if (len <= 0) {
							if (ts_close(socket_p->socket_id) != CM_ERROR) {
								CloseConsoleConnection(ndp, socket_p->f_ip, socket_p->port);
							}
							console_clear_dataNumber(ndp, socket_p->f_ip, socket_p->port);
						}
					}
					id_num = id_num + 1;
					if (id_num > (CONS0LE_NET_CON_NUM + 3)) {
						break;
					}
				}
				socket_p = socket_p->next;
			}
		}
		else
		{
			len = FBReadElement(&ndp->socket_cc, (char*)msg_buf, CONSOLE_MAX_FILE_MSG_LENGTH);
			for (; len > 0; len = FBReadElement(&ndp->socket_cc, (char*)msg_buf, CONSOLE_MAX_FILE_MSG_LENGTH)) {//== 12) {
				socket_id = (u_int)msg_buf[0] + (u_int)msg_buf[1] * 0x100 + (u_int)msg_buf[2] * 0x10000 + (u_int)msg_buf[3] * 0x1000000;/*id*/
				ip = (u_int)msg_buf[4] + (u_int)msg_buf[5] * 0x100 + (u_int)msg_buf[6] * 0x10000 + (u_int)msg_buf[7] * 0x1000000;/*ip*/
				port = (u_int)msg_buf[8] + (u_int)msg_buf[9] * 0x100 + (u_int)msg_buf[10] * 0x10000 + (u_int)msg_buf[11] * 0x1000000;/*port*/
				Console_printf(" socket_id:%d;ip:0x%x,port:%d\n", socket_id, ip, port);
				net_dp = NET_search_socket(ndp, ip, port);
				if (net_dp == NULL) {
					socket_p = NET_insert_socket(ndp, socket_id, ip, port, 10);
					if (socket_p != NULL) {
						socket_p->socket_valid_flag = CM_YES;
						if (socket_p->port == PORT_NO_DEBUG)
							ndp->socket_flag_num++;
						socket_p->tcp_send_err = 0;
						socket_p->time_out = sys_get_soft_timer();
						console_clear_dataNumber(ndp, ip, port);
					}
				}
				else {
					socket_p = net_dp;
					if (socket_p->socket_valid_flag == CM_YES) {
						if (sys_language_flag == 1)answer_debug = "Disconneted Current Link\n";
						else answer_debug = "断开当前本机的连接\n";
						answerlen = strlen(answer_debug);
						SendDebugInfToConsole(ndp, 0, (u_char *)answer_debug, answerlen, socket_p->f_ip, socket_p->port);
						ts_close(socket_p->socket_id);
						if (socket_p->port == PORT_NO_DEBUG) ndp->socket_flag_num--;
					}
					socket_p->tcp_send_err = 0;
					socket_p->time_out = sys_get_soft_timer();
					socket_p->socket_valid_flag = CM_YES;
					if (socket_p->port == PORT_NO_DEBUG) ndp->socket_flag_num++;
					socket_p->timeout = 10;
					socket_p->socket_id = socket_id;
					console_clear_dataNumber(ndp, ip, port);
					ClearFileOPStatus(ndp, socket_p->f_ip, socket_p->port);
				}
				if (ndp->socket_flag_num > 0) {
					sys_print_console_ready = 1;
				}
				socket_p->console_net_sta = CM_YES;
				socket_p->console_pass_ok = CM_NO;
				if (socket_p->port == PORT_NO_DEBUG) {
					Console_printf("＝》Debug Tool Connect to CMU Success!\n");
				}
				else {
					Console_printf("＝》Configuration Tool Connect to CMU Success!\n");
				}
				socket_p->pass_time_count = 0;
				SendPassword(ndp, socket_p);          /*发送口令*/
			}

			length = FBReadElement(&ndp->pipe_cc, (char*)msg_buf, CONSOLE_MAX_FILE_MSG_LENGTH);
			for (; length > 0; length = FBReadElement(&ndp->pipe_cc, (char*)msg_buf, CONSOLE_MAX_FILE_MSG_LENGTH)) {
				msg_head_id = sys_char_to_uint(&msg_buf[0]);
				switch (msg_head_id) {
				case    0x68686868:      /*软总线数据*/
					sbrp = (struct  SOFT_BUS_HEAD *)msg_buf;
					app_id = sbrp->source_app_id;
					if ((app_id & 0x00007fff) == (RDB_APP_ID & 0x00007fff))
					{/* rdb组件发来的 */
						rdb_resp_data = (struct RDB_RESP_DATA *)&msg_buf[sizeof(struct SOFT_BUS_HEAD)];
						interface_id = NTOHL(rdb_resp_data->interface_id);
						switch (interface_id) {
						case    RDB_PROC_DISPATCH_TOP:          	/*按装置监视应答*/
							return_id = NTOHL(rdb_resp_data->resp.dispatch_top.return_id);
							ext_asdu_p = (struct EXT_ASDU *)&(rdb_resp_data->resp.dispatch_top.buf[0]);
							dev_addr = ext_asdu_p->head.source_dev_addr[0] * 256 + ext_asdu_p->head.source_dev_addr[1];
							asdu_length = NTOHS(rdb_resp_data->resp.dispatch_top.len) - sizeof(struct EXT_HEAD);
							port = PORT_NO_DEBUG;
							ip = return_id;
							deal_dev_msg(ndp, dev_addr, &ext_asdu_p->asdu_type, asdu_length, ip, port);
							break;
						case    RDB_PROC_COS_HOOK_MSG:              /*数据库主动上送的变位YX的结构|sb|+|ext_asdu|+|asdu10|*/
							return_id = NTOHL(rdb_resp_data->resp.cos_hook_msg.return_id);
							ext_asdu_p = (struct EXT_ASDU *)&rdb_resp_data->resp.cos_hook_msg.buf[0];
							dev_addr = ext_asdu_p->head.source_dev_addr[0] * 256 + ext_asdu_p->head.source_dev_addr[1];
							asdu_length = NTOHS(rdb_resp_data->resp.cos_hook_msg.len) - sizeof(struct EXT_HEAD);
							if (return_id == WATCH_DEV_USER_ID) {		/*注册所有装置的变位*/
								port = PORT_NO_DEBUG;
								dhp = ndp->watch_db_dev_head;
								while (dhp != NULL) {
									if ((dhp->dev_addr == dev_addr) && (dhp->on_watch_flag == CM_YES)) {
										deal_dev_msg(ndp, dev_addr, &ext_asdu_p->asdu_type, asdu_length, dhp->ip, port);
									}
									dhp = dhp->next;
								}
							}
							else {  								/*注册引用表的变位上送(以报文上送)*/
								//list_app_id=ntohl(rdb_resp_data->resp.cos_hook_msg.list_app_id);
								//list_no=ntohl(rdb_resp_data->resp.cos_hook_msg.list_no);
								//return_id_1=list_no*0x100000+list_app_id;
							}
							break;
						case	RDB_PROC_PERIOD_HOOK_MSG:
							break;
						case	RDB_PROC_COS_DATA_HOOK_MSG:			/*以数据结构上送*/
							deal_index_list_msg_1(ndp, &msg_buf[sizeof(struct SOFT_BUS_HEAD)], length - sizeof(struct SOFT_BUS_HEAD));
							break;
						case  	RDB_PROC_DEV_STA_MSG:	/*异步上送的装置状态*/
							deal_dev_state_msg(ndp, &msg_buf[sizeof(struct SOFT_BUS_HEAD)], length - sizeof(struct SOFT_BUS_HEAD));
							break;
						case	RDB_PROC_CONN_STA_MSG:
							deal_conn_state_msg(ndp, &msg_buf[sizeof(struct SOFT_BUS_HEAD)], length - sizeof(struct SOFT_BUS_HEAD));
							break;
						default:
							break;
						}
					}
					else
					{/*各板卡组件*/
						console_req_data = ((struct MDL_CONSOLE_REQ_DATA *)&msg_buf[sizeof(struct SOFT_BUS_HEAD)]);
						interface_id = NTOHL(console_req_data->interface_id);
						switch (interface_id)
						{
						case    CONSOLE_FROM_BOARD_REGISTER_ID:      			/*1:向组态工具注册的命令*/
							boardcard_addr = NTOHS(console_req_data->req.login.boardcard_addr);
							sbsp = (struct    SOFT_BUS_HEAD *)send_buf;
							console_resp_data = (struct   MDL_CONSOLE_RESP_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
							console_resp_softbus_head((struct    SOFT_BUS_HEAD *)send_buf, (struct    SOFT_BUS_HEAD *)msg_buf);            /*组织回发报文头*/
							sbsp->length = sizeof(struct SOFT_BUS_HEAD) - 12 + sizeof(struct MDL_CONSOLE_RESP_DATA);
							register_mdl_boardcard_inf(ndp, sbrp->source_app_id, sbrp->source_task_id, boardcard_addr); /*注册板卡地址*/
							console_resp_data->result = HTONL(0); 				/*同步回答result*/
							console_resp_data->interface_id = console_req_data->interface_id;
							SBA_send(sbsp, &error_no);
							break;
						case    CONSOLE_FROM_BOARD_MESSAGE_ID: /*写报文到组态工具：通信口监视数据dsdu1和字符串命令dsdu3*/
							return_id = NTOHL(console_req_data->req.data.return_id);
							dsdu_length = NTOHL(console_req_data->req.data.length);
							rhp = search_mdl_boardcard_with_app_id(ndp, app_id);
							boardcard_addr = rhp->boardcard_addr;
							dsdu_type = console_req_data->req.data.data[0];
							if (dsdu_type == 1) {									/*通信报文监视*/
								deal_port_msg(ndp, boardcard_addr, &console_req_data->req.data.data[0], dsdu_length);
							}
							else if (dsdu_type == 16) {								/*规约信息打印*/
								deal_protocol_msg(ndp, boardcard_addr, &console_req_data->req.data.data[0], dsdu_length);
							}
							else if ((dsdu_type == 3) || (dsdu_type == 8)) {			/*字符串命令*/
								port = PORT_NO_DEBUG;
								ip = return_id;
								send_to_console(ndp, DSDU_DATA, boardcard_addr - 1, &console_req_data->req.data.data[0], dsdu_length, ip, port); /*各管理组件来的报文监视dsdu1等直接转发到组态*/
							}
							else if (dsdu_type == 2) {
								socket_p = ndp->socket_first;
								while (socket_p != NULL) {
									if ((socket_p->socket_valid_flag == CM_YES) && (socket_p->port == PORT_NO_DEBUG) && (socket_p->console_pass_ok == CM_YES)) {
										send_to_console(ndp, DSDU_DATA, boardcard_addr, &console_req_data->req.data.data[0], dsdu_length, socket_p->f_ip, socket_p->port);
									}
									socket_p = socket_p->next;
								}
							}
							break;
						case    CONSOLE_FROM_A_BOARD_MESSAGE_ID:      			/*写报文到组态工具：通信口监视数据dsdu1和字符串命令dsdu3*/
							return_id = NTOHL(console_req_data->req.data.return_id);
							dsdu_length = NTOHL(console_req_data->req.data.length);
							rhp = search_mdl_boardcard_with_app_id(ndp, app_id);
							boardcard_addr = rhp->boardcard_addr;
							dsdu_type = console_req_data->req.data.data[0];
							if (dsdu_type == 1) {									/*通信报文监视*/
								deal_port_msg(ndp, boardcard_addr, &console_req_data->req.data.data[0], dsdu_length);
							}
							else if (dsdu_type == 16) {								/*规约信息打印*/
								deal_protocol_msg(ndp, boardcard_addr, &console_req_data->req.data.data[0], dsdu_length);
							}
							else if ((dsdu_type == 3) || (dsdu_type == 8)) {			/*字符串命令*/
								port = PORT_NO_DEBUG;
								ip = return_id;
								send_to_console(ndp, DSDU_DATA, boardcard_addr - 1, &console_req_data->req.data.data[0], dsdu_length, ip, port); /*各管理组件来的报文监视dsdu1等直接转发到组态*/
							}
							break;
						case	CONSOLE_FROM_BOARD_FILE_DATA_ID:				/*与板卡管理组件文件传输*/
							Console_printf("recv file here err");
							break;
						case	CONSOLE_GET_MDL_STATE_ID:
							sbsp = (struct    SOFT_BUS_HEAD *)send_buf;
							console_resp_data = (struct   MDL_CONSOLE_RESP_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
							console_resp_softbus_head((struct    SOFT_BUS_HEAD *)send_buf, (struct    SOFT_BUS_HEAD *)msg_buf);            /*组织回发报文头*/
							sbsp->length = sizeof(struct SOFT_BUS_HEAD) - 12 + sizeof(struct MDL_CONSOLE_RESP_DATA);
							console_resp_data->result = HTONL(0); 				/*同步回答result*/
							console_resp_data->interface_id = console_req_data->interface_id;
							console_resp_data->resp.console_state.state = CM_YES;
							SBA_send(sbsp, &error_no);
							break;
						default:
							break;
						}
					}
					break;
				//case	ESPACIAL_MSG_ID:
				//	ip = sys_char_to_uint(&msg_buf[4]);
				//	port = sys_char_to_uint(&msg_buf[8]);
				//	boardcard_addr = sys_char_to_ushort(&msg_buf[12]);
				//	send_to_console(ndp, DSDU_DATA, boardcard_addr, &msg_buf[14], length - 14, ip, port);
				//	break;
				default:
					break;
				}
			}
			
			length = FBReadElement(&ndp->file_cc, (char*)msg_buf, CONSOLE_MAX_FILE_MSG_LENGTH);
			for (; length > 0; length = FBReadElement(&ndp->file_cc, (char*)msg_buf, CONSOLE_MAX_FILE_MSG_LENGTH)) {
				msg_head_id = sys_char_to_uint(&msg_buf[0]);
				switch (msg_head_id) {
				case    0x68686868:      /*软总线数据*/
					sbrp = (struct  SOFT_BUS_HEAD *)msg_buf;
					app_id = sbrp->source_app_id;
					console_req_data = ((struct MDL_CONSOLE_REQ_DATA *)&msg_buf[sizeof(struct SOFT_BUS_HEAD)]);
					interface_id = NTOHL(console_req_data->interface_id);
					switch (interface_id) {
					case	CONSOLE_FROM_BOARD_FILE_DATA_ID:				/*与板卡管理组件文件传输*/
						boardcard_addr = NTOHS(console_req_data->req.file_data.boardcard_addr);
						ip = NTOHL(console_req_data->req.file_data.return_id);
						port = NTOHL(console_req_data->req.file_data.return_id_1);
						dsdu_length = NTOHL(console_req_data->req.file_data.length);
						send_to_console(ndp, DSDU_DATA, boardcard_addr, &console_req_data->req.file_data.data[0], dsdu_length, ip, port);
						break;
					default:
						break;
					}
					break;
				default:
					break;
				}
			}

			//周期任务
			ndp->period_check_count++;
			ndp->period_callDev_count++;
			ndp->period_callList_count++;
			ndp->tcp_heartBeat_count++;
			ndp->tcp_timeOut_count++;

			if (ndp->period_check_count >= PERIOD_CHECK_SET) {
				ndp->period_check_count = 0;
				socket_p = ndp->socket_first;
				while (socket_p != NULL) {
					if (socket_p->socket_valid_flag == CM_YES) {
						if (socket_p->file.op_sta != CM_NO) {
							socket_p->file.file_timeout_count++;
							if (socket_p->file.file_timeout_count > 30) {
								if (socket_p->file.fp != NULL) {
									ClearFileOPStatus(ndp, socket_p->f_ip, socket_p->port);
								}
								Console_printf("write file operation time out %d(s),terminated ", socket_p->file.file_timeout_count);
								if (socket_p->file_RW_state == FILE_WRITE_STATE) {
									remove(socket_p->file_name);
								}
							}
						}
						if ((socket_p->console_net_sta == CM_YES) && (socket_p->console_pass_ok == CM_NO)) {
							socket_p->pass_time_count++;
							if (socket_p->pass_time_count > 9) {
								answer_debug = "[CONSOLE]:\tTimeout when checking password! TCP link is closed!\n";
								answerlen = strlen(answer_debug);
								SendDebugInfToConsole(ndp, 114, (u_char *)answer_debug, answerlen, socket_p->f_ip, socket_p->port);
								if (ts_close(socket_p->socket_id) != CM_ERROR) {
									CloseConsoleConnection(ndp, socket_p->f_ip, socket_p->port);
								}
							}
							if ((socket_p->pass_time_count % 3) == 0) SendPassword(ndp, socket_p);
						}
					}
					socket_p = socket_p->next;
				}
			}
			if (ndp->period_callDev_count >= PERIOD_CALLDEV_SET) {
				ndp->period_callDev_count = 0;
				period_call_dev(ndp);
			}
			if (ndp->period_callList_count >= PERIOD_CALLLIST_SET) {
				ndp->period_callList_count = 0;
				period_call_index_list(ndp);/*由引用表所属规约周期上送;此处多余*/
			}
			if (ndp->tcp_heartBeat_count >= TCP_HEARTBEAT_SET) {
				ndp->tcp_heartBeat_count = 0;
				console_send_heartbeat(ndp);
			}
			if (ndp->tcp_timeOut_count >= TCP_TIMEOUT_SET) {
				ndp->tcp_timeOut_count = 0;
				console_tcp_timeout_check(ndp);
			}
		}
	}
}

static  void  console_tcp_timeout_check(struct MDL_CONSOLE_DATA *ndp)
{
  	struct   NET_DATA   *socket_p;
  	time_t	 my_time;
    
	socket_p=ndp->socket_first;
	while(socket_p!=NULL){
	  	my_time=sys_get_soft_timer()-socket_p->time_out;
	  	if((socket_p->socket_valid_flag==CM_YES)&&(socket_p->port==PORT_NO_DEBUG)){
	  		if(my_time>30){
				ts_close(socket_p->socket_id);
				CloseConsoleConnection(ndp,socket_p->f_ip,socket_p->port);
				console_clear_dataNumber(ndp,socket_p->f_ip,socket_p->port);
				socket_p->time_out=sys_get_soft_timer();    			
	    	}
	  	}
	  	socket_p=socket_p->next;
	} 
}
//找到报文头，获得一帧完整数据
static  int NET_tcp_recv(struct MDL_CONSOLE_DATA *ndp,struct  NET_DATA  *socket_p,u_char *buf,int len,u_int ip,u_int port)
{
  int   i,j;
  u_char    data_temp;  
  
	if(socket_p==NULL)  return -1;
	for(i=0;i<len;i++) {
	    data_temp=buf[i];
        if( socket_p->net_data.syn_head_rece_flag==CM_NO ) {
			socket_p->net_data.data[7]=data_temp;
			if( socket_p->net_data.data[0]==0x90 && socket_p->net_data.data[1]==0xeb && socket_p->net_data.data[6]==0x90 && socket_p->net_data.data[7]==0xeb ) {
				socket_p->net_data.syn_head_rece_flag=CM_YES;
				socket_p->net_data.recv_count=8;
				socket_p->net_data.recv_bytes=8+(int)socket_p->net_data.data[2]+
				(int)socket_p->net_data.data[3]*0x100+
				(int)socket_p->net_data.data[4]*0x10000+
				(int)socket_p->net_data.data[5]*0x1000000;
				if( socket_p->net_data.recv_bytes>=CONSOLE_MAX_MSG_LEN) {
					socket_p->net_data.data[0]=0;
					socket_p->net_data.data[1]=0;
					socket_p->net_data.data[6]=0;
					socket_p->net_data.data[7]=0;
					socket_p->net_data.syn_head_rece_flag=CM_NO;
					socket_p->net_data.recv_count=0;
					socket_p->net_data.recv_bytes=0;
				}
			}
			else  {
				for(j=0;j<7;j++) 
					socket_p->net_data.data[j]=socket_p->net_data.data[j+1];
			}
        }
        else if(socket_p->net_data.syn_head_rece_flag==CM_YES) {
			socket_p->net_data.data[socket_p->net_data.recv_count]=data_temp;
			socket_p->net_data.recv_count=socket_p->net_data.recv_count+1;
			if(socket_p->net_data.recv_count>=socket_p->net_data.recv_bytes) {
				console_check_dataNumber(ndp,&socket_p->net_data.data[0],socket_p->net_data.recv_bytes,socket_p);
				socket_p->net_data.data[0]=0;
				socket_p->net_data.data[1]=0;
				socket_p->net_data.data[6]=0;
				socket_p->net_data.data[7]=0;
				socket_p->net_data.syn_head_rece_flag=CM_NO;
				socket_p->net_data.recv_count=0;
				socket_p->net_data.recv_bytes=0;
			}
		}
  	}
  	
  	return(0);
}
//处理一帧完整数据
static void  console_check_dataNumber(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int len, struct  NET_DATA  *socket_p)
{
    struct   NEW_NET_PACKET *p;
    //int i;
    
    p=(struct NEW_NET_PACKET *)buf;
    if(p->reservel[1]==0)/*ASDU数据 */
    {
        console_deal_ASDU_msg(ndp,buf,len,socket_p);
        
    }
    else if(p->reservel[1]==1)/*DSDU数据 */
    {
        console_deal_DSDU_msg(ndp,buf,len,socket_p);        
    }
}

//static void  console_write_espacial_pipe_id(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int len,u_int ip,u_int port)
//{
//	int msgs;
//	u_char	msg_buf[300];
		
//	msg_buf[3]=LSB(LSW(ip));
//	msg_buf[2]=MSB(LSW(ip));
//	msg_buf[1]=LSB(MSW(ip));
//	msg_buf[0]=MSB(MSW(ip));
//	msg_buf[7]=LSB(LSW(port));
//	msg_buf[6]=MSB(LSW(port));
//	msg_buf[5]=LSB(MSW(port));
//	msg_buf[4]=MSB(MSW(port));
//	memcpy(&msg_buf[8],buf,len);
   	
//   	msgs= FBAppendElement(&ndp->espacial_cc, (char *)msg_buf, len+8);
//   	if (msgs < 0) {
//   		Console_printf("espacial_cc failed.len=%d ",len);
//   	}
//}

//static void  console_write_pipe_id(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int len,u_int ip,u_int port,u_short /board_addr)
//{
//	int msgs;
//	u_char	msg_buf[2148];
		
//	msg_buf[0]=MSB(MSW(ESPACIAL_MSG_ID));
//	msg_buf[1]=LSB(MSW(ESPACIAL_MSG_ID));
//	msg_buf[2]=MSB(LSW(ESPACIAL_MSG_ID));
//	msg_buf[3]=LSB(LSW(ESPACIAL_MSG_ID));
//	msg_buf[4]=MSB(MSW(ip));
//	msg_buf[5]=LSB(MSW(ip));
//	msg_buf[6]=MSB(LSW(ip));
//	msg_buf[7]=LSB(LSW(ip));
//	msg_buf[8]=MSB(MSW(port));
//	msg_buf[9]=LSB(MSW(port));
//	msg_buf[10]=MSB(LSW(port));
//	msg_buf[11]=LSB(LSW(port));
//	msg_buf[12]=MSB(board_addr);
//	msg_buf[13]=LSB(board_addr);
//	memcpy(&msg_buf[14],buf,len);
	
//	msgs= FBAppendElement(&ndp->pipe_cc, (char *)msg_buf, len+14);
//	if (msgs < 0) {
//   		Console_printf("sys_msgq_send pipe_id failed.");
//   	}
//}
static  void console_clear_dataNumber(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port)
{
  struct    NET_DATA *socket_p;
  
  socket_p=NET_search_socket(ndp,ip,port);
  if(socket_p==NULL) return;  
  socket_p->tcp_send_dataNumber=0;
}

static struct  NET_DATA *NET_insert_socket(struct MDL_CONSOLE_DATA *ndp,int socket_id,u_int f_ip,u_int port,u_int timeout)
{
	struct   NET_DATA  * socket_p;

	if(ndp->socket_num>CONS0LE_NET_CON_NUM) return NULL;
	socket_p=(struct NET_DATA * )malloc(sizeof(struct NET_DATA));
	if(socket_p==NULL){
		Console_printf("socket_p malloc error");
		return NULL;
	}
	ndp->socket_num++;
	socket_p->factory_addr=0;
	socket_p->dev_addr=0;
	socket_p->dev_addr_flag=CM_NO;
	socket_p->socket_id=socket_id;
	socket_p->socket_valid_flag=CM_NO;
	socket_p->port=port;
	socket_p->f_ip=f_ip;
	socket_p->timeout=timeout;  
	socket_p->next=NULL;
	socket_p->prev=NULL;
	socket_p->net_data.syn_head_rece_flag=CM_NO;
	socket_p->net_data.recv_count=0;
	socket_p->net_data.recv_bytes=0;
	socket_p->data_number=0;
	socket_p->dataNumber_flag=CM_NO;
	socket_p->tcp_send_err=0;
	socket_p->file.fp=NULL;
	socket_p->file.frm_no[0]=0;
	socket_p->file.frm_no[1]=0;
	socket_p->file.frsm=0;
	socket_p->file.size=0;
	//socket_p->file.current_fpos=NULL;
	memset(&socket_p->file.current_fpos,0,sizeof(fpos_t));
	socket_p->file.op_sta=CM_NO;
	socket_p->FileLenForDebug=0;
	if(ndp->socket_first==NULL){
		ndp->socket_first=socket_p;
	}
	else{
		socket_p->next=ndp->socket_first;
		ndp->socket_first->prev=socket_p;
		ndp->socket_first=socket_p;
	}
	return socket_p;
}

static struct  NET_DATA *NET_search_socket(struct MDL_CONSOLE_DATA *ndp,u_int f_ip,u_int port)
{
  struct   NET_DATA  * socket_p;

	socket_p=ndp->socket_first;
	while(socket_p!=NULL ){
		if((socket_p->f_ip==f_ip)&&(socket_p->port==port)) {
			return  socket_p;
		}
		socket_p=socket_p->next;
	}
	return  NULL;
}

static  struct  NET_DATA  *NET_search_socket_by_port(struct MDL_CONSOLE_DATA *ndp,u_int port)
{
  	struct   NET_DATA  * socket_p;
	socket_p=ndp->socket_first;
	while( socket_p!=NULL ){
		if((socket_p->port==port)&&(socket_p->socket_valid_flag==CM_YES)){
			return  socket_p;
		}
		socket_p=socket_p->next;
	}
	return  NULL;
}

static void    console_deal_ASDU_msg(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length, struct NET_DATA *socket_p)/*处理组态对通用分类的ASDU的召唤 */
{
    u_char cot,fun,inf;
    u_short dev_addr,temp;
    u_char  send_buf[2048];        /*1024转存asdu10*/
    int return_id;
    struct  SB_HEAD sb_head;
    struct  EXT_HEAD    *ext_asdu_p;
    struct  NEW_NET_PACKET *net_p;
    struct  ASDU10 *asdu10_p;
    struct  ASDU6 *asdu6_p;
	int		i;
	u_int ip; 
	u_int port;
  	struct  SYS_TIME t;
  	u_short boardcard_addr;

  	//socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;    
	ip = socket_p->f_ip;
	port = socket_p->port;
    if(length==28){/*心跳报文*/
    	socket_p->time_out=sys_get_soft_timer();
    	return;
    }
    net_p=(struct  NEW_NET_PACKET*)mes;
	dev_addr=net_p->destination_dev_addr[0]+net_p->destination_dev_addr[1]*256;
	boardcard_addr=(u_short)net_p->reservel[0];
	if((mes[NET_PACKET_LEN]==21)||(mes[NET_PACKET_LEN]==10)){
	    asdu10_p=(struct ASDU10 *)&mes[NET_PACKET_LEN];
		//asdu_type=asdu10_p->asdu_type;
	    cot=asdu10_p->cot;
	    fun=asdu10_p->fun;
	    inf=asdu10_p->inf;
		printf("asdu =%d  asdutype=%d cot=%d,fun=%d inf=%d \n", net_p->reservel[1], mes[NET_PACKET_LEN],cot,fun,inf);
	    if((cot==42)&&(fun==254)&&(inf==240)){          	/*召唤全部的组的标题:此时即为开始监视装置*/
	        log_watch_db_dev_inf(ndp,1,dev_addr,ip,port);
	    }
	    else if((cot==9)&&(fun==254)&&(inf==245)){       	/*开始总查询:此时打开监视装置*/
	        log_watch_db_dev_inf(ndp,1,dev_addr,ip,port);
	        for(i=0;i<ndp->register_dev_num;i++){
	        	if(ndp->register_dev_addr[i]==dev_addr)		/*已有此装置*/
	        		break;		
	        }
	        if(i==ndp->register_dev_num){					/*没有此装置*/
	        	ndp->register_dev_addr[i]=dev_addr;
	        	ndp->register_dev_num++;					/*对开始总查询的装置组件周期地逐装置逐组号地对六遥进行主动召唤*/
	        }
		}
	    else if((cot==10)&&(fun==254)&&(inf==245)){       	/*终止总查询:此时即为关闭监视装置*/
	        log_watch_db_dev_inf(ndp,3,dev_addr,ip,port);	/*on_watch_flag=CM_NO*/
	        return;
	    }
	    sb_head.source_app_id=ndp->app_id;
	    sb_head.source_task_id=ndp->task_id;
	    sb_head.destination_app_id=RDB_APP_ID;
	    sb_head.destination_task_id=1;
	    
	    ext_asdu_p=(struct EXT_HEAD *)send_buf;
	    ext_asdu_p->source_factory_addr[0]=net_p->source_factory_addr[1];
	    ext_asdu_p->source_factory_addr[1]=net_p->source_factory_addr[0];
	    ext_asdu_p->source_dev_addr[0]=net_p->source_dev_addr[1];
	    ext_asdu_p->source_dev_addr[1]=net_p->source_dev_addr[0];
	    ext_asdu_p->destination_factory_addr[0]=net_p->destination_factory_addr[1];
	    ext_asdu_p->destination_factory_addr[1]=net_p->destination_factory_addr[0];
	    ext_asdu_p->destination_dev_addr[0]=net_p->destination_dev_addr[1];
	    ext_asdu_p->destination_dev_addr[1]=net_p->destination_dev_addr[0];
		ext_asdu_p->return_id[0]=LSB(LSW(port));
		ext_asdu_p->return_id[1]=MSB(LSW(port));
		ext_asdu_p->return_id[2]=LSB(MSW(port));
		ext_asdu_p->return_id[3]=MSB(MSW(port));		/*回复是在EXT_HEAD结构头里*/
		ext_asdu_p->cpu_no=0xff;
		ext_asdu_p->sec_no=0xfe;
		ext_asdu_p->reserve[0]=0;						/*库里要*/
		ext_asdu_p->reserve[1]=0;
		return_id=ip;									/*回复时在DISPATCH_TOP_RESP结构头里*/
	    if( (sizeof(struct EXT_HEAD *)+length-NET_PACKET_LEN)>2048 )
			return;
	    memcpy(&send_buf[sizeof(struct EXT_HEAD)],&mes[NET_PACKET_LEN],length-NET_PACKET_LEN);
	    rdb_proc_dispatch_top(&sb_head,return_id,length-28+sizeof(struct EXT_HEAD),send_buf);       /*调数据库异步接口 发 asdu10给数据库*/
    }
  else if(mes[NET_PACKET_LEN]==6)
  {
  	asdu6_p=(struct ASDU6 *)&mes[NET_PACKET_LEN];
		
		if((boardcard_addr==0xff)||(boardcard_addr+1==sys_board_addr))
		{
			temp=(u_short)(asdu6_p->time[1])*256+(u_short)(asdu6_p->time[0]);
			t.msecond=temp%1000;
			t.second=temp/1000;
			t.minute=asdu6_p->time[2];
			t.hour=asdu6_p->time[3];
			t.day=asdu6_p->time[4];
			t.month=asdu6_p->time[5];
			t.year=asdu6_p->time[6]+1900;
			
	  		Console_printf("time set: %04d-%02d-%02d  %02d:%02d:%02d %03d ",t.year,t.month,t.day,t.hour,t.minute,t.second,t.msecond);							
			sys_set_time(&t);
		}
  }
}

static void log_watch_dev_state_inf(struct MDL_CONSOLE_DATA *ndp,int fig,u_int ip,u_int port)
{/*fig=1:增加一个被监视的装置，fig=-1：删除被监视一个装置，fig=0:清除全部的被监视装置*/

    struct    WATCH_DEV_STATE  *rhp;         /*维护装置在不在监视状态*/

    rhp=ndp->watch_dev_state_head;
    switch(fig){
        case 1:
            while(rhp!=NULL){
                if((rhp->ip==ip)&&(rhp->port==port)){
	            	rhp->on_watch_flag=CM_YES;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
	            rhp=(struct WATCH_DEV_STATE *) malloc(sizeof(struct WATCH_DEV_STATE));
	            rhp->prev=NULL;
	            rhp->next=NULL;
	            rhp->ip=ip;
	            rhp->port=port;
	            rhp->on_watch_flag=CM_YES;
	            if(ndp->watch_dev_state_head==NULL) ndp->watch_dev_state_head=rhp;
	            else  {
					rhp->next=ndp->watch_dev_state_head;
					ndp->watch_dev_state_head->prev=rhp;
					ndp->watch_dev_state_head=rhp;		/*加到链头 最快*/
  	            }
	        }      
        	break;
        case -1:/*删除一个装置*/
            while(rhp!=NULL){
                if((rhp->ip==ip)&&(rhp->port==port)){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_dev_state_head) ndp->watch_dev_state_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_dev_state_head){
						      rhp->next->prev=NULL;
						      ndp->watch_dev_state_head=rhp->next;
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
        case 0:
            while(rhp!=NULL){
             	ndp->watch_dev_state_head=rhp->next;
                free(rhp);
                rhp=ndp->watch_dev_state_head;
            }
            break;
         case 2:/*清除此IP监视的全部装置*/
           while(rhp!=NULL){
                if(rhp->ip==ip){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_dev_state_head) ndp->watch_dev_state_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_dev_state_head){
						      rhp->next->prev=NULL;
						      ndp->watch_dev_state_head=rhp->next;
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
    return;
}

static void log_watch_db_dev_inf(struct MDL_CONSOLE_DATA *ndp,int fig,u_short addr,u_int ip,u_int port)     /*登记组态按装置监视实时库*/
{/*fig=1:增加一个被监视的装置，fig=-1：删除被监视一个装置，fig=0:清除全部的被监视装置*/

    struct    WATCH_DB_DEV  *rhp;         /*维护装置在不在监视状态*/
	int i;
    rhp=ndp->watch_db_dev_head;
    switch(fig){
        case 1:/*增加一个被监视装置*/
            while(rhp!=NULL){
                if((rhp->dev_addr==addr)&&(rhp->ip==ip)&&(rhp->port==port)){
	            	rhp->on_watch_flag=CM_YES;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
	            rhp=(struct WATCH_DB_DEV *) malloc(sizeof(struct WATCH_DB_DEV));/*无*/
	            rhp->prev=NULL;
	            rhp->next=NULL;
	            rhp->dev_addr=addr;
	            rhp->ip=ip;
	            rhp->port=port;
	            rhp->on_watch_flag=CM_YES;
	            rhp->group_num=0;
	            for(i=0;i<6;i++){
	            	rhp->sixY_group[i]=0;
	            }
	            if(ndp->watch_db_dev_head==NULL) ndp->watch_db_dev_head=rhp;
	            else  {
					rhp->next=ndp->watch_db_dev_head;
					ndp->watch_db_dev_head->prev=rhp;
					ndp->watch_db_dev_head=rhp;		/*加到链头 最快*/
  	            }
	        }      
        	break;
        case -1:/*删除一个装置*/
            while(rhp!=NULL){
                if((rhp->dev_addr==addr)&&(rhp->ip==ip)&&(rhp->port==port)){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_db_dev_head) ndp->watch_db_dev_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_db_dev_head){
						      rhp->next->prev=NULL;
						      ndp->watch_db_dev_head=rhp->next;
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
        case 0:/*清除全部的装置*/
            while(rhp!=NULL){
             	ndp->watch_db_dev_head=rhp->next;
                free(rhp);
                rhp=ndp->watch_db_dev_head;
            }
            break;
        case 2:/*清除此IP监视的全部装置*/
           while(rhp!=NULL){
                if(rhp->ip==ip){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_db_dev_head) ndp->watch_db_dev_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_db_dev_head){
						      rhp->next->prev=NULL;
						      ndp->watch_db_dev_head=rhp->next;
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
        case 3:/*置位一个装置(暂且不从链上删除hu)*/
            while(rhp!=NULL){
                if((rhp->dev_addr==addr)&&(rhp->ip==ip)&&(rhp->port==port)){
                    rhp->on_watch_flag=CM_NO;
                    break;
                }
                rhp=rhp->next;
            }
            break;
        default:
        	break;
    }
    return;
}

static void     log_watch_index_list(struct MDL_CONSOLE_DATA *ndp,int fig,u_int return_id,u_int return_id_1,u_short boardcard_addr,u_char port_type,u_char port_no,
				u_char list_no,u_short start_no,u_short point_num,u_int ip,u_int port)
{
    struct WATCH_INDEX_LIST_DATA *rhp,*temp_rhp;

	sys_sem_take(&(ndp->console_watch_list_SEM), WAIT_FOREVER, 0);
    rhp=ndp->watch_index_list_head;
    switch(fig){
        case    1:
            while(rhp!=NULL){
                if( (rhp->return_id==return_id)&&(rhp->return_id_1==return_id_1) ){
	                rhp->boardcard_addr=boardcard_addr;
	                rhp->list_no=list_no;
	                rhp->start_no=start_no;
					rhp->point_num=point_num;
	                rhp->port_type=port_type;
	                rhp->port_no=port_no;
					rhp->ip=ip;
					rhp->port=port;
	            	rhp->on_watch_flag=CM_YES;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
                rhp=(struct WATCH_INDEX_LIST_DATA *)malloc(sizeof(struct WATCH_INDEX_LIST_DATA));
                rhp->prev=NULL;
                rhp->next=NULL;
                rhp->return_id=return_id;
                rhp->return_id_1=return_id_1;
                rhp->boardcard_addr=boardcard_addr;
                rhp->list_no=list_no;
                rhp->start_no=start_no;
				rhp->point_num=point_num;
                rhp->port_type=port_type;
                rhp->port_no=port_no;
				rhp->ip=ip;
				rhp->port=port;
	            rhp->on_watch_flag=CM_YES;
                if(ndp->watch_index_list_head==NULL) ndp->watch_index_list_head=rhp;
                else  {
					rhp->next=ndp->watch_index_list_head;
					ndp->watch_index_list_head->prev=rhp;
					ndp->watch_index_list_head=rhp;		/*加到链头 最快*/
                }
            }
            break;
        case    -1:
            while(rhp!=NULL){
                if((rhp->return_id==return_id)&&(rhp->return_id_1==return_id_1)){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_index_list_head) ndp->watch_index_list_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_index_list_head){
						      rhp->next->prev=NULL;
						      ndp->watch_index_list_head=rhp->next;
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
            while(rhp!=NULL){
            	ndp->watch_index_list_head=rhp->next;
                free(rhp);
                rhp=ndp->watch_index_list_head;
            }
            break;
        case	2:/*注销该IP的所有引用表*/
            while(rhp!=NULL){
                if(rhp->return_id==return_id){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_index_list_head) ndp->watch_index_list_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_index_list_head){
						      rhp->next->prev=NULL;
						      ndp->watch_index_list_head=rhp->next;
						}
						else  {
						      rhp->prev->next=rhp->next;
						      rhp->next->prev=rhp->prev;
						}
					}
					temp_rhp=rhp;
					rhp=rhp->next;
					free(temp_rhp);
					continue;
                }
                rhp=rhp->next;
            }
         	break;
        case    3:
            while(rhp!=NULL){
                if( (rhp->return_id==return_id)&&(rhp->return_id_1==return_id_1) ){
	            	rhp->on_watch_flag=CM_NO;
                    break;
                }
                rhp=rhp->next;
            }
            break;
        default:
            break;  
    }
    
    sys_sem_give(&(ndp->console_watch_list_SEM));
   return;
}

static struct WATCH_INDEX_LIST_DATA *search_watch_index_list_with_user_id(struct MDL_CONSOLE_DATA *ndp,u_int return_id,u_int return_id_1)
{/*只用ip作为return_id找*/
    struct WATCH_INDEX_LIST_DATA *rhp;
    
    rhp=ndp->watch_index_list_head;
    while(rhp!=NULL){
        if((rhp->return_id==return_id)&&(rhp->return_id_1==return_id_1))   return rhp;
        rhp=rhp->next;
    }
    return NULL;
}

static void log_watch_port_msg(struct MDL_CONSOLE_DATA *ndp,int fig,u_char board_addr,u_char port_type,u_char port_no,u_short dev_addr,u_int ip,u_int port)     /* 登记dsdu1报文监视 */
{
    struct WATCH_PORT_MSG_DATA *rhp;
    
    rhp=ndp->watch_port_msg_head;
    switch(fig){
        case    1:
            while(rhp!=NULL){
                if((rhp->boardcard_addr==board_addr)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)
                &&(rhp->dev_addr==dev_addr)&&(rhp->ip==ip)&&(rhp->port==port)){		/* 全匹配 */
                    rhp->boardcard_addr=board_addr;
                    rhp->port_type=port_type;
                    rhp->port_no=port_no;
                    rhp->dev_addr=dev_addr;
                    rhp->ip=ip;
                    rhp->port=port;
                    rhp->on_watch_flag=CM_YES;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
                rhp=(struct WATCH_PORT_MSG_DATA *)malloc(sizeof(struct WATCH_PORT_MSG_DATA));
                rhp->prev=NULL;
                rhp->next=NULL;
                rhp->boardcard_addr=board_addr;
                rhp->dev_addr=dev_addr;
                rhp->port_type=port_type;
                rhp->port_no=port_no;
				rhp->ip=ip;
				rhp->port=port;
               	rhp->on_watch_flag=CM_YES;
                if(ndp->watch_port_msg_head==NULL) ndp->watch_port_msg_head=rhp;
			 	else	{
					rhp->next=ndp->watch_port_msg_head;
					ndp->watch_port_msg_head->prev=rhp;
					ndp->watch_port_msg_head=rhp;		/*加到链头 最快*/
				}
                
            }
            break;
        case    -1:		/*释放掉内存*/
            while(rhp!=NULL){
                if((rhp->boardcard_addr==board_addr)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)
                &&(rhp->dev_addr==dev_addr)&&(rhp->ip==ip)&&(rhp->port==port)){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_port_msg_head) ndp->watch_port_msg_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_port_msg_head){
						      rhp->next->prev=NULL;
						      ndp->watch_port_msg_head=rhp->next;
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
            	ndp->watch_port_msg_head=rhp->next;
                free(rhp);
                rhp=ndp->watch_port_msg_head;
            }
            break;
        case 2:/*清除此IP监视的全部端口*/
           while(rhp!=NULL){
                if(rhp->ip==ip){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_port_msg_head) ndp->watch_port_msg_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_port_msg_head){
						      rhp->next->prev=NULL;
						      ndp->watch_port_msg_head=rhp->next;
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
    return;	
}

static void log_watch_protocol_msg(struct MDL_CONSOLE_DATA *ndp,int fig,u_char board_addr,u_char port_type,u_char port_no,u_int ip,u_int port)     /* dsdu16规约信息打印 */
{
    struct WATCH_PROTOCOL_MSG_DATA *rhp;
    
    rhp=ndp->watch_protocol_msg_head;
    switch(fig){
        case    1:
            while(rhp!=NULL){
                if((rhp->boardcard_addr==board_addr)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)
                &&(rhp->ip==ip)&&(rhp->port==port)){		/* 全匹配 */
                    rhp->boardcard_addr=board_addr;
                    rhp->port_type=port_type;
                    rhp->port_no=port_no;
                    rhp->ip=ip;
                    rhp->port=port;
                    rhp->on_watch_flag=CM_YES;
                    break;
                }
                rhp=rhp->next;
            }
            if(rhp==NULL){
                rhp=(struct WATCH_PROTOCOL_MSG_DATA *)malloc(sizeof(struct WATCH_PROTOCOL_MSG_DATA));
                rhp->prev=NULL;
                rhp->next=NULL;
                rhp->boardcard_addr=board_addr;
                rhp->port_type=port_type;
                rhp->port_no=port_no;
				rhp->ip=ip;
				rhp->port=port;
               	rhp->on_watch_flag=CM_YES;
                if(ndp->watch_protocol_msg_head==NULL) ndp->watch_protocol_msg_head=rhp;
			 	else	{
					rhp->next=ndp->watch_protocol_msg_head;
					ndp->watch_protocol_msg_head->prev=rhp;
					ndp->watch_protocol_msg_head=rhp;		/*加到链头 最快*/
				}
                
            }
            break;
        case    -1:		/*释放掉内存*/
            while(rhp!=NULL){
                if((rhp->boardcard_addr==board_addr)&&(rhp->port_type==port_type)&&(rhp->port_no==port_no)
                &&(rhp->ip==ip)&&(rhp->port==port)){
					if(rhp->next==NULL){		/*链尾*/
						if(rhp==ndp->watch_protocol_msg_head) ndp->watch_protocol_msg_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_protocol_msg_head){/*链首*/
						      rhp->next->prev=NULL;
						      ndp->watch_protocol_msg_head=rhp->next;
						}
						else  {		/*中间*/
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
            	ndp->watch_protocol_msg_head=rhp->next;
                free(rhp);
                rhp=ndp->watch_protocol_msg_head;
            }
            break;
        case 2:/*清除此IP监视的全部装置*/
           while(rhp!=NULL){
                if(rhp->ip==ip){
					if(rhp->next==NULL){
						if(rhp==ndp->watch_protocol_msg_head) ndp->watch_protocol_msg_head=NULL;
						else  rhp->prev->next=NULL;
					}
					else {
						if(rhp==ndp->watch_protocol_msg_head){
						      rhp->next->prev=NULL;
						      ndp->watch_protocol_msg_head=rhp->next;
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
    return;	
}

static void console_deal_DSDU_msg(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,struct NET_DATA *socket_p)/*length:mes数据长度，mes[]包括网络报头在内的完整网络数据包 */
{
    u_int 	len,return_id,answerlen,destination_app_id;
    int     fig;
    char 	answer_debug[100];
    u_char  boardcard_addr,port_type,port_no;
    u_short dev_addr;
    //struct  strstream * strp;
    //struct  MDL_CONSOLE_RESP_DATA *rdb_resp_data;
    struct  NEW_NET_PACKET *p;
    struct  MUL_BOARDCARD_STRUCT  *rhp;
    struct  DSDU1_DOWN	*dsdu1_p;
    struct  DSDU16_DOWN *dsdu16_p;
	u_int ip;u_int port;
 
  	//socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
	ip = socket_p->f_ip;
	port = socket_p->port;
    if(length==28){/*心跳报文*/
    	socket_p->time_out=sys_get_soft_timer();
    	return;
    }
   	p=(struct NEW_NET_PACKET *)mes;
    len=p->length[0]+p->length[1]*0x100+p->length[2]*0x10000+p->length[3]*0x1000000;
    if(len!=length-8)	return;
    boardcard_addr=p->reservel[0];
	printf("dsdu =%d  asdutype=%d \n", p->reservel[1], mes[NET_PACKET_LEN]);
    switch( mes[NET_PACKET_LEN] )
    {
        case    MY_WATCH_DATA:						/*1 通信报文监视*/
            if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,boardcard_addr+1))==NULL){
            	return;
            }
			dsdu1_p=(struct  DSDU1_DOWN	*)&mes[NET_PACKET_LEN];
			if(dsdu1_p->command==0) fig=1;
			if(dsdu1_p->command==1) fig=-1;			/*关闭 释放*/
			port_type=dsdu1_p->port_type;
			port_no=dsdu1_p->port_no;
			dev_addr=dsdu1_p->dev_addr[0]+dsdu1_p->dev_addr[1]*256;
			log_watch_port_msg(ndp,fig,boardcard_addr+1,port_type,port_no,dev_addr,ip,port);
			return_id=ip;
			if(fig==1){								/*此处只打开，关闭用心跳判断网络连接状态*/
				mdl_board_manage_itf_a_send_data(ndp->app_id,ndp->task_id,rhp->app_id,1,return_id,&mes[NET_PACKET_LEN],len-20);
			}
            break;
        case    MY_RESET:   						/*2 远程复位所有板卡*/
            sprintf(answer_debug,"%d>>[CONSOLE]:\trestart CMU\n",sys_board_addr);
            answerlen=strlen(answer_debug);
            SendDebugInfToConsole(ndp,110,(u_char *)answer_debug,answerlen,ip,port);
			if((NET_search_socket_by_port(ndp,PORT_NO_CCU)!=NULL)&&(port==PORT_NO_DEBUG)){
				Console_printf("restart is forbidden ");
				return;								/*组态工具在连接不允许复位*/
			}
			
			sys_reset();
			break;
        case    MY_STRCMD:  						/*3 字符串命令*/
            deal_dsdu3(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
            break;
        case    MY_FOPEN:   										/*4 openfile*/
            if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,boardcard_addr+1))==NULL){
            	Console_printf("dsdu4 can't find board [0]=%d",boardcard_addr);
            	return;
            }
            if(mes[NET_PACKET_LEN+1]==1) socket_p->file_RW_state=FILE_READ_STATE;
            else socket_p->file_RW_state=FILE_WRITE_STATE;
           	if( (boardcard_addr+1==sys_board_addr)||(socket_p->file_RW_state==FILE_READ_STATE) ){/*本板卡或读文件 用nfs在第本板卡读*/
           		deal_dsdu4(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
           	}
            else{
            	destination_app_id=rhp->app_id;
				mdl_board_manage_itf_send_file_data(ndp->app_id,ndp->task_id, destination_app_id,1,ip,port,&mes[NET_PACKET_LEN],len-20);
        	}
            break;
        case    MY_READY:   										/*5 读文件就绪的命令:StartTransFileDataToConsole*/
            if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,boardcard_addr+1))==NULL){
            	Console_printf("dsdu5 can't find board [0]=%d",boardcard_addr);
            	return;
            }
            if((boardcard_addr+1==sys_board_addr)||(socket_p->file_RW_state==FILE_READ_STATE)){
            	deal_dsdu5(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
            }
            else{
				destination_app_id=rhp->app_id;
				mdl_board_manage_itf_send_file_data(ndp->app_id,ndp->task_id, destination_app_id,1,ip,port,&mes[NET_PACKET_LEN],len-20);            	
            }
            break;              
        case    MY_FDATA:   										/*6 文件传输，向下:FileTransClm*/
            if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,boardcard_addr+1))==NULL){
            	Console_printf("dsdu6 can't find board [0]=%d",boardcard_addr);
            	return;
            }
            if((boardcard_addr+1==sys_board_addr)||(socket_p->file_RW_state==FILE_READ_STATE)){
	          	deal_dsdu6(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
        	}
        	else{
        		if(boardcard_addr+1>SYS_BOARD_NUM){
	            	Console_printf("can't find board [%d]",boardcard_addr+1);
            	}
				destination_app_id=rhp->app_id;
				mdl_board_manage_itf_send_file_data(ndp->app_id,ndp->task_id, destination_app_id,1,ip,port,&mes[NET_PACKET_LEN],len-20);       	
        	}
            break;
        case    MY_FCLOSE:  										/*7 关闭文件命令:AnswerFileCloseCmd*/
            if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,boardcard_addr+1))==NULL){
            	Console_printf("dsdu7 can't find board [0]=%d",boardcard_addr);
            	return;
            }
            if((boardcard_addr+1==sys_board_addr)||(socket_p->file_RW_state==FILE_READ_STATE)){
             	deal_dsdu7(ndp,ip,port);
            }
        	else{
            	if(boardcard_addr+1>SYS_BOARD_NUM){
            		Console_printf("board No overflow %d ",boardcard_addr);
            	}
				destination_app_id=rhp->app_id;
				mdl_board_manage_itf_send_file_data(ndp->app_id,ndp->task_id, destination_app_id,1,ip,port,&mes[NET_PACKET_LEN],len-20);       	
        	}
            break;
        case    MY_DIR: 					/*dsdu8*/
            deal_dsdu8(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
            break;
        case    MY_RENAME:					/*dsdu9*/
            RenameFile(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
            break;
        case    MY_DELETE:					/*dsdu10*/
			Csl_DeleteFile(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
            break;  
        case    MY_WATCH_INDEX:				/*监视引用表 dsdu12*/
            //console_write_espacial_pipe_id(ndp,mes,length,ip,port);
			deal_dsdu12(ndp, mes, length, ip, port);
            break;
        case    MY_PASS:											/*dsdu14*/
            CheckPassword(ndp,&mes[NET_PACKET_LEN],ip,port);    	/*口令验证*/
            break;
        case    MY_WATCH_PROTOCOL:                          		/*16 规约信息监视命令，直接发到对应的板卡管理组件*/
            if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,boardcard_addr+1))==NULL)
				return;
			dsdu16_p=(struct  DSDU16_DOWN *)&mes[NET_PACKET_LEN];
			if(dsdu16_p->command==0) fig=1;
			if(dsdu16_p->command==1) fig=-1;						/*关闭 释放*/
			port_type=dsdu16_p->port_type;
			port_no=dsdu16_p->port_no;
			log_watch_protocol_msg(ndp,fig,boardcard_addr+1,port_type,port_no,ip,port);
			return_id=ip;
			if(fig==1){												/*此处只打开，关闭用心跳判断网络连接状态*/
				mdl_board_manage_itf_a_send_data(ndp->app_id,ndp->task_id,rhp->app_id,1,return_id,&mes[NET_PACKET_LEN],len-20);
			}
	        break;
        case	MY_PORT_INF:										/*17 召唤组态配置信息*/
			if (socket_p->console_pass_ok == CM_YES) {
				if (socket_p->port == PORT_NO_DEBUG) {
					SendPortInfToConsole(ndp, ip, port);
				}
			}
			break;
        case	MY_DEVICE_INFO:									/*29 召唤装置描述信息*/
			if (socket_p->console_pass_ok == CM_YES) {
				if (socket_p->port == PORT_NO_DEBUG) {
					deal_dsdu29(ndp, mes, length, ip, port);
				}
			}
			break;
        case	MY_PORT_DECS:										/*30 召唤端口描述信息*/
		    if(socket_p->console_pass_ok==CM_YES){
		    	if(socket_p->port==PORT_NO_DEBUG){
        			//console_write_espacial_pipe_id(ndp,mes,length,ip,port);
					deal_dsdu30(ndp, mes, length, ip, port);
		        }
		    }
        	break;
        case	MY_QUERY_RMCMD_RECORD:								/*18 查询远方命令*/
        	//console_write_espacial_pipe_id(ndp,mes,length,ip,port);
        	break;
        case	MY_QUERY_EVENT:										/*19 通用历史数据查询*/
        	//console_write_espacial_pipe_id(ndp,mes,length,ip,port);
        	break;
        case	MY_MANUAL_SET:										/*20 人工置数*/
        	deal_dsdu20(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);
        	break;
        case	MY_CLEAR_MANUAL_SET:								/*21 关闭人工置数*/
        	deal_dsdu21(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);        	
        	break;
        case	MY_CLEAR_ALL_MANUAL_SET:							/*22 所有人工置数关闭*/
        	deal_dsdu22(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);        	
        	break;        	
        case	MY_CLEAR_DEV_MANUAL_SET:							/*23 关闭一个装置所有条目人工置数*/
        	deal_dsdu23(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);        	
        	break;        	
        case	MY_CLEAR_LIST_MANUAL_SET:
        	deal_dsdu24(ndp,mes,length,ip,port);					/*24 关闭一个引用表的所有人工置数*/        	
        	break;        	
        case	MY_CALL_ALL_DEV_STATE:
        	deal_dsdu25(ndp,mes,length,ip,port);					/*25 查询所有装置状态*/        	
        	break;        	
        case	MY_CALL_ALL_LINK_STATE:
        	deal_dsdu26(ndp,mes,length,ip,port);					/*26 查询所有连接状态*/        	
        	break;        	
        case	MY_QUERY_WAVE_REPORT:
        	//console_write_espacial_pipe_id(ndp,&mes[0],length,ip,port);					/*27 查询历史波形记录*/        	
        	break;  
        case	MY_READ_TIME:
        	deal_dsdu28(ndp,&mes[NET_PACKET_LEN],len-20,ip,port);			/*28 读取装置当前时间*/    
        	break;
        case MY_READ_LOG:
        	
        	break;			    	
        default:
            break;
    }
}

static void deal_dsdu3(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	char 	cmdbuf[50];
	u_int 	return_id;
	char	answer_buf[100];
	int temp;
    struct  MUL_BOARDCARD_STRUCT  *rhp;
	int len;

	memcpy(cmdbuf,&mes[1],length-1);
	cmdbuf[length-1]='\0';
	if(length<=1) {
		return;
	}
 	if(sscanf(cmdbuf,"debug cpu%d",&temp)==1) {
 		if(temp<=4 && temp>=1)
 			ndp->str_cmd_current_board=temp;
 		else{
			answer_buf[0]=3;
			sprintf(&answer_buf[1],"no the board no %d\n",temp);
			len=strlen(answer_buf);
    		send_to_console(ndp,DSDU_DATA,sys_board_addr,(u_char *)answer_buf,len+2,ip,port);
 			return;
 		}
 	}
	else if(strcmp(cmdbuf,"debug")==0) {
		ndp->str_cmd_current_board=sys_board_addr;/*默认本板卡*/
	}
	
	if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,ndp->str_cmd_current_board))==NULL){
    	Console_printf("can't find board(%d) ",ndp->str_cmd_current_board);
    	return;
    }
    return_id=ip;
    
	mdl_board_manage_itf_a_send_data(ndp->app_id,ndp->task_id,rhp->app_id,1,return_id,&mes[0],length);
}


static  void    deal_dsdu8(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	int 	i,dir_len,k;
	u_int 	return_id;
	//int 	temp;
    struct  MUL_BOARDCARD_STRUCT  *rhp;
	char	send_buf[100];
	u_short	board_addr;
	char 	dirName[50],temp_name[50],temp_name1[50];
	char 	*name_ptr;
	board_addr=0;
	dir_len=mes[1];
	memcpy(dirName,&mes[2],dir_len);
	dirName[dir_len]='\0';
	Console_printf("dirName:%s\n ",dirName);
	for(i=0;i<strlen(dirName);i++){/*全变小写*/
		if(dirName[i]>=0x41 && dirName[i]<=0x5a){
			temp_name[i]=dirName[i]+32;
		}
		else temp_name[i]=dirName[i];
	}
	temp_name[strlen(dirName)]='\0';/*全小写*/
	strcpy(temp_name1,temp_name);	/*全小写*/
	if(strcmp(temp_name,"rcs9798")==0 || strcmp(temp_name,"<root>")==0){/*rcs9798*/
		//send_all_dir_to_console(ndp,ip,temp_name,strlen(temp_name)+1);
		return;
	}
	else if((k=strncmp(temp_name1,"rcs9798",7))==0){/* rcs9798//c2: rcs9798/c2:/other */
		name_ptr=temp_name1;
		for(i=0;i<strlen(temp_name1)-7;i++){
			if(temp_name1[7+i]!='/'){
				name_ptr=&temp_name1[7+i];
				break;
			}
		}
		strcpy(dirName,name_ptr);/*c2:/wave/wave0*/
		board_addr=dirName[1]-0x30;
	}
	else if((k=strncmp(temp_name1,"<root>",6))==0){/* <root>/c2: <root>/c2:/other */
		name_ptr=temp_name1;
		for(i=0;i<strlen(temp_name1)-6;i++){
			if(temp_name1[6+i]!='/'){
				name_ptr=&temp_name1[6+i];
				break;
			}
		}
		strcpy(dirName,name_ptr);/*c2:/wave/wave0*/
		board_addr=dirName[1]-0x30;
	}
	else if((k=strncmp(temp_name1,"tffs",4))==0){
		strcpy(dirName,temp_name1);
		board_addr=dirName[4]-0x30;
	}
	else{						/*c1: c1:/other*/
		strcpy(dirName,temp_name1);
		name_ptr=strchr(temp_name1,'/');
		if(name_ptr==NULL){
			if(strlen(temp_name1)<4){
				board_addr=temp_name1[1]-0x30;
			}
		}
		else{
			board_addr=*(name_ptr-2)-0x30;				
		}
	}
	send_buf[0]=8;
	send_buf[1]=strlen(dirName);
	memcpy(&send_buf[2],dirName,strlen(dirName));
	if((rhp=search_mdl_boardcard_with_boardcard_addr(ndp,board_addr))==NULL){
		Console_printf("Have no the Card%d\n",board_addr);
		return;
	}
	return_id=ip;
	mdl_board_manage_itf_a_send_data(ndp->app_id,ndp->task_id,rhp->app_id,1,return_id,(u_char *)send_buf,strlen(dirName)+2);
	
}

static void deal_dsdu12(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
    int 	num,len,len_o,j;
    int 	i,app_id;
    u_char 	list_no,kod,gdd0,gdd1,gdd2,addr[2];
    u_short boardcard_addr,start_no,point_num;
    u_char  send_buf[2048];        /*2048*/
    u_char  recv_buf[1024];
    int   	return_id,return_id_1,num_flag;
    struct  SB_HEAD sb_head;
    struct  NEW_NET_PACKET *p;
    struct  DSDU12_DOWN *dsdu12_down_p;
    struct  DSDU12_UP   *dsdu12_up_p;
    struct  INDEX_GDD_DATA *index_gdd_p;    /*数据库按引用表读的返回报文结构*/
	
    p=(struct NEW_NET_PACKET *)mes;
    boardcard_addr=(u_short)p->reservel[0];/*报文来回是从0开始*/
    len=p->length[0]+p->length[1]*0x100+p->length[2]*0x10000+p->length[3]*0x1000000;

    dsdu12_down_p=(struct DSDU12_DOWN *)&mes[NET_PACKET_LEN];
    dsdu12_up_p=(struct DSDU12_UP *)&send_buf[0];
    sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=ndp->task_id;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;

    app_id=sys_appid_segment+(boardcard_addr+1)*256+dsdu12_down_p->port_type*64+dsdu12_down_p->port_no+1;/*计算规约的app_id*/
    return_id=ip;				
    return_id_1=dsdu12_down_p->list_no*0x100000+app_id;	/**/
    index_gdd_p=(struct INDEX_GDD_DATA *)recv_buf;
    list_no=dsdu12_down_p->list_no;
    start_no=dsdu12_down_p->start_no[0]+dsdu12_down_p->start_no[1]*256;
    point_num=dsdu12_down_p->point_num[0]+dsdu12_down_p->point_num[1]*256;
    kod=dsdu12_down_p->kod;
    if(dsdu12_down_p->cmd==0){							/*打开*/
        log_watch_index_list(ndp,1,return_id,return_id_1,boardcard_addr+1,dsdu12_down_p->port_type,dsdu12_down_p->port_no,
        dsdu12_down_p->list_no,start_no,point_num,ip,port);/*组态登记监视的引用表*/
        rdb_proc_add_list_owner(&sb_head,ndp->app_id,ndp->task_id,return_id,app_id,dsdu12_down_p->list_no);  /*注册引用表*/
       	dsdu12_up_p->dsdu_type=12;
        dsdu12_up_p->cont=0;								/*后续位*/
        dsdu12_up_p->cot=dsdu12_down_p->cot;         		/*自发*/
        dsdu12_up_p->port_type=dsdu12_down_p->port_type;
        dsdu12_up_p->port_no=dsdu12_down_p->port_no;
        dsdu12_up_p->list_no=dsdu12_down_p->list_no;
        j=0;
        while(1){
            if(rdb_proc_read_list(&sb_head,app_id,list_no,start_no,point_num,kod,1024-20,&recv_buf[0])>=0){  /*返回的报文在recv_buf[]中*/
                dsdu12_up_p->start_no[0]=LSB(LSW(index_gdd_p->begin_no));
                dsdu12_up_p->start_no[1]=MSB(LSW(index_gdd_p->begin_no));
                dsdu12_up_p->point_num[0]=LSB((index_gdd_p->num)&0x007f);
                dsdu12_up_p->point_num[1]=MSB((index_gdd_p->num)&0x007f);
                num_flag=index_gdd_p->num;
				len=10;			len_o=18;					/*指向第一条的地址*/
				num=num_flag&0x007f;
				for(i=0;i<num;i++){
					addr[0]=recv_buf[len_o];				/*dev_addr[1]*/
									len_o++;
					addr[1]=recv_buf[len_o];				/*dev_addr[0]*/
									len_o++;
					send_buf[len]=addr[1];
					len++;
					send_buf[len]=addr[0];
					len++;	
					memcpy(&send_buf[len],&recv_buf[len_o],3);		/*gin[2] kod*/
					len+=3;		len_o+=3;
					gdd0=recv_buf[len_o];
								len_o++;
					gdd1=recv_buf[len_o];
								len_o++;
					gdd2=recv_buf[len_o];
								len_o++;	
					send_buf[len]=gdd0;
					len++;
					send_buf[len]=gdd1;
					len++;
					send_buf[len]=gdd2;
					len++;
					memcpy(&send_buf[len],&recv_buf[len_o],gdd1);	/*直接copy gid*/
					len+=gdd1;				len_o+=gdd1;
					if(len>1000){									/*原则上不会超长*/
						dsdu12_up_p->cont=1;
						//console_write_pipe_id(ndp,send_buf,len,ip,port,boardcard_addr+1);
						send_to_console(ndp, DSDU_DATA, boardcard_addr+1, send_buf, len, ip, port);
						break;										/*只送一部分*/
					} 
				}
				if( (num_flag&0x0080)==0){
					dsdu12_up_p->cont=0;							/*无后续*/
				}
				else{
					dsdu12_up_p->cont=1;
				}
            	//console_write_pipe_id(ndp,send_buf,len,ip,port,boardcard_addr+1);
				send_to_console(ndp, DSDU_DATA, boardcard_addr+1, send_buf, len, ip, port);
             	if( (num_flag&0x0080)==0 ) break;
              	start_no=index_gdd_p->begin_no+(u_short)(num_flag&0x007f);
              	if(point_num<=(u_short)(num_flag&0x007f))
				{
					break;
				}
                point_num-=(u_short)(num_flag&0x007f);
                if(point_num<=0) break;
            }
            else{
           		Console_printf("read index list err ");
           		break;
           	}
           	j++;
           	if(j>30) break;
        }
    }
    else{       /*关闭*/ 
        log_watch_index_list(ndp,3,return_id,return_id_1,boardcard_addr+1,dsdu12_down_p->port_type,dsdu12_down_p->port_no,dsdu12_down_p->list_no,
        					start_no,point_num,ip,port);/*置位*/
        rdb_proc_delete_list_owner(&sb_head,ndp->app_id,ndp->task_id,return_id,app_id, dsdu12_down_p->list_no);  /*向数据库注销引用表*/
    }
}


static  void deal_dsdu20(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)			/*人工置数*/
{
	//u_short dev_addr;
	struct DSDU20_DOWN *dsdu20_p;
	u_char buf_q[2048];
	u_char buf_r[2048];
	u_char send_buf[2048];/*dev0 dev1 gin0 gin1 kod 19 10 1 =18*0x3f=1134*/
	struct MANUAL_SET_DATA *  	manual_p;                                                                             
	struct MANUAL_SET_RESULT*	result_p;
    struct SB_HEAD sb_head;
	int set_num,result_num,num_temp;
	int i,len,len_s;
	u_char gdd1;
	//u_char boardcard_addr;
	u_char addr[2];

    sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=1;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;
	
	manual_p=(struct MANUAL_SET_DATA *)buf_q;/*sizeof(MANUAL_SET_DATA)*0x3f+sizeof(int)=1705*/
	result_p=(struct MANUAL_SET_RESULT*)buf_r;
	
	dsdu20_p=(struct DSDU20_DOWN *)mes;
	set_num=dsdu20_p->num;
	if(set_num>0x3f){
		Console_printf(" too many manual set items ");
		return;
	}
	if((sizeof(struct MANUAL_SET_DATA)+(set_num-1)*sizeof(struct MANUAL_SET_ENTRY) )>=2048){
		return;
	}
	manual_p->num=set_num;
	result_p->num=set_num;
	len=2;
	for(i=0;i<set_num;i++){
		addr[0]=mes[len];
					len++;
		addr[1]=mes[len];		
					len++;
		manual_p->set_entry[i].dev_addr=addr[0]+addr[1]*256;
		manual_p->set_entry[i].group_no=mes[len];
					len++;
		manual_p->set_entry[i].entry_no=mes[len];
					len++;
					len++;								/*kod*/
		manual_p->set_entry[i].gdd[0]=mes[len];
					len++;
		manual_p->set_entry[i].gdd[1]=mes[len];
					len++;
		manual_p->set_entry[i].gdd[2]=mes[len];
					len++;
		memcpy(&(manual_p->set_entry[i].gid[0]),&mes[len],manual_p->set_entry[i].gdd[1]);
		len+=manual_p->set_entry[i].gdd[1];
		if(len>2000){
			Console_printf("item length err ");
			return;
		}
	}
	if(rdb_proc_manual_set(&sb_head,manual_p,result_p)>=0){
		result_num=result_p->num;
		if(result_num!=set_num){
			Console_printf("item num err ");
			return;
		}
		send_buf[0]=20;						/*dsdu_type*/
		send_buf[1]=result_num;				/*num*/
		len=2;	len_s=2;
		num_temp=0;
		for(i=0;i<set_num;i++){
			send_buf[len_s]=mes[len];			/*dev_addr[0]*/
			len_s++;		len++;
			send_buf[len_s]=mes[len];			/*dev_addr[1]*/
			len_s++;		len++;
			send_buf[len_s]=mes[len];			/*group*/
			len_s++;		len++;
			send_buf[len_s]=mes[len];			/*entry*/
			len_s++;		len++;
			send_buf[len_s]=mes[len];			/*kod*/
			len_s++;		len++;
			send_buf[len_s]=(result_p->result[i])&0x01;/*RDB回答的是CM_YES CM_NO*/
			len_s++;
			//gdd0=mes[len];	len++;
			gdd1=mes[len];	len++;
			//gdd2=mes[len];	len++;
							len+=gdd1;
			num_temp++;
			if(len>=2000){
				send_buf[1]=num_temp;
				send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len_s,ip,port);
				return;
			}
		}
		send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len_s,ip,port);
	}
	else{
		Console_printf("manual set fail ");
		return;
	}
}

static  void deal_dsdu21(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)	/*关闭人工置数*/
{
	u_char 	result,group_no,entry_no;
    struct 	SB_HEAD sb_head;
	int 	i,len,len_s;
	u_short dev_addr;
	u_char ngd,kod;
	u_char clear_num;
	u_char send_buf[1024];
	//u_char boardcard_addr;
	u_char addr[2];

	sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=1;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;
	
	len=1;
	clear_num=mes[len];						/*条目*/
	len++;
	send_buf[0]=21;
	send_buf[1]=clear_num;
	len_s=2;
	ngd=0;
	for(i=0;i<clear_num;i++){
		addr[0]=mes[len];
		len++;
		addr[1]=mes[len];
		len++;
		dev_addr=addr[0]+addr[1]*256;
		group_no=mes[len];
		len++;
		entry_no=mes[len];
		len++;
		kod=mes[len];
		len++;				/*kod*/
		if (rdb_proc_manual_clear(&sb_head, dev_addr, group_no, entry_no, &result) >= 0) {
			send_buf[len_s] = addr[0];
			len_s++;
			send_buf[len_s] = addr[1];
			len_s++;
			send_buf[len_s] = group_no;
			len_s++;
			send_buf[len_s] = entry_no;
			len_s++;
			send_buf[len_s] = kod;
			len_s++;
			send_buf[len_s] = result & 0x01;
			len_s++;
			ngd++;
		}
		else{
			Console_printf("group:%d entry:%d reset item fail ",group_no,entry_no);
		}
	}
	send_buf[1]=ngd;
	send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],len_s,ip,port);
}

static  void deal_dsdu22(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)/*所有人工置数关闭*/
{
    struct 	SB_HEAD sb_head;
	//int len;
	u_char result;
	u_char send_buf[1024];
	//u_char boardcard_addr;

	sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=1;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;
	
	if(rdb_proc_manual_clear_all(&sb_head,&result)>=0){
		send_buf[0]=22;
		send_buf[1]=result&0x01;
		send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],2,ip,port);
	}
	else{
		Console_printf("manual set recover fail ");
	}
	
}

static  void deal_dsdu23(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)/*关闭一个装置所有条目人工置数*/
{
    struct 	SB_HEAD sb_head;
	//int 	len;
	u_char 	result;
	u_char 	send_buf[1024];
	u_short dev_addr;
	
	sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=1;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;

	dev_addr=mes[1]+mes[2]*256;
	if(rdb_proc_manual_clear_dev(&sb_head,dev_addr,&result)>=0){
		send_buf[0]=23;
		send_buf[1]=mes[1];
		send_buf[2]=mes[2];
		send_buf[3]=result&0x01;
		send_to_console(ndp,DSDU_DATA,sys_board_addr,&send_buf[0],4,ip,port);					
	}	
	else{
		Console_printf("device:%d manual set recover fail ",dev_addr);	
	}
}

static void	deal_dsdu24(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
    u_char boardcard_addr,port_type,port_no;
    struct  NEW_NET_PACKET *p;
	u_char 	result;
	u_char 	send_buf[1024];
	//int len;
	u_int app_id,list_no;
    struct 	SB_HEAD sb_head;

    p=(struct NEW_NET_PACKET *)mes;
    boardcard_addr=(u_short)p->reservel[0];/*报文来回是从0开始*/
    //len=p->length[0]+p->length[1]*0x100+p->length[2]*0x10000+p->length[3]*0x1000000;

 	sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=1;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;

	port_type=mes[NET_PACKET_LEN+1];
	port_no=mes[NET_PACKET_LEN+2];
    list_no=mes[NET_PACKET_LEN+3];
    app_id=sys_appid_segment+(boardcard_addr+1)*256+port_type*64+port_no+1;                               /*计算规约的app_id*/

	if(rdb_proc_manual_clear_list(&sb_head,app_id,list_no,&result)>=0){
		send_buf[0]=24;
		send_buf[1]=port_type;
		send_buf[2]=port_no;
		send_buf[3]=list_no;		
		send_buf[4]=result&0x01;
		send_to_console(ndp,DSDU_DATA,boardcard_addr+1,&send_buf[0],5,ip,port);					
	}	
	else{
		Console_printf("index list:%d manual set recover fail ",list_no);	
	}
   	
} 	
static void	deal_dsdu25(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	int fig;
	struct SB_HEAD sb_head;

	sb_head.source_app_id=ndp->app_id;
	sb_head.source_task_id=ndp->task_id;
	sb_head.destination_app_id=RDB_APP_ID;
	sb_head.destination_task_id=1;

	if(mes[NET_PACKET_LEN+1]==0) fig=1;
	if(mes[NET_PACKET_LEN+1]==1) fig=-1;			/*关闭 释放*/
	log_watch_dev_state_inf(ndp,fig,ip,port);
	if(fig==1){
		rdb_proc_get_all_dev_sta(&sb_head,4000);/*4s*/
	}
	else if(fig==-1){
		rdb_proc_get_all_dev_sta(&sb_head,0);/*4s*/		
	}
}

static void	deal_dsdu26(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	int fig;
    struct 	SB_HEAD sb_head;

	sb_head.source_app_id=ndp->app_id;
	sb_head.source_task_id=ndp->task_id;
	sb_head.destination_app_id=RDB_APP_ID;
	sb_head.destination_task_id=1;

	if(mes[NET_PACKET_LEN+1]==0) fig=1;
	if(mes[NET_PACKET_LEN+1]==1) fig=-1;			/*关闭 释放*/
	log_watch_dev_state_inf(ndp,fig,ip,port);
	if(fig==1){
		rdb_proc_get_all_conn_sta(&sb_head,4000);/*4s*/
	}
	if(fig==-1){
		rdb_proc_get_all_conn_sta(&sb_head,0);/*4s*/		
	}
}

static void deal_dsdu28(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	u_char	answer_buf[100];
	int len;
	struct  SYS_TIME t;
 	u_short temp;
  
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
	
	send_to_console(ndp,DSDU_DATA,sys_board_addr,answer_buf,len,ip,port);
	return;
}

static void SendDebugInfToConsole(struct MDL_CONSOLE_DATA *ndp,u_char alarmlevel,u_char * buf,int length,u_int ip,u_int port)/*将调试数据发送到组态工具 */
{/*输入的buf为DSDU中的调试数据部分,length为调试数据的长度（字节数） */
    u_int buf_len=500;
    u_char send_buf[500];
    int len;
    struct  DSDU2 *dsdu2_p;
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_net_sta==CM_NO)  return;          /*和组态工具通信中断 */

    len=length;											/* '\0' */
    if((length+3)>buf_len) len=buf_len-3;
    dsdu2_p=(struct DSDU2 *)send_buf;
    dsdu2_p->dsdu_type=2;
    dsdu2_p->alarm_level=alarmlevel;
    memcpy(&(dsdu2_p->data),buf,len);               	/*length=参数输入的buf中的字节数 */
    send_to_console(ndp,DSDU_DATA,sys_board_addr,send_buf,len+3,ip,port);
    return;
}

static  void    deal_dsdu4(struct MDL_CONSOLE_DATA *ndp,u_char *mes,u_short length,u_int ip,u_int port)/*dsdu4*/
{
    char temp_buf[15],debug_buf[100],temp_name[100],temp_name1[100],name[100],dir_name[100],file_name[100];//,temp_dir[100];
    u_int i,answerlen;
    char *strptr,*name_ptr;
  	struct    NET_DATA *socket_p;
  	u_char	flag;
  	
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_pass_ok==CM_NO)  return;
	ClearFileOPStatus(ndp,socket_p->f_ip,socket_p->port);		/* 清文件状态*/
    
    strcpy(temp_name,(char *)&mes[6]);
	strcpy(temp_name1,temp_name);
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
		if(strcmp(temp_name,"<root>")==0){	/* <root>/c2: <root>/c2:/other */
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
        strcpy(socket_p->file_name,name);       	  			/* c1:/other/12_56789.dat tffs1:/prog/vxworks */
	}
	else{														/*不含路径;默认第一个CPU板*/
	    //if((strcmp(name,"vxworks")==0)||(strcmp(name,"vxdll.dll")==0)){							/* vxworks */
	    if(strcmp(name,SYS_PROG_FILE_NAME)==0) {
	    	strcpy(socket_p->file_name,ndp->prog_path);				/* tffs1:/prog/ */
	        strcat(socket_p->file_name,name);       			/* tffs1:/prog/vxworks */
		}
	    //else if(strcmp(name,"ipaddr.ini")==0){					/* ipaddr.ini */
	    else if(strcmp(name,SYS_IP_FILE_NAME)==0){					/* ipaddr.ini */
	    	strcpy(socket_p->file_name,ndp->set_path);				/* tffs1:/set/ */
	        strcat(socket_p->file_name,name);       			/* tffs1:/set/ipaddr.ini */
		}
		//else if(strstr(name,".ini")!=NULL){						/* .ini 文件 */
	    else if(strstr(name,SYS_INI_FILE_NAME)!=NULL){
	    	strcpy(socket_p->file_name,ndp->ini_path);			/* tffs1:/ccu/ */
	        strcat(socket_p->file_name,name);       			/* tffs1:/ccu/rcs9798.ini_old */
		}
		//else if(strstr(name,".cfg")!=NULL){						/* .cfg 文件 */
	    else if(strstr(name,SYS_CFG_FILE_NAME)!=NULL){
	    	strcpy(socket_p->file_name,ndp->ini_path);				/* tffs1:/ccu/ */
	        strcat(socket_p->file_name,name);       			/* tffs1:/ccu/ccu_工程间隔.cfg */
		}
		else{													/*不含路径 则默认为c1:/other/*/
			sprintf(socket_p->file_name,SYS_CCU_BAK_PATH);
			strcat(socket_p->file_name,name);
		}
	}
	
    if(mes[1]==0){/*DSDU4的命令类型：写文件 */
    	strcpy(name,socket_p->file_name);						/* 对写tffs%d:的文件匹配 */
		strptr=strrchr(name,'/');
        strcpy(file_name,strptr+1);
        *(strptr+1)='\0';										/* tffs1:/bin/ */
        strcpy(dir_name,name);									/* vxworks */
        
    	flag=CM_YES;
		if(flag==CM_YES){
	        if(socket_p->file.fp!=NULL){
	        	fclose(socket_p->file.fp);
	        	socket_p->file.fp=NULL;
	        }
	        socket_p->file.fp=fopen(socket_p->file_name,"wb");
	        if(socket_p->file.fp==NULL){
	        	 socket_p->file.op_sta=0;
	             sprintf(debug_buf,"[CONSOLE]:  open '%s'fail ",socket_p->file_name);
	             answerlen=strlen(debug_buf);
	             SendDebugInfToConsole(ndp,113,(u_char *)debug_buf,answerlen,ip,port);
	        }
	        else{
	             socket_p->file.size=mes[2]+(((u_int)mes[3])<<8)+(((u_int)mes[4])<<16)+(((u_int)mes[5])<<24);
	             socket_p->file.op_sta=WRITING; 
	             socket_p->file.frm_no[0]=0;
	             socket_p->file.frm_no[1]=0;
	             socket_p->file.frsm=(int)(socket_p->file.fp);	/*文件状态积*/
	        }
    	}
    }
    else if(mes[1]==1){/*DSDU4的命令类型：读文件 */
        if(socket_p->file.fp!=NULL){
        	fclose(socket_p->file.fp);
        	socket_p->file.fp=NULL;
        }
        socket_p->file.size=sys_get_fileLen(socket_p->file_name);
        socket_p->file.fp=fopen(socket_p->file_name,"r");
        if((socket_p->file.fp==NULL)||(socket_p->file.size<0)){
             socket_p->file.op_sta=0;
             sprintf(debug_buf,"[CONSOLE]:  open '%s' fail ",socket_p->file_name);
             answerlen=strlen(debug_buf);
             SendDebugInfToConsole(ndp,113,(u_char *)debug_buf,answerlen,ip,port);
        }
        else {
             socket_p->file.op_sta=READING_READY;/*接下来准备接收组态下行的读就绪命令，然后再进入READING状态 */
             socket_p->file.frm_no[0]=0;
             socket_p->file.frm_no[1]=0;
             socket_p->file.frsm=(int)(socket_p->file.fp);
        }
    }
    
    temp_buf[0]=MY_FOPEN;                   /*dsdu_type=4*/
    if(socket_p->file.op_sta>0) {
        temp_buf[1]=1; 						/*文件打开成功*/
        socket_p->file.file_timeout_count=0;
    }
    else    temp_buf[1]=0;                  /*文件打开失败*/
    temp_buf[2]=(u_char)(socket_p->file.size);
    temp_buf[3]=(u_char)((socket_p->file.size)>>8);
    temp_buf[4]=(u_char)((socket_p->file.size)>>16);
    temp_buf[5]=(u_char)((socket_p->file.size)>>24);
    temp_buf[6]=(u_char)(socket_p->file.frsm);
    temp_buf[7]=(u_char)((socket_p->file.frsm)>>8);
    temp_buf[8]=(u_char)((socket_p->file.frsm)>>16);
    temp_buf[9]=(u_char)((socket_p->file.frsm)>>24);
    
    send_to_console(ndp,DSDU_DATA,sys_board_addr,(u_char *)temp_buf,10,ip,port);  /*回复组态文件读/写打开与否*/
}

static void deal_dsdu5(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port)/*dsdu5*/
{/*接收到组态工具的读就绪命令，将文件操作状态从READING_READY改为READING, */
    int frsm,answerlen;
    char *answer_debug;
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_pass_ok==CM_NO)  return;
    frsm=buf[1]+(((int)buf[2])<<8)+(((int)buf[3])<<16)+(((int)buf[4])<<24);
    if(socket_p->file.frsm!=frsm){
        answer_debug="[CONSOLE]:\tread file err: frsm err \n";
        answerlen=strlen(answer_debug);
        SendDebugInfToConsole(ndp,111,(u_char *)answer_debug,answerlen,ip,port);
        return;
    }
    if(buf[5]==1){/*准备就绪*/
        socket_p->file.file_timeout_count=0;
        if(socket_p->file.op_sta==READING_READY){
            socket_p->file.op_sta=READING;
            SendFileDataToConsole(ndp,ip,port);     /* 上装文件*/
        }
    }
    return;
}

static void SendFileDataToConsole(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port)/*负责组态工具要求上装文件时候发送文件数据 */
{
    u_int i;
    u_char * temp_buf;
    //u_char debug_buf[100];
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;

    if(socket_p->file.op_sta==READING){
        temp_buf=(u_char*)malloc(FDATABLOCKLENGTH+10);
        if(temp_buf==NULL){
        	Console_printf("SendFileDataToConsole malloc err");
        	return;
        }
        //fgetpos((FILE*)(socket_p->file.frsm),(socket_p->file.current_fpos));/*保存发送前的指针，如果此帧收不到确认，则用此指针恢复文件读的位置 */
        fgetpos((FILE*)(socket_p->file.frsm),&(socket_p->file.current_fpos));
        temp_buf[5]=1;
        for(i=0;i<FDATABLOCKLENGTH;i++){
            temp_buf[8+i]=(u_char)fgetc((FILE*)(socket_p->file.frsm));
            if(feof((FILE*)(socket_p->file.frsm))){/*到达文件尾部 */
                temp_buf[5]=0;
                break;
            }
        }
        temp_buf[0]=6;
        temp_buf[1]=(u_char)((socket_p->file.frsm));
        temp_buf[2]=(u_char)((socket_p->file.frsm)>>8);
        temp_buf[3]=(u_char)((socket_p->file.frsm)>>16);
        temp_buf[4]=(u_char)((socket_p->file.frsm)>>24);
        temp_buf[6]=socket_p->file.frm_no[0];
        temp_buf[7]=socket_p->file.frm_no[1];
        send_to_console(ndp,DSDU_DATA,sys_board_addr,temp_buf,8+i,ip,port);
        socket_p->FileLenForDebug=socket_p->FileLenForDebug+i;
        if(temp_buf!=NULL){
        	free(temp_buf);
        }
        socket_p->file.op_sta=READING_BUSY;
	}
    return;
}

static void deal_dsdu6(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port)/*组态写给装置文件(下装)dsdu6*/
{
    int frsm;
    u_int answerlen;
    char debug_buf[150];
    char *answer_debug;
    u_char* temp_buf;
    u_int buf_len=10;   
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_pass_ok==CM_NO)  return;
    if(socket_p->file.op_sta==CM_NO) return;
    
    if(socket_p->file.op_sta==WRITING){/*文件写操作 说明下来的此dsdu6为文件传帧*/
    	frsm=buf[1]+(((int)buf[2])<<8)+(((int)buf[3])<<16)+(((int)buf[4])<<24);
        if(socket_p->file.frsm!=frsm){/*检查文件状态积*/
            answer_debug="[CONSOLE]: frsm is not matched when write file,Download file is blocked! \n";
            answerlen=strlen(answer_debug);
            SendDebugInfToConsole(ndp,102,(u_char *)answer_debug,answerlen,ip,port);
            return;
        }
        temp_buf=(u_char *)malloc(buf_len);
        if(temp_buf==NULL){
        	Console_printf("deal_dsdu6 malloc err");
        	return;
        }
        if((socket_p->file.frm_no[0]==buf[6])&&(socket_p->file.frm_no[1]==buf[7])){/*检查数据段号 */
            //fgetpos((FILE*)frsm,(socket_p->file.current_fpos));						/*把当前文件指针位置存一下*/
            fgetpos((FILE*)frsm,&(socket_p->file.current_fpos));
            if(fwrite(&buf[8],1,(length-8),socket_p->file.fp)==(length-8)){
              temp_buf[5]=1;
                socket_p->file.frm_no[0]++;							/*数据段号加1*/
                if(socket_p->file.frm_no[0]==0){
                    socket_p->file.frm_no[1]++;
                }
                socket_p->FileLenForDebug=socket_p->FileLenForDebug+(length-8);
                socket_p->file.file_timeout_count=0;
            }
            else{
                //fsetpos((FILE*)frsm,(socket_p->file.current_fpos));/*如果接收失败，则保持写入本帧数据前的指针，等待组态重传 */
                fsetpos((FILE*)frsm,&(socket_p->file.current_fpos));
                temp_buf[5]=0;
                sprintf(debug_buf,"\n\b[CONSOLE]:\treceive file err <<--- No.%d frame data block err ",(buf[6]+(((u_short)buf[7])<<8)));
                answerlen=strlen(debug_buf);
                SendDebugInfToConsole(ndp,103,(u_char *)debug_buf,answerlen,ip,port);
            }
        }
        else{
            temp_buf[5]=0;										/*如果接受到的数据段号和本机记录的数据段号不一致，则回传输失败 */
            sprintf(debug_buf,"\n\b[CONSOLE]:\treceive file err !CMU No. %d,tool No. %d ",(socket_p->file.frm_no[0]+(((u_short)socket_p->file.frm_no[1])<<8)),(buf[6]+(((u_short)buf[7])<<8)));
            answerlen=strlen(debug_buf);
            SendDebugInfToConsole(ndp,104,(u_char *)debug_buf,answerlen,ip,port);
            
        }
        temp_buf[0]=6;
        temp_buf[1]=(char)frsm;
        temp_buf[2]=(char)(frsm>>8);
        temp_buf[3]=(char)(frsm>>16);
        temp_buf[4]=(char)(frsm>>24);
        temp_buf[6]=buf[6];
        temp_buf[7]=buf[7];
        send_to_console(ndp,DSDU_DATA,sys_board_addr,temp_buf,8,ip,port);
        if((buf[5]==0)&&(temp_buf[5]==1)){						/*没有后续，并且最后一帧数据接受正确 */
            socket_p->file.op_sta=WRT_READY_CLOSE;
        }
        if(temp_buf!=NULL){
        	free(temp_buf);
        }
    }
    else if(socket_p->file.op_sta==READING_BUSY){/*已经将文件数据发出，处理组态工具的确认 *//*文件读操作：即上位机的接收到数据回答hu*/
        frsm=buf[1]+(((int)buf[2])<<8)+(((int)buf[3])<<16)+(((int)buf[4])<<24);
        if(socket_p->file.frsm!=frsm){
            answer_debug="[CONSOLE]:\tanswer file err \n"; /*是否需要关闭文件重新再传? hu*/
            answerlen=strlen(answer_debug);
            SendDebugInfToConsole(ndp,113,(u_char *)answer_debug,answerlen,ip,port);
            return;
        }
        if((socket_p->file.frm_no[0]==buf[6])&&(socket_p->file.frm_no[1]==buf[7])){
            if(buf[5]==1){
                if(feof((FILE*)(socket_p->file.frsm))){/*已经收到读文件的最后一帧确认回答 */
                    socket_p->file.op_sta=RAD_READY_CLOSE;
                    return;
                }
                socket_p->file.frm_no[0]++;
                if(socket_p->file.frm_no[0]==0)  socket_p->file.frm_no[1]++;
                socket_p->file.file_timeout_count=0;
            }
            else {                               		/*上一帧没发成功，文件指针移还原到上帧*/
                //fsetpos((FILE*)frsm,(socket_p->file.current_fpos));
                fsetpos((FILE*)frsm,&(socket_p->file.current_fpos));
            }
            socket_p->file.op_sta=READING;           	/*READING_BUSY=>READING*/
        }
        else{
            sprintf(debug_buf,"\n%d>>\b[CONSOLE]:\tread file err! CMU No. %d tool No. %d ",sys_board_addr,(socket_p->file.frm_no[0]+(((u_short)socket_p->file.frm_no[1])<<8)),(buf[6]+(((u_short)buf[7])<<8)));
            answerlen=strlen(debug_buf);
            SendDebugInfToConsole(ndp,113,(u_char *)debug_buf,answerlen,ip,port);
        }
        SendFileDataToConsole(ndp,ip,port);     /*文件传输*/
    }
    return;
}

static void deal_dsdu7(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port)/*回答“文件关闭”命令 */
{
    char answer_debug[100];
    u_int answerlen;
  	struct    NET_DATA *socket_p;
	//FILE	*fp;
	
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;

    if(socket_p->console_pass_ok==CM_NO)  return;
    if(socket_p->file.op_sta==WRT_READY_CLOSE){
        ClearFileOPStatus(ndp,ip,port);
        socket_p->file.file_timeout_count=0;
        AnswerACKNAK(ndp,ACK,ip,port);
        
        
        
    }
    else if(socket_p->file.op_sta==RAD_READY_CLOSE){
        ClearFileOPStatus(ndp,ip,port);
        socket_p->file.file_timeout_count=0;
        AnswerACKNAK(ndp,ACK,ip,port);
   }
    else{
        sprintf(answer_debug,"[CONSOLE]:  terminate operation fail !\n");
        answerlen=strlen(answer_debug);
        SendDebugInfToConsole(ndp,113,(u_char *)answer_debug,answerlen,ip,port);
        AnswerACKNAK(ndp,ACK,ip,port);
    }

    return;
}

static void RenameFile(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port)
{
    char debug_buf[100];
    u_int answerlen;
    char oldname[40],newname[40],string[40];
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_pass_ok==CM_NO)  return;
    if(socket_p->file.op_sta==CM_NO){
        strncpy(string,(char *)&buf[3],buf[1]);         /*buf[1]是旧文件名长度 */
        sprintf(oldname,"c1:/%s",string);
        strncpy(string,(char *)&buf[3+buf[1]],buf[2]);  /*buf[2]是新文件名长度 */
        sprintf(newname,"c1:/%s",string);
        if(rename(oldname,newname)==CM_OK){
            AnswerACKNAK(ndp,ACK,ip,port);
            sprintf(debug_buf,"\n\b[CONSOLE]:\tfile '%s' rename '%s'!",oldname,newname);
            answerlen=strlen(debug_buf);
            SendDebugInfToConsole(ndp,108,(u_char *)debug_buf,answerlen,ip,port);

            return;
        }
    }
    AnswerACKNAK(ndp,NAK,ip,port);
    return;
}

static void Csl_DeleteFile(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int length,u_int ip,u_int port)/*删除文件 */
{
    char debug_buf[100];
    u_int answerlen;
    char string[40];
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_pass_ok==CM_NO)  return;
    if(socket_p->file.op_sta==CM_NO){/*无其他文件操作 */
        sprintf(string,"c1:/%s",&buf[1]);
        if(remove(string)==CM_OK){
            AnswerACKNAK(ndp,ACK,ip,port);
            sprintf(debug_buf,"\nfile '%s' is deleted!",string);
            answerlen=strlen(debug_buf);
            SendDebugInfToConsole(ndp,109,(u_char *)debug_buf,answerlen,ip,port);
            return;
        }
    }
    AnswerACKNAK(ndp,NAK,ip,port);
    return;
}

static void AnswerACKNAK(struct MDL_CONSOLE_DATA *ndp,u_char fig,u_int ip,u_int port)/*发送ACK、NACK回答 */
{
    u_char temp_buf[2];
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_pass_ok==CM_NO)  return;
    temp_buf[0]=11;
    temp_buf[1]=fig;
    send_to_console(ndp,DSDU_DATA,sys_board_addr,temp_buf,2,ip,port);
    return;
}

static void ClearFileOPStatus(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port)/*清除文件操作的标志，恢复到初始状态 */
{
 	struct    NET_DATA *socket_p;
  	//u_char    answer_debug[100];
  	
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
 	
 	if(socket_p->file.fp!=NULL){
 		fclose(socket_p->file.fp);
 		socket_p->file.fp=NULL;
 	}
    socket_p->file.frm_no[0]=0;
    socket_p->file.frm_no[1]=0;
    socket_p->file.frsm=0;
    socket_p->file.size=0;
    //socket_p->file.current_fpos=NULL;
    memset(&socket_p->file.current_fpos,0,sizeof(fpos_t));
    socket_p->file.op_sta=CM_NO;
    socket_p->FileLenForDebug=0;
    return;
}

static void  console_accept_task(struct  MDL_CONSOLE_DATA *ndp)
{
    u_int  client_addr_length,optval,socket_id,id,msgs;
    struct   sockaddr_in   pclient_addr,serv_addr;
    struct   linger        op;
    u_char   buf[20];
    u_int    temp;

    client_addr_length=sizeof(struct sockaddr_in);
    memset((u_char *)&serv_addr,0, sizeof(serv_addr));/*将缓冲区清零 */
    serv_addr.sin_family=AF_INET;
    serv_addr.sin_port=htons(PORT_NO_CCU);              /*PORT_NO_DEBUG=7000, */
    serv_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    socket_id=socket(AF_INET,SOCK_STREAM,0); 
    if(socket_id<0 )  {
        Init_printf("console Socket failed");
        exit(0);
    }
    optval=1;
    setsockopt(socket_id,SOL_SOCKET,SO_KEEPALIVE,(char *)&optval,sizeof(optval));
    optval=1;
    setsockopt(socket_id,IPPROTO_TCP,TCP_NODELAY,(char *)&optval,sizeof(optval));
    if( bind(socket_id,(struct sockaddr *)&serv_addr,sizeof(serv_addr))<0 ) {
        ts_close (socket_id);
        Init_printf("console bind failed\n");
        exit(0);
    }
    if( listen(socket_id,2)<0 ) {
        ts_close (socket_id);
        Init_printf("console listen failed\n");
        exit(0);
    }
    while(1) {
        id=accept(socket_id,(struct sockaddr *)&pclient_addr,&client_addr_length);
        if(id<0) 
			Console_printf("console accept failed\n");
        else {
                op.l_onoff=1;
                op.l_linger=0;
                setsockopt(id,SOL_SOCKET,SO_LINGER,(char *)&op,sizeof(op));
                optval=CM_TRUE;
                ioctl(id,FIONBIO,(int)&optval);
                
                buf[0]=LSB(LSW(id));
                buf[1]=MSB(LSW(id));
                buf[2]=LSB(MSW(id));
                buf[3]=MSB(MSW(id));
                //temp=HTONL(pclient_addr.sin_addr.s_addr);                   
                temp=NTOHL(pclient_addr.sin_addr.s_addr); // zxf
                buf[4]=LSB(LSW(temp));
                buf[5]=MSB(LSW(temp));
                buf[6]=LSB(MSW(temp));
                buf[7]=MSB(MSW(temp));          
                temp=PORT_NO_CCU;                   
                buf[8]=LSB(LSW(temp));
                buf[9]=MSB(LSW(temp));
                buf[10]=LSB(MSW(temp));
                buf[11]=MSB(MSW(temp));    
				
                msgs= FBAppendElement(&ndp->socket_cc, (char *)buf, 12);
				
                if(msgs<0) { 
                    ts_close(id);
                    Console_printf("sys_msgq_send socket_cc failed.");
                }
                      
        }
        sleep(2);
       }
}
static void  console_accept_7001_task(struct  MDL_CONSOLE_DATA *ndp)
{
    int  optval,socket_id,id,msgs;
    struct   sockaddr_in   pclient_addr,serv_addr;
    struct   linger        op;
    u_char   buf[20];
    u_int    temp;
	u_int client_addr_length;
    
    client_addr_length=sizeof(struct sockaddr_in);
    memset((u_char *)&serv_addr,0, sizeof(serv_addr));/*将缓冲区清零 */
    serv_addr.sin_family=AF_INET;
    serv_addr.sin_port=htons(PORT_NO_DEBUG);              /*PORT_NO_DEBUG=7001, */
    serv_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    socket_id=socket(AF_INET,SOCK_STREAM,0); 
    if(socket_id<0 )  {
        Init_printf("console Socket failed\n");
        exit(0);
    }
    optval=1;
    setsockopt(socket_id,SOL_SOCKET,SO_KEEPALIVE,(char *)&optval,sizeof(optval));
    optval=1;
    setsockopt(socket_id,IPPROTO_TCP,TCP_NODELAY,(char *)&optval,sizeof(optval));
	op.l_onoff=1;
	op.l_linger=0;
	setsockopt(socket_id,SOL_SOCKET,SO_LINGER,(char *)&op,sizeof(op));
    if( bind(socket_id,(struct sockaddr *)&serv_addr,sizeof(serv_addr))<0 ) {
        ts_close (socket_id);
        Init_printf("console bind failed\n");
        exit(0);
    }
    if( listen(socket_id,2)<0 ) {
        ts_close (socket_id);
        Init_printf("console listen failed\n");
        exit(0);
    }
    while(1) {
        id=accept(socket_id,(struct sockaddr *)&pclient_addr,&client_addr_length);
        if(id<0) Console_printf("console accept failed\n");
        else {
    		optval=1;
    		setsockopt(id,IPPROTO_TCP,TCP_NODELAY,(char *)&optval,sizeof(optval));
            op.l_onoff=1;
            op.l_linger=0;
            setsockopt(id,SOL_SOCKET,SO_LINGER,(char *)&op,sizeof(op));
            optval=CM_TRUE;
            ioctl(id,FIONBIO,(int)&optval);
            
            buf[0]=LSB(LSW(id));
            buf[1]=MSB(LSW(id));
            buf[2]=LSB(MSW(id));
            buf[3]=MSB(MSW(id));
            //temp=HTONL(pclient_addr.sin_addr.s_addr);                   
            temp=NTOHL(pclient_addr.sin_addr.s_addr); // zxf
            buf[4]=LSB(LSW(temp));
            buf[5]=MSB(LSW(temp));
            buf[6]=LSB(MSW(temp));
            buf[7]=MSB(MSW(temp));          
            temp=PORT_NO_DEBUG;                   
            buf[8]=LSB(LSW(temp));
            buf[9]=MSB(LSW(temp));
            buf[10]=LSB(MSW(temp));
            buf[11]=MSB(MSW(temp));          
            
			//show_hexmsg("7001", buf, 12);
            msgs= FBAppendElement(&ndp->socket_cc, (char *)buf, 12);
            if(msgs<0) { 
                ts_close(id);
                Console_printf("sys_msgq_send socket_cc failed.");
            }
        }
        sleep(2);
       }
}

static  void console_send_tcp(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int length, struct NET_DATA *socket_p)
{
	u_int source_ip;
	//struct   NET_DATA       *socket_p;
	
	source_ip=0xffffffff;
	//socket_p=NET_search_socket(ndp,ip,port);
	if(socket_p==NULL) return;
	
	if(socket_p->socket_valid_flag==CM_YES ) {         
		if( sys_tcp_send_data(socket_p->socket_id,buf,length,ndp->con_no,socket_p->f_ip,source_ip,0)==-1){
			Console_printf("TCP data tcp_send_err:%d %x\n",socket_p->tcp_send_err,errno);
			socket_p->tcp_send_err++;
			usleep(200000);
		}
		else {
			socket_p->tcp_send_err=0;
			socket_p->tcp_send_dataNumber++;
		}
	}
}

static void console_send_heartbeat(struct MDL_CONSOLE_DATA *ndp)
{
	u_int source_ip;
	u_char send_buf[28];
	struct   NET_DATA       *socket_p;
    struct   NEW_NET_PACKET *p;

     source_ip=0xffffffff;
	socket_p=ndp->socket_first;
	while(socket_p!=NULL){
        p=(struct NEW_NET_PACKET *)(send_buf);
        p->first_flag[0]=0x90;
        p->first_flag[1]=0xeb;
        p->second_flag[0]=0x90;
        p->second_flag[1]=0xeb; 
        p->source_factory_addr[0]=0;
        p->source_factory_addr[1]=0;
        p->source_dev_addr[0]=LSB(sys_9798_addr);
        p->source_dev_addr[1]=MSB(sys_9798_addr);
        p->destination_factory_addr[0]=0;
        p->destination_factory_addr[1]=0;
        p->destination_dev_addr[0]=0;
        p->destination_dev_addr[1]=0;   
	   	p->data_number[0]=LSB(socket_p->tcp_send_dataNumber);
	   	p->data_number[1]=MSB(socket_p->tcp_send_dataNumber);
        p->device_type[0]=43;
        p->device_type[1]=0;
        p->device_state[0]=0;
        p->device_state[1]=0;           
        p->first_route_addr[0]=0;
        p->first_route_addr[1]=0;
        p->last_route_addr[0]=0;
        p->last_route_addr[1]=0;
        p->reservel[0]=(u_char)sys_board_addr-1;
        p->reservel[1]=ASDU_DATA;
        p->length[0]=20;
        p->length[1]=0;
        p->length[2]=0;
        p->length[3]=0;

		if( (socket_p->socket_valid_flag==CM_YES)&&(socket_p->port==PORT_NO_DEBUG)&&(socket_p->console_pass_ok==CM_YES)) {        
			if( sys_tcp_send_data(socket_p->socket_id,send_buf,28,ndp->con_no,socket_p->f_ip,source_ip,0)==-1) {
				Console_printf("TCp heart tcp_send_err:%d %x",socket_p->tcp_send_err, errno);
				usleep(200000);
			}
			else {
				socket_p->tcp_send_err=0;
				socket_p->tcp_send_dataNumber++;
			}
		}
		socket_p=socket_p->next;
	}
}
static void CloseConsoleConnection(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port)
{
    int  i,app_id;
    u_char send_buf[10]; 
    struct SB_HEAD sb_head;
    struct WATCH_INDEX_LIST_DATA *rhp;
  	struct   NET_DATA *socket_p;
    struct MUL_BOARDCARD_STRUCT  *bhp;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    socket_p->tcp_send_err=0;
    socket_p->socket_valid_flag=CM_NO;
	if(socket_p->port==PORT_NO_DEBUG) ndp->socket_flag_num--;
    socket_p->console_net_sta=CM_NO;
    socket_p->pass_time_count=0;

    sb_head.source_app_id=ndp->app_id;
    sb_head.source_task_id=1;
    sb_head.destination_app_id=RDB_APP_ID;
    sb_head.destination_task_id=1;

    socket_p->tcp_send_dataNumber=0;
    log_watch_db_dev_inf(ndp,2,0,ip,port);          		/*本组件注销所有在监视的装置*/
    log_watch_index_list(ndp,2,ip,2,3,4,5,6,7,8,ip,port);  	/*本组件注销此IP所有在监视的引用表*/
	log_watch_port_msg(ndp,2,3,4,5,6,ip,port);
	log_watch_protocol_msg(ndp,2,3,4,5,ip,port);
	log_watch_dev_state_inf(ndp,2,ip,port);
	rdb_proc_get_all_dev_sta(&sb_head,0);/*4s*/		
	rdb_proc_get_all_conn_sta(&sb_head,0);/*4s*/		

	if(ndp->socket_flag_num==0){
		sys_print_console_ready = 0;
		send_buf[0]=255;
		send_buf[1]=255;	
	    bhp=ndp->mul_boardcard_head;
	    while(bhp!=NULL){
			mdl_board_manage_itf_a_send_data(ndp->app_id,ndp->task_id,bhp->app_id,1,ip,send_buf,2);
	        bhp=bhp->next;
	    }
	}

	ndp->register_dev_num=0;							/*周期召唤也停止*/
    rhp=ndp->watch_index_list_head;         			/*向数据库注销所有的引用表*/
    i=0;
    while(rhp!=NULL){
    	if(rhp->ip==ip){								/*向数据库销此IP监视的所有引用表*/
	    	app_id=sys_appid_segment+rhp->boardcard_addr*256+rhp->port_type*64+rhp->port_no+1;   
	        rdb_proc_delete_list_owner(&sb_head,ndp->app_id,ndp->task_id,rhp->return_id,app_id,rhp->list_no); 
			Console_printf(" rdb_proc_delete_list_owner\n");
		}
		rhp=rhp->next; 
		i++;
		if(i>10) break;
    }
    ClearFileOPStatus(ndp,ip,port);
}

static void     register_mdl_boardcard_inf(struct MDL_CONSOLE_DATA *ndp,u_int source_app_id,u_int source_task_id,u_char boardcard_addr)/*各板卡管理组件向本组态注册后用此函数登记*/
{
    struct MUL_BOARDCARD_STRUCT  *rhp,*rhp_last;
    //taskLock();
    sys_sem_take(&(ndp->console_watch_list_SEM), WAIT_FOREVER, 0);
    rhp=ndp->mul_boardcard_head;
    while(rhp!=NULL){
        if(rhp->boardcard_addr==boardcard_addr ) {		/*已有*/
            rhp->app_id=source_app_id;
            rhp->task_id=source_task_id;
            break;
        }
        rhp=rhp->next;
    }
	if(rhp==NULL){
	    rhp=(struct MUL_BOARDCARD_STRUCT *) malloc(sizeof(struct MUL_BOARDCARD_STRUCT));
	    if(rhp==NULL){
	    	//Console_printf("malloc MUL_BOARDCARD_STRUCT error");
    		sys_sem_give(&(ndp->console_watch_list_SEM));
	    	return;
	    }
	    ndp->register_board_num++;
	    rhp->next=NULL;
	    rhp->app_id=source_app_id;
	    rhp->task_id=source_task_id;
	    rhp->boardcard_addr=boardcard_addr;
	    if(ndp->mul_boardcard_head==NULL) ndp->mul_boardcard_head=rhp;
	    else  {
	        rhp_last=ndp->mul_boardcard_head;
	        while(rhp_last->next!=NULL) rhp_last=rhp_last->next;
	        rhp_last->next=rhp;                                 /*加到链尾*/
	    }
	}
    sys_sem_give(&(ndp->console_watch_list_SEM));
}

static struct MUL_BOARDCARD_STRUCT  * search_mdl_boardcard_with_app_id(struct MDL_CONSOLE_DATA *ndp,u_int source_app_id)/*用于管理组件上传dsdu1用app_id找对就的板卡地址上发*/
{
    struct MUL_BOARDCARD_STRUCT  *rhp;
    rhp=ndp->mul_boardcard_head;
    while(rhp!=NULL){
        if(rhp->app_id==source_app_id ) {/*已有*/
            return rhp;
        }
        rhp=rhp->next;
    }
    //if(rhp==NULL)
        return NULL;    
}

static struct MUL_BOARDCARD_STRUCT  * search_mdl_boardcard_with_boardcard_addr(struct MDL_CONSOLE_DATA *ndp,u_short boardcard_addr)/*用于下发dsdu1时找对应组件的app_id*/
{
    struct MUL_BOARDCARD_STRUCT  *rhp;
    rhp=ndp->mul_boardcard_head;
    while(rhp!=NULL){
        if(rhp->boardcard_addr==boardcard_addr ) {/*已有*/
            return rhp;
        }
        rhp=rhp->next;
    }
/*    if(rhp==NULL)*/
        return NULL;    
}

static void SendPassword(struct MDL_CONSOLE_DATA *ndp, struct NET_DATA *socket_p)/*组态工具建立TCP连接后RCS9798主动发送口令*/
{
    //u_int str_len=10;
    //struct   NEW_NET_PACKET *p;
    u_char   send_buf[10];
    struct DSDU14 *dsdu14_p;
  	//struct    NET_DATA *socket_p;
  
  	//socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_net_sta==CM_NO) return;
   
    dsdu14_p=(struct DSDU14 *)send_buf;
    socket_p->console_pass=rand();
    dsdu14_p->dsdu_type=14;
    dsdu14_p->pass[0]=(u_char)socket_p->console_pass;
    dsdu14_p->pass[1]=(u_char)(socket_p->console_pass>>8);
    dsdu14_p->pass[2]=(u_char)(socket_p->console_pass>>16);
    dsdu14_p->pass[3]=(u_char)(socket_p->console_pass>>24);
    send_to_console(ndp,DSDU_DATA,0,send_buf,5, socket_p->f_ip, socket_p->port);
    
    return;
}

static void CheckPassword(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int ip,u_int port)/*验证组态工具建立TCP连接后的口令tang*/
{
    unsigned char i,j,k,pass[4],report_buf[2];
    char	debug_buf[50];
    unsigned int temp,recepass,result,num,answerlen;
  	struct    NET_DATA *socket_p;
  
  	socket_p=NET_search_socket(ndp,ip,port);
  	if(socket_p==NULL) return;
    if(socket_p->console_net_sta==CM_NO) return;
    pass[3]=(u_char)(socket_p->console_pass>>24);
    pass[2]=(u_char)(socket_p->console_pass>>16);
    pass[1]=(u_char)(socket_p->console_pass>>8);
    pass[0]=(u_char)socket_p->console_pass;
    temp=pass[3]|(pass[2]<<8)|(pass[1]<<16)|(pass[0]<<24);
   	if(port==PORT_NO_DEBUG){
	    temp=temp+0xdc73;
	}
	else temp=temp+0xab09;
    pass[3]=(u_char)(temp>>24);
    pass[2]=(u_char)(temp>>16);
    pass[1]=(u_char)(temp>>8);
    pass[0]=(u_char)temp;
    num=pass[0]+pass[1]+pass[2]+pass[3];
    num=num&0x0f;
    j=0;k=0;
    result=0;
    for(i=0;i<=num;i++){
        if(temp>=0x80000000) j=1;
        else j=0;
        temp=temp<<1;
        temp=temp+k;
        k=j;
        result=result^temp;
    }
    recepass=buf[1]+(((u_int)buf[2])<<8)+(((u_int)buf[3])<<16)+(((u_int)buf[4])<<24);
    report_buf[0]=15;/*DSDU type*/
    if(recepass==result){
        report_buf[1]=1;					/*成功*/
        socket_p->console_pass_ok=CM_YES;		/*口令通过置位*/
        socket_p->pass_time_count=0;
    }
    else{
        report_buf[1]=0;
        socket_p->console_pass_ok=CM_NO;
        sprintf(debug_buf,"\n%d>>\b[CONSOLE]:\t invalid password !",sys_board_addr);
        answerlen=strlen(debug_buf);
        SendDebugInfToConsole(ndp,113,(u_char *)debug_buf,answerlen,ip,port);
    }
    send_to_console(ndp,DSDU_DATA,0,report_buf,2,ip,port);
}

static	void form_dummy_dev_inf(struct MDL_CONSOLE_DATA *ndp,u_char *buf,u_int *len)
{

	buf[0]=4;							/*板卡号*/
	buf[1]=2;							/*串口数*/

	buf[2]=1;							/*串口号*/
	if(sys_language_flag==1){
		strcpy((char *)&buf[3],"COM1");			/*串口描述*/
	}
	else
	{
		strcpy((char *)&buf[3],"串口1");			/*串口描述*/
	}
	buf[13]=4;							/*装置数*/
	buf[14]=LSB(65530);					/*装置地址*/
	buf[15]=MSB(65530);					/*装置地址*/
	buf[16]=LSB(65531);					/*装置地址*/
	buf[17]=MSB(65531);					/*装置地址*/
	buf[18]=LSB(65532);					/*装置地址*/
	buf[19]=MSB(65532);					/*装置地址*/
	buf[20]=LSB(65533);				/*装置地址*/
	buf[21]=MSB(65533);				/*装置地址*/
	buf[22]=0;							/*引用表数*/	
	buf[23]=2;							/*串口号*/
	if(sys_language_flag==1)
	{
		strcpy((char *)&buf[24],"COM2");			/*串口描述*/
	}
	else
	{
		strcpy((char *)&buf[24],"串口2");			/*串口描述*/
	}
	buf[32]=0;							/*装置数*/
	buf[33]=0;							/*引用表数*/	
	buf[34]=0;							/*网口数*/
	*len=35;
}

static void	SendPortInfToConsole(struct MDL_CONSOLE_DATA *ndp,u_int ip,u_int port)/*调用每个板卡同步接口*/
{
	int j,board_num;
	u_int len;
	u_char send_buf[2048];
	u_char recv_buf[2048];
	u_char buf[100];
	struct MUL_BOARDCARD_STRUCT  *rhp;

	sys_console_list_data.console_list_num=0;
	
	send_buf[0]=17;						/*dsdu_type*/	
	send_buf[1]=ndp->register_board_num;/*已注册的板卡数*/
	if(ndp->register_board_num>4){
		Console_printf(" register_board_num err!");
		return;
	}
    j=2;
    board_num=0;
   	rhp=ndp->mul_boardcard_head;
	while(rhp!=NULL){
		if(mdl_boardcard_get_port_inf(ndp->app_id,ndp->task_id,rhp->app_id,1,rhp->boardcard_addr,&len,recv_buf)!=-1){/*同步接口取板卡的端口信息*/
			board_num++;
			if(len+j>2048){
				Console_printf("message is too long  length:%d!",len);
				break;
			}
			memcpy(&send_buf[j],recv_buf,len);
			j=j+len;
		}
		rhp=rhp->next;
	}
	if(ndp->register_board_num!=board_num){
		Console_printf("register_board_num err");
	}
	
	form_dummy_dev_inf(ndp,buf,&len);
	if(j+len>=2048){
		Console_printf("message is too long  j:%d!",j);
		return;
	}
	send_buf[1]=board_num+1;	
	memcpy(&send_buf[j],buf,len);
	j=j+len;
	
	//console_write_pipe_id(ndp,send_buf,j,ip,port,ndp->boardcard_addr);
	send_to_console(ndp, DSDU_DATA, ndp->boardcard_addr, send_buf, j, ip, port);
}

//static	void form_dummy_dev_inf_ext(struct MDL_CONSOLE_DATA *ndp,u_char *buf,int *len)
//{
//	int i;
//	
//	i=0;
//
//	buf[i++]=4;							/*板卡号*/
//	buf[i++]=2;							/*串口数*/
//
//	buf[i++]=1;							/*串口号*/
//	if(sys_language_flag==1)strcpy((char *)&buf[i],"COM1");			/*串口描述*/
//	else strcpy((char *)&buf[i],"串口1");			/*串口描述*/
//	i+=40;
//	buf[i++]=3;							/*装置数*/
//	buf[i++]=LSB(65530);					/*装置地址*/
//	buf[i++]=MSB(65530);					/*装置地址*/
//	if(sys_language_flag==1)strcpy((char *)&buf[i],"Virtual Device for device state");			/*串口描述*/
//	else strcpy((char *)&buf[i],"状态信息虚装置");			/*串口描述*/
//	i+=40;
//	buf[i++]=LSB(65531);					/*装置地址*/
//	buf[i++]=MSB(65531);					/*装置地址*/
//	if(sys_language_flag==1)strcpy((char *)&buf[i],"Vitual Device for Synthesized Info");			/*串口描述*/
//	else strcpy((char *)&buf[i],"复合信息虚装置");			/*串口描述*/
//	i+=40;
//	buf[i++]=LSB(65532);					/*装置地址*/
//	buf[i++]=MSB(65532);					/*装置地址*/
//	if(sys_language_flag==1)strcpy((char *)&buf[i],"User defined device");			/*串口描述*/
//	else strcpy((char *)&buf[i],"自定义装置");			/*串口描述*/
//	i+=40;
//	buf[i++]=0;							/*引用表数*/	
//	buf[i++]=2;							/*串口号*/
//	if(sys_language_flag==1)strcpy((char *)&buf[i],"COM2");			/*串口描述*/
//	else strcpy((char *)&buf[i],"串口2");			/*串口描述*/
//	i+=40;
//	buf[i++]=0;							/*装置数*/
//	buf[i++]=0;							/*引用表数*/	
//	buf[i++]=0;							/*网口数*/
//	*len=i;
//}

static void deal_dsdu29(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	int i,j,k,ret;
	u_int dev_num;
	u_char send_buf[2048];
	u_char buf[100], *bufp;
	//int	len_r;
	struct PROP_DATA *prop_data;
	struct  NEW_NET_PACKET * p;
	u_short boardcard_addr;
	struct SB_HEAD sb_head;
	
	sb_head.source_app_id=MDL_CONSOLE_APPID;/* console */
  sb_head.source_task_id=1;
  sb_head.destination_app_id=RDB_APP_ID;/* rdb */
  sb_head.destination_task_id=1;
  
  
	p=(struct NEW_NET_PACKET *)mes;
  boardcard_addr=(u_short)p->reservel[0];/*报文来回是从0开始*/

	prop_data=(struct PROP_DATA *)buf;
	
	send_buf[0]=29;						/*dsdu_type*/	
	send_buf[1]=0;						/*后续*/	
	send_buf[2]=0;						/*数目*/	
  j=3;
 	//len_r=0;
 	ret=rdb_proc_get_equip_num_by_id(&sb_head,0x5500,&dev_num);
	if(ret<0)
	{
    dev_num=0;
	}

	k=0;
	for(i=0;i<dev_num;i++)
	{
		ret=rdb_proc_get_prop_by_id(&sb_head,0x5500,i,4,prop_data); 
		if(ret<0)
		{
		   send_buf[j++]=0;
		   send_buf[j++]=0;                                                                
		}
		else
		{
//		   send_buf[j++]=prop_data->gid[0];   
//		   send_buf[j++]=prop_data->gid[1];
		   bufp=&prop_data->gid[0];
		   send_buf[j++]=bufp[0];   
		   send_buf[j++]=bufp[1];
		}  
		ret=rdb_proc_get_prop_by_id(&sb_head,0x5500,i,8,prop_data); 
		if(ret<0)
		{
		   memset(&send_buf[j],0,40);
		   if(sys_language_flag==1)strcpy((char *)&send_buf[j],"Unkown Type");
		   else strcpy((char *)&send_buf[j],"未知类型");
		   j+=40;                                                                
		}
		else
		{
		   prop_data->gid[prop_data->gdd[1]]='\0';
		   memset(&send_buf[j],0,40);
		   memcpy(&send_buf[j],&prop_data->gid[0],prop_data->gdd[1]);
		   j+=40; 
		} 
		ret=rdb_proc_get_prop_by_id(&sb_head,0x5500,i,0x5503,prop_data); 
		if(ret<0)
		{
		   memset(&send_buf[j],0,40);
		   strcpy((char *)&send_buf[j]," ");
		   j+=40;                                                                
		}
		else
		{
		   prop_data->gid[prop_data->gdd[1]]='\0';
		   memset(&send_buf[j],0,40);
		   memcpy(&send_buf[j],&prop_data->gid[0],prop_data->gdd[1]);
		   j+=40; 
		} 	
		k++;
		if(k>=20)
		{	
			send_buf[1]=1;						/*后续*/	
			send_buf[2]=k;						/*数目*/	
			//console_write_pipe_id(ndp,send_buf,j,ip,port,boardcard_addr+1);
			send_to_console(ndp, DSDU_DATA, boardcard_addr + 1, send_buf, j, ip, port);
			k=0;
			j=3;
			usleep(400000);
		}
	}

	send_buf[1]=0;						/*后续*/	
	send_buf[2]=k;						/*数目*/	
	//console_write_pipe_id(ndp,send_buf,j,ip,port,boardcard_addr+1);
	send_to_console(ndp, DSDU_DATA, boardcard_addr + 1, send_buf, j, ip, port);
}

static void deal_dsdu30(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
{
	u_char send_buf[2048];
	u_char recv_buf[2048];
	struct  NEW_NET_PACKET * p;
	u_short boardcard_addr;
	struct MUL_BOARDCARD_STRUCT  *rhp;
	int j,board_num;
	u_int len;

	send_buf[0]=30;						/*dsdu_type*/	
	send_buf[1]=0;						/*后续*/	
	send_buf[2]=0;						/*数目*/	
	p=(struct NEW_NET_PACKET *)mes;
  boardcard_addr=(u_short)p->reservel[0];/*报文来回是从0开始*/

	j=3;
	board_num=0;
  rhp=ndp->mul_boardcard_head;
	while(rhp!=NULL){
		if(mdl_boardcard_get_port_decs(ndp->app_id,ndp->task_id,rhp->app_id,1,rhp->boardcard_addr,&len,recv_buf)!=-1){/*同步接口取板卡的端口信息*/
			board_num++;
			if(len>0)
			{
				if(len+j>2048){
					break;
				}
				send_buf[2]+=recv_buf[0];
				memcpy(&send_buf[j],recv_buf+1,len-1);
				j=j+len-1;
			}
		}
		rhp=rhp->next;
	}  
  
	//console_write_pipe_id(ndp,send_buf,j,ip,port,boardcard_addr+1);
	send_to_console(ndp, DSDU_DATA, boardcard_addr + 1, send_buf, j, ip, port);
}

//static void deal_dsdu31(struct MDL_CONSOLE_DATA *ndp,u_char *mes,int length,u_int ip,u_int port)
//{
//	
//}

static void Console_printf(const char *format,...)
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
    
	//tql删除
    //my_printf("[console]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[console]: %s \n",str);
    #endif
    
    return;
}

