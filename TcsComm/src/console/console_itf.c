/****************************************************************
 * FileName :mdl_console_itf.c
 * Description:组态组件接口函数
 *
 * Modify Log:
 * 
 ****************************************************************/ 
 
//#include "vxWorks.h"
//#include "stdio.h"
//#include "stdlib.h"
//#include "ioLib.h"
//#include "netinet/in.h"
//#include "mdl_console_itf.h"
//#include "../sys_function/sys_define.h"
//#include "../sys_function/sys_extern.h"
//#include "../mdl_softbus/softbus.h"
#ifndef _WIN32
#include <arpa/inet.h>
#endif

#include "sys_dir.h"
#include "sys_extern.h"
#include "softbus.h"

#include "console_itf.h"

int mdl_console_my_invoke_id=0;

static void ConsoleItf_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern	int 	mdl_console_encode_softbus_head(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,struct SOFT_BUS_HEAD  *send_data,u_int user_id,int service_type)
{
	send_data->first_tag=0x68686868;	
	send_data->second_tag=0x68686868;
	send_data->source_app_id=source_app_id;
	send_data->source_task_id=source_task_id;
	send_data->destination.app_id=destination_app_id;
	send_data->destination_task_id=destination_task_id;		
	send_data->service_type=service_type;
	if(service_type==4 ) {
		send_data->invoke_id=mdl_console_my_invoke_id;
		mdl_console_my_invoke_id++;
	}
	send_data->event_id=0;		
	send_data->frame_num=0;		
	send_data->frame_no=0;			
	send_data->user_id=user_id;			
	return 	0;
}
/* -- 同步接口 start --*/
extern	int	mdl_console_itf_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_char  *data,int length,int *result)/*data指向dsdu，data_length为dsdu 的长度*/
{
	u_char	*send_buf;
	//u_char	recv_buf[1024];
	struct	MDL_CONSOLE_REQ_DATA  	*req_data;		
	//struct	MDL_CONSOLE_RESP_DATA  	*resp_data;
	struct 	SOFT_BUS_HEAD *sendp;//,*recvp;		
	int		ret,errorno;		

	*result=0;
	if(destination_task_id==1){
		if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1>=CONSOLE_MAX_SOFTBUS_MSG_LENGTH){
			ConsoleItf_printf(" msg is too long\n");
			return 0;
		}
	}
	else	{
		ConsoleItf_printf("destination_task_id:%d err\n",destination_task_id);
		return 0;
	}
	send_buf=(u_char *)malloc(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1);
	if(send_buf==NULL){
		ConsoleItf_printf("mdl_console_itf_send_data send_buf malloc err\n");
		return 0;
	}
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	//recvp=(struct 	SOFT_BUS_HEAD*)recv_buf;
	mdl_console_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,4);	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1;	
	req_data=(struct MDL_CONSOLE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(CONSOLE_FROM_BOARD_MESSAGE_ID);
	req_data->req.data.return_id=HTONL(return_id);
	req_data->req.data.length=HTONL(length);
	memcpy(&(req_data->req.data.data[0]),data,length);
	ret=SBA_send(sendp,&errorno);
   
	free(send_buf);
	if ((ret == 0) && (sys_print_console_ready == 1))
	{
		*result=NTOHL(0);
	}
	else
	{
		*result=NTOHL(1);
	}
    return 0;
}
/* -- 同步接口 end --*/

extern	int	mdl_console_itf_a_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_char  *data,int length)/*data指向dsdu，data_length为dsdu 的长度*/
{
	u_char	*send_buf;
	struct	MDL_CONSOLE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	int		errorno;		

	if(destination_task_id==1){
		if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1>=CONSOLE_MAX_SOFTBUS_MSG_LENGTH){
			ConsoleItf_printf("data length of  CONSOLE execesses the max \n");
			return -1;
		}
	}
	else	{
		ConsoleItf_printf("destination_task_id:%d err\n",destination_task_id);
		return -1;
	}
	send_buf=(u_char *)malloc(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1);
	if(send_buf==NULL){
		ConsoleItf_printf("mdl_console_itf_a_send_data send_buf malloc err\n");
		return -1;
	}
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_console_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,1);	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1;	
	req_data=(struct MDL_CONSOLE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(CONSOLE_FROM_A_BOARD_MESSAGE_ID);			/*写报文到组态工具 dsdu1*/
	req_data->req.data.return_id=HTONL(return_id);
	req_data->req.data.length=HTONL(length);
	memcpy(&(req_data->req.data.data[0]),data,length);	
	
	SBA_send(sendp,&errorno);
	free(send_buf);
	return 0;
}

