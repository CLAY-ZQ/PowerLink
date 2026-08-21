/****************************************************************
 * Description:板卡组件接口函数
 *
 * Modify Log:
 * 
 ****************************************************************/ 
 
//#include "vxWorks.h"
//#include "stdio.h"
//#include "stdlib.h"
//#include "ioLib.h"
//#include "netinet/in.h"
//#include "../sys_function/sys_define.h"
//#include "../sys_function/sys_extern.h"
//#include "../mdl_softbus/softbus.h"
//#include "mdl_board_manage_itf.h"


#ifndef _WIN32
#include <arpa/inet.h>
#endif

#include "sys_extern.h"
#include "softbus.h"
#include "board_manage_itf.h"

static u_int board_manage_invokeID=0;                  /*每次函数调用加1*/

static void BoardItf_printf(const char *format,...);

static	int 	mdl_board_manage_encode_softbus_head(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,struct SOFT_BUS_HEAD  *send_data,u_int user_id,int service_type)
{
	send_data->first_tag=0x68686868;	
	send_data->second_tag=0x68686868;
	send_data->source_app_id=source_app_id;
	send_data->source_task_id=source_task_id;
	send_data->destination.app_id=destination_app_id;
	send_data->destination_task_id=destination_task_id;		
	send_data->service_type=service_type;
	if(service_type==4 ) {/*4= 当使用SB_send_recv()函数时，service_type=4,invoke_id有效*/
		send_data->invoke_id=board_manage_invokeID;
		board_manage_invokeID++;
	}
	send_data->event_id=0;		
	send_data->frame_num=0;		
	send_data->frame_no=0;			
	send_data->user_id=user_id;			
	return 	0;
}

/****************组态向板卡要端口信息 同步接口 start*****************************/
static	int board_manage_send_port_inf(struct  SOFT_BUS_HEAD   *recvp, struct  SOFT_BUS_HEAD *send_p)
{
	int i,j,k,head_length,com_num;
    //struct  SOFT_BUS_HEAD   *send_p;
    struct  MDL_BOARD_MANAGE_RESP_DATA   *resp_p;
    struct  MDL_BOARD_MANAGE_REQ_DATA    *req_p;  
    char  *send_buf;				/*可别超长了1024*/
 	
 	j=0;com_num=0;
 	//send_p=(struct  SOFT_BUS_HEAD *)send_buf;
 	send_buf=(char *)send_p;
 	board_resp_softbus_head(send_p,recvp);
    req_p=(struct    MDL_BOARD_MANAGE_REQ_DATA *)((u_char *)recvp+sizeof(struct SOFT_BUS_HEAD));  
 	resp_p=(struct  MDL_BOARD_MANAGE_RESP_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
 	resp_p->interface_id=req_p->interface_id;
 	resp_p->result=HTONL(0);
 	head_length=sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_RESP_DATA)-1;
 	send_buf[head_length+j]=sys_board_addr-1;							/*板卡号 从0开始*/
 	j++;
 	send_buf[head_length+j]=com_num;									/*串口数*/
 	j++;
 	for(i=0;i<SYS_COM_NUM;i++){
 		if((com_init_p[i].protocol_type!=0)||(com_init_p[i].addr_num!=0)){/*组了对上规约或对下规约*/
 			com_num++;
 			send_buf[head_length+j]=com_init_p[i].com_no;				/*串口号*/
 			j++;
			if(sys_language_flag==1)
			{
 				sprintf(&send_buf[head_length+j],"COM%d",com_init_p[i].com_no);
			}
			else
			{
 				sprintf(&send_buf[head_length+j],"串口%d",com_init_p[i].com_no);
			}
 			j=j+10;
 			send_buf[head_length+j]=com_init_p[i].addr_num;
 			j++;
 			for(k=0;k<com_init_p[i].addr_num;k++){
 				send_buf[head_length+j]=LSB(com_init_p[i].dev_addr[k]);		/*装置地址*/
 				j++;
 				send_buf[head_length+j]=MSB(com_init_p[i].dev_addr[k]);
 				j++;
 			}
 			send_buf[head_length+j]=com_init_p[i].list_num;					/*引用表数*/
 			j++;
 			for(k=0;k<com_init_p[i].list_num;k++){
				send_buf[head_length+j]=com_init_p[i].list_lib_no[k];		/*引用表库号*/
				j++;
				send_buf[head_length+j]=com_init_p[i].list_type[k];			/*引用表类型*/
				j++;
				strncpy(&send_buf[head_length+j],(char *)com_init_p[i].list_description[k],10);/*引用表描述*/
				j=j+10;
			}
 		}
 	}
 	send_buf[head_length+1]=com_num;/*串口数*/
 	if(j>=2048){
 		BoardItf_printf("COM message is overflow 1");
 		return -1;
 	}
 	send_buf[head_length+j]=sys_config_data[sys_board_addr-1].con_num;/*连接数*/
 	j++;
 	if(sys_config_data[sys_board_addr-1].con_num>SYS_CON_NUM){
 		BoardItf_printf("too many linker port ");
 		return -1;
 	}
 	for(i=0;i<sys_config_data[sys_board_addr-1].con_num;i++){
 		send_buf[head_length+j]=con_init_p[i].con_no;				/*连接号*/
 		j++;
		if(sys_language_flag==1)
		{
 			sprintf(&send_buf[head_length+j],"Link%d",con_init_p[i].con_no);
		}
		else
		{
 			sprintf(&send_buf[head_length+j],"连接号%d",con_init_p[i].con_no);
		}
 		j=j+10;
 		send_buf[head_length+j]=con_init_p[i].dev_num;				/*装置数*/
 		j++;
 		for(k=0;k<con_init_p[i].dev_num;k++){
 			send_buf[head_length+j]=LSB(con_init_p[i].dev_addr[k]);	/*装置地址*/
 			j++;
 			send_buf[head_length+j]=MSB(con_init_p[i].dev_addr[k]);
 			j++;
 		}
		send_buf[head_length+j]=con_init_p[i].list_num;				/*引用表数*/
		j++;
		for(k=0;k<con_init_p[i].list_num;k++){
			send_buf[head_length+j]=con_init_p[i].list_lib_no[k];	/*引用表库号*/
			j++;
			send_buf[head_length+j]=con_init_p[i].list_type[k];		/*引用表类型*/
			j++;
			strncpy(&send_buf[head_length+j],(char *)con_init_p[i].list_description[k],10);/*引用表描述*/
			j=j+10;
		}
 	}
 	if(j>=2048){
 		BoardItf_printf("message length overflow 2");
 		return -1;
 	}
 	resp_p->resp.port_data.length=HTONL(j);
 	send_p->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_RESP_DATA)-1+j;
 	//SBA_send(send_p,&error_no);
 	return (0);
}

