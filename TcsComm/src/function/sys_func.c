#ifndef _WIN32
#include "sys/socket.h"
#else
#include <time.h>
#endif

//#include "../../include/sys_extern.h"
#include "sys_stream.h"
#include "sys_func.h"
#include "sys_dir.h"
#include "os_func.h"
#include "log.h"

extern 	int 	board_send_net_watch_data(u_char *send_buf,int length,int type,int direction,int con_no,u_int destiantion_ip,u_int source_ip,u_short dev_addr);

const unsigned char CRCHi[] = {
0x0,0xc0,0xc1,0x1,0xc3,0x3,0x2,0xc2,0xc6,0x6,0x7,0xc7,0x5,0xc5,0xc4,0x4,
0xcc,0xc,0xd,0xcd,0xf,0xcf,0xce,0xe,0xa,0xca,0xcb,0xb,0xc9,0x9,0x8,0xc8,
0xd8,0x18,0x19,0xd9,0x1b,0xdb,0xda,0x1a,0x1e,0xde,0xdf,0x1f,0xdd,0x1d,0x1c,0xdc,
0x14,0xd4,0xd5,0x15,0xd7,0x17,0x16,0xd6,0xd2,0x12,0x13,0xd3,0x11,0xd1,0xd0,0x10,
0xf0,0x30,0x31,0xf1,0x33,0xf3,0xf2,0x32,0x36,0xf6,0xf7,0x37,0xf5,0x35,0x34,0xf4,
0x3c,0xfc,0xfd,0x3d,0xff,0x3f,0x3e,0xfe,0xfa,0x3a,0x3b,0xfb,0x39,0xf9,0xf8,0x38,
0x28,0xe8,0xe9,0x29,0xeb,0x2b,0x2a,0xea,0xee,0x2e,0x2f,0xef,0x2d,0xed,0xec,0x2c,
0xe4,0x24,0x25,0xe5,0x27,0xe7,0xe6,0x26,0x22,0xe2,0xe3,0x23,0xe1,0x21,0x20,0xe0,
0xa0,0x60,0x61,0xa1,0x63,0xa3,0xa2,0x62,0x66,0xa6,0xa7,0x67,0xa5,0x65,0x64,0xa4,
0x6c,0xac,0xad,0x6d,0xaf,0x6f,0x6e,0xae,0xaa,0x6a,0x6b,0xab,0x69,0xa9,0xa8,0x68,
0x78,0xb8,0xb9,0x79,0xbb,0x7b,0x7a,0xba,0xbe,0x7e,0x7f,0xbf,0x7d,0xbd,0xbc,0x7c,
0xb4,0x74,0x75,0xb5,0x77,0xb7,0xb6,0x76,0x72,0xb2,0xb3,0x73,0xb1,0x71,0x70,0xb0,
0x50,0x90,0x91,0x51,0x93,0x53,0x52,0x92,0x96,0x56,0x57,0x97,0x55,0x95,0x94,0x54,
0x9c,0x5c,0x5d,0x9d,0x5f,0x9f,0x9e,0x5e,0x5a,0x9a,0x9b,0x5b,0x99,0x59,0x58,0x98,
0x88,0x48,0x49,0x89,0x4b,0x8b,0x8a,0x4a,0x4e,0x8e,0x8f,0x4f,0x8d,0x4d,0x4c,0x8c,
0x44,0x84,0x85,0x45,0x87,0x47,0x46,0x86,0x82,0x42,0x43,0x83,0x41,0x81,0x80,0x40, };

const unsigned char CRCLo[] = {
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40,0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,
0x0,0xc1,0x81,0x40,0x1,0xc0,0x80,0x41,0x1,0xc0,0x80,0x41,0x0,0xc1,0x81,0x40, };

unsigned short CRC16(unsigned char c, unsigned short crc_check)
{
	unsigned short index, crc_high;
	unsigned char crc_low;

	index = LSB(crc_check) ^ c;
	crc_low = MSB(crc_check) ^ CRCLo[index];
	crc_high = CRCHi[index];
	crc_check = (crc_high << 8) | crc_low;

	return crc_check;
}