extern	int	mdl_console_itf_send_file_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_int return_id_1,u_char  *data,int length)/*data指向dsdu，data_length为dsdu 的长度*/
{
	u_char	*send_buf;	
	struct	MDL_CONSOLE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	int		errorno;		
	
	send_buf=(u_char *)malloc(CONSOLE_MAX_FILE_MSG_LENGTH);
	if(send_buf==NULL){
		ConsoleItf_printf("CONSOLE_MAX_FILE_MSG malloc err\n");
		return -1;
	}
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1>=CONSOLE_MAX_FILE_MSG_LENGTH){
		free(send_buf);
		return -1;	/*数据超长*/
	}
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_console_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,1);	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_CONSOLE_REQ_DATA)+length-1;	
	req_data=(struct MDL_CONSOLE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(CONSOLE_FROM_BOARD_FILE_DATA_ID);			/*3: 文件传输报文到组态工具 */
	req_data->req.file_data.boardcard_addr=HTONS(sys_board_addr);
	req_data->req.file_data.return_id=HTONL(return_id);
	req_data->req.file_data.return_id_1=HTONL(return_id_1);
	req_data->req.file_data.length=HTONL(length);
	memcpy(&(req_data->req.file_data.data[0]),data,length);	
    if(SBA_send(sendp,&errorno)<0) 
    {
      	ConsoleItf_printf(" SBA_send err\n");
      	free(send_buf);
      	return -1;
    }
	free(send_buf);
	return 0;
}



/****************板卡向组态注册 同步接口 start*****************************/
extern int mdl_console_itf_register_boardcard_manager(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_char boardcard_addr)
{	
	u_char	send_buf[1024];//,recv_buf[1024];			
	struct	MDL_CONSOLE_REQ_DATA  	*req_p;		
	struct 	SOFT_BUS_HEAD *sendp;//,*recvp;		
	int	error_no;			
	
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_CONSOLE_REQ_DATA)>=1024) {
		ConsoleItf_printf("mdl_console_itf_register_boardcard_manager: msg is too long\n");
		return -1;
	}
	sendp=(struct SOFT_BUS_HEAD*)send_buf;
//	recvp=(struct SOFT_BUS_HEAD*)recv_buf;
	mdl_console_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,1);	/*service_type=4 同步请求*/
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_CONSOLE_REQ_DATA);	
	req_p=(struct	MDL_CONSOLE_REQ_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_p->interface_id=HTONL(CONSOLE_FROM_BOARD_REGISTER_ID);
	req_p->req.login.boardcard_addr=HTONS((u_short)boardcard_addr);
	
	if(SBA_send(sendp,&error_no)==-1) {
		ConsoleItf_printf("mdl_console_itf_register_boardcard_manager: sdb send failed(%d) appid=0x%x \n",error_no, destination_app_id);
		return -1;
	}
	return 0;
}

/*************** 由buf[]组织send_buf[]报文头******************************/
extern	int 	console_resp_softbus_head(struct SOFT_BUS_HEAD *sendp,struct SOFT_BUS_HEAD *recvp)
{	
	sendp->first_tag=0x68686868;
	sendp->second_tag=0x68686868;
	if(recvp->service_type==4) sendp->service_type=5;
	else sendp->service_type=recvp->service_type;		
	sendp->source_app_id=recvp->destination.app_id;	
	sendp->source_task_id=recvp->destination_task_id;		
	sendp->destination.app_id=recvp->source_app_id;
	sendp->destination_task_id=recvp->source_task_id;	
	sendp->invoke_id=recvp->invoke_id;	
	sendp->event_id=0;				
	sendp->user_id=recvp->user_id;	
	return 0;
}

static void ConsoleItf_printf(const char *format,...)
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
    
    my_printf("[console_itf]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[console_itf]: %s \n",str);
    #endif
    
    return;
}