extern int mdl_boardcard_get_port_inf(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_char boardcard_addr,u_int  *len,u_char *buf)
{/*buf最大2048由组态组件分配*/	
	u_char	recv_buf[2048];			
	u_char	send_buf[2048];			
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_p;		
	struct	MDL_BOARD_MANAGE_RESP_DATA  	*resp_p;
	struct 	SOFT_BUS_HEAD *sendp,*recvp;		
	//int	len1=0;			
	
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)>=2048)	return -1;
	sendp=(struct SOFT_BUS_HEAD*)send_buf;
	recvp=(struct SOFT_BUS_HEAD*)recv_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,4);	/*service_type=4 同步请求*/
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA);	
	req_p=(struct	MDL_BOARD_MANAGE_REQ_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_p->interface_id=HTONL(BOARD_GET_PORT_INF_ID);/*向板卡管理组件要端口信息*/
	req_p->req.board.boardcard_addr=HTONS((u_short)boardcard_addr);
	//if(SB_send_recv(sendp,recvp,2048,2000,&error_no)==-1){
	if(board_manage_send_port_inf(sendp, recvp)==-1) {
		BoardItf_printf("mdl_board_manage no response");
		return -1;/*2000ms*/
	}
	resp_p=(struct MDL_BOARD_MANAGE_RESP_DATA *)&recv_buf[sizeof(struct SOFT_BUS_HEAD)];					
	if(NTOHL(resp_p->interface_id)!=BOARD_GET_PORT_INF_ID){
		return -1;	
	}
	if(NTOHL(resp_p->result)!=0){
		return -1;
	}
	else{
		//len1=ntohl(resp_p->resp.port_data.length);
		*len=NTOHL(resp_p->resp.port_data.length);
		//if(*len>MODULE_BOARD_MANAGE_MAX_MSG_LENGTH){
		if(*len>2048){
			BoardItf_printf("board %d port message overflow :%d",sys_board_addr,*len);
			return -1;
		}
		memcpy((u_char*)buf,(u_char*)(&(resp_p->resp.port_data.data[0])),*len);
		return 		0;
	}
}
/****************组态向板卡要端口信息 同步接口 end *****************************/

/****************组态向板卡要端口描述 同步接口 start*****************************/

