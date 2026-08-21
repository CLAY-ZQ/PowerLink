/****************************************************************
* FileName:	mdl_input_interaction.c
* Description:	645串口
* Editor： tql
* Modify Log:
****************************************************************/

#include "mdl_645_serial.h"
#include "rdb/rdb_dispatch.h"
#include "os_func.h"
#include "rdb/rdb_init.h"

#define P645_PROTO_MAX_NUM 64

static void sys_protocol_task(P645_COM_PORT *dp);
static int init_com_para(P645_COM_PORT *dp, struct SYS_STRSTREAM *strp);
static int init_dev_para(P645_COM_PORT *dp, struct SYS_STRSTREAM *strp);
//static void dbg_out_infor(P645_COM_PORT *dp);
//static void period_check_device_para(P645_COM_PORT *dp);

static void sio_proc_message(P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *pReadBuf, u_int iReadLen);
static void sio_proc_yc(P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *buf, u_char len);
static void sio_proc_ym(P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *buf, u_char len);
static void sio_proc_cap_info(P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *buf, u_char len);
static void proc_dispatch_down_msg(P645_COM_PORT *dp, u_char *buf, int length);
static void proc_dev_message(P645_COM_PORT *dp, u_short dev_addr, struct EXT_ASDU *ext_asdu_p, u_short data_len);
static void proc_asdu21_message(P645_COM_PORT *dp, P645_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len);
static void proc_asdu10_message(P645_COM_PORT *dp, P645_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len);


struct STRING_MODE  aProtocolDesc[] = { {"2007"},{"1997"} };
void *mdl_645_serial_protocol_init (struct SYS_STRSTREAM *strp, int type, u_int  app_id, u_int group_id)
{
	int error_no;
    u_short	dev_addr[64] ;
    u_char	ctrl_type[P645_PROTO_MAX_NUM] ;
    int		ret ;
    P645_COM_PORT *dp;
    
    if (SYS_COM_PROTOCOL != type)
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: protocol type not suit,prog will exit\n") ;
        else mdl_pro_printf("[P645串口]: 规约类型不符,程序即将退出 \n") ;

        sys_strclose(strp) ;
        sys_exitpro();
        return NULL;
    }

    dp = (P645_COM_PORT *) calloc (1,sizeof(P645_COM_PORT)) ;
    if (NULL == dp)
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: main sruct memory distributed failure ,prog will exit\n") ;
        else  mdl_pro_printf("[P645串口]: 主结构内存分配失败,程序即将退出 \n") ;

        sys_exitpro() ;
        return NULL;
    }

	SYS_INIT_PROTOCOL_PARA(dp, type, app_id, group_id);    //赋值给dp

    if (CM_ERROR == init_com_para(dp, strp))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: serial port%dinitilization failure\n", dp->com_no) ;
        else  mdl_pro_printf("[P645串口]: 串口%d初始化失败 \n", dp->com_no) ;

        sys_exitpro () ;
        return NULL;
    }

    if (CM_ERROR == sys_restore_ini_fp(strp))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: restore console pointer failure\n") ;
        else mdl_pro_printf("[P645串口]: 复位组态指针失败 ") ;

        return NULL;
    }
	
	dp->comId = sys_com_init(dp->com_no);
	if (dp->comId < 0)
	{
		Init_printf("%d 串口打开失败 \n", dp->com_no);
		return NULL;
	}

    SYS_GET_DEV_ADDR (dp, dev_addr, P645_DEVICE) ;
    memset (ctrl_type, ASDU10_CTL, dp->dev_num) ;

	int	 i;
	//struct	 SB_HEAD sb_head;
	if (0 == dp->dev_num)	
		return NULL;

	//sb_head.source_app_id = app_id;
	//sb_head.source_task_id = 1;
	//sb_head.destination_app_id = RDB_APP_ID;
	//sb_head.destination_task_id = 1;
	for (i = 0; i < dp->dev_num; i++)
	{
		rdb_proc_registerDevMsg(&dp->sb_head, app_id, dp->task_id, dev_addr[i], ctrl_type[i]);    //???
	}
	
	FBInitCircle(&dp->msg_cc, 8);
	if (SB_register(app_id, group_id, &error_no) < 0)
	{
		if (sys_language_flag)
			Init_printf("protocol module register softbus error, error code = %d \n", error_no);
		else
			Init_printf("规约模块注册软总线失败, 错误编码=%d \n", error_no);
		return NULL;
	}

	ret = SB_recv_register(app_id, dp->task_id, SB_MSGQ_TYPE, &dp->msg_cc, "modubs serial", &error_no);
	if (ret < 0)
	{
		if (sys_language_flag)
			Init_printf("protocol module register recv softbus error, error code = %d \n", error_no);
		else
			Init_printf("规约注册软总线接收模块失败, 错误编码=%d \n", error_no);
		return NULL;
	}
	sys_suspend_for_rdb(&dp->sb_head);

	//create thread
	ret = sys_thread_creat((void *)&sys_protocol_task, dp, 50 * 1024, PTHREAD_PRIORITY);
	if (ret < 0) {
		Init_printf("规约创建任务失败. \n");
		return NULL;
	}

    if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:serial port=%d，initilization success \n", dp->com_no) ;
    else mdl_pro_printf("[P645串口]:串口=%d，初始化成功 \n", dp->com_no) ;
    
    return NULL ;
}

