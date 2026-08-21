/*************************************************
*   Discreption:    103转comtrad
*
*   Modify Log:1.把103报文转换成comtrade波形文件addr_nof.cfg(hdr dat)
			2.各对下规约上来的asdu23 26 27 28 29 30 31通过本组件提供的接口发来,回复的asdu24 25通过软总线用报报文的格式发回
			3.波形文件先存在ram盘上，转换成功后再调用htdb接口函数写入htdb
			4.对一个fan号,故障选择asdu24最多重发3次
			5.对波形报文传输过程中的每一个报文的响应asdu24或25最多重发3次
**************************************************/

#ifndef _WIN32
#include <arpa/inet.h>
#endif
#include <time.h>
#include "sys_extern.h"
#include "sys_asdu.h"
#include "rdb_itf.h"
#include "sys_func.h"
#include "os_func.h"
#include "softbus.h"
#include "sys_dir.h"

#include "comtrade_itf.h"
#include "fbufcircle.h"

enum		head_tag{TIMER_MSG};
enum	    back_tag{CHECK_WAVE_ID};
#define 	_BINARY_WAVE_   
#undef		_WAVE_DEBUG_
#define 	INSERT_WAVE_DATA 
#define		LYJ_WAVE_TEMP

#define 	MAX_DISTURB_ASDU_LENGTH		 		250
#define  	CHECK_WAVE_PERIOD     			 	10 
#define 	WAVE_TIMEOUT          			 	120
#define  	WAVE_CMD_TIMEOUT    			 	20
#define  	WAVE_CMD_RESEND_TIMES  			 	3	
#define  	WAVE_BLOCK_TIMEOUT    			 	WAVE_CMD_TIMEOUT*WAVE_CMD_RESEND_TIMES	
#define  	GET_ASDU26_TIMEOUT      			60	/*300*/
#define  	GET_WAVE_TIMEOUT_REPEAT		 		40
#define  	MAX_WAVE_BLOCK_NUM   			 	16	/*6*/		/*一个NOF最多16个FAN*/
#define  	MAX_WAVE_PROCESS_NUM   			 	5	/*同时召唤的最大波形个数*/
#define  	MAX_WAVE_NUM         			 	48  /*32*/
#define  	MAX_STATUS_DOT_NUM   			 	16
#define  	MAX_WAVE_STATUS_NUM 	 		512
#define  	MAX_RATE_NUM          			 	MAX_WAVE_BLOCK_NUM*8  
#define  	MY_DOT_NUM             		 		8
#define  	MAX_DEVICE_WAVE_NUM_IN_RAM    		16
#define   START_DEAL_WAVE_DELAY				5

static	char	mdl_comtrade_wave_path[20];

int  comtrade_debug_flag=0;
int  comtrade_print_tab=0;
/****************** 双机交换数据 start ********************************/
struct  COMTRADE_DCCU_ASDU255			
{   
    u_char  asdu_type;
    u_char  vsq;
    u_char  cot;
    u_char  address;
    u_char  fun;
    u_char  inf;
    u_char  FAN[2]; 
    u_char  NOF[2]; 
    u_char  save_ptr;    
    u_char  ask_ptr;
    u_char	data[1];    
};
/****************** 双机交换数据 end ********************************/

struct  NRATES_DATA
{
	int  data;
	int  num;
};
struct  STATUS_CHANNEL_DATA
{
	u_char    process_flag;
	u_char    recv_flag;
	u_char    ch_no;	
	u_char    valid;
	char      ch_id[64];		 /*数字量的条目描述*/
   	u_char    fun;
   	u_char    inf;    	    	
   	u_char    save_ptr;
   	struct {
   		u_char    dpi;        
   		u_short   TAP;
   	}data[MAX_STATUS_DOT_NUM];	/*16个*/
};
struct  ANALOG_CHANNEL_DATA
{
	u_char    process_flag;
	u_char    recv_flag;
	u_char    ch_no;
	u_char    valid;
	u_int     data_index;
	char      ch_id[64];		/*ch_id[]存描述如Ia*/
	char      ph_name[64];        /*相别名称*/
	char      uu[32];			/*uu[]存最纲A*/
	u_char    C1[4];	
	u_char    C2[4];
	u_char    K[4];	
	u_int     data[1];		
};
struct  ONE_WAVE_DATA
{	
	u_char    flag;	
	u_char    process_flag;	
	u_char    recv_flag;	
	int       timeout;	
	u_short   NOF;               /*电网故障序号*/
	u_short   FAN;               /*故障序号*/
	u_char    SOF;		    	 /*故障状态*/				
	u_short   hz;                /*采样频率 HZ*/
	u_short   t;                 /*采样间隔 */
	struct    SYS_TIME   time;
	struct    SYS_TIME   first_point_time;
	u_short    status_ch_num;
	u_char    my_status_ch_num;
	struct    STATUS_CHANNEL_DATA  status[MAX_WAVE_STATUS_NUM];						
	u_char    analog_ch_num;
	u_short   analog_data_num;   /*通道信息元素的数目*/		
	struct    ANALOG_CHANNEL_DATA  *analog[256];		
};
struct  WAVE_PROCESSING_DATA
{
	u_char   process_flag;		
	u_char   recv_flag;
	char     factory_name[12];
	u_short  dev_addr;	
	u_short  NOF;             
	u_char   analog_ch_num;
	u_char   analog_index[256];			/*收到的通道号,从小到大1,2,3,128,129,130*/
	u_short   status_ch_num;
	u_char   status_index[MAX_WAVE_STATUS_NUM];			/*status_index[num]存收到的条目号*/
	struct   SYS_TIME   start_time;
	struct   SYS_TIME   end_time;
	u_char   lf;			
	char   ft[7];			
	int      timeout;
	int      nrate_ptr;
	int      wave_total_timeout;

	int	  cmd_resp_flag;
	time_t	  cmd_timeout;	
	int       cmd_times; 	
	u_char    send_buf[300]; 
	u_short   send_length;	

	
	struct   NRATES_DATA nrate[MAX_RATE_NUM];
	u_char   process_block_flag;	
	u_char   process_block_no;
	u_char   wave_block_num;		/*已received的块数*/
	u_char   index[MAX_WAVE_BLOCK_NUM];	/*wdp->index[]存按时间排的块号*/
	struct   ONE_WAVE_DATA  wave[MAX_WAVE_BLOCK_NUM];
};

struct  WAVE_PROCESSING_TAB
{
	int      process_dev_ptr;	
	struct   WAVE_PROCESSING_DATA  *process_dev[MAX_WAVE_PROCESS_NUM];	
};
struct  ASDU23_TAB_DATA
{	
	u_char    valid_flag;	
	u_char    process_flag;
	u_char    recv_flag;	
	u_char	  getnot_flag;
	u_char    times;
	u_char    fun;
	u_char    SOF;
	u_short   FAN;	
	struct    SYS_TIME   time;
};


struct   WAVE_RECORD
{
	u_char   flag;	
	u_short  NOF;
	int      file_no;
	struct   SYS_TIME t;
};

struct DEV_FAN_DATA
{
	struct	DEV_FAN_DATA	*prev;
	struct	DEV_FAN_DATA	*next;
	u_short	dev_addr;
	struct	ASDU23_TAB_DATA  tab[MAX_WAVE_NUM];
	int  	save_ptr;				/*当前存到第几块了*/
	u_char  no_check_ptr;				/*超时检查时当前块号*/
};

struct DEV_FAN_DATA_TAB
{
	struct DEV_FAN_DATA	*dev_fan_head;	
	int		dev_fan_num;
};

struct	MUL_DEV_STRUCT
{
	struct	  MUL_DEV_STRUCT * next;
	u_int	  source_app_id;
	u_int	  source_task_id;
	u_short   dev_addr;
};
struct	MDL_COMTRADE_DATA
{
	u_int		app_id;
	u_int		group_id;
	u_int		task_id;
	FBufCircle  msg_cc;
	FBufCircle  wave_file_cc;
	int         start_deal_wave_flag;
	int         start_deal_wave_count;

	struct  	WAVE_PROCESSING_TAB wave_data;
    struct  	DEV_FAN_DATA_TAB    dev_fan_data;
	struct		MUL_DEV_STRUCT 	*mul_dev_head; 	/*组件与装置的注册信息*/
};



/*************************** Asdu process ***********************************/

