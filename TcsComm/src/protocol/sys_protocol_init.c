/****************************************************************
 * FileName :sb_function.c
 * Description:公共函数
 *
 * Modify Log:
 * 
 ****************************************************************/
//#include "vxWorks.h"
//#include "taskLib.h"
//#include "socket.h"
//#include "netinet/in.h"
//#include "ioLib.h"
//#include "kernelLib.h"
//#include "stdio.h"
//#include "stdlib.h"
//#include "netDrv.h"
//#include "dosFsLib.h"
//#include "wdLib.h"
//#include "semLib.h"
//#include "iv.h"
//#include "intLib.h"
//#include "ixp425Gpio.h"
//#include "ixp425Pci.h"
//#include "ixp425Pci_p.h"
//#include "realclock.h"
///*#include "nfsdLib.h"*/
///*#include "mountLib.h"*/
///*#include "nfsLib.h"*/
//#include "ifLib.h"
//#include "ixp425.h"
//#include "ixdp425.h"
//#include "sj1000.h"
//#include "16c554.h"
//#include "time.h"
//#include "usb/usbdLib.h"
//#include "dcacheCbio.h"
//#include "dpartCbio.h"
//#include "usrFdiskPartLib.h"
//#include "sys_define.h"
//#include "sys_extern.h"


//#include "../../include/os_func.h"
//#include "../../include/sys_dir.h"
#include "../../include/sys_extern.h"
#include "../../include/sys_func.h"
//#include "../../include/sys_asdu.h"
//#include "../../include/softbus.h"
//#include "../../include/rdb_itf.h"
#include "../../include/sys_stream.h"


static  void    ProtocolInit_printf(const char *format,...);
extern  void	my_printf(const char *format,...);

extern	void	sys_protocol_no_init(void);
extern	void *(*protocol_init[SYS_PROT_NUM])(struct SYS_STRSTREAM *strp,int type,u_int	app_id,u_int group_id);
//extern	struct	SYS_STRSTREAM *sys_openstream(char * path,char * mode);
//extern	void	sys_strclose(struct SYS_STRSTREAM * strp);
//extern	int	sys_strseeknext(struct SYS_STRSTREAM *strp);
//extern	int	sys_strfind(struct SYS_STRSTREAM * strp,char *buf,char *string);
//extern	int	sys_checkRBrkt(struct SYS_STRSTREAM * strp);
//extern	int	sys_checkLBrkt(struct SYS_STRSTREAM * strp);
//extern 	void  sys_exitpro();
//extern void sys_dll_check(int detail);
////extern	int	sys_get_board_addr();
//extern	int	sys_strfind(struct SYS_STRSTREAM * strp,char *buf,char *string);
//extern	int	sys_strftell(struct SYS_STRSTREAM * strp,int * line_p);
//extern int sys_com_init( struct SYS_COM_INIT * init );
//extern	void  * sys_dll_load(struct SYS_STRSTREAM * frp,int 	type,u_int  app_id,u_int group_id,int protype);

static	void	sys_protocol_para_init(void);