//P645命令包组成
static int P645CodeReqBuf(P645_DEVICE *pDev,u_char *byData, P645_FOR_DATA *pCommd)
{
	int i;
	byData[0] = 0x68;
	for (i = 0; i < 6; i++)
	{
		byData[i + 1] = pDev->acAddr[i];
	}
	byData[7] = 0x68;
	if (pDev->iProtocol == 1) //1997
	{
		byData[8] = 0x01;
		byData[9] = 0x02;
		byData[10] = 0x33 + pCommd->addr;
		byData[11] = 0x33 + pCommd->words;
		byData[12] = sys_calc_char_sum(byData,12);
		byData[13] = 0x16;
		return 14;
	}
	else  //2007
	{
		byData[8] = 0x11;
		byData[9] = 0x04;
		byData[10] = 0x33+ pCommd->addr;
		byData[11] = 0x33+ pCommd->words;
		byData[12] = 0x33+ pCommd->chns;
		byData[13] = 0x33+ pCommd->resv[0];
		byData[14] = sys_calc_char_sum(byData, 14);
		byData[15] = 0x16;

		return 16;
	}	
}

static void sys_protocol_task(P645_COM_PORT *dp)
{
	int	len,iSendLen;
	u_char	buf[RDB_NET_MAX_MSG_LEN];
	u_char  aSendbuf[32];
	u_int	tag;

	P645_DEVICE *pCurDev = dp->dev_head;
	printf("645_protocol_task \n");
	while (sys_device_protocol_running == SYS_ACTIVE)
	{
		if(pCurDev==0)
			pCurDev = dp->dev_head;
		else
			pCurDev = pCurDev->next;
		if (pCurDev)
		{
			P645_FOR_DATA *pCommd = pCurDev->pCmd_for_data;
			for (; pCommd; pCommd= pCommd->pNext)
			{
				//优先处理消息
				len = FBReadElement(&dp->msg_cc, (char*)buf, RDB_NET_MAX_MSG_LEN);
				for (; len > 0; len = FBReadElement(&dp->msg_cc, (char*)buf, RDB_NET_MAX_MSG_LEN))
				{
					tag = sys_char_to_uint(buf);
					if (tag == SYS_SOFT_BUS_ID)
					{
						proc_dispatch_down_msg(dp, buf, len);
					}
				}
				//if (pCurDev->iProtocol == 1)//tqldbg
				//	com_init_p[dp->com_no].data = 1200;
				//else
				//	com_init_p[dp->com_no].data = 2400;
				//dp->comId = sys_com_init(dp->com_no);

				iSendLen = P645CodeReqBuf(pCurDev,aSendbuf,pCommd);
				//发送循环命令
				iSendLen=sys_put_sio_msg(dp->com_no, aSendbuf, iSendLen);
				//printf("COM%d Tx[%d]:", dp->com_no, iSendLen);
				//show_hexmsg("send:", aSendbuf, iSendLen);
				board_send_com_watch_data(aSendbuf, iSendLen, 1, dp->com_no, pCurDev->dev_addr, pCurDev->dev_addr);  //调试信息打印
				if (iSendLen > 0)
				{
					dp->cdev_p = pCurDev;
					usleep(500000);
#if(0)
					char aaabuf[] = { 0x68 ,0x06 ,0x0 ,0x0 ,0x48 ,0x73 ,0x47 ,0x68 ,0x91
						,0x07 ,0x33 ,0x34 ,0x35 ,0x35 ,0xa3 ,0x38 ,0xb3 ,0xcf ,0x16 };
					//char aaabuf[] = { 0x68 ,0x06 ,0x00 ,0x00 ,0x48 ,0x73 ,0x47 ,0x68 ,0x81
					//	,0x04 ,0x54, 0xE9, 0xCC, 0x37, 0x98 ,0x16 };
					len = 19;
					memcpy(buf, aaabuf, len);
#else
					len = serialread(dp->comId, (char*)buf, sizeof(buf), 2000);    /*串口接收数据*/
#endif
					//show_hexmsg("recv:", buf, len);
					board_send_com_watch_data(buf, len, 1, dp->com_no, pCurDev->dev_addr, pCurDev->dev_addr);  //调试信息打印 
					if (len > 0)
					{
						int ii = 0; //2017  4个0xff 唤醒字符
						while (buf[ii] == 0xfe && ii<len)
							ii++;
						if(ii<len)
							sio_proc_message(dp, pCommd,buf+ii,len-ii);
					}
				}
				rdb_proc_set_dev_net_sta(&dp->sb_head, pCurDev->dev_addr, NET_A_USED, 2);

				//close(dp->comId);//tqldbg
				usleep(pCurDev->sio_send_for_data_set);
			}
			usleep(500000);
		}
		else
	    	usleep(400000);			
	}
}
//初始化窗口参数
static int init_com_para(P645_COM_PORT *dp, struct SYS_STRSTREAM *strp)
{
    int		dev_ix, dev_addr ;
    char	*p_com_ini, *p, key[64], str[64]  ;
    p_com_ini = (char *)malloc(MAX_INI_TXT_LEN) ;
    
    if (NULL == p_com_ini)
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:console memory distribute failure") ;
        else mdl_pro_printf("[P645串口]: 组态内存分配失败 ") ;

        return CM_ERROR ;
    }
    
    if (CM_ERROR == sys_get_com_cfg(strp, p_com_ini, MAX_INI_TXT_LEN))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:console acquired failure") ;
        else mdl_pro_printf("[P645串口]: 组态获取失败 ") ;

        free(p_com_ini) ;
        sys_restore_ini_fp(strp) ;
        return CM_ERROR ;
    }
    
    if (sys_language_flag)	sprintf (key, "Address") ;
    else			sprintf (key, "地址") ;
    dp->com_no		=	sys_read_ini_int_var (key, p_com_ini, 0) ;
    dp->com_state	=	RDB_RET_DISCONN ;
    
    if (sys_language_flag)	sprintf (key, "Com Recv Timeout(Second)(WORD)") ;
    else			sprintf (key, "串口接收超时(秒)(WORD)") ;
    dp->sio_recv_time_out_count		=	0 ;
    dp->sio_recv_time_out_set		=	sys_read_ini_int_var (key, p_com_ini, 4) ;
    dp->sio_recv_time_out_set		*= 	1000;
    dp->sio_recv_time_out_set		/=	100 ;
    
    if (sys_language_flag)	sprintf (key, "Timer Send Comm State(Second)(WORD)") ;
    else			sprintf (key, "定时上送通讯状态(秒)(WORD)") ;
    dp->timer_send_dev_state_count	=	0 ;
    dp->timer_send_dev_state_set	=	sys_read_ini_int_var (key, p_com_ini, 10) ;
    dp->timer_send_dev_state_set 	*= 	1000;
    dp->timer_send_dev_state_set	/=	100 ;
    
    if (sys_language_flag)	sprintf (key, "Disp Inner Infor Timeout(Second)(WORD)") ;
    else			sprintf (key, "显示程序内部信息定时(秒)(WORD)") ;
    dp->dbg_out_infor_count	=	0 ;
    dp->dbg_out_infor_set	=	sys_read_ini_int_var (key, p_com_ini, 5) ;
    dp->dbg_out_infor_set 	*= 	1000;
    dp->dbg_out_infor_set	/=	100 ;
    dp->dbg_out_state		=	sys_can_disp_infor (SYS_COM_PROTOCOL, dp->com_no) ;
    
    if (sys_language_flag)	sprintf (str, "IED Number") ;
    else			sprintf (str, "装置数目") ;
    dp->dev_num			=	sys_read_ini_int_var (str, p_com_ini, 0) ;
    
    if (dp->dev_num > P645_PROTO_MAX_NUM)
    {
        mdl_pro_printf("[P645串口] 装置数目大于%d，强制为此数目", P645_PROTO_MAX_NUM) ;
        dp->dev_num = P645_PROTO_MAX_NUM ;
	}

	if (sys_language_flag)	sprintf(key, "IED Comm DisConn Timeout(Second)(WORD)");
	else			sprintf(key, "装置通讯中断超时(秒)(WORD)");
	dp->dev_comm_stop_set = sys_read_ini_int_var(key, p_com_ini, 100);
	dp->dev_comm_stop_set *= 1000;
	dp->dev_comm_stop_set /= 100;
	dp->dev_comm_stop_set *= dp->dev_num;/*为何要乘以装置数目*/

	if (sys_language_flag)	sprintf(key, "Display data infor of DOC(u_char)");
	else			sprintf(key, "显示文本定义数据处理信息(u_char)");
	dp->debug_display = sys_read_ini_int_var(key, p_com_ini, 0);

	if (sys_language_flag)	sprintf(key, "Display all Infor u_char with Failed on Verification of Crc or Endup(u_char)");
	else			sprintf(key, "校验码或结束符出错时显示完整报文(u_char)");
	dp->debug_crc_err = sys_read_ini_int_var(key, p_com_ini, 0);

	p = strstr(p_com_ini, str);
	if (NULL == p)	
	{
		free(p_com_ini);
		return CM_ERROR;
	}
	if (sys_language_flag)	sprintf(key, "Address");
	else			sprintf(key, "地址");

	for (dev_ix = 0; dev_ix < dp->dev_num; dev_ix++)
	{
		if (0 == dev_ix)
		{
			dp->dev_head = (P645_DEVICE *)calloc(1,sizeof(P645_DEVICE));
			if (NULL == dp->dev_head)
			{
				mdl_pro_printf("[P645串口] 装置链表表头创建失败");
				free(p_com_ini);
				return CM_ERROR;
			}
			dp->cdev_p = dp->dev_head;
		}
		else
		{
			dp->cdev_p->next = (P645_DEVICE *)calloc(1,sizeof(P645_DEVICE));
			if (NULL == dp->cdev_p->next)
			{
				mdl_pro_printf("[P645串口] 装置链表数据创建失败");
				free(p_com_ini);
				return CM_ERROR;
			}
			dp->cdev_p = dp->cdev_p->next;
		}
		memset(dp->cdev_p, 0, sizeof(P645_DEVICE));
		if (CM_ERROR == sys_read_ini_dev_addr(key, p, &dev_addr, dev_ix))
		{
			if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: read device address failure");
			else		mdl_pro_printf("[P645串口]:  读取装置地址失败  ");
			free(p_com_ini);
			return CM_ERROR;
		}

		dp->cdev_p->dev_addr = dev_addr;
		dp->cdev_p->dev_ix = dev_ix;
		dp->cdev_p->dev_state = RDB_RET_DISCONN;

		if (CM_ERROR == init_dev_para(dp, strp))
		{
			free(p_com_ini);
			return CM_ERROR;
		}
	}

	if (dp->cdev_p != NULL)
		dp->cdev_p->next = dp->dev_head;
	free(p_com_ini);
	return  CM_OK;
}
//读相关信息中的命令
static char *FetchForDataCmd(P645_DEVICE *pDev,char *pSrcData,char *pParamName,u_char iType)
{
	char *pTemp = pSrcData;
	char *pTemp2;
	while (pTemp != 0) //读遥信命令
	{
		int retRead;
		int aReadVal[6];
		pTemp2 = strstr(pTemp, pParamName);
		if (pTemp2 != 0)
		{
			pTemp = strstr(pTemp2, "=");
			if (pTemp != 0)
			{
				retRead = sscanf(pTemp, "=%d,%d,%d,%d,%d,%d", &aReadVal[0], &aReadVal[1], &aReadVal[2],
					&aReadVal[3], &aReadVal[4], &aReadVal[5]);
				if (retRead == 6)
				{
					P645_FOR_DATA *pCommad = (P645_FOR_DATA *)malloc(sizeof(P645_FOR_DATA));
					memset(pCommad, 0, sizeof(P645_FOR_DATA));
					pCommad->type = iType;
					pCommad->fun = aReadVal[0];
					pCommad->words = aReadVal[2];
					pCommad->addr = aReadVal[1];
					pCommad->chns = aReadVal[3];
					pCommad->resv[0] = aReadVal[4];
					pCommad->resv[1] = aReadVal[5];
					pCommad->pNext = 0;
					pDev->cmd_for_data_num++;

					if (pDev->pCmd_for_data) //命令加入队列
					{
						P645_FOR_DATA *pHead = pDev->pCmd_for_data;
						while (pHead->pNext)
							pHead = pHead->pNext;
						pHead->pNext = pCommad;
					}
					else
						pDev->pCmd_for_data = pCommad;
				}
			}
		}
		else
			break;

	}
	return pTemp;
}

