/****************************************************************
* FileName:	mdl_modbus_serial.h
* Description:	modbus串口(规约号364)
* Editor： tql
* Modify Log:
****************************************************************/

/*程序中0xff在3个地方被赋予意义：*/
/*1、枚举遥信被赋初值0xff，表示遥信组数最大不应该为255*/
/*2、soe遥信的返回条目定义为0xff时，表示soe遥信自动复归*/
/*3、返回报文各段信号定义，ff为复归信号、fe为确认帧、fd为否定帧*/

/*3、返回报文组的查找被限定不为0xaa时，返回组应该小于0xaa*/

#ifndef _MODBUS_PROTOCOL_H_
#define _MODBUS_PROTOCOL_H_

#include "sys_protocol_interface.h"
//#include "rdb/rdb_define.h"

#define MODBUS_PROTO_MAX_DEV_NUM	128

#define MODBUS_TIMER_BASE		100	/*毫秒*/

#define MODBUS_MAX_YC_GRP_NUM		4
#define MODBUS_MAX_YX_GRP_NUM		8
#define MODBUS_MAX_YM_GRP_NUM		2
#define MODBUS_MAX_YK_GRP_NUM		1
#define MODBUS_MAX_YT_GRP_NUM		1
#define MODBUS_MAX_SOE_GRP_NUM		1

//#define MODBUS_MAX_YK_item_NUM		16
//#define MODBUS_MAX_YT_item_NUM		16

#define MAX_BACK_CODE_NUM		4	/*返回报文需要进行比较的特征码最大数目*/
#define MAX_STATE_ITEM_NUM		6	/*返回报文需要进行比较的特征码最大数目*/
#define MAX_CMD_BYTE_NUM		40	/*要信号命令报文的最大长度*/
#define MAX_ENUM_YX_ARRAY_NUM		128	/*枚举遥信最大条目数*/
#define MAX_PER_GROUP_NUM		8	/*一帧报文包含的信号组数*/


typedef struct 	/*暂时将每组的要信号命令最大组数定为MAX_PER_GROUP_NUM 5*/
{
	void   *pNext;
	u_int	count;				/*要数据计数器*/
	int     firstflag;            //第一次接收
	u_char  type;               //类型 1=遥信 2=遥测 3=遥调
	u_char	fun;                //功能码
	u_char  words;              //字数
	unsigned short addr;               //地址
	unsigned short chns;              //通道数
	unsigned char iStart;             //起始序号,从0开始
	unsigned char iGroupNo;           //组号，从0开始
	unsigned short iResv[2];            //备用
}Modbus_FOR_DATA;


struct STATE_CONTROL		/*相似的扩展应该用于控制显示的遥信遥测组*/
{
	u_char	group;				/*信息xx=关联报文受本组第几组信号控制_1=00,*/
	u_char	num;				/**读取到的信号条目号数目**/
	u_char	item[MAX_STATE_ITEM_NUM];	/*信息xx=关联报文受信号组控制条目号_1=00,01,*/
} ;

struct Modbus_YM
{
	u_char	grp_num ;
	struct  GROUP_DATA  *group_data[MODBUS_MAX_YM_GRP_NUM];
	u_char	valid;
} ;

struct Modbus_YC
{
	int	is_float_type ;
	u_char	grp_num ;
	struct  GROUP_DATA  *group_data[MODBUS_MAX_YC_GRP_NUM];
	float* state[MODBUS_MAX_YC_GRP_NUM];
	u_char	valid;
} ;


/******枚举遥信数据结构******/

struct Modbus_YX
{
	u_char	grp_num ;  //组个数
	struct  GROUP_DATA  *group_data[MODBUS_MAX_YX_GRP_NUM];
	u_char	*state[MODBUS_MAX_YX_GRP_NUM] ;
	u_char	valid;
} ;

struct Modbus_YK
{
	u_char	DPI ;
	u_char	entry ;
	u_char	rii ;

	u_char	grp_num ;
	struct  GROUP_DATA  *group_data[MODBUS_MAX_YK_GRP_NUM];
} ;

struct Modbus_YT
{
	u_char	grp_num ;
	struct  GROUP_DATA  *group_data[MODBUS_MAX_YK_GRP_NUM];
} ;

/*******操作命令数据结构*******/
typedef struct                 /*遥控命令数据结构*/
{	
	void   *pNext;
	u_int	set ;		/*兼容以前的按照装置超时的文本，现在直接在串口配置超时*/
	u_char  type;               //类型 1=遥控 2=遥调
	u_char	fun;                //功能码
	u_char  iItemNo;            //条目号
	u_short iAddr;            //mobus遥控地址
	u_short iOpenVal;        //遥控：分值    遥调：备用
	u_short iCloseVal;       //遥控：合值    遥调：备用
	//遥控：条目标识，如果=0x7F 说明两个modbus遥控对于一个数据库遥控
	//遥调：特殊标识
	u_short iItemFlag;     
}Modbus_Yout_DATA;


/*********SOE格式定义********/
struct	Modbus_SOE_DEF
{
	u_char	valid;
	u_char	format[15];	/*信息xx=soe信号时间格式=10,20,30,40,50,60*/
	u_char	fmt_len;
	u_char	fmt_BCD;	/*信息xx=soe时间格式按BCD码处理=01,*/
	u_char	location[MAX_PER_GROUP_NUM];	/*信息xx=soe信号时间格式开始位置=5,相对报文头偏移字节数*/
	/*按此去进行打时标，如果值一样，则打成相同的*/
	u_char	loc_num;
	