/*退出主程序*/
extern int sys_exitpro()
{
    exit (-1);
}

extern	int	sys_reset()
{
	char	cmd[32];
	
	sprintf(cmd, "reboot");

	system ("sync");
	sleep (2);
	system(cmd);
	
	return (0);
}	

extern int sys_record_boot_inf(u_char type,struct SYS_TIME * t,char *decs)			/* type(0：启动  1：远程重启 2：软启动 3:自动重启)  decs的长度不超过39个英文字符*/
{
	
	return(0);
}

extern   int sys_del(char *file_name)
{   
	char	filename[100];//*strptr,name[100],dirName[100],; 
	char	name[128]; 
	 	    	    	
	if(strlen(filename)>=100) 	return 	-1;    	
//	strcpy(name,file_name);
//	strptr=strrchr(name,'/');
//	if(strptr!=NULL) {
//		*strptr='\0';
//		strcpy(dirName,name);
//		strcpy(filename,(char *)(strptr+1));
//	}
//	else	{
//		dirName[0]='\0';
//		strcpy(filename,name);		
//	}
	
	sprintf(name, "rm %s", file_name);
	system(name);
	
	return (0);
}

/*获取系统参数*/
static  int  sys_get_system_inf()
{
	return 0;
}

/*
 * 函数: sys_init_variable()
 * 功能: 系统启动时初始化全局运行参数
 *       1. 读取板卡地址/主备状态/远方就地/对机状态
 *       2. 初始化各配置文件路径
 *       3. 解析组态文件 config.ini, 获取管理机地址
 *       4. 根据主备状态计算本机APPID主段/备段
 *       5. 按运行预置方案设置各模块运行标志
 * 返回: 0 成功
 */