static void sys_board_base_inf_init()			/*读出每板的串口与连接数*/
{
  	int 	i,j,board_num,temp,protocol;
	char	string[60],des_tmp[64];
  	struct	SYS_STRSTREAM *strp;
   
	strp=sys_openstream(sys_ccu_ini_path,"r+");
	if(strp==NULL){
		ProtocolInit_printf("cann't open file %s",sys_ccu_ini_path);
		sys_exitpro();
	}
	memset(string,0,60);
	if(sys_language_flag_tmp==1)strcpy(string,"[Board Configuration]");
	else strcpy(string,"[板卡配置]");
	while(1){
		if(feof(strp->fp)!=0) {
			sys_strclose(strp);
			sys_exitpro();
		}
		sys_strseeknext(strp);
		if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	break;
	}
	sys_checkLBrkt(strp);
	sys_strseeknext(strp);
	if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number=%d",&board_num);
	else sscanf(&(strp->buf[strp->pos]),"数目=%d",&board_num);
	if(board_num>SYS_BOARD_NUM) sys_exitpro();
	for(i=0;i<board_num;i++){
		if(sys_language_flag_tmp==1)sprintf(string,"[Board%d]",i);
		else sprintf(string,"[板卡%d]",i);
		while(1){
			if(feof(strp->fp)!=0) {
				sys_strclose(strp);
				return;
			}
			sys_strseeknext(strp);
			if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	break;
		}
		sys_checkLBrkt(strp);
		sys_strseeknext(strp);
		sys_strseeknext(strp);
		sys_strseeknext(strp);
		if(sys_language_flag_tmp==1)sys_strfind(strp,&strp->buf[strp->pos],"[COM Configuration]");
		else sys_strfind(strp,&strp->buf[strp->pos],"[串口配置]");
		sys_checkLBrkt(strp); 
		sys_strseeknext(strp);
		if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number=%d",&temp);
		else sscanf(&(strp->buf[strp->pos]),"数目=%d",&temp);
		/*
		if(temp>sys_com_num[sys_board_addr-1]) {
			sys_strclose(strp);
			sys_exitpro();
		}
		*/
		memset(des_tmp,0,64);
		if(sys_language_flag_tmp==1)strcpy(des_tmp,"Protocol=");
		else strcpy(des_tmp,"规约=");
		for(j=0;j<temp;j++) {
			if(sys_language_flag_tmp==1)sprintf(string,"[COM%d]",j);
			else sprintf(string,"[串口%d配置]",j);
			while(1){
				if(feof(strp->fp)!=0) {
					sys_strclose(strp);
					return;
				}				
				sys_strseeknext(strp);
				if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	break;
			}			
			while(1){
				if(feof(strp->fp)!=0) {
					sys_strclose(strp);
					return;
				}
				sys_strseeknext(strp);
				if(sys_strfind(strp,&strp->buf[strp->pos],des_tmp)==CM_OK) 	{				
					if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Protocol=%d",&protocol);
					else sscanf(&(strp->buf[strp->pos]),"规约=%d",&protocol);
					sys_config_data[i].com_use_flag[j]=protocol;
					break;
				}
				else 	{
					if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	{
						sys_strclose(strp);
						sys_exitpro();
					}
				}
			}
		}
		sys_config_data[i].com_num=temp;	
		memset(des_tmp,0,64);
		if(sys_language_flag_tmp==1)strcpy(des_tmp,"[NET Link Configuration]");
		else strcpy(des_tmp,"[网络配置]");
		while(1){
			if(feof(strp->fp)!=0) {
				sys_strclose(strp);
				return;
			}
			sys_strseeknext(strp);
			if(sys_strfind(strp,&strp->buf[strp->pos],des_tmp)==CM_OK) 	break;
		}
		sys_checkLBrkt(strp);
		sys_strseeknext(strp);
		if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number=%d",&temp);
		else sscanf(&(strp->buf[strp->pos]),"数目=%d",&temp);
		sys_config_data[i].con_num=temp;
		if(temp>SYS_CON_NUM) {
			sys_strclose(strp);
			sys_exitpro();
		}
		memset(des_tmp,0,64);
		if(sys_language_flag_tmp==1)strcpy(des_tmp,"Protocol=");
		else strcpy(des_tmp,"规约=");
		for(j=0;j<temp;j++) {
			if(sys_language_flag_tmp==1)sprintf(string,"[Link%d]",j);
			else sprintf(string,"[网络%d配置]",j);
			while(1){
				if(feof(strp->fp)!=0) {
					sys_strclose(strp);
					return;
				}				
				sys_strseeknext(strp);
				if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	break;
			}			
			while(1){
				if(feof(strp->fp)!=0) {
					sys_strclose(strp);
					return;
				}
				sys_strseeknext(strp);
				if(sys_strfind(strp,&strp->buf[strp->pos],des_tmp)==CM_OK) 	{				
					if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Protocol=%d",&protocol);
					else sscanf(&(strp->buf[strp->pos]),"规约=%d",&protocol);
					sys_config_data[i].con_use_flag[j]=protocol;
					break;
				}
				else 	{
					if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	{
						sys_strclose(strp);
						sys_exitpro();
					}
				}
			}
		}
	}
	sys_strclose(strp);
}