static	int board_manage_send_port_decs(struct  SOFT_BUS_HEAD   *recvp, struct  SOFT_BUS_HEAD *send_p)
{
	int i,j,k,head_length;
    //struct  SOFT_BUS_HEAD   *send_p;
    struct  MDL_BOARD_MANAGE_RESP_DATA   *resp_p;
    struct  MDL_BOARD_MANAGE_REQ_DATA    *req_p;  
    char  *send_buf;
 	
 	j=0;
 	k=0;
 	//send_p=(struct  SOFT_BUS_HEAD *)send_buf;
 	send_buf=(char *)send_p;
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
 		BoardItf_printf("message length overflow1");
 		return -1;
 	}

 	if(sys_config_data[sys_board_addr-1].con_num>SYS_CON_NUM){
 		BoardItf_printf("too many linker port");
 		return -1;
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
 		BoardItf_printf("message length overflow 2");
 		return -1;
 	}
 	send_buf[head_length]=k;
 	resp_p->resp.port_data.length=HTONL(j);
 	send_p->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_RESP_DATA)-1+j;
 	//SBA_send(send_p,&error_no);
 	return (0);
}

extern int mdl_boardcard_get_port_decs(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_char boardcard_addr,u_int  *len,u_char *buf)
{/*buf最大2048由组态组件分配*/	
	u_char	recv_buf[2048];			
	u_char	send_buf[2048];			
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_p;		
	struct	MDL_BOARD_MANAGE_RESP_DATA  	*resp_p;
	struct 	SOFT_BUS_HEAD *sendp,*recvp;		
	//int	len1;			
	
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)>=2048)	return -1;
	sendp=(struct SOFT_BUS_HEAD*)send_buf;
	recvp=(struct SOFT_BUS_HEAD*)recv_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,4);	/*service_type=4 同步请求*/
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA);	
	req_p=(struct	MDL_BOARD_MANAGE_REQ_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_p->interface_id=HTONL(BOARD_GET_PORT_DECS_ID);/*向板卡管理组件要端口信息*/
	req_p->req.board.boardcard_addr=HTONS((u_short)boardcard_addr);
	//if(SB_send_recv(sendp,recvp,2048,2000,&error_no)==-1){
	if(board_manage_send_port_decs(sendp, recvp)==-1) {
		BoardItf_printf("mdl_board_manage no response");
		return -1;/*2000ms*/
	}
	resp_p=(struct MDL_BOARD_MANAGE_RESP_DATA *)&recv_buf[sizeof(struct SOFT_BUS_HEAD)];					
	if(NTOHL(resp_p->interface_id)!=BOARD_GET_PORT_DECS_ID){
		return -1;	
	}
	if(NTOHL(resp_p->result)!=0){
		return -1;
	}
	else{
		//len1=ntohl(resp_p->resp.port_data.length);
		*len=NTOHL(resp_p->resp.port_data.length);
		//if(*len>MODULE_BOARD_MANAGE_MAX_MSG_LENGTH){
		if(*len>2048){
			BoardItf_printf("board %d decs message overflow :%d",sys_board_addr,*len);
			return -1;
		}
		memcpy((u_char*)buf,(u_char*)(&(resp_p->resp.port_data.data[0])),*len);
		return 0;
	}
}
/****************组态向板卡要端口信息 同步接口 end *****************************/

/****************** 向板卡管理组件发数据 start ************************************/
extern	int	mdl_board_manage_itf_a_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_char  *data,int length)/*data指向dsdu，data_length为dsdu 的长度*/
{
	u_char	send_buf[1024];	
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	int		errorno;		
	
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1>=1024)	return -1;	/*数据超长*/
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,1);	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1;	
	req_data=(struct MDL_BOARD_MANAGE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(BOARD_FORM_CONSOLE_CMD_ID);			/* 向板卡发命令 */
	req_data->req.data.return_id=HTONL(return_id);
	req_data->req.data.length=HTONL(length);
	memcpy(&(req_data->req.data.data[0]),data,length);
    if(SBA_send(sendp,&errorno)<0) 
    {
      BoardItf_printf("debug message send err=%d",errorno);
      return -1;
    }
    
    return 0;
}
extern	int	mdl_board_manage_itf_send_file_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int return_id,u_int return_id_1,u_char  *data,int length)/*data指向dsdu，data_length为dsdu 的长度*/
{
	u_char	send_buf[MODULE_BOARD_MANAGE_MAX_MSG_LENGTH];	
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	int		errorno;		
	
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1>=MODULE_BOARD_MANAGE_MAX_MSG_LENGTH)	return -1;	/*数据超长*/
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,1);	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1;	
	req_data=(struct MDL_BOARD_MANAGE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(BOARD_FILE_TRANS_ID);			/* 文件传输 */
	req_data->req.file_data.return_id=HTONL(return_id);
	req_data->req.file_data.return_id_1=HTONL(return_id_1);
	req_data->req.file_data.length=HTONL(length);
	memcpy(&(req_data->req.file_data.data[0]),data,length);	
    if(SBA_send(sendp,&errorno)<0) 
    {
      BoardItf_printf("debug send file err=%d ",errorno);
      return -1;
    }
	
	return 0;
}

