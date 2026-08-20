/****************************************************************
 * FileName :sys_net_accept.c
 * Description:accept公共函数
 *
 * Modify Log:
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
//#include "nfsdLib.h"
//#include "mountLib.h"
//#include "nfsLib.h"
//#include "ifLib.h"
//#include "netinet/tcp.h"
//#include "ixp425.h"
//#include "ixdp425.h"
//#include "pinglib.h"
//#include "sj1000.h"
//#include "16c554.h"
//#include "time.h"
//#include "usb/usbdLib.h"
//#include "dcacheCbio.h"
//#include "dpartCbio.h"
//#include "usrFdiskPartLib.h"
//#include "sys_define.h"
//#include "sys_extern.h"
#ifndef _WIN32
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <netinet/tcp.h>
#endif

#include "sys_extern.h"
#include "sys_func.h"
#include "os_func.h"

struct SYS_NET_ACCEPT_DATA
{
	u_int local_ip;
	u_short local_port;
	u_char judge_dccu_state;
};
struct SYS_NET_ACCEPT_HANDLE
{
	u_int local_ip;
	struct SYS_NET_ACCEPT_MSG *accept_handle_head;
};
static  struct	SYS_NET_ACCEPT_HANDLE  sys_net_accept_handle[5];

sem_t net_accept_sem;

static void 	sys_net_printf(const char *format,...);
extern	void	my_printf(const char *format,...);
extern  int sys_get_ip();

static void sys_net_accept_task(struct	SYS_NET_ACCEPT_DATA *accept_p);
static void sys_net_accept_send_message(u_int local_ip, u_short local_port, u_int remote_ip, u_int id);

extern 	void sys_init_accept_data(void)
{
    int	ret;
    
    ret=sys_sem_create(&(net_accept_sem), 1);            //InitVal 信号量的初始值 : 0创建后需要先释放, 1创建后可直接获取,
    if (-1 == ret)
    {
        sys_net_printf("sys_init_accept_data sys_sem_create failed.");
        sys_exitpro();
        return ;
    }
    
	sys_net_accept_handle[0].local_ip = 1;// sys_ethnet1_ip;
	sys_net_accept_handle[0].accept_handle_head=NULL;
	sys_net_accept_handle[1].local_ip = 2;// sys_ethnet2_ip;
	sys_net_accept_handle[1].accept_handle_head=NULL;
	sys_net_accept_handle[2].local_ip = 3;// sys_ethnet3_ip;
	sys_net_accept_handle[2].accept_handle_head=NULL;
	sys_net_accept_handle[3].local_ip = 4;// sys_ethnet4_ip;
	sys_net_accept_handle[3].accept_handle_head=NULL;
	sys_net_accept_handle[4].local_ip = 0;// sys_ethnet4_ip;
	sys_net_accept_handle[4].accept_handle_head = NULL;
}

extern	void  sys_login_net_accept_msg(u_int local_ip,u_short port,u_int remote_ip,u_int remote_area, FBufCircle *id,u_char type)
{
	struct SYS_NET_ACCEPT_MSG  *rhp,*rhp_last;
	char serverName [100],decs[500];
	int i, ret, flag;
	struct SYS_TIME t;
	
	struct SYS_NET_ACCEPT_DATA	*pAccept= (struct SYS_NET_ACCEPT_DATA*)malloc(sizeof(struct SYS_NET_ACCEPT_DATA));
	rhp=(struct SYS_NET_ACCEPT_MSG *) malloc(sizeof(struct SYS_NET_ACCEPT_MSG));
	if(rhp==NULL) {
		sys_net_printf("malloc fail,local ip(%d.%d.%d.%d),port(%d),remote ip(%d.%d.%d.%d),remote_area=%x.",(u_char)(local_ip>>24),(u_char)(local_ip>>16),(u_char)(local_ip>>8),(u_char)(local_ip),port,(u_char)(remote_ip>>24),(u_char)(remote_ip>>16),(u_char)(remote_ip>>28),(u_char)(remote_ip),remote_area);
        return;
	}
	rhp->next=NULL;
	rhp->id=id;
	rhp->local_port = port;
	rhp->remote_ip=remote_ip;
	rhp->remote_area=remote_area;
	rhp->type=type;
	rhp->judge_dccu_state=0;
	
	sys_sem_take(&(net_accept_sem), WAIT_FOREVER, 0);
	flag=0;
	for(i=0;i<5;i++) {
		if(sys_net_accept_handle[i].local_ip==local_ip) {
		    //检查port是否在链表中，不重复创建监听任务
			rhp_last=sys_net_accept_handle[i].accept_handle_head;
			while(rhp_last!=NULL) {
				if (rhp_last->local_port==port) {
					flag=1;
					break;
				}
				rhp_last=rhp_last->next;
			}
			
			if(sys_net_accept_handle[i].accept_handle_head==NULL) {
				sys_net_accept_handle[i].accept_handle_head=rhp;
			}
			else {
				rhp_last=sys_net_accept_handle[i].accept_handle_head;
				while(rhp_last->next!=NULL) {
					rhp_last=rhp_last->next;
				}
				rhp_last->next=rhp;
			}
			
			break;
		}
	}
	sys_sem_give(&(net_accept_sem));
	
	if (i >= 5) {
		sys_net_printf("match net port fail,local ip(%d.%d.%d.%d),port(%d),remote ip(%d.%d.%d.%d),remote_area=%x.",(u_char)(local_ip>>24),(u_char)(local_ip>>16),(u_char)(local_ip>>8),(u_char)(local_ip),port,(u_char)(remote_ip>>24),(u_char)(remote_ip>>16),(u_char)(remote_ip>>28),(u_char)(remote_ip),remote_area);
		free(rhp);
		return;
	}
	
	//相同的本地IP和端口只创建一个监听任务
	if (flag==1) {
		sys_net_printf("server task exist. (lip=0x%x,rip=0x%x, port=%d).", local_ip, remote_ip, port);
		return;
	}
	
	pAccept->local_ip=local_ip;
	pAccept->local_port=port;
	pAccept->judge_dccu_state=rhp->judge_dccu_state;
	sys_net_printf("accept=%p, local_ip=%08x,port=%d \n", pAccept, local_ip, port);
    //create thread
    ret=sys_thread_creat((void *)&sys_net_accept_task, pAccept, 5000, PTHREAD_PRIORITY);
    if (ret < 0) {
        sys_net_printf("sys_thread_creat failed.local_ip=%08x,port=%d \n", local_ip, port);
        return ;
    }
    else {
        sys_net_printf("create COMMON server task ok(lip=0x%x,rip=0x%x, port=%d).", local_ip,remote_ip,port);   //打印在telnet 主站地址
    	sprintf(decs,"COMMON server task ok : %s",serverName);
		sys_get_time(&t);
		sys_record_boot_inf(0,&t,decs);
    }
    
	return;
}

static	void	sys_net_accept_send_message(u_int local_ip, u_short local_port, u_int remote_ip, u_int id)
{
	struct	 SYS_NET_ACCEPT_MSG *rhp;
	struct	 SYS_NET_ACCEPT_MSG *rhp2;
	u_char   send_buf[20];
	u_char fig;
	int	 i,ret;

	send_buf[0]=SYS_NET_ACCEPT_MSG;
	send_buf[1]=LSB(LSW(id));
	send_buf[2]=MSB(LSW(id));
	send_buf[3]=LSB(MSW(id));
	send_buf[4]=MSB(MSW(id));
	send_buf[5]=LSB(LSW(remote_ip));
	send_buf[6]=MSB(LSW(remote_ip));
	send_buf[7]=LSB(MSW(remote_ip));
	send_buf[8]=MSB(MSW(remote_ip));
	send_buf[9]=LSB(LSW(local_ip));
	send_buf[10]=MSB(LSW(local_ip));
	send_buf[11]=LSB(MSW(local_ip));
	send_buf[12]=MSB(MSW(local_ip));

	rhp=NULL;
	rhp2 = rhp;
	fig = CM_NO;
	for(i=0;i<5;i++) {
			rhp=sys_net_accept_handle[i].accept_handle_head;
	
	while(rhp!=NULL) {
		if( (rhp->local_port==local_port) && ((rhp->remote_ip==remote_ip)||(rhp->remote_ip==0xffffffff)) ) {
			ret= FBAppendElement(rhp->id, (char *)send_buf, 13);
    		if(ret<0) 	
    		{					
    			sys_net_printf("send socket id failed1.");
    		}
    		else {
    			fig=CM_YES;
    		}
				i = 4; //退出外循环
			break;
		}
		rhp=rhp->next;
		}
	}
	
	if(rhp==NULL) {
		while(rhp2!=NULL) {
			if((rhp2->remote_area!=0)&&(rhp2->remote_area!=0xffffffff)&&(((rhp2->remote_area)&remote_ip)==(rhp2->remote_area))) {
				ret= FBAppendElement(rhp->id, (char *)send_buf, 13);
	    		if(ret<0) 	
	    		{					
	    			sys_net_printf("send socket id failed2.");
	    		}
	    		else {
	    			fig=CM_YES;
	    		}
	    		
				break;
			}
			rhp2=rhp2->next;
		}
	}
	
	if(fig==CM_NO) {
		ts_close(id);
	}
}

//static void  sys_net_accept_task(u_int local_ip,u_short local_port,u_char judge_dccu_state)
static void  sys_net_accept_task(struct SYS_NET_ACCEPT_DATA *accept_p)
{
	u_int     client_addr_length;
	int optval, socket_id, id;
  	struct  sockaddr_in   pclient_addr;
  	struct   sockaddr_in   serv_addr;
  	struct   linger        op;
  	u_int 	local_ip;
  	u_short local_port;
  	u_char 	judge_dccu_state;
  	
#ifdef _XILINX_PLF
	//等待ip配置成功
	while (!sys_ip_success_flg)sleep(1);
#endif
	local_ip = accept_p->local_ip;
	if (local_ip==1)
		local_ip = sys_ethnet1_ip;
	else if (local_ip == 2)
		local_ip = sys_ethnet2_ip;
	else if (local_ip == 3)
		local_ip = sys_ethnet3_ip;
	else
		local_ip = 0;
	
  	local_port=accept_p->local_port;
  	judge_dccu_state=accept_p->judge_dccu_state;
	sys_net_printf("COMMON server task is runing******** (p=%p,ip=0x%x, port=%d).", accept_p, local_ip, local_port);
	free(accept_p);

  	client_addr_length=sizeof(struct sockaddr_in);
  	memset((u_char *)&serv_addr,0, sizeof(serv_addr));
  	serv_addr.sin_family=AF_INET;
  	serv_addr.sin_port=htons(local_port);
 	serv_addr.sin_addr.s_addr=htonl(local_ip);

  	socket_id=socket(AF_INET,SOCK_STREAM,0);
  	if(socket_id<0 )  {
		sys_net_printf("Socket failed.");
		sys_exitpro();
  	}
  	optval=1;
  	//setsockopt(socket_id,SOL_SOCKET,SO_KEEPALIVE,(char *)&optval,sizeof(optval));
  	setsockopt(socket_id,IPPROTO_TCP,TCP_NODELAY,(char *)&optval,sizeof(optval));
	setsockopt(socket_id, SOL_SOCKET, SO_REUSEADDR, (char *)&optval, sizeof(optval));

  	if( bind(socket_id,(struct sockaddr *)&serv_addr,sizeof(serv_addr))<0 ) {
        sys_net_printf("bind fail,local ip(%d.%d.%d.%d),port(%d),socketid(%d).",(u_char)(local_ip>>24),(u_char)(local_ip>>16),(u_char)(local_ip>>8),(u_char)(local_ip),local_port,socket_id);
    	ts_close (socket_id);
    	sys_exitpro();
  	}

  	if( listen(socket_id,SYS_NET_CON_NUM)<0 ) {
        sys_net_printf("listen fail,local ip(%d.%d.%d.%d),port(%d),socketid(%d).",(u_char)(local_ip>>24),(u_char)(local_ip>>16),(u_char)(local_ip>>8),(u_char)(local_ip),local_port,socket_id);
    	ts_close (socket_id);
    	sys_exitpro();
  	}
	
  	FOREVER  {
    		sleep(1);
    		if(judge_dccu_state!=0) {
    			if(sys_ccu_running!=SYS_ACTIVE)	continue;
    		}
    		id=accept(socket_id,(struct sockaddr *)&pclient_addr,&client_addr_length);
    		if(id<0) {
    	    	sys_net_printf("accept fail,local ip(%d.%d.%d.%d),port(%d),socketid(%d).",(u_char)(local_ip>>24),(u_char)(local_ip>>16),(u_char)(local_ip>>8),(u_char)(local_ip),local_port,socket_id);
    		}
    		else  {
      		op.l_onoff=1;
      		op.l_linger=0;
      		setsockopt(id,SOL_SOCKET,SO_LINGER,(char *)&op,sizeof(op));
      		optval=1;
      		setsockopt(id,IPPROTO_TCP,TCP_NODELAY,(char *)&optval,sizeof(optval));
      		optval=CM_TRUE;
      		ioctl(id,FIONBIO,(int)&optval);
			
      		sys_net_accept_send_message(local_ip, local_port, ntohl(pclient_addr.sin_addr.s_addr)/*htonl(pclient_addr.sin_addr.s_addr)*/,id);
    	}
 	}
	sys_net_printf("COMMON server task is exit########## (ip=0x%x, port=%d).", local_ip, local_port);
 	return;
}


static void sys_net_printf(const char *format,...)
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
    
    my_printf("[sys_net_printf]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[sys_net_printf]: %s \n",str);
    #endif
    
    return;
}

int ts_close(u_int sk) {
#ifndef _WIN32
	return  close(sk);
#else
	return closesocket(sk);
#endif
}
//设置socket非阻塞
int setnonblocking(int sockfd) {
#ifndef _WIN32
	int flag = fcntl(sockfd, F_GETFL, 0);
	if (flag < 0) {
		printf("fcntl F_GETFL fail");
		return -1;
	}
	if (fcntl(sockfd, F_SETFL, flag | O_NONBLOCK) < 0) {
		printf("fcntl F_SETFL fail");
		return -1;
	}
#else
	int opt_on = 1;
	ioctlsocket(sockfd, FIONBIO, &opt_on);
#endif
	return 0;
}
