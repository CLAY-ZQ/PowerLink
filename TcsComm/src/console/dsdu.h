/****************************************************************
 * FileName :dsdu.h
 * Description:
 * Modify Log:
 ****************************************************************/
#ifndef	_DSDU_H_
#define		_DSDU_H_

struct DSDU1_DOWN 
{    
    u_char  dsdu_type;
	u_char  command;
    u_char  dir;
	u_char  port_type;
	u_char  port_no;
	u_char  dev_addr[2];     	
	u_char  local_ip[4];
	u_char  remote_ip[4];
};

struct DSDU1_UP 
{    
    u_char  dsdu_type;
	u_char  vsq[2];
    u_char  port_type;
	u_char  port_no;
	u_char  dev_addr[2];     	
    u_char  dir; 		/*0:rece,1:send*/
	u_char  local_ip[4];
	u_char  remote_ip[4];
	u_char  len[2];		/*向组态工具发送的监视到的原始数据长度，字节数*/
	u_char  data;
};

struct DSDU2  /*监视方向，调试数据显示的DSDU2结构*/
{
    u_char  dsdu_type;
	u_char  alarm_level;/*告警级别tang*/
	u_char  data;
};
struct DSDU3  /*监视方向，字符串回答显示的DSDU3结构*/
{
    u_char  dsdu_type;
	u_char  data;
};
struct DSDU4 /*监视方向，文件打开返回的DSDU4数据结构*/
{
	u_char dsdu_type;
	u_char result;/*0:失败，1：成功*/
	u_char file_len[4];
	u_char frsm[4];
};
struct DSDU5  /*监视方向，反映文件操作状态的DSDU5结构*/
{
    u_char  dsdu_type;/*=5*/
	u_int   frsm;
	u_char  result;/*0:未就绪，1：就绪*/
};
struct DSDU6_1  /*监视方向，文件传输的DSDU6结构*/
{
    u_char  dsdu_type;/*=6*/
	u_char  frsm[4];
	u_char  follow;/*0:没有后续，1:有后续*/
	u_char  data_block[2];/*数据段号*/
	u_char  data;/*文件数据的开始*/
};
struct DSDU6_2  /*监视方向，文件传输回答的DSDU6结构*/
{
    u_char  dsdu_type;/*=6*/
	u_char  frsm[4];
	u_char  result;/*0:失败，1:成功*/
	u_char  data_block[2];/*数据段号*/
};
struct DSDU12_DOWN				/*控制方向*/
{
	u_char dsdu_type;
	u_char	cot;				/*1:自发 2:循环 :单次应答*/
	u_char cmd;					/*0:打开,1:关闭*/
	u_char kod;
	u_char  port_type;/*通信口类型*/
	u_char  port_no;/*通信口号*/
	u_char list_no;				/*引用表号*/
	u_char start_no[2];			/*起始点号*/
	u_char point_num[2];		/*监视的点号数量*/
};
struct DSDU12_UP				/*监视方向，引用表数据回答的DSDU12结构*/
{
	u_char dsdu_type;
    u_char  cont;					/*后续标志 0:无	1：有*/
	u_char 	cot;					/*原因 0:自发;1:突发*/
	u_char  port_type;				/*通信口类型*/
	u_char  port_no;				/*通信口号*/
	u_char  list_no;				/*引用表号*/
	u_char  start_no[2];			/*起始点号*/
	u_char  point_num[2];			/*监视的点号数量*/
	u_char  dev_addr[2];
	u_char group;
	u_char entry;
	u_char kod;
	u_char gdd[3];
	u_char gid;
};
struct DSDU14
{
	u_char dsdu_type;
	u_char pass[4];/*口令*/
};
struct DSDU16_DOWN
{
    u_char  dsdu_type;
	u_char  command;
	u_char  port_type;
	u_char  port_no;
};
struct DSDU16_UP
{
    u_char  dsdu_type;
	u_char  port_type;
	u_char  port_no;
	u_char  data;
};

struct DSDU18_DOWN				/*远方命令查询*/
{
    u_char  dsdu_type;
	u_char  dev_addr[2];
	u_char	start_time[7];
	u_char	end_time[7];
	u_char  source_board_addr;
	u_char  source_port_type;
	u_char	source_port_no;
	u_char	cmd_type;
};

struct DSDU19_DOWN				/*历史事件查询*/
{
    u_char  dsdu_type;
	u_char  dev_addr[2];
	u_char	start_time[7];
	u_char	end_time[7];
	u_char	event_type;	
};
struct DSDU19_UP
{
    u_char  dsdu_type;
    u_char  cont;
    u_char  vsq[2];
	u_char  dev_addr[2];
	u_char	group;
	u_char	entry;
	u_char	inf;	
	u_char	event_type;	
	u_char	time[7];
	u_char 	gdd[3];
	u_char 	gid;
};
struct DSDU20_DOWN				/*人工置数*/
{
    u_char  dsdu_type;
	u_char	num;
	u_char  dev_addr[2];
	u_char	group;
	u_char	entry;	
	u_char  kod;
	u_char 	gdd[3];
	u_char 	gid;
};
struct DSDU21_DOWN				/*多个单条目的人工置数关闭*/
{
    u_char  dsdu_type;
	u_char	num;
	u_char  dev_addr[2];
	u_char	group;
	u_char	entry;	
	u_char  kod;
};
struct DSDU27_DOWN				/*历史事件查询*/
{
    u_char  dsdu_type;
	u_char  dev_addr[2];
	u_char	qurry_type;
	u_char	start_time[7];
	u_char	end_time[7];
	u_char	NOF[2];	
};
struct DSDU27_UP
{
    u_char  dsdu_type;
    u_char  cont;
    u_char  vsq[2];
	u_char  dev_addr[2];
	u_char	NOF[2];
	u_char	time[7];
	u_char	name_length;
	u_char	data[1];	
};
#endif