extern int sys_init_variable()
{
    struct  SYS_STRSTREAM *strp;
    int	    temp[10];
    char  	des[64];
    
	/* 读取硬件状态: 板卡地址/主备状态/远方就地/对机状态 */
    sys_board_addr=sys_get_board_addr();	
    sys_master_slave=sys_get_master_slave_state();  
    sys_yk_rmotelocal_state=sys_get_local_remote_sta();
    sys_ccub_hardware_state=sys_get_hwtx_sta();
	/* 管理机地址默认0; 控制台打印就绪标志清0 */
    sys_9798_addr=0;
    sys_print_console_ready=0;
	
	/* 初始化各配置文件路径(组态文件/网络IP/出厂地址及备份) */
	sprintf(sys_ccu_ini_path, SYS_CCU_INI_PATH);
	sprintf(sys_pctcp_ini, SYS_PCTCP_INI_PATH);
	sprintf(sys_pctcp_ini_bak, SYS_PCTCP_INI_BAK);
	sprintf(sys_factoryaddr_ini, SYS_ADDR_INI_PATH);
	sprintf(sys_factoryaddr_ini_bak, SYS_ADDR_INI_BAK);
	
	/* 以读写方式打开组态文件 config.ini */
  	strp=sys_openstream(sys_ccu_ini_path,"r+");
  	if(strp==NULL) {
		/* 打开失败, 记录错误日志 */
        log_error("Failed to open config file.");
	}
	/* 打开成功, 按固定格式解析组态文件 */
  	else {
		/* 跳到有效行(跳过空行/注释行/空白) */
        sys_strseeknext(strp);
		/* 定位组态文件起始标记[组态文件开始] */
		sys_strfind(strp,&(strp->buf[strp->pos]),"[组态文件开始]");
		sys_strseeknext(strp);
		/* 解析组态文件格式版本号(当前未使用) */
		sscanf(&(strp->buf[strp->pos]),"格式=%d",&temp[0]); 
		sys_strseeknext(strp);
		/* 定位[工程标识]段 */
		sys_strfind(strp,&(strp->buf[strp->pos]),"[工程标识]");
		/* 校验下一字符为 '{' */
		sys_checkLBrkt(strp);
		sys_strseeknext(strp);
		/* 解析工程名称(当前未使用) */
		sscanf(&(strp->buf[strp->pos]),"工程名称=%s",&des[0]);
		sys_strseeknext(strp);
		/* 解析管理机地址, 供后续APPID计算使用 */
		sscanf(&(strp->buf[strp->pos]),"管理机地址=%d",&temp[0]);
		sys_9798_addr=temp[0];
		/* 关闭组态文件流, 释放内存 */
		sys_strclose(strp);
    }
    
	/* 根据主备状态计算APPID主段/备段: bit15 区分主/备 */
	if(sys_master_slave==SYS_SLAVE) {
		sys_appid_segment=LSB(sys_factory_addr)*0x1000000+sys_9798_addr*0x10000+(1<<15);
		sys_appid_segment_b=LSB(sys_factory_addr)*0x1000000+sys_9798_addr*0x10000;    		
	}
	else {
		sys_appid_segment=LSB(sys_factory_addr)*0x1000000+sys_9798_addr*0x10000;    	
		sys_appid_segment_b=LSB(sys_factory_addr)*0x1000000+sys_9798_addr*0x10000+(1<<15);	
	}    	
    	
	/* 获取系统信息(当前为空实现) */
    sys_get_system_inf();
    
	/* 按 dccu 预置方案设置各模块运行标志 */
    sys_run_precept=0;
    switch(sys_dccu_precept)
    {
        case 0: //单机运行
	/* 单机模式: 各模块均处于激活运行状态 */
            sys_single=SYS_SINGLE;
            sys_ccu_running=SYS_ACTIVE;
            sys_console_protocol_running=SYS_ACTIVE;
            sys_device_protocol_running=SYS_ACTIVE;
            sys_devprot_wave_running=SYS_ACTIVE;
            break;
	/* 其他预置方案暂按单机模式处理 */
        default:
            sys_run_precept=0;
            sys_single=SYS_SINGLE;
            sys_ccu_running=SYS_ACTIVE;
            sys_console_protocol_running=SYS_ACTIVE;
            sys_device_protocol_running=SYS_ACTIVE;
            sys_devprot_wave_running=SYS_ACTIVE;
            break;
    }
    
    return(0);
}

/*得到板卡地址*/
extern	int	sys_get_board_addr()
{
	return  (1);
}

/*获得主备状态: 0,SYS_MASTER; 1,SYS_SLAVE*/
extern	int	sys_get_master_slave_state()
{
	return (SYS_MASTER);
}

/*获得远方就地状态: 0,分; 1,合*/
extern	u_char	sys_get_local_remote_sta()
{
    return (ON);
}
/*获得对机状态: 0对机正常, 1对机闭锁*/
extern	int	sys_get_hwtx_sta()
{
    return (1);
}


/*预告总信号置1*/
extern	int	sys_ygz_on()
{
	return (0);
}
/*预告总信号置0*/
extern	int	sys_ygz_off()
{
	return (0);
}
/*事故总信号置1*/
extern	int	sys_sgz_on()
{
	return (0);
}
/*事故总信号置0*/
extern	int	sys_sgz_off()
{
	return (0);
}

/*将SYS_TIME类型转换为time_t类型*/
extern 	time_t 	sys_time_to_timet(struct SYS_TIME *t)
{
#ifndef _WIN32
	struct 	 tm ansi_time;
	ansi_time.tm_sec=t->second;
	ansi_time.tm_min=t->minute;
	ansi_time.tm_hour=t->hour;
	if(t->day<1) ansi_time.tm_mday=1;
	else ansi_time.tm_mday=t->day;
	if(t->month<1)	ansi_time.tm_mon=0;
	else	ansi_time.tm_mon=t->month-1;
	if(t->year<1990) ansi_time.tm_year=1990-1900;
	else ansi_time.tm_year=t->year-1900;
	ansi_time.tm_isdst=1;
	return  mktime(&ansi_time);
#else
	return time(0);
#endif
}