static	void	mdl_comtrad_deal_msg_task(struct MDL_COMTRADE_DATA *ndp);
static	void	mdl_comtrade_save_file_task(struct MDL_COMTRADE_DATA *ndp);
static  void	dispatch_init();
static  void 	register_mdl_dev_inf(struct MDL_COMTRADE_DATA *ndp,u_int source_app_id,u_int source_task_id,u_short dev_addr);
static	void	(*deal_asdu[256])(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static 	void 	send_disturb_asdu(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	int  	send_dev_message(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	not_suppb(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu23(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu26(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu27(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu28(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu29(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu30(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu31(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static	void	asdu255(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length);
static  void    ask_asdu24(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,struct	ASDU23_TAB_DATA *dp);

static  void    insert_dev_fan(struct MDL_COMTRADE_DATA *ndp,struct DEV_FAN_DATA *rhp);
static  struct  DEV_FAN_DATA *search_asdu23_with_DEVADDR(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
//static struct   DEV_FAN_DATA *search_asdu23_next_with_DEVADDR(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
//static  struct  ASDU23_TAB_DATA *search_asdu23_tab(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,int FAN);

/********************** Wave Conversion ***********************************/
static	void    wave_init(struct MDL_COMTRADE_DATA	*ndp);
static	void	period_check_wave(struct MDL_COMTRADE_DATA	*ndp);
static	void	period_check_asdu23(struct MDL_COMTRADE_DATA	*ndp);
static 	void check_asdu23_with_dev(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
static	int     sort_wave_index(struct MDL_COMTRADE_DATA *ndp,struct WAVE_PROCESSING_DATA *wdp);
static	void	save_wave(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,struct WAVE_PROCESSING_DATA *wdp);
static	void    save_wave_hdr(u_short dev_addr,u_char file_no,struct WAVE_PROCESSING_DATA *wdp);
static	void    save_wave_cfg(u_short dev_addr,u_char file_no,struct WAVE_PROCESSING_DATA *ndp);
static	void    save_wave_data(u_short dev_addr,u_char file_no,struct WAVE_PROCESSING_DATA *ndp);
//static	void    save_wave_file_tab(u_short dev_addr,u_char file_no,u_short NOF,struct SYS_TIME *t,struct WAVE_PROCESSING_DATA *ndp);
static	void    wave_clear(struct MDL_COMTRADE_DATA *ndp,struct WAVE_PROCESSING_DATA *wdp);
//static	void  	wave_clear_all(struct MDL_COMTRADE_DATA *ndp);
static  int     get_status(struct	STATUS_CHANNEL_DATA *dp,int TAP);
static  int     chekct_status_dot(struct WAVE_PROCESSING_DATA *ndp,u_char no,int TAP);
static  int     get_max_dot(struct WAVE_PROCESSING_DATA *ndp,u_char no);
//static  u_int   count_msecond(struct SYS_TIME *time);
//static  int     save_wave_record(u_short dev_addr,int file_no,u_short NOF,struct SYS_TIME *t,struct WAVE_PROCESSING_DATA *ndp);
static	int 	save_asdu23_tab(u_short dev_addr,int no,struct  ASDU23_TAB_DATA *tab);
//static	int 	save_asdu23_tab_saveptr(u_short dev_addr,int saveptr);
static	int 	read_asdu23_tab(u_short dev_addr,int no,struct  ASDU23_TAB_DATA *tab);
static	int 	read_asdu23_tab_saveptr(u_short dev_addr);
//static  int     count_free_space_of_ramdisk0();
static  void  start_deal_wave(struct	MDL_COMTRADE_DATA	*ndp);

static int      search_wave_block_no(struct	WAVE_PROCESSING_DATA  *rhp,u_short FAN);
static struct   WAVE_PROCESSING_DATA *search_wave_processp_with_DEVADDR(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
static struct WAVE_PROCESSING_DATA * search_wave_processp_free(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
static void release_wave_processp_block(struct MDL_COMTRADE_DATA *ndp,struct	WAVE_PROCESSING_DATA  *rhp);
static struct   WAVE_PROCESSING_DATA *search_wave_processp_with_NOF(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_short NOF);
static struct   WAVE_PROCESSING_DATA *search_wave_processp_with_FAN(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_short FAN);
static struct   WAVE_PROCESSING_DATA *search_wave_process_CM_OK(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
static	void	comtrade_recv_err_frame(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,struct	 	WAVE_PROCESSING_DATA *wp,u_short FAN);
static	void	debug_print_dev_tab(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
static struct WAVE_PROCESSING_DATA *get_wave_processp_stru(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
/****************************** 双机 start **************************************/
static  void	dccu_send_asdu255(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr);
static 	time_t 	sys_time_to_convert(struct SYS_TIME *t);

/******************************* 双机 end *************************************/

static void Comtrade_printf(const char *format,...);
extern	void	my_printf(const char *format,...);


extern  int mdl_comtrade_init()
{	
	//struct	SYS_TIME t;
	int 	errorno,ret;
	struct	MDL_COMTRADE_DATA	*ndp;	
	//struct	FUNCTION_HEAD	fh;
	//FILE   *fp ;	

	ndp=(struct MDL_COMTRADE_DATA *)malloc(sizeof(struct MDL_COMTRADE_DATA));
	if(ndp==NULL){
		Init_printf("comtrade_init malloc err !");
		sys_exitpro();
		return (-1);
	}
	ndp->app_id=MDL_COMTRADE_APPID;
	ndp->group_id=9;
	ndp->task_id=1;
	ndp->start_deal_wave_flag=CM_NO;
	ndp->start_deal_wave_count=0;
	/*ndp->start_deal_wave_flag=CM_YES;	调试*/
	FBInitCircle(&ndp->msg_cc, 200);
	FBInitCircle(&ndp->wave_file_cc, 200);
	
    sprintf(mdl_comtrade_wave_path,"%s",SYS_COMTRADE_TEMP_PATH);
	Comtrade_printf("comtrade波形临时存储路径=%s", mdl_comtrade_wave_path) ;
	
	ret=SB_register(ndp->app_id,ndp->group_id,&errorno);
	if(ret<0) {
		Init_printf("COMTRADE regist err=%d",errorno);
		sys_exitpro();
		return -1;
	}
	wave_init(ndp);
	dispatch_init();
   	ret = SB_recv_register(ndp->app_id,ndp->task_id,SYS_MSGQ_TYPE,&ndp->msg_cc,"Comtarade",&errorno);
   	if(ret<0) {
   	    Init_printf("COMTRADE regist recv err=%d \n", errorno);
   	    sys_exitpro();
		return -1;
	}
//	taskSpawn ("t_comtrad_task",100,0,40000,(FUNCPTR)mdl_comtrad_deal_msg_task,(int)ndp,0,0,0,0,0,0,0,0,0);
//	taskSpawn ("t_comtrad_save_task",100,0,20000,(FUNCPTR)mdl_comtrade_save_file_task,(int)ndp,0,0,0,0,0,0,0,0,0);
	
    ret=sys_thread_creat((void *)&mdl_comtrad_deal_msg_task, ndp, 40000, PTHREAD_PRIORITY);
    if (ret < 0) {
        Init_printf("comtrade creat msg_task err");
        sys_exitpro();
        return -1;
    }
    ret=sys_thread_creat((void *)&mdl_comtrade_save_file_task, ndp, 20000, PTHREAD_PRIORITY);
    if (ret < 0) {
        Init_printf("comtrade creat file_task err");
        sys_exitpro();
        return -1;
    }
    
//	t.hour=0;t.minute=START_DEAL_WAVE_DELAY;t.second=0;t.msecond=0;	
//	sys_insert_task(start_deal_wave,10000,100,ndp,SYS_ONCE_RELATIVE,&t,SYS_AUTO_TASK,NULL,NULL,0,NULL,NULL);  
	/*t.hour=0;t.minute=2;t.second=20;t.msecond=0;	
	sys_insert_task(comtrade_login_wave_report,10000,100,ndp,SYS_ONCE_RELATIVE,&t,SYS_AUTO_TASK,NULL,NULL,0,NULL,NULL); */ 
//	t.hour=0;t.minute=0;t.second=CHECK_WAVE_PERIOD;t.msecond=0;
//	sys_insert_task(NULL,0,0,NULL,SYS_PERIOD,&t,SYS_NOT_AUTO_TASK,(int)ndp->msg_id,SYS_MSGQ_TYPE,0,TIMER_MSG,CHECK_WAVE_ID);        
//	while(1) {
//        	if(mdl_dccu_active_detect(ndp->app_id,ndp->task_id)==0) break;
//        	taskDelay(30);    		
//     }
//	mdl_dccu_login_dccu_msg(ndp->app_id,ndp->task_id,ndp->app_id,ndp->task_id);        	
	return 0;
}

static  void  start_deal_wave(struct	MDL_COMTRADE_DATA	*ndp)
{
	ndp->start_deal_wave_flag=CM_YES;
	Comtrade_printf(" 扰动数据传输允许");
}

static	void  wave_init(struct	MDL_COMTRADE_DATA	*ndp)
{	
	int i,j,k;
	ndp->wave_data.process_dev_ptr=0;	
	for(i=0;i<MAX_WAVE_PROCESS_NUM;i++)
		{
		ndp->wave_data.process_dev[i]=(struct WAVE_PROCESSING_DATA *)malloc(sizeof(struct WAVE_PROCESSING_DATA));
		if(ndp->wave_data.process_dev[i]==NULL)
			{
			Init_printf("warring: wave_init  mem alloc err\n");
			}
		else
			{
			ndp->wave_data.process_dev[i]->process_flag=CM_NO;
			ndp->wave_data.process_dev[i]->dev_addr=0;
			ndp->wave_data.process_dev[i]->wave_total_timeout=0;
			for(k=0;k<MAX_WAVE_BLOCK_NUM;k++) 
				{
					ndp->wave_data.process_dev[i]->wave[k].flag=CM_NO;
					ndp->wave_data.process_dev[i]->wave[k].process_flag=CM_NO;
					ndp->wave_data.process_dev[i]->wave[k].recv_flag=CM_NO;
					ndp->wave_data.process_dev[i]->wave[k].my_status_ch_num=0;
					for(j=0;j<256;j++) 
						{
						ndp->wave_data.process_dev[i]->wave[k].analog[j]=NULL;
						}
					
					for(j=0;j<MAX_WAVE_STATUS_NUM;j++) 
						{
						ndp->wave_data.process_dev[i]->wave[k].status[j].recv_flag=CM_NO;
						ndp->wave_data.process_dev[i]->wave[k].status[j].process_flag=CM_NO;
						ndp->wave_data.process_dev[i]->wave[k].status[j].save_ptr=0;
						}
				}
			}
		}
	ndp->dev_fan_data.dev_fan_num=0;	
	ndp->dev_fan_data.dev_fan_head=NULL;
	ndp->mul_dev_head=NULL;
}
static	void	dispatch_init(void)
{
	int	i;
	for(i=0;i<256;i++)
		deal_asdu[i]=not_suppb;
	deal_asdu[23]=asdu23;
	deal_asdu[26]=asdu26;
	deal_asdu[27]=asdu27;
	deal_asdu[28]=asdu28;
	deal_asdu[29]=asdu29;
	deal_asdu[30]=asdu30;
	deal_asdu[31]=asdu31;	
}

static	void	mdl_comtrade_save_file_task(struct	MDL_COMTRADE_DATA	*ndp)
{
	int	 	length;
	u_short 	dev_addr,nof;
	u_char 	buf[500];
	char	 	filename_cfg[40],filename_dat[40],filename_hdr[40];
	struct  	WAVE_REPORT *report;
	
	while (1) {

		length = FBReadElement(&ndp->wave_file_cc, (char*)buf,500);
		for (; length > 0; length = FBReadElement(&ndp->wave_file_cc, (char*)buf,500))
		{
			report = (struct WAVE_REPORT*)buf;
			dev_addr = report->dev_addr;
			nof = report->nof;
			sprintf(filename_hdr, "%s/%d_%d.hdr", mdl_comtrade_wave_path, dev_addr, nof);
			sprintf(filename_cfg, "%s/%d_%d.cfg", mdl_comtrade_wave_path, dev_addr, nof);
			sprintf(filename_dat, "%s/%d_%d.dat", mdl_comtrade_wave_path, dev_addr, nof);

			if (remove(filename_cfg) != CM_OK)
				Comtrade_printf("remove %s Fail", filename_cfg);
			if (remove(filename_dat) != CM_OK)
				Comtrade_printf("remove %s Fail", filename_dat);
			if (remove(filename_hdr) != CM_OK)
				Comtrade_printf("remove %s Fail", filename_hdr);

			sleep(20);/*20s 降低波形文件入库速度*/
		}
		sleep(1);
	}
}
static	void	mdl_comtrad_deal_msg_task(struct MDL_COMTRADE_DATA *ndp)
{
	u_char	*buf,*send_buf;
	struct  SOFT_BUS_HEAD   	*sbp;
	struct	MODULE_COMTRADE_REQ_DATA  	*req_data;	
	//struct	MODULE_COMTRADE_RESP_DATA  	*resp_data;	
	struct  ASDU_HEAD *asdu_p;
	//struct	MDL_DCCU_RESP_DATA	*dccu_resp;
	int	length,data_length,msg_head_id,app_id;
	u_short dev_addr;
	
    int     id_num;
    
     buf=(u_char *)malloc(MODULE_COMTRADE_MAX_MSG_LENGTH);
     if(buf==NULL){
       while(1)
       {
          Init_printf("mdl_comtrad_deal_msg_task run failed for buf malloc error");
          sleep(1);
       }
          return;
     }
     send_buf=(u_char *)malloc(MODULE_COMTRADE_MAX_MSG_LENGTH);
     if(send_buf==NULL){
       while(1)
       {
          Init_printf("mdl_comtrad_deal_msg_task run failed for send_buf malloc error");
          sleep(1);
       }
          return;
     }
     
	 id_num = 0;
	 while (1) {
		 
		length = FBReadElement(&ndp->msg_cc, (char*)buf, MODULE_COMTRADE_MAX_MSG_LENGTH);
		for (; length > 0; length = FBReadElement(&ndp->msg_cc, (char*)buf, MODULE_COMTRADE_MAX_MSG_LENGTH))
		{
			msg_head_id = (u_int)buf[0] * 0x1000000 + (u_int)buf[1] * 0x10000 + (u_int)buf[2] * 0x100 + (u_int)buf[3];
			if (msg_head_id == 0x68686868)
			{
				sbp = (struct  SOFT_BUS_HEAD *)buf;
				app_id = sbp->source_app_id;
				if (app_id == MDL_COMTRADE_APPID_B)/*双机传的asdu23 asdu255*/
				{
					req_data = ((struct MODULE_COMTRADE_REQ_DATA *)&buf[sizeof(struct SOFT_BUS_HEAD)]);
					switch (NTOHL(req_data->interface_id))
					{
					case	1:						/*1:主机向模块发送数据*/
						dev_addr = NTOHS(req_data->req.data.dev_addr);
						data_length = NTOHL(req_data->req.data.data_length);
						asdu_p = (struct ASDU_HEAD*)&(req_data->req.data.data[0]);
						if (asdu_p->asdu_type == 255) {
							asdu255(ndp, dev_addr, &(req_data->req.data.data[0]), data_length);
						}
						break;
					default:
						break;
					}
				}
				else
				{					/*1:规约向本模块发送数据*/
					req_data = ((struct MODULE_COMTRADE_REQ_DATA *)&buf[sizeof(struct SOFT_BUS_HEAD)]);
					switch (NTOHL(req_data->interface_id))
					{
					case	1:		/*1:规约向103转comtrade模块发送数据*/
						dev_addr = NTOHS(req_data->req.data.dev_addr);
						register_mdl_dev_inf(ndp, sbp->source_app_id, sbp->source_task_id, dev_addr);		/*注册用于回发asdu24*/
						data_length = NTOHL(req_data->req.data.data_length);
						asdu_p = (struct ASDU_HEAD*)req_data->req.data.data;
						if (CM_NO == sys_wave_need_flag) Comtrade_printf("录波功能已禁用,装置%d无法录波", dev_addr);
						if ((ndp->start_deal_wave_flag == CM_YES) && (CM_YES == sys_wave_need_flag))
						{
							deal_asdu[asdu_p->asdu_type](ndp, dev_addr, &(req_data->req.data.data[0]), data_length);/* |asdux|*/
						}
						break;
					default:
						break;
					}
				}
			}
		}

	    id_num++;
		if ((id_num % 10) == 1)
		{
			if (ndp->start_deal_wave_flag == CM_NO)
			{
				ndp->start_deal_wave_count += CHECK_WAVE_PERIOD;

				if (ndp->start_deal_wave_count >= 300)
				{
					start_deal_wave(ndp);
				}
			}

			if (comtrade_print_tab)
			{
				dev_addr = comtrade_print_tab;
				debug_print_dev_tab(ndp, dev_addr);
			}

			if ((sys_devprot_wave_running == SYS_ACTIVE) && (ndp->start_deal_wave_flag == CM_YES) && (CM_YES == sys_wave_need_flag))
			{
				period_check_wave(ndp);
				period_check_asdu23(ndp);
			}
		}
	    sleep(1);
	 }
}

//static	int	comrtrade_asdu23_get_savepos_bak(struct MDL_COMTRADE_DATA *ndp,struct	 	DEV_FAN_DATA  *dp)
//{
//	int flag,j,pos;
//	u_int  mintime,nowtime;
//	
//	for(j=0;j<MAX_WAVE_NUM;j++) {/*to find free block*/
//		if(dp->tab[j].valid_flag!=CM_YES)return j;
//	}
//	pos=0;
//	flag=CM_NO;
//	for(j=0;j<MAX_WAVE_NUM;j++) {/*to find received oldest time block*/
//		if(dp->tab[j].recv_flag==CM_YES)
//			{
//			nowtime=sys_time_to_convert(&dp->tab[j].time);
//			if(flag==CM_NO)
//				{
//				flag=CM_YES;
//				mintime=nowtime;
//				pos=j;
//				}
//			else	
//				{
//				if(nowtime<mintime) 
//					{
//					mintime=nowtime;
//					pos=j;
//					}
//				}
//			}
//		}
//	if(flag==CM_YES)return pos;
//	pos=0;
//	flag=CM_NO;
//	for(j=0;j<MAX_WAVE_NUM;j++) /*to find oldest time block*/
//		{ 
//		if(dp->tab[j].valid_flag==CM_YES ) 
//			{
//			nowtime=sys_time_to_convert(&dp->tab[j].time);
//			if(flag==CM_NO)
//				{
//				flag=CM_YES;
//				mintime=nowtime;
//				pos=j;
//				}
//			else	{
//				if(nowtime<mintime) 
//					{
//					mintime=nowtime;
//					pos=j;
//					}
//				}			
//			}
//		}
//	return pos;
//	
//}

static	int	comrtrade_asdu23_get_savepos(struct MDL_COMTRADE_DATA *ndp,struct	 	DEV_FAN_DATA  *dp, struct SYS_TIME *t,u_short FAN)
{
	int j,pos;
	u_int  mintime,nowtime;
	struct SYS_TIME time ;
	
	memcpy(&time,t,sizeof(struct SYS_TIME)) ;
	for(j=0;j<MAX_WAVE_NUM;j++) /*to find same fan block*/
	{
		if(dp->tab[j].FAN==FAN)
		{
			mintime=sys_time_to_convert(&time);
			nowtime=sys_time_to_convert(&dp->tab[j].time);
			if(mintime>nowtime)	return j;
			else return 0xffff ;
		}
	}
	
	for(j=0;j<MAX_WAVE_NUM;j++) {/*to find free block*/
		if(dp->tab[j].valid_flag!=CM_YES)return j;
	}

	pos=0xffff;
	memcpy(&time,t,sizeof(struct SYS_TIME)) ;
	mintime=sys_time_to_convert(&time);
	for(j=0;j<MAX_WAVE_NUM;j++) /*to find oldest time block*/
	{ 
		if(dp->tab[j].valid_flag==CM_YES ) 
		{
			nowtime=sys_time_to_convert(&dp->tab[j].time);		
			if(mintime>nowtime)
			{
				mintime = nowtime ;
				pos=j;
			}		
		}
	}
	return pos;
	
}
static	void	asdu23(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)
{
	struct	 	ASDU23    *asdu_p;
	struct	 	DEV_FAN_DATA  *dp;	
	struct 		SYS_TIME t;
	struct  	ASDU23_TAB_DATA *tab_ptr;
	u_short  	FAN;
	u_char	 	*datap;
	int	 		i,j,break_flag,save_ptr;
	
    	asdu_p=(struct ASDU23 *)buf;
	dp = search_asdu23_with_DEVADDR(ndp,dev_addr);
	if(dp==NULL)
	{
		dp = (struct DEV_FAN_DATA*)malloc(sizeof(struct DEV_FAN_DATA));
		if(dp == NULL) return;
		dp->prev = NULL;
		dp->next = NULL;
		dp->dev_addr = dev_addr;
		dp->save_ptr=0;
		dp->no_check_ptr = 0;
		for(j=0;j<MAX_WAVE_NUM;j++)	{
			if(read_asdu23_tab(dev_addr,j,&(dp->tab[j]))==CM_ERROR) {				
				dp->tab[j].valid_flag=CM_NO;
				dp->tab[j].process_flag=CM_NO;
				dp->tab[j].recv_flag=CM_NO;
				dp->tab[j].getnot_flag=CM_NO;
				dp->tab[j].times=0;
				dp->tab[j].time.year=1970;
			}
		}	
		dp->save_ptr=read_asdu23_tab_saveptr(dev_addr);
		insert_dev_fan(ndp,dp);
	}
	datap=(u_char *)&asdu_p->FAN[0];
	for(i=0;i<(asdu_p->vsq&0x7f);i++) {		/*把故障序号加到表中*/
		if( (10*i+6)>length) {
			Comtrade_printf("the length of asdu23 error");
			break;
		}
		FAN=(u_short)datap[10*i]+(u_short)datap[10*i+1]*256;
		t.msecond=(u_short)datap[10*i+3]+(u_short)datap[10*i+4]*256;
		t.minute=datap[10*i+5]&0x3f;
		t.hour=datap[10*i+6]&0x1f;
		t.day=datap[10*i+7]&0x1f;
		t.month=datap[10*i+8]&0x0f;
		t.year=(datap[10*i+9]&0x7f)+2000;
		break_flag=CM_NO;	
		for(j=0;j<MAX_WAVE_NUM;j++) {
			tab_ptr=&(dp->tab[j]);	/*asdu23_tab_data[32]*/
			if(tab_ptr->FAN==FAN && tab_ptr->valid_flag==CM_YES ){/*32个扰动列表中已有此FAN*/
				if(t.year==tab_ptr->time.year && t.month==tab_ptr->time.month
						&& t.day==tab_ptr->time.day && t.hour==tab_ptr->time.hour
						&& t.minute==tab_ptr->time.minute && t.msecond==tab_ptr->time.msecond )
				{
					break_flag=CM_YES;
					if(tab_ptr->getnot_flag==0x55)
					{
						tab_ptr->getnot_flag=CM_NO;
						/*tab_ptr->times=0;*/
					}
				}
				break;
			}
		}
		if(break_flag==CM_YES) 	continue;
		save_ptr=comrtrade_asdu23_get_savepos(ndp,dp,&t,FAN);
		if(save_ptr>=MAX_WAVE_NUM)
		{
			if(comtrade_debug_flag==1)Comtrade_printf("装置%d 收到新FAN %04x 时间比列表中都老，不插入列表,时间:%d-%02d-%02d %02d:%02d:%02d(%d)",dp->dev_addr,FAN
			,t.year,t.month,t.day,t.hour,t.minute,t.second,t.msecond);
			continue;
		}
		tab_ptr=&(dp->tab[save_ptr]); 
		if(comtrade_debug_flag==1)
		{
			if(tab_ptr->valid_flag==CM_YES)
				Comtrade_printf("装置%d 收到新FAN %04x pos=%d 时间:%d-%02d-%02d %02d:%02d:%02d(%d),替换掉列表中最旧FAN=%04x,时间:%d-%02d-%02d %02d:%02d:%02d(%d)"
			,dp->dev_addr,FAN,save_ptr,t.year,t.month,t.day,t.hour,t.minute,t.second,t.msecond,
			tab_ptr->FAN,tab_ptr->time.year,tab_ptr->time.month,tab_ptr->time.day,tab_ptr->time.hour,tab_ptr->time.minute,tab_ptr->time.second,tab_ptr->time.msecond);
			else
				Comtrade_printf("装置%d 收到新FAN %04x pos=%d 插入列表未用位置",dp->dev_addr,FAN,save_ptr);
		}
		
		tab_ptr->valid_flag=CM_YES;
		tab_ptr->process_flag=CM_NO;
		tab_ptr->recv_flag=CM_NO;			/*没有收到扰动数据*/
		tab_ptr->getnot_flag=CM_NO;
		tab_ptr->times=0;
		tab_ptr->fun=asdu_p->fun;
		tab_ptr->FAN=FAN;		
		tab_ptr->SOF=datap[10*i+2];
		tab_ptr->time.msecond=t.msecond;
		tab_ptr->time.minute=t.minute;
		tab_ptr->time.hour=t.hour;
		tab_ptr->time.day=t.day;
		tab_ptr->time.month=t.month;
		tab_ptr->time.year=t.year;
		
	}
	period_check_asdu23(ndp);	
}
static	void	asdu26(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)
{
	int	 	i,j,no;
	u_short  	NOF,FAN,int_time,temp,ASK_FAN;
	struct	 	ASDU26  *asdu_p;
	struct	 	DEV_FAN_DATA  *dp;	
	struct	 	WAVE_PROCESSING_DATA  *wp,*rhp;
	//struct  	ASDU23_TAB_DATA *asdu23_tab_p;
	struct ASDU24_25 *asdu245p;
	
	asdu_p=(struct ASDU26 *)buf;
	NOF=(u_short)asdu_p->NOF[0]+(u_short)asdu_p->NOF[1]*256;
	FAN=(u_short)asdu_p->FAN[0]+(u_short)asdu_p->FAN[1]*256;
  
	wp=search_wave_processp_with_NOF(ndp,dev_addr,NOF);
	if(wp==NULL) /*找不到此NOF*/		
	{
     rhp=search_wave_process_CM_OK(ndp,dev_addr);
     if(rhp!=NULL)
     {
     		if(comtrade_debug_flag==1)Comtrade_printf("asdu26 save_wave ");
				save_wave(ndp,rhp->dev_addr,rhp);
				rhp->process_flag=CM_NO;
				rhp->dev_addr=0;
				/*period_check_asdu23(ndp);
				return;*/
				
				rhp = get_wave_processp_stru(ndp,dev_addr);
				if(rhp==NULL) return ;
     }
		
		/*rhp=search_wave_processp_with_DEVADDR(ndp,dev_addr);
		if(rhp!=NULL)
		{
			if(rhp->process_flag==CM_YES)
			{
				if(comtrade_debug_flag==1)Comtrade_printf("asdu26 save_wave ");
				save_wave(ndp,rhp->dev_addr,rhp);
				rhp->process_flag=CM_NO;
				rhp->dev_addr=0;
				period_check_asdu23(ndp);
				return;
			}
		}*/

		rhp=search_wave_processp_free(ndp,dev_addr);
		if(rhp==NULL) {
			if(comtrade_debug_flag==1)Comtrade_printf("dev %d recv unexpert asdu26 ??",dev_addr);
			return;
			}
		
		asdu245p=(struct ASDU24_25 *)rhp->send_buf;
		ASK_FAN=asdu245p->FAN[0]+asdu245p->FAN[1]*256;
		if(FAN!=ASK_FAN)
			{
				if(comtrade_debug_flag==1)Comtrade_printf("ASDU26收到FAN=%2x%2x与故障选择FAN=%2x%2x不一致",asdu_p->NOF[0],asdu_p->NOF[1],asdu245p->FAN[0],asdu245p->FAN[1]);
				/*comtrade_recv_err_frame(ndp,dev_addr,rhp,ASK_FAN);
		    return;*/
			}
		rhp->process_flag=CM_YES;
		rhp->process_block_flag=CM_YES;
		rhp->process_block_no=0;
		rhp->recv_flag=CM_NO;
		rhp->NOF=NOF;
		rhp->analog_ch_num=asdu_p->NOC;
		rhp->wave_total_timeout=0;
		rhp->nrate_ptr=0;
		rhp->timeout=WAVE_TIMEOUT;
		for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) {
			rhp->wave[i].flag=CM_NO;
			rhp->wave[i].process_flag=CM_NO;
			rhp->wave[i].recv_flag=CM_NO;
			rhp->wave[i].my_status_ch_num=0;
			for(j=0;j<256;j++) {
				if(rhp->wave[i].analog[j]!=NULL)free(rhp->wave[i].analog[j]);
				rhp->wave[i].analog[j]=NULL;
			}
			for(j=0;j<MAX_WAVE_STATUS_NUM;j++) {
				rhp->wave[i].status[j].recv_flag=CM_NO;
				rhp->wave[i].status[j].process_flag=CM_NO;
				rhp->wave[i].status[j].save_ptr=0;
			}
		}
		wp=rhp;
	}
	else	/*已有此NOF*/
	{	
		wp->timeout=WAVE_TIMEOUT;/*70s*/
		if(wp->process_flag==CM_YES) /*??? why */
		{
			if(wp->analog_ch_num!=asdu_p->NOC)  
				{
				if(comtrade_debug_flag==1)Comtrade_printf("装置通道数目不一致",wp->dev_addr); 
				}
			for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) 
			{
				if(wp->wave[i].process_flag==CM_YES && wp->wave[i].FAN==FAN) 
				{
					if(comtrade_debug_flag==1)Comtrade_printf("wave[%d].process==CM_YES&&wave[%d].FAN==FAN",i,i); 
				}
			}
		  asdu245p=(struct ASDU24_25 *)wp->send_buf;
		  ASK_FAN=asdu245p->FAN[0]+asdu245p->FAN[1]*256;
		  if(FAN!=ASK_FAN)
			{
				if(comtrade_debug_flag==1)Comtrade_printf("ASDU26收到FAN=%x与故障选择FAN=%x不一致",FAN,ASK_FAN);
			}
		}
	}
	for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) 
	{
		if(wp->wave[i].flag==CM_NO) break;
	}
	if(i>=MAX_WAVE_BLOCK_NUM) 
	{
		if(comtrade_debug_flag==1)Comtrade_printf("too much wave blocks ");
		return;
	}
	no=search_wave_block_no(wp,FAN);
	if(no==CM_ERROR)
	{
		wp->process_block_no=i;
		no=i;
	}
	wp->process_block_flag=CM_YES;
	wp->wave[no].flag=CM_YES;				/*此块可以处理,来状态变位时也存到此块*/
	wp->wave[no].process_flag=CM_YES;
	wp->wave[no].recv_flag=CM_NO;
	wp->wave[no].NOF=NOF;
	wp->wave[no].FAN=FAN;
	wp->wave[no].analog_ch_num=asdu_p->NOC;/*通道数目*/
	wp->wave[no].analog_data_num=(u_short)asdu_p->NOE[0]+(u_short)asdu_p->NOE[1]*256;/*一个通道信息元的数目*/
	int_time=(u_short)asdu_p->INT_TIME[0]+(u_short)asdu_p->INT_TIME[1]*256;/*信息元素的时间间隔 us*/
	wp->wave[no].t=int_time;
	temp=(u_short)(10000000/int_time);
	temp=(temp+5)/10;
	wp->wave[no].hz=temp;		/*每秒的点数*/
	wp->timeout=WAVE_TIMEOUT;
	wp->wave[no].timeout=sys_get_soft_timer();
	dp=NULL;
	dp=search_asdu23_with_DEVADDR(ndp,dev_addr);
	if(dp!=NULL) 
	{
		for(i=0;i<MAX_WAVE_NUM;i++) 
		{
			if(dp->tab[i].FAN==FAN && dp->tab[i].valid_flag==CM_YES) 
			{
				wp->wave[no].time=dp->tab[i].time;/*用ASDU23上来的fan的时间,包括ms,m,h,dd,month,year*/
				break;
			}
		}
	}
	temp=(u_short)asdu_p->time[0]+(u_short)asdu_p->time[1]*256;
	wp->wave[no].first_point_time.msecond=temp;
	wp->wave[no].first_point_time.minute=(asdu_p->time[2])&0x3f;
	wp->wave[no].first_point_time.hour=(asdu_p->time[3])&0x7f;
	wp->wave[no].first_point_time.day=wp->wave[no].time.day;
	wp->wave[no].first_point_time.month=wp->wave[no].time.month;
	wp->wave[no].first_point_time.year=wp->wave[no].time.year;
	
	send_disturb_asdu(ndp,dev_addr,buf,length);
}
static	void	asdu27(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)/*通道传输准备就绪*/
{
	struct	 	ASDU27	          *asdu_p;
	struct	 	ANALOG_CHANNEL_DATA  *dp;
	struct	 	WAVE_PROCESSING_DATA *wp;
	struct   	SB_HEAD sb_head;
	u_short  	FAN;
	int	 		i,no;
	u_int    	index;
	char   		dimension[40],description[64],phase[64];
	
	asdu_p=(struct ASDU27 *)buf;
	FAN=(u_short)asdu_p->FAN[0]+(u_short)asdu_p->FAN[1]*256;
	wp=search_wave_processp_with_FAN(ndp,dev_addr,FAN);
	if(wp==NULL)		       	return;
	if(wp->process_flag!=CM_YES)      	return;	
	wp->timeout=WAVE_TIMEOUT;
	no=search_wave_block_no(wp,FAN);
	if(no==CM_ERROR)	  return;
	wp->wave[no].timeout=sys_get_soft_timer();
	if(wp->wave[no].analog[asdu_p->ACC]!=NULL) { 
		free(wp->wave[no].analog[asdu_p->ACC]);				/*先释放此analog下面要重新分配*/
		wp->wave[no].analog[asdu_p->ACC]=NULL;
	}
	wp->wave[no].analog[asdu_p->ACC]=(struct ANALOG_CHANNEL_DATA *)malloc(sizeof(struct ANALOG_CHANNEL_DATA)+(wp->wave[no].analog_data_num+10)*4/*4个bytes用来存模拟量和对应点数的组合*/);/*对本通道分配内存*/	
	if(wp->wave[no].analog[asdu_p->ACC]==NULL) {			/*分配的地址analog_channel_data存一故障序号对应的一个通道的所有值*/
		if(comtrade_debug_flag==1) Comtrade_printf("ASDU27扰动数据内存分配失败");
		return;
	}
	for(i=0;i<wp->wave[no].analog_data_num;i++) wp->wave[no].analog[asdu_p->ACC]->data[i]=0;
	dp=wp->wave[no].analog[asdu_p->ACC];
	dp->process_flag=CM_YES;/**/
	dp->recv_flag=CM_NO;
	dp->ch_no=asdu_p->ACC;
	dp->data_index=0;               
	
	sb_head.source_app_id=ndp->app_id;
	sb_head.source_task_id=ndp->task_id;
	sb_head.destination_app_id=RDB_APP_ID;
	sb_head.destination_task_id=1;
	description[0]='\0';
	phase[0]='\0';
	if(rdb_proc_search_with_acc(&sb_head,dev_addr,dp->ch_no,&index,(u_char *)dimension,(u_char *)description,(u_char *)phase)>=0){
		if(strlen(description)>=63 || strlen(dimension)>=31 ){
			if(sys_language_flag==1)sprintf(&dp->ch_id[0],"ACC%d",dp->ch_no);
			else sprintf(&dp->ch_id[0],"通道%d",dp->ch_no);
			sprintf(&dp->uu[0],"A");
			strcpy(&dp->ph_name[0],"UNKOWN");
			dp->valid=1;			
		}
		else{
			strcpy(&dp->ch_id[0],description);		/*ch_id[]存描述如Ia*/
			strcpy(&dp->uu[0],dimension);			/*uu[]存最纲A*/
			strcpy(&dp->ph_name[0],phase);
			dp->valid=1;
		}
	}
	else{
		if(sys_language_flag==1)sprintf(&dp->ch_id[0],"ACC%d",dp->ch_no);
		else sprintf(&dp->ch_id[0],"通道%d",dp->ch_no);
		sprintf(&dp->uu[0],"A");
		strcpy(&dp->ph_name[0],"UNKOWN");
		dp->valid=1;
	}
	dp->C1[0]=asdu_p->C1[0];/*额定一次值*/
	dp->C1[1]=asdu_p->C1[1];
	dp->C1[2]=asdu_p->C1[2];
	dp->C1[3]=asdu_p->C1[3];
	dp->C2[0]=asdu_p->C2[0];/*额定二次值*/
	dp->C2[1]=asdu_p->C2[1];
	dp->C2[2]=asdu_p->C2[2];
	dp->C2[3]=asdu_p->C2[3];
	dp->K[0]=asdu_p->K[0];	/*参比因子*/
	dp->K[1]=asdu_p->K[1];
	dp->K[2]=asdu_p->K[2];
	dp->K[3]=asdu_p->K[3];
	send_disturb_asdu(ndp,dev_addr,buf,length);	
}
static	void	asdu28(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)
{
	struct	 	ASDU28  *asdu_p;
	struct	 	WAVE_PROCESSING_DATA *wp;
	u_short  	FAN;
	int	 		no;

	asdu_p=(struct ASDU28 *)buf;
	FAN=(u_short)asdu_p->FAN[0]+(u_short)asdu_p->FAN[1]*256;
	wp=search_wave_processp_with_FAN(ndp,dev_addr,FAN);
	if(wp==NULL) 					return;
	if(wp->process_flag!=CM_YES)      	return;
	wp->timeout=WAVE_TIMEOUT;
	no=search_wave_block_no(wp,FAN);
	if(no==CM_ERROR)	  	return;
	wp->wave[no].timeout=sys_get_soft_timer();	/*周期检查period_check_wave()时每一次	rhp->timeout=rhp->timeout-CHECK_WAVE_PERIOD;*/
	send_disturb_asdu(ndp,dev_addr,buf,length);/*回复asdu24同时把回复的asdu24存到wave[no].sendbuf[]*/
	#ifdef	_WAVE_DEBUG_
	Comtrade_printf("asdu28,addr=%d fan=%d ",dev_addr,FAN);
	#endif
}
struct	 DPI_DATA
{
	 u_char   FUN;
	 u_char   INF;
	 u_char   DPI;
};
static	void	asdu29(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)/*传输状态变位的初始状态*/
{
	struct	 	ASDU29  *asdu_p;
	struct	 	WAVE_PROCESSING_DATA *wp;
	//struct	 	DEV_ENTRY_DES_DATA *entry_p;
	struct	 	DPI_DATA *dp;
	struct   	SB_HEAD  sb_head;
	u_short  	FAN,TAP,save_ptr;
	int	 		i,j,no,s_no,recvflag;
	u_int   	index;
	char  		description[64];
	struct ASDU24_25 *asdu245p;

	/****************************************************/	
	asdu_p=(struct ASDU29 *)buf;
	FAN=(u_short)asdu_p->FAN[0]+(u_short)asdu_p->FAN[1]*256;
	wp=search_wave_processp_with_FAN(ndp,dev_addr,FAN);
	if(wp==NULL) 					return;
	if(wp->process_flag!=CM_YES)      	return;	
	wp->timeout=WAVE_TIMEOUT;
	
	asdu245p=(struct ASDU24_25 *)wp->send_buf;
	if(wp->cmd_resp_flag==CM_NO&&asdu245p->FAN[0]==asdu_p->FAN[0]&&asdu245p->FAN[1]==asdu_p->FAN[1])
	{
		wp->cmd_timeout=sys_get_soft_timer();
	}
	no=search_wave_block_no(wp,FAN);	/*6块中第几块*/
	if(no==CM_ERROR)	  return;
	wp->wave[no].timeout=sys_get_soft_timer();
	TAP=(u_short)asdu_p->TAP[0]+(u_short)asdu_p->TAP[1]*256;			/*带标志的状态变位位置TAP*/
	for(i=0;i<asdu_p->NOT;i++) {										/*带标志的状态变位数目NOT*/
		if( (sizeof(struct DPI_DATA)*(i+1)+16)>=MODULE_COMTRADE_MAX_MSG_LENGTH) break;/*还有剩余的FUN+INF+DPI不做处理*/
		dp=(struct DPI_DATA *)((u_char *)&asdu_p->FUN+sizeof(struct DPI_DATA)*i);
		for(j=0;j<MAX_WAVE_STATUS_NUM;j++)
			{
			if(wp->wave[no].status[j].recv_flag==CM_YES)
				{
				if(wp->wave[no].status[j].fun==dp->FUN
					&&wp->wave[no].status[j].inf==dp->INF)
					{
					s_no=j;
					break;
					}
				}
			else
				{
					s_no=j;
					sb_head.source_app_id=ndp->app_id;
					sb_head.source_task_id=1;
					sb_head.destination_app_id=RDB_APP_ID;
					sb_head.destination_task_id=1;
					description[0]='\0';
					if(rdb_proc_search_distub(&sb_head,dev_addr,dp->FUN,dp->INF,&index,(u_char *)description)>=0){
						if(strlen(description)<=63){
							strcpy(&wp->wave[no].status[s_no].ch_id[0],description);/*数字量的条目描述*/
						}
						else{
							sprintf(&wp->wave[no].status[s_no].ch_id[0],"FUN:%dINF:%d",dp->FUN,dp->INF);
						}
					}
					else {
						 sprintf(&wp->wave[no].status[s_no].ch_id[0],"FUN:%dINF:%d",dp->FUN,dp->INF);/* for test hu */
					}
					break;
				}
			}
		if(j>=MAX_WAVE_STATUS_NUM)
			{
			if(comtrade_debug_flag==1)Comtrade_printf("too many status input ???? \n");
			continue;
			}
		save_ptr=wp->wave[no].status[s_no].save_ptr;
		recvflag=CM_NO;
		for(j=0;j<save_ptr;j++)
			{
			if(wp->wave[no].status[s_no].data[j].dpi==dp->DPI
				&&wp->wave[no].status[s_no].data[j].TAP==TAP)
				{
				recvflag=CM_YES;
				break;
				}
			}
		if(recvflag==CM_NO)
			{
			wp->wave[no].status[s_no].process_flag=CM_YES;
			wp->wave[no].status[s_no].valid=1;
			wp->wave[no].status[s_no].recv_flag=CM_YES; 					/*收到一个条目*/
			wp->wave[no].status[s_no].ch_no=s_no;
			wp->wave[no].status[s_no].fun=dp->FUN;
			wp->wave[no].status[s_no].inf=dp->INF;
			wp->wave[no].status[s_no].data[save_ptr].dpi=dp->DPI;
			wp->wave[no].status[s_no].data[save_ptr].TAP=TAP;			/*几个点用一个TAP*/
			save_ptr=(save_ptr+1)%MAX_STATUS_DOT_NUM;
			 wp->wave[no].status[s_no].save_ptr=save_ptr;
			}
		else
			{
				if(comtrade_debug_flag==1)Comtrade_printf("received Repeat asdu29 ,give up\n");
			}
	}
}
static	void	asdu30(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)
{
	struct	 	ASDU30 *asdu_p;
	struct ASDU24_25 *asdu245p;
	struct	 	WAVE_PROCESSING_DATA *wp;
	u_short  	NDV,NFE,FAN;
	u_char	 	*datap;
	int	 	i,j,no,num;
	u_int 		data_index;
	//struct	DEV_FAN_DATA  *rhp;
	
	asdu_p=(struct ASDU30 *)buf;
	FAN=(u_short)asdu_p->FAN[0]+(u_short)asdu_p->FAN[1]*256;
	wp=search_wave_processp_with_FAN(ndp,dev_addr,FAN);
	if(wp==NULL)		       	return;
	if(wp->process_flag!=CM_YES)      	return;
	wp->timeout=WAVE_TIMEOUT;	
	asdu245p=(struct ASDU24_25 *)wp->send_buf;
	if(wp->cmd_resp_flag==CM_NO&&asdu245p->FAN[0]==asdu_p->FAN[0]&&asdu245p->FAN[1]==asdu_p->FAN[1])
		{/*通道内容多时导致超时*/
		wp->cmd_timeout=sys_get_soft_timer();
		}
	no=search_wave_block_no(wp,FAN);		
	if(no==CM_ERROR)	  
		return;
	if(wp->wave[no].analog[asdu_p->ACC]==NULL)		
		return;			/*asdu27中malloc了一个ANALOG_CHANNEL_DATA*/
	if(wp->wave[no].analog[asdu_p->ACC]->ch_no!=asdu_p->ACC)
		return;
	if(wp->wave[no].analog[asdu_p->ACC]->process_flag!=CM_YES) 
		return;	/*asdu27中dp->process_flag=CM_YES*/
	wp->wave[no].timeout=sys_get_soft_timer();
	NFE=(u_short)asdu_p->NFE[0]+(u_short)asdu_p->NFE[1]*256;			/*第一个元素序号*/
	NDV=(u_short)asdu_p->NDV;											/*一个asdu中扰动值的数目*/
	datap=(u_char *)&asdu_p->SDV[0];									/*单个扰动值SDV0~n*/
	
	data_index=wp->wave[no].analog[asdu_p->ACC]->data_index;			/*asdu27中初始为0*/
	j=0;
	num=0;
	if((data_index==0)||(((wp->wave[no].analog[asdu_p->ACC]->data[data_index-1]>>16)&0xffff)<NFE)){/*第一个扰动数据asdu30或者是上个NFE小于这次的NFE*/
	     	for(i=data_index;i<(data_index+(u_int)NDV);i++){
				if(i<(wp->wave[no].analog_data_num+9)){
				     wp->wave[no].analog[asdu_p->ACC]->data[i]=(u_int)(NFE+j)*0x10000+(u_int)((u_int)datap[num*2]+(u_int)datap[num*2+1]*256);
				     j++;
				     num++;
				}
	    	}
	    	data_index=data_index+num;
	    	wp->wave[no].analog[asdu_p->ACC]->data_index=data_index;		/*当前收到的总点数*/
        }
        else	{
             	if(comtrade_debug_flag==1)Comtrade_printf("received Repeat asdu30 ,give up\n");
        }	
}
static	void	comtrade_recv_err_frame(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,struct	 	WAVE_PROCESSING_DATA *wp,u_short FAN)
{

		struct		DEV_FAN_DATA  *rhp;
		int	 	i;
		//u_char str[100];
		if(comtrade_debug_flag==1)Comtrade_printf("dev %d comtrade_recv_unexpect_frame31 fan=%04x \n",dev_addr,FAN);
		/*logMsg("\n dev %d comtrade_recv_unexpect_frame31 fan=%04x           ",dev_addr,FAN);*/
		rhp=search_asdu23_with_DEVADDR(ndp,dev_addr);
		if(rhp!=NULL)
			{
			for(i=0;i<MAX_WAVE_NUM;i++) 
				{ 
					if(rhp->tab[i].valid_flag==CM_YES && rhp->tab[i].recv_flag==CM_NO && rhp->tab[i].FAN==FAN) 
					{
						rhp->tab[i].getnot_flag=0x55; 
					}
				}
			}
		if(wp!=NULL)
		{
			wp->cmd_resp_flag=CM_YES;
			wp->cmd_times=0;
		}
		check_asdu23_with_dev(ndp,dev_addr);
		return;
}

static	void	asdu31(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)
{
	struct	 	ASDU31 *asdu_p;
	struct	 	DEV_FAN_DATA *ddp;
	struct	 	WAVE_PROCESSING_DATA *wp;
	//struct		DEV_FAN_DATA  *rhp;
	struct ASDU24_25 *asdu245p;
	u_short  	FAN;
	int	 	i,no;

	asdu_p=(struct ASDU31 *)buf;
	FAN=(u_short)asdu_p->FAN[0]+(u_short)asdu_p->FAN[1]*256;
	wp=search_wave_processp_with_FAN(ndp,dev_addr,FAN);
	if(wp==NULL) 
		{
		wp=search_wave_processp_with_DEVADDR(ndp,dev_addr);
		if(wp!=NULL)
		{
			asdu245p=(struct ASDU24_25 *)wp->send_buf;
			if(wp->cmd_resp_flag==CM_NO&&asdu245p->FAN[0]==asdu_p->FAN[0]&&asdu245p->FAN[1]==asdu_p->FAN[1])
			{
				comtrade_recv_err_frame(ndp,dev_addr,wp,FAN);
			}
		}
		if(comtrade_debug_flag==1)Comtrade_printf("dev %d comtrade_recv_unknow_frame31 fan=%04x \n",dev_addr,FAN);
		/*logMsg("\ndev %d comtrade_recv_unknow_frame31 fan=%04x           ",dev_addr,FAN);*/
		return;
		}
	if(wp->process_flag!=CM_YES)	
	{
		/*device send terminal anwser without asdu26*/
		comtrade_recv_err_frame(ndp,dev_addr,wp,FAN);
		return;
	}
	wp->timeout=WAVE_TIMEOUT;
	no=search_wave_block_no(wp,FAN);
	if(no==CM_ERROR)	  				return;
	wp->wave[no].timeout=sys_get_soft_timer();
	switch(asdu_p->TOO) {
		case  32:
		case  33:				/*扰动数据传输结束*/
		case  34:
		      wp->process_block_flag=CM_NO;
		      wp->wave[no].process_flag=CM_NO;
		      if(asdu_p->TOO==32) 
		      {
		      	wp->wave[no].recv_flag=CM_YES;/*不带中止的扰动数据传输的结束*/
		      }
		      else  
		      {
		      	  wp->wave[no].recv_flag=CM_NO;				 /*中止的传输结束，下次还要传*/
		      	  wp->wave[no].flag=CM_NO;						/*中止则置此块无效*/
		      	  if(comtrade_debug_flag==1) Comtrade_printf("DEV:%d WAVE: FAN:%d no:%d: asdu_p->TOO:%d fail",dev_addr,FAN,no,asdu_p->TOO);
		      }
			wp->timeout=WAVE_TIMEOUT;
			wp->cmd_resp_flag=CM_YES;
			wp->cmd_times=0;
			ddp = ndp->dev_fan_data.dev_fan_head;
		      while(ddp!=NULL)
              		{
					if(ddp->dev_addr==dev_addr) 	break;					
					ddp=ddp->next;
			  }
		      if(ddp!=NULL) {
			      for(i=0;i<MAX_WAVE_NUM;i++) {				/*在32块中找出对应块*/
				      if(ddp->tab[i].FAN==FAN&&ddp->tab[i].valid_flag==CM_YES) {
					      if(asdu_p->TOO==32)     	ddp->tab[i].recv_flag=CM_YES;
					      else       	 ddp->tab[i].recv_flag=CM_NO;	
					      ddp->tab[i].process_flag=CM_NO;		/*中止的传输结束，使此块重新传*/
					      break;
				      }
			      }
		      }
		      #ifdef _WAVE_DEBUG_
		      if(asdu_p->TOO==32)  Comtrade_printf("DEV:%d WAVE:%d is:success",dev_addr,FAN);
		      else   Comtrade_printf("DEV:%d WAVE: FAN:%d no:%d: asdu_p->TOO:%d fail",dev_addr,FAN,no,asdu_p->TOO);
		      #endif
			  send_disturb_asdu(ndp,dev_addr,buf,length);
		      check_asdu23_with_dev(ndp,dev_addr);
		      return;
		case  35:
		case  36:
		case  37:	/*通道传输结束*/
		      wp->wave[no].analog[asdu_p->ACC]->process_flag=CM_NO;
		      if(asdu_p->TOO==35) 			/*不带中止的通道传输的结束*/
		      {  
		      		wp->wave[no].analog[asdu_p->ACC]->recv_flag=CM_YES;
		      }
		      else
		      {
		      	wp->wave[no].analog[asdu_p->ACC]->recv_flag=CM_NO;
		      	if(comtrade_debug_flag==1) Comtrade_printf("DEV:%d FAN:%d analog:%d fail TOO:%d",dev_addr,FAN,asdu_p->ACC,asdu_p->TOO);
		      }
		      #ifdef  _WAVE_DEBUG_
		      if(asdu_p->TOO==35) Comtrade_printf("DEV:%d wave analog(fan=%d acc=%d no=%d): success",dev_addr,FAN,asdu_p->ACC,no);
		      else Comtrade_printf("DEV:%d wave analog: fail asdu_p->TOO:%d",dev_addr,asdu_p->TOO);
		      #endif
		      break;
		case  38:
		case  39:
		case  40:	/*状态变位传输的结束*/
			if(39==asdu_p->TOO || 40==asdu_p->TOO)
			{
				if(comtrade_debug_flag==1) Comtrade_printf("DEV:%d FAN:d digital fail TOO:%d",dev_addr,FAN,asdu_p->TOO);
			}
			#ifdef  _WAVE_DEBUG_
		      if(asdu_p->TOO==38) Comtrade_printf("DEV:%d wave digital(fan=%d acc=%d no=%d): success",dev_addr,FAN,asdu_p->ACC,no);
		      else Comtrade_printf("DEV:%d wave digital: fail asdu_p->TOO:%d",dev_addr,asdu_p->TOO);
		      #endif
		      break;
		default:
		      break;
	}
	send_disturb_asdu(ndp,dev_addr,buf,length);
}

static	void	not_suppb(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char * buf,int length)
{
	struct	ASDU_HEAD  *asdu_p;
	asdu_p=(struct	ASDU_HEAD *)buf;
	Comtrade_printf("cpu1:mes from dispatch_bottom() not support,asdu type = %d",asdu_p->asdu_type);
	return;
}
static void ask_asdu24(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,struct	ASDU23_TAB_DATA *dp)/*故障选择*/
{
	u_char	 buf[60];
	struct	 ASDU24_25 *asdu_p;
	struct	WAVE_PROCESSING_DATA  *rhp;
	
	rhp=search_wave_processp_with_DEVADDR(ndp,dev_addr);
        if(rhp==NULL) return;        

	asdu_p=(struct ASDU24_25 *)buf;
	asdu_p->asdu_type=24;
	asdu_p->vsq=0x81;
	asdu_p->cot=31;
	asdu_p->address=0;
	asdu_p->fun=dp->fun;
	asdu_p->nouse=0;
	asdu_p->TOO=1;		/*故障的选择*/
	asdu_p->TOV=1;		/*瞬时值*/
	asdu_p->FAN[0]=LSB(dp->FAN);
	asdu_p->FAN[1]=MSB(dp->FAN);
	asdu_p->ACC=0;
	rhp->cmd_times=0;
	rhp->cmd_resp_flag=CM_NO;	
	rhp->send_length=sizeof(struct ASDU24_25);
	memcpy(rhp->send_buf,buf,rhp->send_length);
	rhp->cmd_timeout=sys_get_soft_timer();
	send_dev_message(ndp,dev_addr,buf,sizeof(struct ASDU24_25));	/*buf=|dev_addr|+|data_length|+|asdu24| 故障选择*/
}
static void send_disturb_asdu(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)/*length= |dev_addr|+|data_length|+|asdux|*/
{
	struct	ASDU_HEAD  *asdu_p;
	struct	ASDU24_25  *asdu24_p;
	struct	ASDU26  *asdu26_p;
	struct	ASDU27  *asdu27_p;
	struct	ASDU28  *asdu28_p;
	struct	ASDU31  *asdu31_p;
	u_char	send_buf[MAX_DISTURB_ASDU_LENGTH];
	struct WAVE_PROCESSING_DATA *rhp;
	//int	i;
	
	rhp=search_wave_processp_with_DEVADDR(ndp,dev_addr);
	if(rhp==NULL)	return;
	asdu_p=(struct ASDU_HEAD *)buf;
	asdu24_p=(struct ASDU24_25 *)send_buf;
	asdu24_p->asdu_type=24;
	asdu24_p->vsq=0x81;
	asdu24_p->cot=31;				/*扰动数据的传输*/
	asdu24_p->address=0;
	asdu24_p->fun=asdu_p->fun;
	asdu24_p->nouse=0;
	switch(asdu_p->asdu_type) {
	      	case  	26:				/*上次收到的为asdu26*/
		    	asdu26_p=(struct ASDU26 *)buf;
		    	asdu24_p->TOO=2;	/*请求扰动数据*/
		    	asdu24_p->TOV=1;
		    	asdu24_p->FAN[0]=asdu26_p->FAN[0];
		    	asdu24_p->FAN[1]=asdu26_p->FAN[1];
		    	asdu24_p->ACC=0;		    	
		    	send_dev_message(ndp,dev_addr,send_buf,sizeof(struct ASDU24_25));
		    	memcpy(rhp->send_buf,send_buf,sizeof(struct ASDU24_25));
		    	rhp->cmd_times=0;
			rhp->cmd_resp_flag=CM_NO;			
			rhp->cmd_timeout=sys_get_soft_timer();
		    	rhp->send_length=sizeof(struct ASDU24_25);
		    	break;
	      	case  	27:
		    	asdu27_p=(struct ASDU27 *)buf;
		    	asdu24_p->TOO=8;	/*通道的请求*/
		    	asdu24_p->TOV=1;
		    	asdu24_p->FAN[0]=asdu27_p->FAN[0];
		    	asdu24_p->FAN[1]=asdu27_p->FAN[1];
		    	asdu24_p->ACC=asdu27_p->ACC;
		    	send_dev_message(ndp,dev_addr,send_buf,sizeof(struct ASDU24_25));
		    	memcpy(rhp->send_buf,send_buf,sizeof(struct ASDU24_25));
		    	rhp->cmd_times=0;
			rhp->cmd_resp_flag=CM_NO;			
			rhp->cmd_timeout=sys_get_soft_timer();
		    	rhp->send_length=sizeof(struct ASDU24_25);
		    	break;
	      	case  	28:				/*上次为asdu28*/
		    	asdu28_p=(struct ASDU28 *)buf;
		    	asdu24_p->TOO=16;	/*请求带标志的状态变位*/
		    	asdu24_p->TOV=1;
		    	asdu24_p->FAN[0]=asdu28_p->FAN[0];
		    	asdu24_p->FAN[1]=asdu28_p->FAN[1];
		    	asdu24_p->ACC=0;
		    	send_dev_message(ndp,dev_addr,send_buf,sizeof(struct ASDU24_25));
		    	memcpy(rhp->send_buf,send_buf,sizeof(struct ASDU24_25));
		    	rhp->cmd_times=0;
			rhp->cmd_resp_flag=CM_NO;			
			rhp->cmd_timeout=sys_get_soft_timer();
		    	rhp->send_length=sizeof(struct ASDU24_25);
		    	break;
	      	case  	31:
		    	asdu24_p->asdu_type=25;
		    	asdu31_p=(struct ASDU31 *)buf;
		    	switch(asdu31_p->TOO) {	/*不带中止的扰动数据传输的结束*/
			  	case	32:
					asdu24_p->TOO=64;	/*本asdu24回成功的扰动数据传输(肯定)*/
					break;
			  	case	33:
			  	case	34:			/*中止的扰动数据传输的结束*/
					asdu24_p->TOO=65;	/*不成功的扰动数据传输(否定)*/
					break;
			  	case	35:			/*不带中止的通道传输的结束*/
					asdu24_p->TOO=66;	/*成功的通道传输(肯定)*/
					break;
			  	case	36:
			  	case	37:
					asdu24_p->TOO=67;
					break;
			  	case	38:
					asdu24_p->TOO=68;	/*成功的带标志状态变位传输*/
					break;
			  	case	39:
			  	case	40:
					asdu24_p->TOO=69;
					break;
			  	default:
					return;
					break;
		    	}
		    	asdu24_p->TOV=1;
		    	asdu24_p->FAN[0]=asdu31_p->FAN[0];
		    	asdu24_p->FAN[1]=asdu31_p->FAN[1];
		    	asdu24_p->ACC=asdu31_p->ACC;
		    	send_dev_message(ndp,dev_addr,send_buf,sizeof(struct ASDU24_25));
		    	memcpy(rhp->send_buf,send_buf,sizeof(struct ASDU24_25));	/*再存到one_wave_data.sendbuf[]中*/		    	
		    	if(asdu24_p->TOO==64||asdu31_p->TOO==65)	{
		    		rhp->send_length=0;/*sizeof(struct	ASDU24_25);*/
		    		rhp->cmd_times=0;
				rhp->cmd_resp_flag=CM_YES;			
				rhp->cmd_timeout=sys_get_soft_timer();
			}
		    	else   	{
		    		rhp->cmd_times=0;
				rhp->cmd_resp_flag=CM_NO;			
				rhp->cmd_timeout=sys_get_soft_timer();
		    		rhp->send_length=sizeof(struct ASDU24_25);
		    	}
		    	break;
	      	default:
		    	break;
	}
}

static void 	register_mdl_dev_inf(struct MDL_COMTRADE_DATA *ndp,u_int source_app_id,u_int source_task_id,u_short dev_addr)
{
	struct MUL_DEV_STRUCT  *rhp,*rhp_last;	
	rhp=ndp->mul_dev_head;
	while(rhp!=NULL){
		if(rhp->dev_addr==dev_addr ) {/*已有*/
			rhp->source_app_id=source_app_id;
			rhp->source_task_id=source_task_id;
			return;
		}
		rhp=rhp->next;
	}
	rhp=(struct MUL_DEV_STRUCT *) malloc(sizeof(struct MUL_DEV_STRUCT));/*无*/
	rhp->next=NULL;
	rhp->source_app_id=source_app_id;
	rhp->source_task_id=source_task_id;
	rhp->dev_addr=dev_addr;
	if(ndp->mul_dev_head==NULL) ndp->mul_dev_head=rhp;
	else  {
		rhp_last=ndp->mul_dev_head;
		while(rhp_last->next!=NULL) rhp_last=rhp_last->next;
		rhp_last->next=rhp;									/*加到链尾*/
	}
}
static	int send_dev_message(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)/*length为|asdux|长度*/
{
	u_char	send_buf[MODULE_COMTRADE_MAX_MSG_LENGTH];
	struct	MODULE_COMTRADE_RESP_DATA	*resp_data;
	struct	MUL_DEV_STRUCT *rhp;
	struct 	SOFT_BUS_HEAD *send_p;	
	struct  ASDU24_25 *asdu24_p;
	u_int 	destination_app_id,destination_task_id,asdu_length;
	int 	errorno,send_length;	
	
	send_length=sizeof(struct SOFT_BUS_HEAD)+sizeof(struct	MODULE_COMTRADE_RESP_DATA)-1+length;
	if(send_length>=MODULE_COMTRADE_MAX_MSG_LENGTH){
		Comtrade_printf("asdu24 length err ");
		return	-1;
	}
	asdu24_p=(struct ASDU24_25*)buf; 
	if(comtrade_debug_flag==1)Comtrade_printf(" dev=%d send asdu%d FAN=%02x%02x ACC=%d too=%d  ",dev_addr,asdu24_p->asdu_type,asdu24_p->FAN[1],asdu24_p->FAN[0],asdu24_p->ACC,asdu24_p->TOO);
	
	send_p=(struct SOFT_BUS_HEAD*)send_buf;
	asdu_length=length;						/*asdu24_25长度不会超过256*/
		rhp=ndp->mul_dev_head;
		while(rhp!=NULL){
			if(rhp->dev_addr==dev_addr ){
				destination_app_id=rhp->source_app_id;
				destination_task_id=rhp->source_task_id;
				break;
			}
			rhp=rhp->next;
		}
		if(rhp==NULL) return -1;
		mdl_comtrade_encode_softbus_head(MDL_COMTRADE_APPID,1,destination_app_id,destination_task_id,(struct SOFT_BUS_HEAD*)send_buf,0);	
		send_p->length=send_length-12;
		resp_data=(struct MODULE_COMTRADE_RESP_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
		resp_data->result=0;
		resp_data->interface_id=HTONL(1);	  /*1:103转comtrade模块向规约发送数据*/  	
		resp_data->resp.data.dev_addr=HTONS(dev_addr);
		resp_data->resp.data.data_length=HTONL(asdu_length);/*|asdux|*/
		memcpy(&resp_data->resp.data.data[0],&buf[0],asdu_length);
		if(SBA_send(send_p,&errorno)==-1) return -1;
		return 0;
}
static void insert_dev_fan(struct MDL_COMTRADE_DATA *ndp,struct DEV_FAN_DATA *rhp)
{	
	if(ndp->dev_fan_data.dev_fan_head==NULL)	ndp->dev_fan_data.dev_fan_head=rhp;
	else	{
		rhp->next=ndp->dev_fan_data.dev_fan_head;
		ndp->dev_fan_data.dev_fan_head->prev=rhp;
		ndp->dev_fan_data.dev_fan_head=rhp;/*加在头部*/
	}
	ndp->dev_fan_data.dev_fan_num++;
}

//static struct  ASDU23_TAB_DATA *search_asdu23_tab(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,int FAN)/*有修改,原来没有地址匹配*/
//{
//	int	j;
//	struct DEV_FAN_DATA *rhp;
//	rhp=ndp->dev_fan_data.dev_fan_head;
//	while(rhp!=NULL)
//	{
//     		if(rhp->dev_addr==dev_addr)
//     		{
//	      		for(j=0;j<MAX_WAVE_NUM;j++) {
//					if(rhp->tab[j].FAN==FAN && rhp->tab[j].valid_flag==CM_YES && rhp->tab[j].process_flag==CM_YES) {
//						return 	&(rhp->tab[j]);
//					}
//				}
//			}
//			rhp=rhp->next;
//	}
//	return NULL;
//}

static struct DEV_FAN_DATA *search_asdu23_with_DEVADDR(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	struct DEV_FAN_DATA *rhp;
	rhp=ndp->dev_fan_data.dev_fan_head;
	while(rhp!=NULL)
	{
		if(rhp->dev_addr==dev_addr)	return rhp;
		rhp=rhp->next;
	}
	return NULL;
}
//static struct DEV_FAN_DATA *search_asdu23_next_with_DEVADDR(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
//{
//	struct DEV_FAN_DATA *rhp;
//
//	rhp=ndp->dev_fan_data.dev_fan_head;
//	while(rhp!=NULL) 
//	{
//		if(rhp->dev_addr==dev_addr)	break;
//		rhp=rhp->next;
//	}
//	if(rhp!=NULL)					
//	{
//		if(rhp->next!=NULL) return(rhp->next);		/**/
//		else return(ndp->dev_fan_data.dev_fan_head);		/*最后一个*/
//	}
//	else	return NULL;		
//}

static 	time_t 	sys_time_to_convert(struct SYS_TIME *t)
{
#ifndef _WIN32
	struct 	 tm ansi_time;	
	ansi_time.tm_sec=t->msecond/1000;
	ansi_time.tm_min=t->minute;	
	ansi_time.tm_hour=t->hour;
	if(t->day<1) ansi_time.tm_mday=1;
	else ansi_time.tm_mday=t->day;
	if(t->month<1)	ansi_time.tm_mon=0;
	else	ansi_time.tm_mon=t->month-1;
	if(t->year<1990) ansi_time.tm_year=1990-1900;
	else ansi_time.tm_year=t->year-1900;
	ansi_time.tm_isdst=1;	
	return  mktime(&ansi_time);
#else
	return time(0);
#endif
}
static	int	deal_min_fan(struct MDL_COMTRADE_DATA *ndp,struct DEV_FAN_DATA  *rdp,struct	WAVE_PROCESSING_DATA *rhp)
{
	int	i,tab_no,flag;
	u_short	fan;
	u_int  timebase,mindelttime,nowdelttime,nowtime;
	
	if(rhp->dev_addr == 0)
	{
		if(search_wave_processp_with_DEVADDR(ndp,rdp->dev_addr)!=NULL)
		{
			if(comtrade_debug_flag==1) 
				Comtrade_printf("装置%d已有处理波形结构！！！，不召唤波形",rdp->dev_addr);
			return -1;
		}
	}
	if(rhp->dev_addr==rdp->dev_addr)
	{
	  for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) 
	  {
	  	if(rhp->wave[i].flag==CM_NO) break;
	  }
	  if(i>=MAX_WAVE_BLOCK_NUM) 
	  {
	  	if(comtrade_debug_flag==1)Comtrade_printf("too much wave blocks ");
	  	return -1;
	  }
	}
	flag=CM_NO;
	/*Comtrade_printf("addr=%d  deal_min_fan",rhp->dev_addr);*/
	if(rhp->dev_addr!=rdp->dev_addr)timebase=0;/*处理波形结构为空，新NOF波形*/
	else
	{
		timebase=sys_time_to_convert(&rhp->wave[0].first_point_time);/*该NOF第一块时间*/
	}
	for(i=0;i<MAX_WAVE_NUM;i++) { 
		if(rdp->tab[i].valid_flag==CM_YES && rdp->tab[i].recv_flag==CM_NO && rdp->tab[i].getnot_flag==CM_NO) 
			{
			nowtime=sys_time_to_convert(&rdp->tab[i].time);
			if(nowtime>timebase)nowdelttime=nowtime-timebase; /*找最老的或时间最近的*/
			else nowdelttime=timebase-nowtime;
			if(flag==CM_NO) {
				flag=CM_YES;
				mindelttime=nowdelttime;
				fan=rdp->tab[i].FAN;					
				tab_no=i;
			}
			else	{
				if(mindelttime>nowdelttime) {
					mindelttime=nowdelttime;
					fan=rdp->tab[i].FAN;					
					tab_no=i;
				}
				else if(mindelttime==nowdelttime){
					if(fan>rdp->tab[i].FAN){
						fan=rdp->tab[i].FAN;					
					  tab_no=i;
					}
				}
			}
		}
	}
	if(flag==CM_NO)	{return -1;/*Comtrade_printf("addr=%d  无需要召唤波形",rhp->dev_addr);*/}
	if((rhp->process_flag==CM_YES)&&(mindelttime>30))
/*如果所要召唤的波形和当前召唤的波形时间差	
	大于30,认为是不同的故障*/
		{
/*		rhp->timeout=0;
    Comtrade_printf("addr=%d  波形时间差大于30",rhp->dev_addr);
		return -1;*/
		}
	rhp->dev_addr=rdp->dev_addr;
	rhp->timeout=WAVE_TIMEOUT;
	if(rdp->tab[tab_no].times<20) {						
		ask_asdu24(ndp,rdp->dev_addr,&rdp->tab[tab_no]);
		rdp->tab[tab_no].times++;
		rdp->no_check_ptr=tab_no;
	}
	else	{
		ask_asdu24(ndp,rdp->dev_addr,&rdp->tab[tab_no]);
		rdp->tab[tab_no].getnot_flag=0x55;
		rdp->tab[tab_no].times=0;						
	}	
	rhp->timeout=WAVE_TIMEOUT;
	return 0;
}	

static void period_check_asdu23(struct MDL_COMTRADE_DATA *ndp)
{
	//time_t	my_time;		
	int	ret,wave_ptr_addr;	
	struct	DEV_FAN_DATA  *rdp,*rdprec;
	struct	WAVE_PROCESSING_DATA *rhp;
	SB_HEAD sbhead;
	u_char devstate;
	sbhead.source_app_id=ndp->app_id;
	sbhead.source_task_id=ndp->task_id;
	sbhead.destination_app_id=RDB_APP_ID;
	sbhead.destination_task_id=1;
		
	rhp=search_wave_processp_free(ndp,0);/*未使用的处理波形结构*/
	if(rhp==NULL)return;/*wave block too many */
	wave_ptr_addr=ndp->wave_data.process_dev_ptr;/*上次选择故障的装置地址*/
	if(wave_ptr_addr==0) rdp=ndp->dev_fan_data.dev_fan_head;
	else 	
		{
		rdp=search_asdu23_with_DEVADDR(ndp,wave_ptr_addr);/*找到上次要波形的装置对应的FAN结构*/
		if(rdp==NULL)rdp=ndp->dev_fan_data.dev_fan_head;
		else
			{
			if(rdp->next==NULL)rdp=ndp->dev_fan_data.dev_fan_head;
			else rdp=rdp->next;  /*检查下一个装置*/
			}
		}
	rdprec=rdp;
	while(1)
		{
		if(rdp==NULL)	return;	
		devstate=0;
		rdb_proc_get_dev_sta(&sbhead,rdp->dev_addr,&devstate);
		if(((devstate&0x30)==0x20)||((devstate&0xC0)==0x80))
			{
			if(search_wave_processp_free(ndp,rdp->dev_addr)==NULL)/*正在处理的波形结构中是否存在该装置*/
				{
				ret=deal_min_fan(ndp,rdp,rhp);/*没有该装置 允许选择故障*/
				if(ret==0)
					{
					ndp->wave_data.process_dev_ptr=rdp->dev_addr;
					return;
					}
				}
			}
		if(rdp->next==NULL)rdp=ndp->dev_fan_data.dev_fan_head;
		else rdp=rdp->next;
		if(rdp==rdprec)break;
		}
	return;
}
static void check_asdu23_with_dev(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	//time_t	my_time;		
//	int	ret;	
	struct	DEV_FAN_DATA  *rdp;
	struct	WAVE_PROCESSING_DATA *rhp;
	
	rhp=search_wave_processp_free(ndp,dev_addr);
	if(rhp==NULL)return;/*wave block no in processing */
	rdp=search_asdu23_with_DEVADDR(ndp,dev_addr);
	//if(rdp!=NULL)ret=deal_min_fan(ndp,rdp,rhp);
	if(rdp!=NULL)deal_min_fan(ndp,rdp,rhp);
#if 0	
	if(ret==0)return;
	else
		{/*当前装置已经没有临近时间的波形记录*/
		if(rhp->process_flag==CM_YES)
			{
			Comtrade_printf("check_asdu23_with_dev save_wave ");
			save_wave(ndp,rhp->dev_addr,rhp);
			}
		rhp->process_flag=CM_NO;
		rhp->dev_addr=0;
		period_check_asdu23(ndp);
		}
#endif	
	return;
}

static void period_check_wave(struct MDL_COMTRADE_DATA *ndp)
{
	int	i;
	time_t	my_time;
	SB_HEAD sbhead;
	u_char devstate;
	struct	WAVE_PROCESSING_DATA *rhp;
	sbhead.source_app_id=ndp->app_id;
	sbhead.source_task_id=ndp->task_id;
	sbhead.destination_app_id=RDB_APP_ID;
	sbhead.destination_task_id=1;
	
	for(i=0;i<MAX_WAVE_PROCESS_NUM;i++)
		{
		rhp=ndp->wave_data.process_dev[i];
		if(rhp!=NULL) 
			{
			if(rhp->dev_addr!=0)
				{
				if(comtrade_debug_flag==1) Comtrade_printf("i=%d addr=%d process_flag=%d NOF=%d ",i,rhp->dev_addr,rhp->process_flag,rhp->NOF);
				devstate=0;
				rdb_proc_get_dev_sta(&sbhead,rhp->dev_addr,&devstate);
				if(((devstate&0x30)!=0x20)&&((devstate&0xC0)!=0x80))
					{
					if(comtrade_debug_flag==1)Comtrade_printf("装置%d 断,释放已经召唤的波形\n",rhp->dev_addr);
					release_wave_processp_block(ndp,rhp);
					continue;
					}
				rhp->timeout=rhp->timeout-CHECK_WAVE_PERIOD;/*每收到asdu26 27 28 29 30 31时置为70*/
				rhp->wave_total_timeout++;
				if(rhp->timeout<=0||rhp->wave_total_timeout>=200) /*70s未收到此NOF*/
					{	
					save_wave(ndp,rhp->dev_addr,rhp);/*存此NOF的扰动数据*/
					rhp->dev_addr=0;
					rhp->process_flag=CM_NO;
					period_check_asdu23(ndp);
					continue;				
					}
				if(rhp->cmd_resp_flag==CM_NO)/*下发ASDU24 25时置CM_NO，收到ASDU31时置CM_YES，即作用域为状态变位传输或某个通道数据传输全过程*/
					{
					my_time=sys_get_soft_timer()-rhp->cmd_timeout;
					if(my_time>=WAVE_CMD_TIMEOUT) 
						{
						if(rhp->send_length<=0) 
							{
							rhp->cmd_times=0;
							rhp->cmd_resp_flag=CM_YES;
							rhp->send_length=0;
							rhp->cmd_timeout=sys_get_soft_timer();
							if(comtrade_debug_flag==1)Comtrade_printf(" 装置%d 命令超时len＝0  ",rhp->dev_addr);
							check_asdu23_with_dev(ndp,rhp->dev_addr);
							}
						else 	
							{
							if(comtrade_debug_flag==1)Comtrade_printf(" 装置%d 命令超时  ",rhp->dev_addr);
							if(rhp->cmd_times<WAVE_CMD_RESEND_TIMES) 
								{						
								send_dev_message(ndp,rhp->dev_addr,&rhp->send_buf[0],rhp->send_length);
								rhp->cmd_timeout=sys_get_soft_timer();							
								rhp->cmd_times++;
								rhp->timeout=WAVE_TIMEOUT;
								}
							else 	
								{
								rhp->cmd_times=0;
								rhp->cmd_resp_flag=CM_YES;
								rhp->send_length=0;
								rhp->cmd_timeout=sys_get_soft_timer();
								if(comtrade_debug_flag==1)Comtrade_printf(" 装置%d命令超时次数大于%d 重新召唤波形",rhp->dev_addr,WAVE_CMD_RESEND_TIMES);
								check_asdu23_with_dev(ndp,rhp->dev_addr);
								}
							} 
						}
				}
				else
					{
					check_asdu23_with_dev(ndp,rhp->dev_addr);
					}
				}
			else
				{
				period_check_asdu23(ndp);
				}
			}
		}

}


static	void save_wave(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,struct WAVE_PROCESSING_DATA *wdp)
{
	int 	i,no,ret;	
	struct  WAVE_REPORT report;
	char	 	filename_cfg[40],filename_dat[40],filename_hdr[40];

	
	if(wdp!=NULL)wdp->wave_total_timeout=0;
	else return;
	if(sort_wave_index(ndp,wdp)==CM_ERROR) {
		Comtrade_printf("sort err ");
		return;
	}
	if(sys_dccu_precept!=0 && sys_devprot_wave_running==SYS_ACTIVE){/*非单机运行且召唤波形*/
		dccu_send_asdu255(ndp,dev_addr);							/*同步备机*/
	}
	Comtrade_printf("装置 %d 保存波形%d",dev_addr,wdp->NOF);
	save_wave_hdr(dev_addr,0,wdp);
	save_wave_data(dev_addr,0,wdp);
	save_wave_cfg(dev_addr,0,wdp);
	report.dev_addr=dev_addr;
	report.nof=wdp->NOF;
	report.time=wdp->start_time;
	report.time.second=wdp->start_time.msecond/1000;
	report.time.msecond=wdp->start_time.msecond%1000;	
	report.fault_time=wdp->end_time;
	report.fault_time.second=wdp->end_time.msecond/1000;
	report.fault_time.msecond=wdp->end_time.msecond%1000;	
	report.fan_num=wdp->wave_block_num;
	for(i=0;i<report.fan_num;i++){
		no=wdp->index[i];
		report.fandata[i].time=wdp->wave[no].time;
		report.fandata[i].fan=wdp->wave[no].FAN;
	}				
	report.source_file_flag=0;
	memset(report.source_file_name,0,MDL_HTDB_FILE_NAME_LENGTH);
	
	//if(msgQSend(ndp->wave_file_msg_id,(u_char*)&report,sizeof(struct  WAVE_REPORT),NO_WAIT,MSG_PRI_NORMAL)==CM_ERROR)
	ret= FBAppendElement(&ndp->wave_file_cc, (char *)&report, sizeof(struct  WAVE_REPORT));
	if(ret<0) 	
	{
		Comtrade_printf("send to wave_file_msg_id msg err");
		sprintf(filename_hdr,"%s/%d_%d.hdr",mdl_comtrade_wave_path,dev_addr,wdp->NOF);
		sprintf(filename_cfg,"%s/%d_%d.cfg",mdl_comtrade_wave_path,dev_addr,wdp->NOF);
		sprintf(filename_dat,"%s/%d_%d.dat",mdl_comtrade_wave_path,dev_addr,wdp->NOF);
		
//		if(sys_del_file_insert(2*60,filename_hdr,40)<0)
//			{  
//				Comtrade_printf("波形：%s插入波形删除队列失败，强制删除",filename_cfg);
//	               if(remove(filename_cfg)!=CM_OK)Comtrade_printf("remove %s Fail",filename_cfg);
//	               if(remove(filename_dat)!=CM_OK)Comtrade_printf("remove %s Fail",filename_dat);
//	               if(remove(filename_hdr)!=CM_OK)Comtrade_printf("remove %s Fail",filename_hdr);
//			}
		if(remove(filename_cfg)!=CM_OK)Comtrade_printf("remove %s Fail",filename_cfg);
		if(remove(filename_dat)!=CM_OK)Comtrade_printf("remove %s Fail",filename_dat);
		if(remove(filename_hdr)!=CM_OK)Comtrade_printf("remove %s Fail",filename_hdr);
			
	}
		
	wave_clear(ndp,wdp);					/*释放用来维护装置的本NOF的WAVE_PROCESSING_DATA,包括释放模拟通道的内存*/	
}


struct	SORT_DATA
{
	u_int	time;
	u_char	no;
};
static	void   my_sort(struct SORT_DATA *data,int num)
{
	int	 i,j,h,n,change;
	struct	 SORT_DATA temp;
	h=num;
	n=num;
	while(h>1){
	   	h=(h+1)/2;
	   	do	{
	      		change=CM_NO;
	      		for(i=0;i<n-h;i++){
		 		j=h+i;
		 		if( data[i].time>data[j].time ){
		     			temp=data[i];
		     			data[i]=data[j];
		     			data[j]=temp;
		     			change=CM_YES;
		 		}
	      		}
	   	}while( change==CM_YES );
	}
}

static	int sort_wave_index(struct MDL_COMTRADE_DATA *ndp,struct WAVE_PROCESSING_DATA *wdp)
{
	int		i,j,num,no;
	struct	SORT_DATA  temp[MAX_WAVE_BLOCK_NUM];
	int     k;
	struct DEV_FAN_DATA *dp;
  	char str[100];
	
	num=0;
	for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) {							/*6块波形里找*/
		if(wdp->wave[i].recv_flag==CM_YES) {						/*这一块扰动数据已收到*/
			temp[num].time=(u_int)wdp->wave[i].time.hour*60*60*1000
				       +(u_int)wdp->wave[i].time.minute*60*1000
				       +(u_int)wdp->wave[i].time.msecond;
			temp[num].no=i;
			num++;
		}														/*把个收到的块的时间和块号存*/
	}
	if(num==0) {
		sprintf(str, "装置%d NOF:%d 没有收到完整FAN 丢掉",wdp->dev_addr,wdp->NOF);
	  	//my_write_log(str) ;
	  	Comtrade_printf("%s.",str);
		release_wave_processp_block(ndp,wdp);
	     Comtrade_printf("SORT CM_ERROR no wave completely received ");		/*一个完整的FAN都没收到，除之*/									
		return CM_ERROR;
	}
	my_sort(&temp[0],num);
	wdp->wave_block_num=num;/*块数*/
	for(i=0;i<wdp->wave_block_num;i++) {
		wdp->index[i]=temp[i].no;								/*wdp->index[]存按时间排的块号*/
	}
	num=0;
	no=wdp->index[0];
	wdp->analog_ch_num=wdp->wave[no].analog_ch_num;
	for(j=0;j<256;j++) {
		if( wdp->wave[no].analog[j]!=NULL) { 
	       		if( wdp->wave[no].analog[j]->recv_flag==CM_YES ) {/*第j通道扰动数据已收到*/
		       		wdp->analog_index[num]=j;					/*wdp->analog_index[]存收到的通道,从小到大*/
		       		num++;
		       	}
	       }
	}	
	if(num==0)
	{ 
	  sprintf(str, "装置%d NOF:%d no wave has analog chanel",wdp->dev_addr,wdp->NOF);
	  //my_write_log(str) ;
	  Comtrade_printf("%s.",str);
		release_wave_processp_block(ndp,wdp);
		Comtrade_printf("SORT CM_ERROR no wave has analog chanel ");
		return CM_ERROR;
	}
			
	num=0;
	no=wdp->index[0];										/*最前面的块号*/
	for(j=0;j<MAX_WAVE_STATUS_NUM;j++) {
	       if( wdp->wave[no].status[j].recv_flag==CM_YES ) {	/*条目号为j的状态变位已收到*/
		       wdp->status_index[num]=j;					/*status_index[num]存收到的条目号*/
		       num++;
	       }
	}
	if(num==0) {											/*一个数字量条目都没收到*/
		/*release_wave_processp_block(ndp,wdp);*/
		Comtrade_printf("can't find Binary state! delete wave ");
	}
	wdp->status_ch_num=num;								/*状态变位的条目数*/
	wdp->start_time=wdp->wave[wdp->index[0]].first_point_time;
	wdp->end_time=wdp->wave[wdp->index[0]].time;
	wdp->start_time.year=wdp->end_time.year;
	wdp->start_time.month=wdp->end_time.month;
	wdp->start_time.day=wdp->end_time.day;

	if(sys_language_flag==1)strcpy(wdp->factory_name,"Substation");
	else strcpy(wdp->factory_name,"变电站");
	strcpy(wdp->ft,"ASCII");
	wdp->lf=50;
	dp=ndp->dev_fan_data.dev_fan_head;						/*清asdu23表中相应块*/
	while(dp!=NULL)
	{
		if(dp->dev_addr==wdp->dev_addr) {
			for(j=0;j<wdp->wave_block_num;j++) {			/*这几块都收到了，下次不再重要因此要存一下标志*/					 
				for(k=0;k<MAX_WAVE_NUM;k++) {				/*32*/
					if(dp->tab[k].FAN==wdp->wave[wdp->index[j]].FAN && dp->tab[k].valid_flag==CM_YES) {
						dp->tab[k].recv_flag=CM_YES;	
						Comtrade_printf("tab[%d].FAN=%04x, recv_flag=CM_YES",k,dp->tab[k].FAN);					
						save_asdu23_tab(wdp->dev_addr,k,&dp->tab[k]);	/*存/c:/wave/xxx.tab---|||---|||*/
						/*break;*/
					}
				}
			 }			 
			 break;
		}
		dp=dp->next;
	}
	Comtrade_printf("Conver CM_OK addr:%d,Block Number:%d,NOF:%d",wdp->dev_addr,wdp->wave_block_num,wdp->NOF);	
	return CM_OK;
}
static	void  wave_clear(struct MDL_COMTRADE_DATA *ndp,struct WAVE_PROCESSING_DATA *wdp)
{
	int  	i,j;
	if(wdp==NULL) 	return;
	wdp->process_flag=CM_NO;
	wdp->dev_addr=0;
	wdp->NOF=0;
	for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) 
		{
		for(j=0;j<256;j++) 
			{
	     		if( wdp->wave[i].analog[j]!=NULL ) 
					{
		   		free(wdp->wave[i].analog[j]);
		   		wdp->wave[i].analog[j]=NULL;
	     		}
	  }
		wdp->wave[i].FAN=0;
		wdp->wave[i].flag=CM_NO;
		wdp->wave[i].process_flag=CM_NO;
		wdp->wave[i].recv_flag=CM_NO;
		
	}
}
//static	void  wave_clear_all(struct MDL_COMTRADE_DATA *ndp)/*清掉所有波形数据的内存*/
//{
//	int  	m,i,j;
//	struct	WAVE_PROCESSING_DATA  *wdp;
//
//	for(m=0;m<MAX_WAVE_PROCESS_NUM;m++)
//		{
//		wdp=ndp->wave_data.process_dev[m];
//		if(wdp!=NULL) 
//			{
//			for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) 
//				{
//				for(j=0;j<256;j++) 
//					{
//				     	if( wdp->wave[i].analog[j]!=NULL ) 
//							{		
//						   	free(wdp->wave[i].analog[j]);
//						   	wdp->wave[i].analog[j]=NULL;
//				     			}
//				     	}
//					wdp->wave[i].FAN=0;
//					wdp->wave[i].flag=CM_NO;
//				}
//			wdp->process_flag=CM_NO;
//			wdp->dev_addr=0;
//			wdp->NOF=0;
//			}
//		}
//	return ;	
//}

static	void save_wave_hdr(u_short dev_addr,u_char file_no,struct WAVE_PROCESSING_DATA *wdp)
{
	char	 string[40];
	struct	 SYS_TIME	t;
	FILE	 *fp;
	u_short i,ms;

	sys_get_time(&t);		
	sprintf(string,"%s/%d_%d.hdr",mdl_comtrade_wave_path,dev_addr,wdp->NOF);	
	fp=fopen(string,"w");
	if(fp!=NULL) {		
		fprintf(fp,"                           Fault Recorder                                \r\n");
		fprintf(fp,"---------------------------------------------------------------------\r\n");
		fprintf(fp,"Station Name：     \r\n");
		fprintf(fp,"Device ID：\r\n");
		fprintf(fp,"Save Time:%d-%d-%d  %d:%d:%d\r\n",t.year,t.month,t.day,t.hour,t.minute,t.second);
		
		for(i=0;i<wdp->wave_block_num;i++)
		{
			ms=wdp->wave[i].time.msecond;
			fprintf(fp,"Fan[%d]=%d  ",i,wdp->wave[i].FAN);
			fprintf(fp,"Time:%d-%d-%d  %d:%d:%d.%03d \r\n",wdp->wave[i].time.year,wdp->wave[i].time.month,wdp->wave[i].time.day,wdp->wave[i].time.hour,wdp->wave[i].time.minute,ms/1000,ms%1000);
		}
		fclose(fp);
	}
}
static	void save_wave_cfg(u_short dev_addr,u_char file_no,struct WAVE_PROCESSING_DATA *wdp)
{
	char	 	string[40];
	int	 		i,no,analog_no,status_no,data_num;
	struct	 	ANALOG_CHANNEL_DATA  *dp;
	struct	 	STATUS_CHANNEL_DATA  *ndp;
	FILE	 	*fp;
	float	 	f;//,f_temp;
	u_char s_len;
	
	sprintf(string,"%s/%d_%d.cfg",mdl_comtrade_wave_path,dev_addr,wdp->NOF);	
	fp=fopen(string,"w");
	if(fp==NULL) return;

	fprintf(fp,"%s,%d,1999\r\n",wdp->factory_name,dev_addr);
	fprintf(fp,"%d,%dA,%dD\r\n",wdp->analog_ch_num+wdp->status_ch_num,wdp->analog_ch_num,wdp->status_ch_num);

	no=wdp->index[0];  /*最早的wave块*/
	for(i=0;i<wdp->analog_ch_num;i++) {
		analog_no=wdp->analog_index[i];
		dp=wdp->wave[no].analog[analog_no];
		if(dp!=NULL && dp->valid==1) {
			fprintf(fp,"%d,",i+1);
			fprintf(fp,"%s,",dp->ch_id);   /* ch_id */
			fprintf(fp,"%s,",dp->ph_name);               /* ph */
			fprintf(fp,",");               /* ccbm */
			fprintf(fp,"%s,",dp->uu);      /* uu*//*量纲*/
			*(((u_char *)&f)+3)=dp->K[0];
			*(((u_char *)&f)+2)=dp->K[1];
			*(((u_char *)&f)+1)=dp->K[2];
			*(((u_char *)&f)+0)=dp->K[3];
			if(0!=f) f=1/f;
			fprintf(fp,"%f,",f);           /* a  */
			fprintf(fp,"%s,","0.");        /* b  */
			fprintf(fp,"%s,","0.");        /* skew*/
			fprintf(fp,"-32767,");         /* min*/
			fprintf(fp,"32767,");         /* max*/
			
			/*fprintf(fp,"1.0,");*/           /*primary*/
			/*fprintf(fp,"1.0,");*/           /*secondary*/
			*(((u_char *)&f)+3)=dp->C1[0];
			*(((u_char *)&f)+2)=dp->C1[1];
			*(((u_char *)&f)+1)=dp->C1[2];
			*(((u_char *)&f)+0)=dp->C1[3];
			fprintf(fp,"%f,",f);           /*primary*/
			*(((u_char *)&f)+3)=dp->C2[0];
			*(((u_char *)&f)+2)=dp->C2[1];
			*(((u_char *)&f)+1)=dp->C2[2];
			*(((u_char *)&f)+0)=dp->C2[3];
			fprintf(fp,"%f,",f);           /*secondary*/
			fprintf(fp,"S\r\n");         /*PS*/
		}
		else
		{
			fprintf(fp,"%d,",i+1);						/* An */
			fprintf(fp,"%s,","ACC(invalid)");	/* ch_id */
			fprintf(fp,"%s,","UNKOWN");				/* ph */
			fprintf(fp,",");									/* ccbm */
			fprintf(fp,"%s,","A");						/* uu*//*量纲*/
//			if(0!=f_temp) f=1/f_temp;
//			fprintf(fp,"%f,",f);					/* a  */
			fprintf(fp,"%s,","0.");				/* a  */
			fprintf(fp,"%s,","0.");				/* b  */
			fprintf(fp,"%s,","0.");				/* skew*/
			fprintf(fp,"-32767,");				/* min*/
			fprintf(fp,"32767,");         /* max*/
			fprintf(fp,"1.0,");						/*primary*/
			fprintf(fp,"1.0,");						/*secondary*/
			fprintf(fp,"S\r\n");					/*PS*/
		}
	}
	no=wdp->index[0];
	for(i=0;i<wdp->status_ch_num;i++) {
		status_no=wdp->status_index[i];
		ndp=&wdp->wave[no].status[status_no];
		if( ndp->recv_flag==CM_YES /*&& ndp->valid==1*/) {
			fprintf(fp,"%d,",i+1);
			
			s_len = strlen(ndp->ch_id);
			if(s_len>63) ndp->ch_id[63]=0;
			
			fprintf(fp,"%s,",ndp->ch_id);   /* ch_id *//*数字量的条目描述*/
			fprintf(fp,",");            /* ph */
			fprintf(fp,",");
			fprintf(fp,"0\r\n");
		}
	}
	fprintf(fp,"%d\r\n",wdp->lf);		/*频率 50*/

	fprintf(fp,"%d\r\n",wdp->nrate_ptr);	/*插点数*/
	data_num=0;
	for(i=0;i<wdp->nrate_ptr;i++) {
	     data_num=data_num+wdp->nrate[i].num;
		fprintf(fp,"%d,%d\r\n",wdp->nrate[i].data,data_num);/*该块采样频率 插点数*/
	}
	fprintf(fp,"%02d/%02d/%04d,%02d:%02d:%02d.%06d\r\n",wdp->start_time.day,
						wdp->start_time.month,
					    wdp->start_time.year,
					    wdp->start_time.hour,
					    wdp->start_time.minute,
					    (wdp->start_time.msecond/1000),
					    (wdp->start_time.msecond%1000)*1000);
	fprintf(fp,"%02d/%02d/%04d,%02d:%02d:%02d.%06d\r\n",wdp->end_time.day,
						wdp->end_time.month,  
					    wdp->end_time.year,
					    wdp->end_time.hour,
					    wdp->end_time.minute,
					    (wdp->end_time.msecond/1000),
					    (wdp->end_time.msecond%1000)*1000);
	#ifndef _BINARY_WAVE_
	fprintf(fp,"%s\r\n",wdp->ft);							/*sor_wave_index()中strcpy(ndp->ft,"ASCII");*/
	#endif
	#ifdef _BINARY_WAVE_
	fprintf(fp,"%s\r\n","BINARY"); 
	#endif
	fclose(fp);
}

//static u_int count_msecond(struct SYS_TIME *time)
//{
//	return( (u_int)time->hour*60*60*1000
//	       +(u_int)time->minute*60*1000
//	       +(u_int)time->msecond );
//}

static u_int find_index_from_analog(struct	 ANALOG_CHANNEL_DATA  *dp,u_short *analog_index,u_int index)
{
	int 	i;
	u_int 	my_index;
	
	if(*analog_index>index)return 0x11;
	if(*analog_index<index){
		for(i=*analog_index;i<dp->data_index;i++){
			my_index=(dp->data[i]>>16)&0xffff;
			if(my_index<index)continue;		/*仍小，再往下找*/
			else if(my_index==index){/*同点在此点*/
				*analog_index=i;
				return 0xaa;
			}
			else {
				*analog_index=i;
				return 0xff;
			}
		}
		if(i>=dp->data_index){
			Comtrade_printf("analog_index=%d,index=%d",*analog_index,index);
			
			return 0x55;
		}
	}
	if(*analog_index==index)return 0xaa;
	return 0xaaaaff;
}
#ifdef  _BINARY_WAVE_
static	void save_wave_data(u_short dev_addr,u_char file_no,struct WAVE_PROCESSING_DATA *ndp)
{
	char	 string[40];
	u_int	 i,j,k,time,time1,time2,timestamp,num,num_temp,num_temp1,dpi_temp,my_element_num;
	u_int    start_ana_index,end_ana_index,lyj_tmp;
	int	 no,no1,status_no,analog_no,n_flag,n_num;
	struct	 ANALOG_CHANNEL_DATA  *dp;
	FILE	 *fp;
	u_char   data[4];
	u_short  status_buf[60],status_num;
	float    k1,k2;
	u_short  analog_data,analog_index[256];
	u_int	 time_tmp;	
	
	sprintf(string,"%s/%d_%d.dat",mdl_comtrade_wave_path,dev_addr,ndp->NOF);		
	fp=fopen(string,"wb");
	if(fp==NULL) return;
	num=0;
	num_temp=0;
	num_temp1=0;
	timestamp=0;
	time1=0;
	no=ndp->index[0];/*同一个NOF的波形号*/	
	time=(u_int)ndp->wave[no].time.hour*60*60*1000+(u_int)ndp->wave[no].time.minute*60*1000+(u_int)ndp->wave[no].time.msecond;		
	time2=time;
	for(i=0;i<ndp->wave_block_num;i++) {
		no=ndp->index[i];		
		time1=(int)ndp->wave[no].time.hour*60*60*1000+(int)ndp->wave[no].time.minute*60*1000+(int)ndp->wave[no].time.msecond;
		time_tmp=(time1-time)*1000;		/*当前块的时间-上一块的时间*/
		if(i==0) num=0;
		else num=num+(time_tmp/ndp->wave[ndp->index[i-1]].t);			
		n_num=0;
		n_flag=CM_NO;
		if(i>=1) {
			no1=ndp->index[i-1];
			if(num>num_temp) {
				for(j=0;j<(num-num_temp);j++) {
					if(chekct_status_dot(ndp,no1,(num_temp1+j))==CM_OK) {						
						data[0]=LSB(LSW(num_temp+j+1));
						data[1]=MSB(LSW(num_temp+j+1));
						data[2]=LSB(MSW(num_temp+j+1));
						data[3]=MSB(MSW(num_temp+j+1));
						fwrite(data,4,1,fp);
						data[0]=LSB(LSW(timestamp));
						data[1]=MSB(LSW(timestamp));
						data[2]=LSB(MSW(timestamp));
						data[3]=MSB(MSW(timestamp));
						fwrite(data,4,1,fp);
						for(k=0;k<ndp->analog_ch_num;k++) {
							data[0]=0x00;
							data[1]=0x00;
							fwrite(data,2,1,fp);
						}
						for(k=0;k<60;k++) status_buf[k]=0;
						for(k=0;k<ndp->status_ch_num;k++) {
							status_no=ndp->status_index[k];
							dpi_temp=get_status(&ndp->wave[no1].status[status_no],num_temp1+j);
							if(dpi_temp!=CM_ERROR) {
								if(dpi_temp==2)  status_buf[k/16]=status_buf[k/16]|(1<<(k%16));
							}						
						}
						status_num=k/16;
						if((k%16)!=0) status_num++;
						for(k=0;k<status_num;k++) {
							data[0]=LSB(status_buf[k]);
							data[1]=MSB(status_buf[k]);
							fwrite(data,2,1,fp);
						}
						n_num++;
						n_flag=CM_YES;
					}
					else if(n_flag==CM_YES && n_num>0) {
						ndp->nrate[ndp->nrate_ptr].data=ndp->wave[no1].hz;
						ndp->nrate[ndp->nrate_ptr].num=n_num;
						ndp->nrate_ptr=(ndp->nrate_ptr+1);
						if(ndp->nrate_ptr>=MAX_RATE_NUM) ndp->nrate_ptr=MAX_RATE_NUM;
						n_num=0;
						n_flag=CM_NO;
						
					}
					timestamp=timestamp+ndp->wave[no1].t;
			   	}
			   	if(n_flag==CM_YES && n_num>0) {
					ndp->nrate[ndp->nrate_ptr].data=ndp->wave[no1].hz;
					ndp->nrate[ndp->nrate_ptr].num=n_num;
					ndp->nrate_ptr=(ndp->nrate_ptr+1);
					if(ndp->nrate_ptr>=MAX_RATE_NUM) ndp->nrate_ptr=MAX_RATE_NUM;
					n_num=0;
					n_flag=CM_NO;
			   	}
			}
		}
		time=time1;
		timestamp=(time1-time2)*1000;	/*当前块-第一块*/	
		#ifdef LYJ_WAVE_TEMP
//		element_num=ndp->wave[no].analog_data_num;
		analog_no=ndp->analog_index[0];
		dp=ndp->wave[no].analog[analog_no];
		j=1;
		while(dp==NULL){
			analog_no=ndp->analog_index[j];
			dp=ndp->wave[no].analog[analog_no];
			j++;
			if(j>255){				
				Comtrade_printf("can't find analog in saving DATA");
				
				fclose(fp);
				return;
			}
		}
		if(dp!=NULL)
		{
			start_ana_index=(dp->data[0]>>16)&0xffff;
			end_ana_index=(dp->data[dp->data_index-1]>>16)&0xffff;
			my_element_num=end_ana_index-start_ana_index+1;
			memset(&analog_index[0],0,sizeof(analog_index));
		}
		for(j=0;j<my_element_num;j++) {
			data[0]=LSB(LSW(num+j+1));
			data[1]=MSB(LSW(num+j+1));
			data[2]=LSB(MSW(num+j+1));
			data[3]=MSB(MSW(num+j+1));
			fwrite(data,4,1,fp);
			data[0]=LSB(LSW(timestamp));
			data[1]=MSB(LSW(timestamp));
			data[2]=LSB(MSW(timestamp));
			data[3]=MSB(MSW(timestamp));
			fwrite(data,4,1,fp);
			
			k=0;
			do
			{
				analog_no=ndp->analog_index[k];
				dp=ndp->wave[no].analog[analog_no];
				k++;
				if(k>255)
				{
					Comtrade_printf("can't find analog in saving DATA");
					fclose(fp);
					return;
				}
			}while(dp==NULL);
			
			if(dp!=NULL)
			{
				for(k=0;k<ndp->analog_ch_num;k++) {
					analog_no=ndp->analog_index[k];
					dp=ndp->wave[no].analog[analog_no];
					if(dp!=NULL) {
						lyj_tmp=(dp->data[analog_index[k]]>>16)&0xffff;
						if(lyj_tmp==(start_ana_index+j)){
							*((u_char *)&k1+3)=ndp->wave[ndp->index[0]].analog[analog_no]->K[0];
							*((u_char *)&k1+2)=ndp->wave[ndp->index[0]].analog[analog_no]->K[1];
							*((u_char *)&k1+1)=ndp->wave[ndp->index[0]].analog[analog_no]->K[2];
							*((u_char *)&k1+0)=ndp->wave[ndp->index[0]].analog[analog_no]->K[3];					
							*((u_char *)&k2+3)=dp->K[0];
							*((u_char *)&k2+2)=dp->K[1];
							*((u_char *)&k2+1)=dp->K[2];
							*((u_char *)&k2+0)=dp->K[3];
							if(k2!=0) analog_data=(dp->data[analog_index[k]]&0xffff)*k1/k2;
							else   analog_data=0x8000;						
							data[0]=LSB(analog_data);
							data[1]=MSB(analog_data);						
							analog_index[k]=analog_index[k]+1;
						}
						else if(lyj_tmp>(start_ana_index+j)){
							data[0]=0x00;
							data[1]=0x00;
						}
						else{
							lyj_tmp=find_index_from_analog(dp,&analog_index[k],start_ana_index+j);
							if(lyj_tmp==0xaa){
								*((u_char *)&k1+3)=ndp->wave[ndp->index[0]].analog[analog_no]->K[0];
								*((u_char *)&k1+2)=ndp->wave[ndp->index[0]].analog[analog_no]->K[1];
								*((u_char *)&k1+1)=ndp->wave[ndp->index[0]].analog[analog_no]->K[2];
								*((u_char *)&k1+0)=ndp->wave[ndp->index[0]].analog[analog_no]->K[3];					
								*((u_char *)&k2+3)=dp->K[0];
								*((u_char *)&k2+2)=dp->K[1];
								*((u_char *)&k2+1)=dp->K[2];
								*((u_char *)&k2+0)=dp->K[3];
								if(k2!=0) analog_data=(dp->data[analog_index[k]]&0xffff)*k1/k2;
								else     analog_data=0x0000;							
								data[0]=LSB(analog_data);
								data[1]=MSB(analog_data);
								analog_index[k]=analog_index[k]+1;
							}
							else{
								data[0]=0x00;
								data[1]=0x00;
								
								analog_index[k]++;
							}
						}
						fwrite(data,2,1,fp);
					}
					else {
						data[0]=0x00;
						data[1]=0x00;
						fwrite(data,2,1,fp);
					}
				}
			}
			
			for(k=0;k<60;k++) status_buf[k]=0;
			for(k=0;k<ndp->status_ch_num;k++) {
				status_no=ndp->status_index[k];
				dpi_temp=get_status(&ndp->wave[no].status[status_no],j);
				if(dpi_temp!=CM_ERROR) {
				     if(dpi_temp==2)  status_buf[k/16]=status_buf[k/16]|(1<<(k%16));
				}
			}
			status_num=k/16;
			if((k%16)!=0) status_num++;
			for(k=0;k<status_num;k++) {
				data[0]=LSB(status_buf[k]);
				data[1]=MSB(status_buf[k]);
				fwrite(data,2,1,fp);
			}
			timestamp=timestamp+ndp->wave[no].t;
		}		
		#endif
		num_temp1=j;
		num_temp=num+j;
		ndp->nrate[ndp->nrate_ptr].data=ndp->wave[no].hz;
		ndp->nrate[ndp->nrate_ptr].num=/*ndp->wave[no].analog_data_num*/my_element_num;
		ndp->nrate_ptr=(ndp->nrate_ptr+1);
		if(ndp->nrate_ptr>=MAX_RATE_NUM) ndp->nrate_ptr=MAX_RATE_NUM;
	}
	if(i>=1) {
		no1=ndp->index[i-1];		
		num=num+get_max_dot(ndp,no1);			     	
		if(num>num_temp) {
			num=num+MY_DOT_NUM;
			n_num=0;
			n_flag=CM_NO;
			for(j=0;j<(num-num_temp);j++) {
				if(chekct_status_dot(ndp,no1,(num_temp1+j))==CM_OK) {
					data[0]=LSB(LSW(num_temp+j+1));
					data[1]=MSB(LSW(num_temp+j+1));
					data[2]=LSB(MSW(num_temp+j+1));
					data[3]=MSB(MSW(num_temp+j+1));
					fwrite(data,4,1,fp);
					data[0]=LSB(LSW(timestamp));
					data[1]=MSB(LSW(timestamp));
					data[2]=LSB(MSW(timestamp));
					data[3]=MSB(MSW(timestamp));
					fwrite(data,4,1,fp);
					for(k=0;k<ndp->analog_ch_num;k++) {
						data[0]=0x00;
						data[1]=0x00;
						fwrite(data,2,1,fp);
					}
					for(k=0;k<60;k++) status_buf[k]=0;
					for(k=0;k<ndp->status_ch_num;k++) {
						status_no=ndp->status_index[k];
						dpi_temp=get_status(&ndp->wave[no1].status[status_no],num_temp1+j);
						if(dpi_temp!=CM_ERROR) {
							if(dpi_temp==2)	status_buf[k/16]=status_buf[k/16]|(1<<(k%16));
						}
					}
					status_num=k/16;
					if((k%16)!=0) status_num++;
					for(k=0;k<status_num;k++) {
						data[0]=LSB(status_buf[k]);
						data[1]=MSB(status_buf[k]);
						fwrite(data,2,1,fp);
					}
					n_num++;
					n_flag=CM_YES;
				}
				else if(n_flag==CM_YES && n_num>0) {
					ndp->nrate[ndp->nrate_ptr].data=ndp->wave[no1].hz;
					ndp->nrate[ndp->nrate_ptr].num=n_num;
					ndp->nrate_ptr=(ndp->nrate_ptr+1);
					if(ndp->nrate_ptr>=MAX_RATE_NUM) ndp->nrate_ptr=MAX_RATE_NUM;
					n_num=0;
					n_flag=CM_NO;
					
				}
				timestamp=timestamp+ndp->wave[no1].t;
			}
			if(n_flag==CM_YES && n_num>0) {
				ndp->nrate[ndp->nrate_ptr].data=ndp->wave[no1].hz;
				ndp->nrate[ndp->nrate_ptr].num=n_num;
				ndp->nrate_ptr=(ndp->nrate_ptr+1);
				if(ndp->nrate_ptr>=MAX_RATE_NUM) ndp->nrate_ptr=MAX_RATE_NUM;
				n_num=0;
				n_flag=CM_NO;
			}
		} 
	}
	fclose(fp);
}
#endif

static int  get_status(struct  STATUS_CHANNEL_DATA *dp,int TAP)
{
	int   i;
	for(i=0;i<dp->save_ptr;i++) {			/*本数字通道的变位数目*/
	       if(TAP>=dp->data[i].TAP) {		/*参数TAP（也块开始的距离：点数）在某两个变位之间*/
		     if((i+1)<dp->save_ptr) {
			   if(TAP<dp->data[i+1].TAP) {
				return dp->data[i].dpi;
			   }
		     }
		     else return dp->data[i].dpi;	/*i已指到此通道最后一个变位*/
	      }
	}
	return CM_ERROR;
}
static  int chekct_status_dot(struct WAVE_PROCESSING_DATA *ndp,u_char no,int TAP)
{
	int  i,j,status_no;
	for(i=0;i<ndp->status_ch_num;i++) {
	       status_no=ndp->status_index[i];
	       for(j=0;j<ndp->wave[no].status[status_no].save_ptr;j++) {
		     if(TAP>=(ndp->wave[no].status[status_no].data[j].TAP-MY_DOT_NUM) && TAP<(ndp->wave[no].status[status_no].data[j].TAP+MY_DOT_NUM) ) {
			  return CM_OK;
		     }
	       }
	}
	return CM_ERROR;
}
static int get_max_dot(struct WAVE_PROCESSING_DATA *ndp,u_char no)/*几个数字条目中最大的变位位置*/
{
	int  i,j,status_no,max;

	max=0;
	for(i=0;i<ndp->status_ch_num;i++) {
	      status_no=ndp->status_index[i];
	      for(j=0;j<ndp->wave[no].status[status_no].save_ptr;j++) {
		   if(ndp->wave[no].status[status_no].data[j].TAP>max) {
			max=ndp->wave[no].status[status_no].data[j].TAP;
		   }
	      }
	}
	return max;
}
static int search_wave_block_no(struct	WAVE_PROCESSING_DATA  *rhp,u_short FAN)
{
	int	i;
	if(rhp==NULL) return CM_ERROR;
	for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) {
		if(rhp->wave[i].flag==CM_YES && rhp->wave[i].FAN==FAN)  return i;
	}
	return CM_ERROR;
}
static struct WAVE_PROCESSING_DATA *search_wave_processp_with_DEVADDR(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	struct	WAVE_PROCESSING_DATA  *rhp;
	int i;
	for(i=0;i<MAX_WAVE_PROCESS_NUM;i++)
		{
			rhp=ndp->wave_data.process_dev[i];
			if(rhp!=NULL) 
				{
				if(rhp->dev_addr==dev_addr) return rhp;
				}
		}
	return NULL;
}

static struct WAVE_PROCESSING_DATA *search_wave_process_CM_OK(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	struct	WAVE_PROCESSING_DATA  *rhp;
	int i,j;
	u_char rev_ok;
	
	for(i=0;i<MAX_WAVE_PROCESS_NUM;i++)
	{
		 rhp=ndp->wave_data.process_dev[i];
		if(rhp!=NULL) 
		{
			 if(rhp->dev_addr==dev_addr&&rhp->process_flag==CM_YES&&rhp->process_block_flag==CM_NO)/*该结构在处理波形且块处理结束*/ 
			 { 
			 	 rev_ok=0;
			 	 for(j=0;j<MAX_WAVE_BLOCK_NUM;j++)
			 	 {
			 	 	 if(rhp->wave[j].flag==CM_YES)  /*有块接收完毕*/
			 	 	 {
			 	 	 	 if((rhp->wave[j].process_flag==CM_NO)&&(rhp->wave[j].recv_flag==CM_YES))
			 	 	 	 	rev_ok++;
			 	 	 } 
			 	 }
			 	 if(rev_ok) return rhp;    /*至少有一块接收完毕*/
			 	 else 	
			 	 { 
			 	 		if(comtrade_debug_flag==1) Comtrade_printf("释放处理波形结构addr=%d,NOF=%d",rhp->dev_addr,rhp->NOF);
			 	 		wave_clear(ndp,rhp); /*否则，释放结构*/
			 	 		get_wave_processp_stru(ndp,dev_addr);
			 	 }
			 }
		}
	}
	return NULL;
}
static struct WAVE_PROCESSING_DATA * search_wave_processp_free(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	//struct	WAVE_PROCESSING_DATA  *rhp;
	int i;
	for(i=0;i<MAX_WAVE_PROCESS_NUM;i++)
		{
			if(ndp->wave_data.process_dev[i]!=NULL)
				{
				if(ndp->wave_data.process_dev[i]->dev_addr==dev_addr)	return ndp->wave_data.process_dev[i];
				}
		}
	return NULL;
}

static void release_wave_processp_block(struct MDL_COMTRADE_DATA *ndp,struct	WAVE_PROCESSING_DATA  *rhp)
{
	int i,j;
	struct	DEV_FAN_DATA  *rdp;
	if(rhp==NULL)return;
	rdp=search_asdu23_with_DEVADDR(ndp,rhp->dev_addr);
	
	if(rdp!=NULL)
		{
		for(j=0;j<MAX_WAVE_BLOCK_NUM;j++) 
			{
			if(rhp->wave[j].flag==CM_YES)
				{
				for(i=0;i<MAX_WAVE_NUM;i++) 
					{				/*在32块中找出对应块*/
					if(rdp->tab[i].FAN==rhp->wave[j].FAN&&rdp->tab[i].valid_flag==CM_YES) 
						{
						rdp->tab[i].recv_flag=CM_NO;	
						rdp->tab[i].process_flag=CM_NO;		/*中止的传输结束，使此块重新传*/
						break;
						}
					}
				}
			}
		}
	wave_clear(ndp,rhp);
	return ;
}

static struct WAVE_PROCESSING_DATA *get_wave_processp_stru(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	 	struct	WAVE_PROCESSING_DATA  *rhp;
	 
	  rhp=search_wave_processp_free(ndp,dev_addr);
	  if(rhp!=NULL) 
	  {
	   if(comtrade_debug_flag==1)
	   { 
	   	 sleep(1);
	   	 Comtrade_printf("dev %d 波形结构不唯一!!!",dev_addr);
	   }
	   return rhp;
	 }
	 else
	 {
	 	 rhp=search_wave_processp_free(ndp,0);
	 	 if(rhp==NULL)
	 	 {
	 	 	usleep(100000);
	 	 	Comtrade_printf(" 没有多余的处理波形结构,暂时不召唤波形");
	 	 	return NULL;
	 	 }
	 	 else
	 	 { 
	 	 	if(comtrade_debug_flag==1)
	 	 	{
	 	 		usleep(500000);
	 	 		Comtrade_printf("重新分配装置%d波形处理结构",dev_addr);
	    	 /* logMsg("\n重新分配装置%d波形处理结构     ",dev_addr);*/
	 	 	}
	 	 	rhp->dev_addr=dev_addr;
	    rhp->timeout=WAVE_TIMEOUT;
	    return rhp;
	 	 }			  		
	 }
	 return rhp;
}


static struct WAVE_PROCESSING_DATA *search_wave_processp_with_NOF(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_short NOF)
{
	struct	WAVE_PROCESSING_DATA  *rhp;
	int i;
	for(i=0;i<MAX_WAVE_PROCESS_NUM;i++)
		{
			rhp=ndp->wave_data.process_dev[i];
			if((rhp!=NULL)&&(rhp->process_flag==CM_YES)) {
				if(rhp->dev_addr==dev_addr && rhp->NOF==NOF) return rhp;
				}
		}
	return NULL;
}
static struct WAVE_PROCESSING_DATA *search_wave_processp_with_FAN(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_short FAN)
{
	struct	WAVE_PROCESSING_DATA  *rhp;
	int	i,j;
	for(j=0;j<MAX_WAVE_PROCESS_NUM;j++)
		{
			rhp=ndp->wave_data.process_dev[j];
			if(rhp!=NULL && rhp->process_flag==CM_YES) 
				{
				if(rhp->dev_addr==dev_addr ) 
					{
					for(i=0;i<MAX_WAVE_BLOCK_NUM;i++) 
						{
						if(rhp->wave[i].flag==CM_YES && rhp->wave[i].FAN==FAN)  return rhp;
						}	
					}
				}
		}
	return NULL;
}

static	int save_asdu23_tab(u_short dev_addr,int no,struct  ASDU23_TAB_DATA *tab)
{
	FILE	*fp;
	int	ptr,ptr1,i,num,my_no;
	struct	ASDU23_TAB_DATA  temp;
	char	string[40];
	
	num=sizeof(struct ASDU23_TAB_DATA);	
//	sprintf(string,"c%d:/other/%d.tab",sys_board_addr,dev_addr);
	sprintf(string,"%s/%d.tab",SYS_COMTRADE_PATH,dev_addr);
    	fp=fopen(string,"rb");
    	if(fp==NULL) {
	    	temp.valid_flag=CM_NO;
	    	temp.process_flag=CM_NO;
	    	temp.recv_flag=CM_NO;
	    	temp.getnot_flag=CM_NO;
	    	fp=fopen(string,"wb"); 
	    	if(fp==NULL) return CM_ERROR;
	    	my_no=0;	    	
    		fseek(fp,0,SEEK_SET);
    		fwrite((u_char *)&my_no,4,1,fp);
	    	ptr1=4;
	    	for(i=0;i<MAX_WAVE_NUM;i++) {			/*在文件中初始存32个tab结构*/
			fseek(fp,ptr1,SEEK_SET);		/*指向文件开始ptr1处*/
		 	fwrite((u_char *)&temp,num,1,fp);
		 	ptr1=ptr1+num;
	    	}
	    	fclose(fp);
    	}    	    	
    	else fclose(fp);
    	fp=fopen(string,"rb+");
    	if(fp!=NULL) {
    		ptr=no*num+4;
    		fseek(fp,ptr,SEEK_SET);
    		fwrite((u_char *)tab,num,1,fp);
    		fclose(fp);
    		return CM_OK;
    	}
    	else return CM_ERROR;
}

static	int read_asdu23_tab(u_short dev_addr,int no,struct  ASDU23_TAB_DATA *tab)
{
	FILE	*fp;
	int	num,ret,ptr;
	char	string[40];

	ret=CM_ERROR;
	num=sizeof(struct ASDU23_TAB_DATA);		
//	sprintf(string,"c%d:/other/%d.tab",sys_board_addr,dev_addr);
	sprintf(string,"%s/%d.tab",SYS_COMTRADE_PATH,dev_addr);
	fp=fopen(string,"rb+");
    	if(fp!=NULL) {	   	
	   	ptr=no*num+4;
	   	fseek(fp,ptr,SEEK_SET);					
	   	if(fread((u_char *)tab,1,num,fp)==num) ret=CM_OK		/*把第no个ASDU23_TAB_DATA结构直接读到*tab*/;
	   	fclose(fp);
    	}	     
    	return ret;
}
static	int read_asdu23_tab_saveptr(u_short dev_addr)
{
	FILE	*fp;
	int	save_ptr;
	char	string[40];
	
	sprintf(string,"%s/%d.tab",SYS_COMTRADE_PATH,dev_addr);
	fp=fopen(string,"rb+");
    	if(fp!=NULL) {
	   	fseek(fp,0,SEEK_SET);
	   	fread((u_char *)&save_ptr,4,1,fp);
	   	fclose(fp);
	   	if(save_ptr<0) return 0;
	   	if(save_ptr>=MAX_WAVE_NUM)	return (MAX_WAVE_NUM-1);
	   	return save_ptr;
    	}	     
    	return 	0;
}


/***************** 双机同步处理 start***************************/
static  void	dccu_send_asdu255(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	u_char send_buf[MODULE_COMTRADE_MAX_MSG_LENGTH];
	int i,len;
	struct  COMTRADE_DCCU_ASDU255 *asdu225_p;	
	struct	 DEV_FAN_DATA  *dp;	

	asdu225_p=(struct  COMTRADE_DCCU_ASDU255*)send_buf;
	asdu225_p->asdu_type=255;
	asdu225_p->vsq=0x81;
	asdu225_p->cot=0x01;								/*转换成功*/
	asdu225_p->address=0xff;
	asdu225_p->fun=255;
	asdu225_p->inf=255;
	dp=NULL;
	dp = search_asdu23_with_DEVADDR(ndp,dev_addr);
	if(dp==NULL) {
		Comtrade_printf("can't find device %d",dev_addr);	
		return;
	}
	len=sizeof(struct COMTRADE_DCCU_ASDU255)-1+sizeof(struct ASDU23_TAB_DATA)*MAX_WAVE_NUM;
	if(len>=MODULE_COMTRADE_MAX_MSG_LENGTH){
		Comtrade_printf("asdu23 Fan Number is too Large");
		return;
	}
	memcpy(&asdu225_p->data[0],(u_char *)&dp->tab[0],sizeof(struct ASDU23_TAB_DATA)*MAX_WAVE_NUM);
	mdl_comtrade_itf_a_send_data(ndp->app_id,1,MDL_COMTRADE_APPID_B,1,dev_addr,send_buf,len);
	for(i=0;i<MAX_WAVE_NUM;i++){
/*
		Comtrade_printf("send dev:%d FAN:%d process_flag:%d, recv_flag:%d  valid_flag:%d",
			dev_addr,dp->tab[i].FAN,dp->tab[i].process_flag,dp->tab[i].recv_flag,dp->tab[i].valid_flag);
*/
		dp->tab[i].process_flag=CM_NO;								/*所有FAN的process_flag置CM_NO 切换前正在转换的本机重发故障选择*/
		save_asdu23_tab(dev_addr,i,&dp->tab[i]);
	}	

}

static	void	asdu255(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr,u_char *buf,int length)
{
	//u_short  	FAN;
	int     i;
	struct DEV_FAN_DATA *dp;
	struct  COMTRADE_DCCU_ASDU255 *asdu255_p;	
	
	asdu255_p=(struct  COMTRADE_DCCU_ASDU255*)buf;	
	dp = search_asdu23_with_DEVADDR(ndp,dev_addr);
	if(dp==NULL){
		dp = (struct DEV_FAN_DATA*)malloc(sizeof(struct DEV_FAN_DATA));
		if(dp == NULL) return;
		dp->prev = NULL;
		dp->next = NULL;
		dp->dev_addr = dev_addr;
		dp->save_ptr=0;
		dp->no_check_ptr = 0;				
		memcpy((u_char *)&dp->tab[0],&asdu255_p->data[0],sizeof(struct ASDU23_TAB_DATA)*MAX_WAVE_NUM);
		insert_dev_fan(ndp,dp);
	}
	else	memcpy((u_char *)&dp->tab[0],&asdu255_p->data[0],sizeof(struct ASDU23_TAB_DATA)*MAX_WAVE_NUM);
	for(i=0;i<MAX_WAVE_NUM;i++){
		dp->tab[i].process_flag=CM_NO;								/*所有FAN的process_flag置CM_NO 切换前正在转换的本机重发故障选择*/
		save_asdu23_tab(dev_addr,i,&dp->tab[i]);
	}	
}

/***************** 双机同步处理 end***************************/

static	void	debug_print_dev_tab(struct MDL_COMTRADE_DATA *ndp,u_short dev_addr)
{
	struct	 	DEV_FAN_DATA  *dp;	
	struct  	ASDU23_TAB_DATA *tab_ptr;
	int j ,flag;
	
  flag = 0;
	dp = search_asdu23_with_DEVADDR(ndp,dev_addr);
	if(dp==NULL)
	{ 
		Comtrade_printf("装置%d 无波形列表 从tab中读取",dev_addr);
		dp = (struct DEV_FAN_DATA*)malloc(sizeof(struct DEV_FAN_DATA));
		if(dp == NULL) return;
		flag = 1;
		dp->prev = NULL;
		dp->next = NULL;
		dp->dev_addr = dev_addr;
		dp->save_ptr=0;
		dp->no_check_ptr = 0;
		for(j=0;j<MAX_WAVE_NUM;j++)	{
			if(read_asdu23_tab(dev_addr,j,&(dp->tab[j]))==CM_ERROR) {	
				Comtrade_printf("装置%d 从tab中读取失败",dev_addr);
				free(dp);
				return;							
			}
		}	
		dp->save_ptr=read_asdu23_tab_saveptr(dev_addr);
	}
	
	Comtrade_printf("装置%d波形列表如下：",dev_addr);
	for(j=0;j<MAX_WAVE_NUM;j++)
	{
		tab_ptr=&(dp->tab[j]);	
		Comtrade_printf("列表%d valid_flag=%d process_flag=%d recv_flag=%d times=%d FAN=0x%04x 时间:%d-%02d-%02d %02d:%02d:%02d(%d)"
		,j,tab_ptr->valid_flag,tab_ptr->process_flag,tab_ptr->recv_flag,tab_ptr->times,tab_ptr->FAN,tab_ptr->time.year,tab_ptr->time.month,tab_ptr->time.day,tab_ptr->time.hour,tab_ptr->time.minute,tab_ptr->time.second,tab_ptr->time.msecond);
	}
	if(flag==1) free(dp);
}
			

static void Comtrade_printf(const char *format,...)
{
    char    str[MAX_DEBUG_LEN];
    va_list _ap;
    int     len;
    
    va_start(_ap, format);
    len=vsnprintf(str,MAX_DEBUG_LEN,format, _ap);
    va_end(_ap);
    if(len==0) {
        return;
    }
    
    my_printf("[comtrade]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[comtrade]: %s \n",str);
    #endif
    
    return;
}