	u_char	flag;		/*信息xx=soe状态用独立字节表示=00,*/
	u_char	state[2];	/*信息xx=soe状态字节开关定义=01,02*/
	u_char	addr;		/*信息xx=soe状态字节偏移字节数定义=01*/
} ;

struct	Modbus_YX_SOE
{
	u_char	grp_num ;
	u_char	grp[MODBUS_MAX_SOE_GRP_NUM] ;
	u_char	item[MODBUS_MAX_SOE_GRP_NUM] ;
	
	/*u_char	soe_grp[MODBUS_MAX_SOE_GRP_NUM];*/	/*信息xx=soe遥信对应动作元件组序号_1=*/
	u_char	*soe_item[MODBUS_MAX_SOE_GRP_NUM];	/*信息xx=soe遥信组条目号列举_1*/
	u_char	*soe_off[MODBUS_MAX_SOE_GRP_NUM];	/*信息xx=soe遥信组状态返回列举_1*/
	u_char	soe_num[MODBUS_MAX_SOE_GRP_NUM];
} ;
/*********SOE格式定义********/

/******遥信复归格式定义******/
struct Modbus_RESET_YX		/*可以将类似的结构合并*/
{
	u_char	flag;			/*信息xx=接收复归帧时复归全部遥信=01,*/
	u_char	num;				/**读取到的遥信组序号数目**/
	u_char	grp[MODBUS_MAX_YX_GRP_NUM];	/*信息xx=接收复归帧时复归遥信组序号=00,01,*/
} ;
/******遥信复归格式定义******/

struct MODULE_DEVICE
{
	u_char  srlAddr;  //串口地址
	u_char	sio_for_data_ix;
	u_char	sio_for_data_ms_flag ;

	u_char  crc_endoan;
	u_char  crc_type;
	u_char	dev_yc_highword_ahead;               /*遥测高字在前，遥测为四字节时才有效，默认为1*/
	u_char	dev_yc_highbyte_ahead;               /*遥测每个字中高字节在前，默认为1*/
	u_char	dev_float_highword_ahead;            /*浮点遥测数据高字在前，默认为遥测高字*/
	u_char	dev_float_highbyte_ahead;            /*浮点遥测数据高字节在前，默认为遥测高字节*/
	u_char	dev_yx_zero_on;			     /*遥信状态合位用0表示，默认为0*/
	u_char	yx_endian_word;    //遥信高字在前
	u_char	yx_endian_byte;    //遥信高字节在前

	u_char	sio_send_for_cmd_ix ;
	u_int	sio_send_for_data_count ;
	u_int	sio_send_for_data_set ;
	
	u_int	dev_comm_stop_count ;
	
	u_int	syn_time_count ;		/*信息xx=对时命令定时=04,01,00,01,*/
	u_int	syn_time_set ;
	
	u_char	dev_ret_rdb_rii ;
	u_char	dev_ix ;
	u_short	dev_addr ;
	u_char	dev_state ;
	time_t   requ_last;   //上次请求时间
	
	u_char	cmd_for_data_num;	/*定时要数据组数*/
	Modbus_FOR_DATA *pCmd_for_data;
	
	u_char isFun;   //是否比较功能码
	u_char yt_wh_ahead;
	u_char yt_bh_ahead;
	u_char cmd_yout_num;
	Modbus_Yout_DATA *pYout_data;
	
	struct	Modbus_SOE_DEF soe_def ;
	
	u_char	reset_yx_on;		/*遥信复归*/
	struct	Modbus_RESET_YX reset_yx;
	

	struct	Modbus_YX	yx ;
	struct	Modbus_YC	yc;
	struct	Modbus_YM	ym ;
	struct	Modbus_YK	yk ;
	struct	Modbus_YT	yt ;
	struct	Modbus_YX_SOE	yx_soe ;

	struct	MODULE_DEVICE *next ;
};

typedef struct	 
{
	u_char		com_no;
	u_char		com_state;
	u_char		protocol_type;
	u_char		board_addr;
	u_int		app_id;
	u_int		group_id;
	u_int		task_id;
	int         comId;
	struct		SB_HEAD	sb_head;

	u_char	sel_on_dev_ix ;
	u_char	sel_off_dev_ix ;
	
	u_char	debug_display ;/*显示处理接收报文的数据信息*/
	u_char	debug_crc_err ;/*校验码或结束符出错时显示完整报文*/
	
	u_char	sio_send_attr;
	
	u_int	recv_time_out_set ;
	u_int	dev_comm_stop_set ;
	u_int	oper_times_set;
	
	u_int	timer_send_dev_state_count ;
	u_int	timer_send_dev_state_set ;
	
	u_int	dbg_out_infor_count ;
	u_int	dbg_out_infor_set ;
	
	FBufCircle msg_cc;

	u_char	dev_num ;
	struct	MODULE_DEVICE	*dev_head ;
	struct	MODULE_DEVICE	*cdev_p   ;
	
	
	int	dbg_out_state ;
}MODULE_COM_PORT;


void *mdl_modbus_serial_protocol_init(struct SYS_STRSTREAM *strp, int type, u_int  app_id, u_int group_id);

#endif

