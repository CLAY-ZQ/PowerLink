/****************************************************************
 * Description:规约注册模块
 *
 * Modify Log:
 *
 *
 ****************************************************************/

#include "../../include/sys_extern.h"
#include "../../include/sys_func.h"
#include "../../include/sys_stream.h"
#include "protocol/mdl_modbus_serial.h"


extern void *mdl_ModbusNetDev_init(struct SYS_STRSTREAM * strp,int type,u_int  app_id,u_int group_id);
extern void *mdl_modbus_serial_protocol_init(struct SYS_STRSTREAM *strp, int type, u_int  app_id, u_int group_id);
extern  void* mdl_modbus_up_init(struct SYS_STRSTREAM* strp, int type, u_int  app_id, u_int group_id);
extern void *mdl_645_serial_protocol_init (struct SYS_STRSTREAM *strp, int type, u_int  app_id, u_int group_id);
static  void    Protocol_printf(const char *format,...);
extern  void	my_printf(const char *format,...);
extern  void extern_protocol_no_init(void);

static	void *	notused(struct SYS_STRSTREAM * strp,int type,u_int  app_id,u_int group_id);

void *	(* protocol_init[SYS_PROT_NUM])(struct SYS_STRSTREAM * fp,int type,u_int  app_id,u_int group_id);

extern	void	sys_protocol_no_init(void)
{
	int	i;
	for(i=0;i<SYS_PROT_NUM;i++)
	{
		protocol_init[i]=notused;
	}
	
	protocol_init[361] = mdl_modbus_serial_protocol_init;
	protocol_init[369] = mdl_modbus_up_init;
	protocol_init[522]=mdl_ModbusNetDev_init;
	protocol_init[645]=mdl_645_serial_protocol_init;
	extern_protocol_no_init();
}

static	void *	notused(struct SYS_STRSTREAM * strp,int type,u_int  app_id,u_int group_id)
{
	char		des[100];
        
    if(sys_language_flag==1)strcpy(des,"Number of Info Subset="); 
    else strcpy(des,"引用表数目=");
	if(type==SYS_COM_PROTOCOL) {
 		while(1){
 			sys_strseeknext(strp);
	    	if(sys_strfind(strp,&strp->buf[strp->pos],des)==CM_OK) 	break;
	    	if(feof(strp->fp)){
		        Protocol_printf("[notused]: find keyWord CM_ERROR when EOF");
		        break;
		   }
		}
		
		return	NULL;
	}
	else 	{		
 		while(1){
 			sys_strseeknext(strp);
	    	if(sys_strfind(strp,&strp->buf[strp->pos],des)==CM_OK) 	break;
	    	if(feof(strp->fp)){
	    	    Protocol_printf("[notused]: find keyWord CM_ERROR when EOF");
	    	    break;
	    	}
		}
		return	NULL;
	}
}

static void Protocol_printf(const char *format,...)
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
    
    my_printf("[sys_protocol]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[sys_protocol]: %s \n",str);
    #endif
    
    return;
}
