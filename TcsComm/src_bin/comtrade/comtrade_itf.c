/****************************************************************
 * Description:103转COMTRADE组件接口函数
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
//#include "mdl_comtrade_itf.h"

#ifndef _WIN32
#include <arpa/inet.h>
#endif
//#include "../../include/sys_dir.h"
#include "sys_extern.h"
#include "softbus.h"

#include "comtrade_itf.h"


static void ComtradeItf_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern	int 	mdl_comtrade_encode_softbus_head(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,struct SOFT_BUS_HEAD  *send_data,u_int user_id)
{
	send_data->first_tag=0x68686868;	
	send_data->second_tag=0x68686868;
	send_data->source_app_id=source_app_id;
	send_data->source_task_id=source_task_id;
	send_data->destination.app_id=destination_app_id;
	send_data->destination_task_id=destination_task_id;		
	send_data->user_id=user_id;			
	send_data->service_type=1;
	return 	0;
}
extern	int	mdl_comtrade_itf_a_send_data(u_int source_app_id,u_int source_task_id,u_int destination_app_id,u_int destination_task_id,u_short dev_addr,u_char  *data,int length)/*data指向asdu，data_length为asdu 的长度*/
{
	u_char	send_buf[MODULE_COMTRADE_MAX_MSG_LENGTH];	
	struct	MODULE_COMTRADE_REQ_DATA  	*req_data;		
	struct 	SOFT_BUS_HEAD *sendp;		
	int		errorno;		
	
	if( (sizeof(struct SOFT_BUS_HEAD)+sizeof(struct MODULE_COMTRADE_REQ_DATA)+length-1)>=MODULE_COMTRADE_MAX_MSG_LENGTH ) return -1;
	sendp=(struct 	SOFT_BUS_HEAD *)send_buf;
	mdl_comtrade_encode_softbus_head(source_app_id,source_task_id,destination_app_id,destination_task_id,sendp,0);	
	sendp->length=sizeof(struct SOFT_BUS_HEAD)-12+sizeof(struct MODULE_COMTRADE_REQ_DATA)+length-1;	
	req_data=(struct MODULE_COMTRADE_REQ_DATA*)&send_buf[sizeof(struct SOFT_BUS_HEAD)];
	req_data->interface_id=HTONL(1);	
	req_data->req.data.dev_addr=HTONS(dev_addr);				
	req_data->req.data.data_length=HTONL(length);
	memcpy(&(req_data->req.data.data[0]),data,length);	
	if(SBA_send(sendp,&errorno)<0) 
    {
      ComtradeItf_printf("COMTRADE softbus send err=%d ",errorno);
      return -1;
    }
    return 0;
}

static void ComtradeItf_printf(const char *format,...)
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
    
    my_printf("[comtrade_itf]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[comtrade_itf]: %s \n",str);
    #endif
    
    return;
}