//初始化设备参数
static int init_dev_para(P645_COM_PORT *dp, struct SYS_STRSTREAM *strp)
{
	char  aStrAddr[128];
	char key[64];
	int     i;
    char	*p_dev_ini ;
	char    *pTemp;
    P645_DEVICE *dev_p ;
    
    dev_p = dp->cdev_p ;
    
    p_dev_ini = (char *)malloc (MAX_INI_TXT_LEN) ;
    if (NULL == p_dev_ini)
    {
    	if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:Device %d distribute console memory failure", dev_p->dev_addr) ;
    	else  mdl_pro_printf("[P645串口] 装置%d分配装置组态内存失败", dev_p->dev_addr) ;
    	
    	free(p_dev_ini);
    	return CM_ERROR ;
    }
    
    if (CM_ERROR == sys_get_dev_cfg (strp, dev_p->dev_addr, p_dev_ini, MAX_INI_TXT_LEN))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]get device information failure(addr = %d)  \n", dev_p->dev_addr) ;
        else  mdl_pro_printf("[P645串口] 获取装置信息失败(addr = %d)  \n", dev_p->dev_addr) ;

        free(p_dev_ini) ;
        return CM_ERROR ;
    }
	
	dev_p->yc.grp_num=rdb_get_dev_group(dev_p->dev_addr, "遥测",
		dev_p->yc.group_data, 2);
	dev_p->ym.grp_num = rdb_get_dev_group(dev_p->dev_addr, "遥脉",
		dev_p->ym.group_data, 2);
    
    /*------读取定时下发报文数据------*/
    dev_p->sio_for_data_ix = 0xff;	/*++后，从1开始*/
