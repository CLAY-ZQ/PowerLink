/****************************************************************
* FileName:	mdl_645_serial.h
* Description:	645串口
* Editor： tql
* Modify Log:
****************************************************************/


#ifndef _645_PROTOCOL_H_
#define _645_PROTOCOL_H_

#include "sys_protocol_interface.h"
//#include "rdb/rdb_define.h"

//BCD码转十进制
#define BCD2DEC(x) (((x) >> 4) * 10 + ((x) & 0x0F))


typedef struct 	/*暂时将每组的要信号命令最大组数定为MAX_PER_GROUP_NUM 5*/
{
	void   *pNext;
	u_int	count;				/*要数据计数器*/
	u_int	set;				/*信息xx=要信号命令定时_1=1*/
	int     firstflag;            //第一次接收
	u_char  type;               //类型 1=遥信 2=遥测 3=遥调
	u_char	fun;                //不用
	u_char  words;              //字数
	unsigned short addr;               //地址
	unsigned short chns;              //通道数
	unsigned short resv[2];            //备用
}P645_FOR_DATA;



struct YM645
{
	u_char	grp_num ;
	struct  GROUP_DATA  *group_data[2];
	u_char	valid;
} ;

enum PHASE{
    A = 0,
    B,
    C
};

typedef struct	 
{
    float f32Rated;                         //分补为单相电容器额定容量（共补为第1组电容）
    u_char u8Status;                          //01投入，02切除
    u_int u32SwitchCnt;                    //电容投切次数
    float f32Current;                       //电容电流
}CAP;                                   //电容器数据


typedef struct	 
{
    u_char u8Type;                            //01共补，02分补                              //电容器ID（DLT645通讯地址）
    u_int u32Alarm_Code;                    //告警编码                 
    float f32Temperature;                   //电容器内部温度
    CAP stCap[3];                       //分补为A、B、C三相电容，共补为第1、2、3组电容（额定容量0为该组无效）   
    u_char *u8Command[3];                       //01投入控制命令，02切除控制命令(分补为A、B、C三相电容，共补为第1、2、3组电容)
}CAP_INFO;                             //电容器组数据


/******遥信复归格式定义******/

typedef struct PP645_DEVICE
{
	u_char  acAddr[6];  //串口地址
	u_char  iProtocol;    //协议类型
	u_char	sio_for_data_ix;
	u_char	sio_for_data_ms_flag ;

	u_char	sio_send_for_cmd_ix;
	u_int	sio_send_for_data_count;
	u_int	sio_send_for_data_set;

	u_char	dev_yc_highword_ahead;               /*遥测高字在前，遥测为四字节时才有效，默认为1*/
	u_char	dev_yc_highbyte_ahead;               /*遥测每个字中高字节在前，默认为1*/
	
	u_int	dev_comm_stop_count ;
	
	u_int	syn_time_count ;		/*信息xx=对时命令定时=04,01,00,01,*/
	u_int	syn_time_set ;
	
	u_char	dev_ret_rdb_rii ;
	u_char	dev_ix ;
	u_short	dev_addr ;
	u_char	dev_state ;

	u_char	cmd_for_data_num;	/*定时要数据组数*/
	P645_FOR_DATA *pCmd_for_data;

	struct	YM645	yc;
	struct	YM645	ym ;
	CAP_INFO  cap_info;

	struct PP645_DEVICE *next ;
}P645_DEVICE;

typedef struct	 
{
	u_char		com_no;
	u_char		com_state;
	u_char		protocol_type;
	u_char		board_addr;
	u_int		app_id;
	u_int		group_id;
	u_int		task_id;
	u_int       comId;
	struct		SB_HEAD	sb_head;

	u_char	sel_on_dev_ix ;
	u_char	sel_off_dev_ix ;
	
	u_char	debug_display ;/*显示处理接收报文的数据信息*/
	u_char	debug_crc_err ;/*校验码或结束符出错时显示完整报文*/
	
	u_char	sio_send_attr;
/*	u_char	sio_send_grp_ix[5];*/
	
	u_int	sio_recv_time_out_count ;
	u_int	sio_recv_time_out_set ;

	u_int	dev_comm_stop_set ;
	
	u_int	timer_send_dev_state_count ;
	u_int	timer_send_dev_state_set ;

	
	u_int	dbg_out_infor_count ;
	u_int	dbg_out_infor_set ;
	
	FBufCircle msg_cc;

	u_char	dev_num ;
	P645_DEVICE	*dev_head ;
	P645_DEVICE	*cdev_p   ;
	
	
	int	dbg_out_state ;
}P645_COM_PORT;


void *mdl_645_serial_protocol_init(struct SYS_STRSTREAM *strp, int type, u_int  app_id, u_int group_id);

#endif