/****************** 向板卡管理组件发数据 end ************************************/

/****************** 复位所有板卡函数 start ************************************/
extern int sys_reset_all_board()		/*复位所有板卡 */
{
	int length;
	u_char cmd_buf[10];
	u_char	send_buf[300];	
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	u_int source_app_id,source_task_id,destination_app_id,destination_task_id;
	int		errorno;		
	
	source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;	
	source_task_id=1;
	destination_app_id=8;/*组播的组号*/
	destination_task_id=1;
	cmd_buf[0]=2;	/*dsdu2*/
	length=1;
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1>=300)	return -1;	/*数据超长*/
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,3);/*第8组播()板卡管理组件*/	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1;	
	req_data=(struct MDL_BOARD_MANAGE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(BOARD_FORM_CONSOLE_CMD_ID);			/* 向板卡发命令 dsdu*/
	req_data->req.data.length=HTONL(length);
	memcpy(&(req_data->req.data.data[0]),cmd_buf,length);
    if(SBA_send(sendp,&errorno)<0) 
    {
      BoardItf_printf("reset all board command err=%d ",errorno);
      return -1;
    }	
  return 0;
}
/****************** 复位所有板卡函数 end ************************************/

/****************** 复位指定板卡函数 start ************************************/
extern int sys_reset_appoint_board(u_short board_addr)		/*复位所有板卡 */
{
	int length;
	u_char cmd_buf[10];
	u_char	send_buf[300];	
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	u_int source_app_id,source_task_id,destination_app_id,destination_task_id;
	int		errorno;		
	
	source_app_id=sys_appid_segment+sys_board_addr*256+2*64+1;	
	source_task_id=1;
	destination_app_id=sys_appid_segment+board_addr*256+2*64+1;	
	destination_task_id=1;
	cmd_buf[0]=2;	/*dsdu2*/
	length=1;
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1>=300)	return -1;	/*数据超长*/
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0,1);/*指定板卡管理组件*/	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)+length-1;	
	req_data=(struct MDL_BOARD_MANAGE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(BOARD_FORM_CONSOLE_CMD_ID);			/* 向板卡发命令 dsdu*/
	req_data->req.data.length=HTONL(length);
	memcpy(&(req_data->req.data.data[0]),cmd_buf,length);
    if(SBA_send(sendp,&errorno)<0) 
    {
      BoardItf_printf("reset board(%d) command err=%d ",board_addr,errorno);
      return -1;
    }	
    return 0;
}
/****************** 复位所有板卡函数 end ************************************/

extern int mdl_boardcard_set_time(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_int   appid,struct SYS_TIME *t,int  period)
{	
	u_char	send_buf[300];			
	struct	MDL_BOARD_MANAGE_REQ_DATA  	*req_p;		
	struct 	SOFT_BUS_HEAD *sendp;		
	int		error_no;			
	
	if(sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA)>=300)	return -1;
	sendp=(struct SOFT_BUS_HEAD*)send_buf;
	mdl_board_manage_encode_softbus_head(source_app_id,source_task_id,MDL_BOARD_MANAGE_APPID,destination_task_id,sendp,0,3);/*第8组播*/	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MDL_BOARD_MANAGE_REQ_DATA);	
	req_p=(struct	MDL_BOARD_MANAGE_REQ_DATA *)&send_buf[sizeof(struct SOFT_BUS_HEAD)];

	req_p->interface_id=HTONL(BOARD_PROTOCOL_SET_TIME_ID);					/*设置系统时间*/
    req_p->req.set_time.appid=HTONL(appid);      
    req_p->req.set_time.t.msecond=HTONS(t->msecond);
    req_p->req.set_time.t.second=t->second;
    req_p->req.set_time.t.minute=t->minute;
    req_p->req.set_time.t.hour=t->hour;
    req_p->req.set_time.t.day=t->day;
    req_p->req.set_time.t.month=t->month;
    req_p->req.set_time.t.year=HTONS(t->year);
    req_p->req.set_time.period=HTONL(period);

    if(SBA_send(sendp,&error_no)<0) 
    {
		BoardItf_printf("set time command send err=%d ",error_no);
		return -1;
    }
  /* if(t->msecond==0)*/sys_msecond_count_flag=t->msecond*2;
	return 		0;
}

/*************** 由buf[]组织send_buf[]报文头******************************/
extern	int 	board_resp_softbus_head(struct SOFT_BUS_HEAD *sendp,struct SOFT_BUS_HEAD *recvp)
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

static void BoardItf_printf(const char *format,...)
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
    
    my_printf("[board_itf]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[board_itf]: %s \n",str);
    #endif
    
    return;
}
