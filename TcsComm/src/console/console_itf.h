/****************************************************************
 * FileName :
 * Description:
 *
 * Modify Log:
 * 
 ****************************************************************/
#ifndef	_CONSOLE_ITF_H_
#define	_CONSOLE_ITF_H_

#include "softbus.h"


#define  CONSOLE_MAX_FILE_MSG_LENGTH  		11000			/*发送文件长度*/
#define  CONSOLE_MAX_SOFTBUS_MSG_LENGTH  	2048			/*除文件外的其他软总线数据*/
#define  CONSOLE_PROC_WATCH_MSG            	((u_int)1)
#define  MDL_CONSOLE_APPID					(sys_appid_segment+sys_board_addr*256+3*64+3)
#define	 CONSOLE_FROM_BOARD_REGISTER_ID		1
#define	 CONSOLE_FROM_A_BOARD_MESSAGE_ID	2
#define	 CONSOLE_FROM_BOARD_MESSAGE_ID		3
#define	 CONSOLE_FROM_BOARD_FILE_DATA_ID	4
#define	 CONSOLE_GET_MDL_STATE_ID			5

extern	int	mdl_console_encode_softbus_head(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,struct SOFT_BUS_HEAD  *send_data,u_int user_id,int service_type);
extern	int	mdl_console_itf_a_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_char  *data,int length);
extern	int	mdl_console_itf_send_file_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_int return_id_1,u_char  *data,int length);
extern 	int	mdl_console_itf_register_boardcard_manager(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_char boardcard_addr);
extern	int	console_resp_softbus_head(struct SOFT_BUS_HEAD *sendp,struct SOFT_BUS_HEAD *recvp);

/***********************************************/
extern  int mdl_console_init();
extern void console_regist_list();

/***********************************************/

#pragma pack(push,1)	

struct	BOARD_ADDR
{
	u_short	boardcard_addr;
};
struct	DATA
{
	u_int	 return_id;
	int	 length;
	u_char   data[1]; /*DCDU数据*/
};
struct	CONSOLE_FILE_DATA
{
	u_short	boardcard_addr;
	u_int	return_id;
	u_int	return_id_1;
	int		length;
	u_char	data[1]; /*DCDU数据*/
};

struct	MDL_CONSOLE_REQ_DATA
{		
	int	interface_id; /*
				interface_id：
    				1：向组态工具注册组态工具的命令
    				2：写报文到组态工具  
    				3: 文件传输报文到组态工具  	  
    				4: 取得组态组件的状态
    				*/
	union
	{		
		struct  BOARD_ADDR  	login;
		struct  DATA			data;				
		struct  CONSOLE_FILE_DATA		file_data;				
	}req;
};


struct	CONSOLE_CMD_DATA
{
	u_int	 return_id;
	int	 length;
	u_char   data[1]; /*DCDU数据*/
};

struct	CONSOLE_STATE
{
	u_char state;
};
	
struct	MDL_CONSOLE_RESP_DATA/*应答数据结构*/
{	
	int	interface_id; /* 
				interface_id：
    				1：组态调试工具发送的命令    				
    				4: 组态组件的状态
    				*/  
	int	result;		/*0:正常	1：错误*/	
	union
	{		
		struct	CONSOLE_CMD_DATA		data; /*interface_id=1 */		
		struct	CONSOLE_STATE			console_state;
	}resp;
};		   
#pragma pack(pop)	

#endif