/*    dev_p->sio_for_real_grp_num = 0;*/
    
	pTemp = strstr(p_dev_ini,"[相关信息]");
	pTemp=FetchForDataCmd(dev_p,pTemp,"遥信查询",1);
	pTemp=FetchForDataCmd(dev_p, pTemp, "遥测查询",2);
	pTemp=FetchForDataCmd(dev_p, pTemp, "遥脉查询",3);
   
   
    /****遥信复归模块定义***/
    sys_read_ini_str_var("P645地址(STRING)", p_dev_ini, aStrAddr);
	for (i = 0; i <6;i++){
		char  acTemp[2];
		acTemp[1] = 0;
		acTemp[0] = aStrAddr[i * 2];
		if (acTemp[0] == 0)
			break;
		dev_p->acAddr[5 - i] = atoi(acTemp);

		acTemp[0] = aStrAddr[i * 2+1];
		if (acTemp[0] == 0)
			break;
		dev_p->acAddr[5-i] = (dev_p->acAddr[5-i]<<4) + atoi(acTemp);
	}
    if (sys_language_flag)
    {
        dev_p->dev_yc_highword_ahead = sys_read_ini_int_var ("Intiger high word front(BYTE)", p_dev_ini, 0) ;
        dev_p->dev_yc_highbyte_ahead = sys_read_ini_int_var ("Intiger high byte front(BYTE)", p_dev_ini, 1) ;
        //ix = dev_p->dev_yc_highword_ahead ;
    }
	else
	{
		dev_p->dev_yc_highword_ahead = sys_read_ini_int_var("整型高字在前(BYTE)", p_dev_ini, 0);
		dev_p->dev_yc_highbyte_ahead = sys_read_ini_int_var("整型高字节在前(BYTE)", p_dev_ini, 1);
	}

	if (sys_language_flag)	sprintf((char *)key, "Com Query Circle(Second)(WORD)");
	else			sprintf((char *)key, "串口查询周期(秒)(WORD)");
	dev_p->sio_send_for_data_set = sys_read_ini_int_var(key, p_dev_ini, 2);
	dev_p->sio_send_for_data_set *= 1000000;

	sprintf((char *)key, "协议类型(ENUM)");
	dev_p->iProtocol = sys_read_ini_enum_var(key, p_dev_ini, aProtocolDesc,2);

    free (p_dev_ini) ;
    return CM_OK ;
}

