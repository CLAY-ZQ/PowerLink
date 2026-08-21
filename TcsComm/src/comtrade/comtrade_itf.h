/****************************************************************
 * Description:
 *
 * Modify Log:
 * 
 ****************************************************************/

 
#ifndef	_COMTRADE_H_
#define	_COMTRADE_H_

#include "sys/types.h"

#define	MODULE_COMTRADE_MAX_MSG_LENGTH	1024
#define  MDL_COMTRADE_APPID				(sys_appid_segment+sys_board_addr*256+2*64+2)
#define  MDL_COMTRADE_APPID_B			(sys_appid_segment_b+sys_board_addr*256+2*64+2)

extern	int 	mdl_comtrade_encode_softbus_head(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,struct SOFT_BUS_HEAD  *send_data,u_int user_id);
extern	int		mdl_comtrade_itf_a_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_short dev_addr,u_char  *data,int length);
extern  int 	mdl_comtrade_init();


#pragma pack(push,1)		
struct  DEV_ADDR_DATA 
{
	u_short		dev_addr;
};
struct  DEV_REQ_ASDU_DATA 
{
	u_short		dev_addr;
	int			data_length;
	u_char      data[1];
			/*103标准ASDU数据,为下面ASDU数据类型的一种
			ASDU23
			ASDU26
			ASDU27
			ASDU28
			ASDU29
			ASDU30
			ASDU31
			*/
};
struct  DEV_RESP_ASDU_DATA 
{
	u_short		dev_addr;
	int			data_length;
	u_char      data[1];
			/*103标准ASDU数据,为下面ASDU数据类型的一种
			ASDU24
			ASDU25	
			*/
};

/*请求数据结构*/
struct	MODULE_COMTRADE_REQ_DATA
{	
	int	interface_id;/*	1:规约向103转comtrade模块发送数据*/		    
	union
	{		
		struct  DEV_REQ_ASDU_DATA  data;
		
	}req;
};
/*应答数据结构*/
struct	MODULE_COMTRADE_RESP_DATA
{	
	int		interface_id;/*	1:103转comtrade模块向规约发送数据*/
	int		result;
	union
	{		
			struct  DEV_RESP_ASDU_DATA  data;
	
	}resp;
};
#pragma pack(pop)		
#endif