static	void	sys_protocol_para_init(void)
{
    int i,j;
    
    for (i=0; i<SYS_BOARD_NUM; i++)
    {
        sys_config_data[i].con_num=0;
        sys_config_data[i].com_num=0;
        sys_config_data[i].dev_num=0;
        
        for (j=0; j<SYS_CON_NUM; j++)
        {
            sys_config_data[i].con_use_flag[j]=0;
            sys_config_data[i].f_pos_con[j]=0;
            sys_config_data[i].f_line_con[j]=0;
        }
        
        for (j=0; j<SYS_COM_NUM; j++)
        {
            sys_config_data[i].com_use_flag[j]=0;
            sys_config_data[i].f_pos_com[j]=0;
            sys_config_data[i].f_line_com[j]=0;
        }
    }
    
    for (i=0; i<SYS_COM_NUM; i++)
    {
        com_init_p[i].comId=-1;
        com_init_p[i].com_no=-1;
        com_init_p[i].protocol_type=0;
    }
    
    for (i=0; i<SYS_COM_NUM; i++)
    {
        con_init_p[i].con_no=-1;
        con_init_p[i].protocol_type=0;
    }
    
    return;
}

extern	void	sys_protocol_init(void)
{
      	char	description[50];
      	char	string[20];
      	int	i,j,k,con_no,prot_type,temp,board_addr,ip[4],group_id,num;
      	struct	SYS_STRSTREAM *strp;


	ProtocolInit_printf("come to sys_protocol_init  ");
	
	sys_protocol_para_init();

	//规约创建

	sys_protocol_no_init();

	sys_board_base_inf_init();
	
	if(sys_language_flag_tmp==1)
		sprintf(string,"[Board%d]",sys_get_board_addr()-1);
	else 
		sprintf(string,"[板卡%d]",sys_get_board_addr()-1);
	strp=sys_openstream(sys_ccu_ini_path,"r+");					//读取数据
	if(strp==NULL){
		ProtocolInit_printf("cann't open file %s",sys_ccu_ini_path);
		sys_exitpro();
		return;
	}
	while(1){
		if(feof(strp->fp)!=0) {
			sys_strclose(strp);
			sys_exitpro();
			return;
		}
		sys_strseeknext(strp);
	    if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 
			break;
	}
	
	sys_checkLBrkt(strp);
	sys_strseeknext(strp);
	if(sys_language_flag_tmp==1)
		sscanf(&(strp->buf[strp->pos]),"Address=%d",&board_addr);
	else 
		sscanf(&(strp->buf[strp->pos]),"地址=%d",&board_addr);
	if(board_addr>=4) {
		sys_strclose(strp);
		sys_exitpro();
		return;
	}
	sys_strseeknext(strp);
	if(sys_language_flag_tmp==1){
	   sscanf(&(strp->buf[strp->pos]),"Type=%s",description);		
	   sys_strseeknext(strp);
	   sys_strfind(strp,&strp->buf[strp->pos],"[COM Configuration]");
	   sys_checkLBrkt(strp); 
	   sys_strseeknext(strp);
	   sscanf(&(strp->buf[strp->pos]),"Number=%d",&temp);
    }
    else{
        sscanf(&(strp->buf[strp->pos]),"类型=%s",description);		
	    sys_strseeknext(strp);
	    sys_strfind(strp,&strp->buf[strp->pos],"[串口配置]");
	    sys_checkLBrkt(strp); 
	    sys_strseeknext(strp);
	    sscanf(&(strp->buf[strp->pos]),"数目=%d",&temp);
    }
	sys_config_data[board_addr].com_num=temp;
	for(i=0;i<sys_config_data[board_addr].com_num;i++){
	    if(sys_language_flag_tmp==1)strcpy(string,"[COM");
	    else strcpy(string,"[串口");
		while(1){
	    	sys_strseeknext(strp);
			if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	break;
	    }
    	sys_checkLBrkt(strp);		    	
    	sys_config_data[board_addr].f_pos_com[i]=sys_strftell(strp,&sys_config_data[board_addr].f_line_com[i]);
    	sys_strseeknext(strp);
    	if(sys_language_flag_tmp==1){
    	    sys_strfind(strp,&strp->buf[strp->pos],"Description=COM");
    	    sys_strseeknext(strp);
    	    sscanf(&(strp->buf[strp->pos]),"Address=%d",&temp);
        }
        else{
            sys_strfind(strp,&strp->buf[strp->pos],"描述=串口");
    	    sys_strseeknext(strp);
    	    sscanf(&(strp->buf[strp->pos]),"地址=%d",&temp);
        }
    	com_init_p[i].com_no=temp;
	    if(sys_language_flag_tmp==1)strcpy(string,"Protocol=");
	    else strcpy(string,"规约=");
		while(1){
	    	sys_strseeknext(strp);
			if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK){
				if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Protocol=%d,%s",&temp,description);
				else sscanf(&(strp->buf[strp->pos]),"规约=%d,%s",&temp,description);
				 break;
			}
    	}
    	com_init_p[i].protocol_type=temp;
    	strcpy(com_init_p[i].protocol_name,description);
    	sys_config_data[board_addr].com_use_flag[com_init_p[i].com_no]=com_init_p[i].protocol_type;
    	sys_strseeknext(strp);
    	if(sys_language_flag_tmp==1){
    	    sscanf(&(strp->buf[strp->pos]),"MODE=%s",description);
    	    if(strcmp(description,"RS485")==0)		com_init_p[i].line_mode=0;
    	    else if(strcmp(description,"RS422")==0)		com_init_p[i].line_mode=1;
    	    else if(strcmp(description,"RS232")==0)		com_init_p[i].line_mode=2;		    	
    	    else if(strcmp(description,"MODEM_S")==0)	com_init_p[i].line_mode=3;	/*MODEM同步*/	    	
    	    else if(strcmp(description,"MODEM_A")==0)	com_init_p[i].line_mode=4;	/*MODEM异步*/
    	    else  com_init_p[i].line_mode=2;
        }
        else{
            sscanf(&(strp->buf[strp->pos]),"MODE=%s",description);
    	    if(strcmp(description,"RS485")==0)		com_init_p[i].line_mode=0;
    	    else if(strcmp(description,"RS422")==0)		com_init_p[i].line_mode=1;
    	    else if(strcmp(description,"RS232")==0)		com_init_p[i].line_mode=2;		    	
    	    else if(strcmp(description,"MODEM同步")==0)	com_init_p[i].line_mode=3;		    	
    	    else if(strcmp(description,"MODEM异步")==0)	com_init_p[i].line_mode=4;		    	
    	    else  com_init_p[i].line_mode=2;
        }
    	sys_strseeknext(strp);
    	sscanf(&(strp->buf[strp->pos]),"DATABIT=%d",&temp);
    	com_init_p[i].data=temp;
    	sys_strseeknext(strp);
    	sscanf(&(strp->buf[strp->pos]),"STOPBIT=%d",&temp);
    	com_init_p[i].stop=temp;
    	sys_strseeknext(strp);
    	sscanf(&(strp->buf[strp->pos]),"PARITY=%s",description);
    	if(sys_language_flag_tmp==1){
    	    if(strcmp(description,"even")==0)		com_init_p[i].parity=CHECK_EVEN;
    	    else if(strcmp(description,"odd")==0)	com_init_p[i].parity=CHECK_ODD;
    	    else if(strcmp(description,"none")==0)	com_init_p[i].parity=CHECK_NONE;	
    	    else if(strcmp(description,"mark")==0)	com_init_p[i].parity=CHECK_MARK;
    	    else if(strcmp(description,"space")==0)	com_init_p[i].parity=CHECK_SPACE;	    			    	
    	    else	com_init_p[i].parity=0;
        }
        else{
    	    if(strcmp(description,"偶校验")==0)		com_init_p[i].parity=CHECK_EVEN;
    	    else if(strcmp(description,"奇校验")==0)	com_init_p[i].parity=CHECK_ODD;
    	    else if(strcmp(description,"无校验")==0)	com_init_p[i].parity=CHECK_NONE;	
    	    else if(strcmp(description,"mark校验")==0)	com_init_p[i].parity=CHECK_MARK;	
    	    else if(strcmp(description,"space校验")==0)	com_init_p[i].parity=CHECK_SPACE;		    			    	
    	    else	com_init_p[i].parity=0;
        }
        sys_strseeknext(strp);
    	sscanf(&(strp->buf[strp->pos]),"BAUDRATE=%u",&temp);
    	com_init_p[i].bps=temp;		
    	ProtocolInit_printf("com_no=%d,MODE=%d,parity=%d,bps=%d",com_init_p[i].com_no,com_init_p[i].line_mode,com_init_p[i].parity,com_init_p[i].bps);     			    	
    	sys_strseeknext(strp);
    	sscanf(&(strp->buf[strp->pos]),"SYNCHAR=%s",com_init_p[i].syn);  
    	
    	//串口的初始化放在规约中进行
    	//sys_com_init(&com_init_p[i]);
    	
    	sys_strseeknext(strp);
    	if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"IED Number=%d",&num);
    	else sscanf(&(strp->buf[strp->pos]),"装置数目=%d",&num);
 
    	com_init_p[i].addr_num=num;
    	for(j=0;j<num;j++){
	     	sys_strseeknext(strp);
	    	if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Address=%d",&temp);
	    	else sscanf(&(strp->buf[strp->pos]),"地址=%d",&temp);
	    	com_init_p[i].dev_addr[j]=temp;
		}	    
		
		sys_strseeknext(strp);
		if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number of Info Subset=%d",&num);	
		else sscanf(&(strp->buf[strp->pos]),"引用表数目=%d",&num);	
		com_init_p[i].list_num=num;

		for(j=0;j<com_init_p[i].list_num;j++){
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"ID of Info Subset=%d",&num);
			else sscanf(&(strp->buf[strp->pos]),"引用表库号=%d",&num);
			com_init_p[i].list_lib_no[j]=num;
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Type of Info Subset=%d",&num);
			else sscanf(&(strp->buf[strp->pos]),"引用表类型=%d",&num);
			com_init_p[i].list_type[j]=num;
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Name of Info Subset=%s",com_init_p[i].list_description[j]);
			else sscanf(&(strp->buf[strp->pos]),"引用表描述=%s",com_init_p[i].list_description[j]);
			ProtocolInit_printf("引用表描述:%s",com_init_p[i].list_description[j]);
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number of Info Entry=%d",&num);
			else sscanf(&(strp->buf[strp->pos]),"表元素数目=%d",&num);
			for(k=0;k<num;k++){
				sys_strseeknext(strp);
			}
		}

    	if(com_init_p[i].protocol_type>=SYS_PROT_NUM){
	    	ProtocolInit_printf("协议号超过范围! protocol_type=%d",com_init_p[i].protocol_type);
	    	sys_strclose(strp);
	    	sys_exitpro();
	    	return;
    	}
    	sys_strfseek(strp,sys_config_data[board_addr].f_pos_com[i],sys_config_data[board_addr].f_line_com[i]);	
    
    	if(com_init_p[i].protocol_type>=512)	group_id=7;
    	else				group_id=6;

    	(*protocol_init[com_init_p[i].protocol_type])(strp,SYS_COM_PROTOCOL,sys_appid_segment+(board_addr+1)*256+com_init_p[i].com_no+1,group_id);  //modbus规约
		
    	ProtocolInit_printf("BOARD%d com %02d config success=%x,",board_addr+1,i+1,sys_appid_segment+(board_addr+1)*256+com_init_p[i].com_no+1);
    	sys_checkRBrkt(strp);
	}
	sys_checkRBrkt(strp);		

	sys_strseeknext(strp);
	if(sys_language_flag_tmp==1)sys_strfind(strp,&strp->buf[strp->pos],"[NET Link Configuration]");
	else sys_strfind(strp,&strp->buf[strp->pos],"[网络配置]");
	sys_checkLBrkt(strp);
	sys_strseeknext(strp);
	if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number=%d",&temp);
	else sscanf(&(strp->buf[strp->pos]),"数目=%d",&temp);
	sys_config_data[board_addr].con_num=temp;
	for(i=0;i<sys_config_data[board_addr].con_num;i++) {
	    if(sys_language_flag_tmp==1)strcpy(string,"[Link");
	    else strcpy(string,"[网络");
		while(1){
			sys_strseeknext(strp);
			if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK) 	break;
		}
		sys_checkLBrkt(strp);  
		sys_config_data[board_addr].f_pos_con[i]=sys_strftell(strp,&sys_config_data[board_addr].f_line_con[i]);
		sys_strseeknext(strp);
		if(sys_language_flag_tmp==1)sys_strfind(strp,&strp->buf[strp->pos],"Description=Link");
		else sys_strfind(strp,&strp->buf[strp->pos],"描述=网络");
    	sys_strseeknext(strp);
    	if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Address=%d",&con_no);
    	else sscanf(&(strp->buf[strp->pos]),"地址=%d",&con_no);
    	con_init_p[i].con_no=con_no;
    	if(sys_language_flag_tmp==1)strcpy(string,"Protocol=");
    	else strcpy(string,"规约=");
		while(1){	    	
    		sys_strseeknext(strp);	    	
			if(sys_strfind(strp,&strp->buf[strp->pos],string)==CM_OK){
				if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Protocol=%d,%s",&prot_type,description);
				else sscanf(&(strp->buf[strp->pos]),"规约=%d,%s",&prot_type,description);
				break;
			}
	   	}
	   	con_init_p[i].protocol_type=prot_type;
	   	strcpy(con_init_p[i].protocol_name,description);
	   	sys_config_data[board_addr].con_use_flag[con_init_p[i].con_no]=con_init_p[i].protocol_type;
    	sys_strseeknext(strp);
    	if(sys_language_flag_tmp==1){
    	    sscanf(&(strp->buf[strp->pos]),"Port=%d",&temp);
		    sys_strseeknext(strp);
		    sscanf(&(strp->buf[strp->pos]),"IP=%d.%d.%d.%d",&ip[0],&ip[1],&ip[2],&ip[3]);		    	
		    sys_strseeknext(strp);
		    sscanf(&(strp->buf[strp->pos]),"IED Number=%d",&num);
	    }
	    else {
	        sscanf(&(strp->buf[strp->pos]),"端口号=%d",&temp);
		    sys_strseeknext(strp);
		    sscanf(&(strp->buf[strp->pos]),"IP地址=%d.%d.%d.%d",&ip[0],&ip[1],&ip[2],&ip[3]);		    	
		    sys_strseeknext(strp);
		    sscanf(&(strp->buf[strp->pos]),"装置数目=%d",&num);	
	    }	
		con_init_p[i].dev_num=num;
		for(j=0;j<num;j++){
	     	sys_strseeknext(strp);
	    	if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Address=%d",&temp);
	    	else sscanf(&(strp->buf[strp->pos]),"地址=%d",&temp);
	    	con_init_p[i].dev_addr[j]=temp;
		}
		sys_strseeknext(strp);
		if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number of Info Subset=%d",&num);	
		else sscanf(&(strp->buf[strp->pos]),"引用表数目=%d",&num);	
		con_init_p[i].list_num=num;
		for(j=0;j<con_init_p[i].list_num;j++){
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"ID of Info Subset=%d",&num);
			else sscanf(&(strp->buf[strp->pos]),"引用表库号=%d",&num);
			con_init_p[i].list_lib_no[j]=num;
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Type of Info Subset=%d",&num);
			else sscanf(&(strp->buf[strp->pos]),"引用表类型=%d",&num);
			con_init_p[i].list_type[j]=num;
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Name of Info Subset=%s",con_init_p[i].list_description[j]);
			else sscanf(&(strp->buf[strp->pos]),"引用表描述=%s",con_init_p[i].list_description[j]);
			ProtocolInit_printf("引用表描述:%s",con_init_p[i].list_description[j]);
			sys_strseeknext(strp);
			if(sys_language_flag_tmp==1)sscanf(&(strp->buf[strp->pos]),"Number of Info Entry=%d",&num);
			else sscanf(&(strp->buf[strp->pos]),"表元素数目=%d",&num);
			for(k=0;k<num;k++){
				sys_strseeknext(strp);
			}
		}

    	if(prot_type>=SYS_PROT_NUM){
	    	ProtocolInit_printf("line = %d, error -- prot_type out of range\n",strp->line);
	    	sys_strclose(strp);
	    	sys_exitpro();
	    	return;
    	}
    	sys_strfseek(strp,sys_config_data[board_addr].f_pos_con[i],sys_config_data[board_addr].f_line_con[i]);
    	if(prot_type>=512)	group_id=7;
    	else	group_id=6;
    	ProtocolInit_printf("con_no:%d, prot_type:%d",con_no,prot_type);

    	(*protocol_init[prot_type])(strp,SYS_NET_PROTOCOL,sys_appid_segment+(board_addr+1)*256+64+con_no+1,group_id);	//104主站  19	    	

    	ProtocolInit_printf("BOARD%d connetion %02d config success",board_addr+1,i+1);
		//sys_checkRBrkt(strp);
	}
	sys_strclose(strp);
	ProtocolInit_printf("LVP config success\n");
}

static void ProtocolInit_printf(const char *format,...)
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
    
    my_printf("[sys_protocol_init]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[sys_protocol_init]: %s \n",str);
    #endif
    
    return;
}