//接收信息处理
static void sio_proc_message (P645_COM_PORT *dp, P645_FOR_DATA *pCommd,
	u_char *pReadBuf,u_int iReadLen)
{
	//struct SYS_TIME *time=0;
	//u_char *sta=0;
	u_char iCrc;
   
	//校验长度
	if (iReadLen < 10){
		return;
	}
	//校验设备号 ，功能码
	if (memcmp((char *)&pReadBuf[1], (char *)dp->cdev_p->acAddr,6) !=0)
	{
		return;
	}
	//校验码
	iCrc= sys_calc_char_sum(pReadBuf, iReadLen-2);
	if (iCrc != pReadBuf[iReadLen-2] )
	{
		return;
	}
	sio_proc_cap_info(dp, pCommd, pReadBuf, iReadLen);
	// switch (pCommd->type)
	// {
	// case 2:
	// 	sio_proc_yc(dp, pCommd, pReadBuf, iReadLen);
	// 	break;
	// case 3:
	// 	sio_proc_ym(dp, pCommd, pReadBuf, iReadLen);
	// 	break;
	// default:
	// 	break;
	// }
   
}

static void sio_proc_cap_info (P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *buf, u_char len)
{
	u_char	i,index,u8TempData[4];

	index=24;
	//A相电容器额定容量
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[A].f32Rated = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;
	//B相电容器额定容量
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[B].f32Rated = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;
	//C相电容器额定容量
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[C].f32Rated = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;
	//自身类型
	dp->cdev_p->cap_info.u8Type = BCD2DEC(buf[index] - 0x33);
	index++;
	//告警编码
	for(i=0;i<4;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.u32Alarm_Code = u8TempData[0]*1000000+u8TempData[1]*10000+u8TempData[2]*100+u8TempData[3];
	//A相电容器投切状态
	dp->cdev_p->cap_info.stCap[A].u8Status = BCD2DEC(buf[index] - 0x33);
	index++;
	//B相电容器投切状态
	dp->cdev_p->cap_info.stCap[B].u8Status = BCD2DEC(buf[index] - 0x33);
	index++;
	//C相电容器投切状态
	dp->cdev_p->cap_info.stCap[C].u8Status = BCD2DEC(buf[index] - 0x33);
	index++;
	//A相电容器投切次数
	for(i=0;i<4;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[A].u32SwitchCnt = u8TempData[0]*1000000+u8TempData[1]*10000+u8TempData[2]*100+u8TempData[3];
	//A相电容器投切次数
	for(i=0;i<4;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[A].u32SwitchCnt = u8TempData[0]*1000000+u8TempData[1]*10000+u8TempData[2]*100+u8TempData[3];
	//B相电容器投切次数
	for(i=0;i<4;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[B].u32SwitchCnt = u8TempData[0]*1000000+u8TempData[1]*10000+u8TempData[2]*100+u8TempData[3];
	//C相电容器投切次数
	for(i=0;i<4;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[C].u32SwitchCnt = u8TempData[0]*1000000+u8TempData[1]*10000+u8TempData[2]*100+u8TempData[3];
	//A相电容器电流
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[A].f32Current = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;
	//B相电容器电流
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[B].f32Current = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;
	//C相电容器电流
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.stCap[C].f32Current = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;
	//电容器内部温度
	for(i=0;i<2;i++)
	{
		u8TempData[i] = BCD2DEC(buf[index] - 0x33);
		index++;
	}
	dp->cdev_p->cap_info.f32Temperature = (float)(u8TempData[0]*100+u8TempData[1])*0.1f;

}


//处理遥脉
static void sio_proc_yc (P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *buf, u_char len)
{
	u_char	i, iStart;
	u_char  num;
    struct	PROTOCOL_YC_DATA data[2] ;
    struct	YM645	*yc_p =&dp->cdev_p->yc;
	int   iDataVal = 0;
	u_char  iTmp;
	int iValLen = 0;
	int iSigned = 1;
	
	num = 0;
	iStart = pCommd->resv[1]; //从1开始
	if (num >= yc_p->grp_num)
		return;  //组不存在
	if ((iStart) > yc_p->group_data[num]->element_num)
		return; //元素不存在

	data[0].group = yc_p->group_data[num]->group_no;
	data[0].entry = iStart;

	if (dp->cdev_p->iProtocol==1)//1997
	{
		iValLen = buf[9] - 2;
		i = len-3;
	}
	else //2007  2017
	{
		iValLen = buf[9] - 4;
		i = len-3;
	}
	if (buf[i] & 0x80) {
		iSigned = -1;//符号
		iTmp = buf[i] - 0xb3;
	}
	else
		iTmp = buf[i] - 0x33;
	iDataVal = (iTmp >> 4) * 10 + (iTmp & 0x0F);
	i--; iValLen--;
	
	for (; iValLen > 0; iValLen--)
	{
		iTmp = buf[i] - 0x33;
		iDataVal = (iTmp >> 4) * 10 + (iTmp & 0x0F) + iDataVal * 100;
		i--;
	}
	data[0].data.f_value = iDataVal*iSigned;
	data[0].quality = VALID_TYPE;
//	printf("dian du item_num=%d, data =%d  \n", iStart, iDataVal);
	sys_send_yc(&dp->sb_head, dp->cdev_p->dev_addr, 1,
		PE_FLOAT_TYPE, S_PERIOD_SEND_CODE, CONTINUE_TYPE,
		data, SYS_COM_PROTOCOL, dp->com_no);
}
//处理遥脉
static void sio_proc_ym(P645_COM_PORT *dp, P645_FOR_DATA *pCommd, u_char *buf, u_char len)
{
	u_char	i, iStart;
	u_char  num;
	struct	PROTOCOL_YM_DATA data[2];
	struct	YM645	*ym_p = &dp->cdev_p->ym;
	u_int   iDataVal = 0;
	u_char  iTmp;
	int iValLen = 0;

	num = 0;
	iStart = pCommd->resv[1]; //从1开始
	if (num >= ym_p->grp_num)
		return;  //组不存在
	if ((iStart) > ym_p->group_data[num]->element_num)
		return; //元素不存在

	data[0].group = ym_p->group_data[num]->group_no;
	data[0].entry = iStart;

	if (dp->cdev_p->iProtocol == 1) //1997
	{
		iValLen = buf[9] - 2;
		i = len - 3;
	}
	else
	{
		iValLen = buf[9] - 4;
		i = len - 3;
	}
	for (; iValLen > 0; iValLen--)
	{
		iTmp = buf[i] - 0x33;
		iDataVal = (iTmp >> 4) * 10 + (iTmp & 0x0F) + iDataVal * 100;
		i--;
	}
	data[0].data = iDataVal;
	data[0].quality = VALID_TYPE;
	//	printf("dian du item_num=%d, data =%d  \n", iStart, iDataVal);
	sys_send_ym(&dp->sb_head, dp->cdev_p->dev_addr,
		1, S_PERIOD_SEND_CODE, CONTINUE_TYPE,
		data, SYS_COM_PROTOCOL, dp->com_no);
}

static void proc_dispatch_down_msg(P645_COM_PORT *dp, u_char *buf, int length)
{
    struct	SOFT_BUS_HEAD *sb_head ;
    sb_head = (struct SOFT_BUS_HEAD *)buf ;

	if (RDB_APP_ID == sb_head->source_app_id)			/* 实时数据库信息 */
	{
		u_short data_len, dev_addr;
		struct EXT_HEAD *ext_head_p;
		struct	RDB_RESP_DATA *rdb_resp_data_p;
		sys_disp_str(SYS_COM_PROTOCOL, dp->com_no, "--收到实时数据库信息--");

		rdb_resp_data_p = (struct RDB_RESP_DATA *)&buf[sizeof(struct SOFT_BUS_HEAD)];
		switch (NTOHL(rdb_resp_data_p->interface_id))
		{
		case RDB_PROC_DISPATCH_TOP:
		case RDB_PROC_REGISTER_DEVMSG:
			data_len = NTOHS(rdb_resp_data_p->resp.dev_msg.len);
			ext_head_p = (struct EXT_HEAD *)rdb_resp_data_p->resp.dev_msg.buf;
			dev_addr = (ext_head_p->destination_dev_addr[0] << 8) | (ext_head_p->destination_dev_addr[1]);
			//sys_disp_buf(watch_type, watch_no, rdb_resp_data_p->resp.dev_msg.buf, data_len, "*接收到软总线报文", CM_NO);
			proc_dev_message(dp, dev_addr, (struct EXT_ASDU *)ext_head_p, data_len);
			break;
		default:
			show_hexmsg("P645 serial unknow msg", buf, length);
			break;
		}
	}
}

static void proc_dev_message (P645_COM_PORT *dp, u_short dev_addr, struct EXT_ASDU *ext_asdu_p, u_short data_len)
{
    P645_DEVICE *dev_p ;
    
    SYS_SEARCH_DEV (dp, dev_addr, dev_p, P645_DEVICE) ;
    if (NULL == dev_p)
    {
        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_addr, " **装置地址未能找到**", CM_NO) ;
        return ;
    }
    
    sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, ext_asdu_p->asdu_type, " ******接收到软报文asdu", CM_NO) ;

    switch (ext_asdu_p->asdu_type)
    {
    case 21:
        proc_asdu21_message (dp, dev_p, ext_asdu_p, data_len) ;
        break ;
    case 10:
        proc_asdu10_message (dp, dev_p, ext_asdu_p, data_len) ;
        break ;
    default:
        break ;
    }
}

static void proc_asdu10_message(P645_COM_PORT *dp, P645_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len)
{
	struct EXT_ASDU10	*ext_asdu10_p;
	u_char group, send_buf[128];

	memcpy(send_buf, ext_asdu_p, data_len);
	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_p->dev_addr, CM_NO);

	ext_asdu10_p = (struct EXT_ASDU10 *)send_buf;
	group = ext_asdu10_p->GIN[0];
	//entry = ext_asdu10_p->GIN[1];

	if (group == 0)
	{
		sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：接收到软总线无效报文, 舍弃，GIN0为", CM_NO);
		return;
	}

	ext_asdu10_p->cot = 41;
	sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：通用分类服务命令报文FUN-INF未定义功能", CM_NO);
	
	//tql_debug
	rdb_proc_dispatch_bottom(&dp->sb_head, data_len, send_buf);

	return;
}

static void proc_asdu21_message(P645_COM_PORT *dp, P645_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len)
{
    struct EXT_ASDU21	*ext_asdu21_p ;
    
    ext_asdu21_p = (struct EXT_ASDU21 *)ext_asdu_p ;

    if (0xfe == ext_asdu21_p->fun && 0xf0 == ext_asdu21_p->inf)
    {
        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_addr, " -->软总线召唤组标题", CM_NO) ;
        sys_send_group_desc(&dp->sb_head, &ext_asdu21_p->head,
            dev_p->dev_addr, 0, ext_asdu21_p->RII,S_READ_CMD_VALID_CODE,
            NULL,SYS_COM_PROTOCOL,dp->com_no) ;
    }
}