/*将time_t类型转换为SYS_TIME类型*/
extern 	int sys_timet_to_time(time_t *source,struct SYS_TIME *target)
{
#ifndef _WIN32
	struct 	 tm ansi_time;
	time_t	source_time;

	source_time=*source;
	localtime_r(&source_time,&ansi_time);
	target->second=ansi_time.tm_sec;
	target->minute=ansi_time.tm_min;
	target->hour=ansi_time.tm_hour;
	target->day=ansi_time.tm_mday;
	target->month=ansi_time.tm_mon+1;
	target->year=ansi_time.tm_year+1900;
	return ansi_time.tm_isdst;
#else
	return 199;
#endif
}

static 	int timeval_to_sys_time(struct timeval *t_val, struct SYS_TIME *sys_t)
{
#ifndef _WIN32
	time_t utc;
	struct tm *tm_time;

	utc = t_val->tv_sec;
	tm_time = localtime(&utc);
	sys_t->msecond = t_val->tv_usec / 1000;
	sys_t->second = tm_time->tm_sec;
	sys_t->minute = tm_time->tm_min;
	sys_t->hour = tm_time->tm_hour;
	sys_t->day = tm_time->tm_mday;
	sys_t->month = tm_time->tm_mon+1;
	sys_t->year = tm_time->tm_year + 1900;
#endif
	return 0;
}

extern 	int sys_get_time(struct SYS_TIME *sys_t)
{
	struct timeval t_val;
#ifndef _WIN32
	gettimeofday(&t_val, NULL); 
#else
	SYSTEMTIME st;
	GetLocalTime(&st);
	t_val.tv_sec = (long)time(NULL);
	t_val.tv_usec = st.wMilliseconds * 1000;
#endif
	timeval_to_sys_time(&t_val, sys_t);
	return 0;
}

extern 	int sys_set_time(struct SYS_TIME *sys_t)
{
#ifndef _WIN32
	struct 	timeval t_val;
	u_int	second;
	
	second=sys_time_to_timet(sys_t);
	
	t_val.tv_sec=second;
	t_val.tv_usec=sys_t->msecond*1000;

	settimeofday(&t_val, NULL);
#endif
	
	return 0;
}

extern time_t sys_get_soft_timer(void)
{
#ifndef _WIN32
	struct timeval t_val;
	gettimeofday(&t_val, NULL);
	return (t_val.tv_sec);
#else
	return time(0);
#endif
	
	
}
extern 	int sys_get_tval(struct timeval *t_val)
{
#ifndef _WIN32
	gettimeofday(t_val, NULL);
#else
	SYSTEMTIME st;
	GetLocalTime(&st);
	t_val->tv_sec = (long)time(NULL);
	t_val->tv_usec = st.wMilliseconds * 1000;
#endif
	return 0;
}
extern 	int sys_bigger_tval(struct timeval *t_val1, struct timeval *t_val2)
{
	if (t_val1->tv_sec > t_val2->tv_sec)
		return 1;
	else if (t_val1->tv_sec == t_val2->tv_sec)
	{
		if (t_val1->tv_usec > t_val2->tv_usec)
			return 1;
	}
	return 0;
}
extern 	struct timeval sys_add_tvalUs(struct timeval *t_val,int iUs)
{
	struct timeval nval;
	nval.tv_usec=t_val->tv_usec + iUs;
	nval.tv_sec = t_val->tv_sec;
	if (nval.tv_usec >= 1000000)
	{
		nval.tv_usec -= 1000000;
		nval.tv_sec++;
	}
	return nval;
}

extern 	struct timeval sys_add_tvalnUs(struct timeval* t_val, int iUs)
{
	struct timeval nval;
	int t_sec, t_lsec;
	t_sec = iUs / 1000000;
	t_lsec = iUs % 1000000;
	nval.tv_usec = t_val->tv_usec + t_lsec;
	nval.tv_sec = t_val->tv_sec + t_sec;
	if (nval.tv_usec >= 1000000)
	{
		nval.tv_usec -= 1000000;
		nval.tv_sec++;
	}
	return nval;
}

/*4字节char转换为int变量*/
extern int sys_char_to_int(u_char *data)
{
	int iVal = 0;
	char *buf = (char*)data;
	iVal = buf[0];
	iVal = (iVal << 8) + buf[1];
	iVal = (iVal << 8) + buf[2];
	iVal = (iVal << 8) + buf[3];
	return iVal;	
}
/*4字节char转换为u_int变量*/
extern u_int sys_char_to_uint(u_char *data)
{
	u_int iVal = 0;
	iVal = data[0];
	iVal = (iVal << 8) + data[1];
	iVal = (iVal << 8) + data[2];
	iVal = (iVal << 8) + data[3];
	return iVal;	
}
/*4字节char转换为short变量*/
extern short sys_char_to_short(u_char *data)
{
	short iVal = 0;
	char *buf = (char*)data;
	iVal = buf[0];
	iVal = (iVal << 8) + buf[1];
	return iVal;
}
/*4字节char转换为u_short变量*/
extern u_short sys_char_to_ushort(u_char *data)
{
	u_short iVal = 0;
	iVal = data[0];
	iVal = (iVal << 8) + data[1];
	return iVal;
}

/*从一个int DATA队列中计算出最大数值*/
extern int sys_my_max(int *data, int num)
{
    int i,temp;
    
    temp = data[0];
    for(i=0; i<num; i++) 
    {
        if (temp < data[i]) 
        {
            temp=data[i];
        }
    }
    
    return temp;
}

/*得到一个文件的长度*/
extern	 int sys_get_fileLen(char *string)
{
	FILE	 *fp;
	int	 len;

	len=CM_ERROR;
	fp=fopen(string,"r");
	if(fp!=NULL) {
		fseek(fp,0,2);
		len=ftell(fp);
		fclose(fp);
	}	
	else
	{
		log_error("sys_get_fileLen:can't open [%s].", string);
	}
	return len;
}

extern int sys_check_socket(int s,u_int time)
{
	struct timeval wait;
	//struct fd_set read_set,write_set;
	fd_set read_set,write_set;
	
	wait.tv_sec=0;
	wait.tv_usec=time;
	if(s==CM_ERROR) return -1;
	FD_ZERO(&read_set);
	FD_ZERO(&write_set);
	FD_SET(s,&write_set);
	if(select(s+1,(fd_set *)0,&write_set,(fd_set *)0,&wait)==CM_ERROR) return -1;
	if(FD_ISSET(s,&write_set)) return 0;
	return -1;
}

extern	int  sys_tcp_send_data(int  tcp_id,u_char *send_buf,int send_len,int con_no,u_int destiantion_ip,u_int source_ip,u_short dev_addr)
{
	int		num,ptr,i;	
	
	if(sys_check_socket(tcp_id,0)==-1) {
		log_error("sys_check_socket err.");
		return -1;		
	}
	num=send_len;
	ptr=0;
	while(num!=0) {
		i=send(tcp_id,&send_buf[ptr],num,0);
		if( i==CM_ERROR )	 {
			log_error("sys_tcp_send_data err, send_len:%d num:%d.", send_len, num);
			return -1;
		}
		else {
		   	num=num-i;
		   	ptr=ptr+i;
		}
	}
	/*调用组态工具的接口函数，将原始报文发送出去*/
	//tql_dbg 删除，前面刚发送，不知道再调这个函数干什么
	//board_send_net_watch_data(send_buf,send_len,2,1,con_no,destiantion_ip,source_ip,dev_addr);/*TCP_DATA TX_DIR*/
	
	return 	0;
} 


extern void Init_printf(const char *format,...)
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
    
    log_info("[Init]: %s", str);
    
    return;
}
