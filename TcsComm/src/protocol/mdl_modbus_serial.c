/****************************************************************
* FileName:	mdl_input_interaction.c
* Description:	modbus串口头文件(规约号364)
* Editor： tql
* Modify Log:
****************************************************************/

#include "mdl_modbus_serial.h"
#include "rdb/rdb_dispatch.h"
#include "os_func.h"
#include "rdb/rdb_init.h"

static void sys_protocol_task(MODULE_COM_PORT *dp);
static int init_com_para(MODULE_COM_PORT *dp, struct SYS_STRSTREAM *strp);
static int init_dev_para(MODULE_COM_PORT *dp, struct SYS_STRSTREAM *strp);
void dbg_out_infor(MODULE_COM_PORT *dp);
void period_check_device_para(MODULE_COM_PORT *dp);
//void period_check(MODULE_COM_PORT *dp);

int sio_proc_message(MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd, u_char *pReadBuf, u_int iReadLen);
static void sio_proc_yx(MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd, u_char *buf, u_char len);
static void sio_proc_yc(MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd, u_char *buf, u_char len);
static void sio_proc_ym(MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd, u_char *buf, u_char len);
static void sio_proc_soe(MODULE_COM_PORT *dp, u_char *buf, u_char *sta, u_char num, struct SYS_TIME *time);
static void proc_dispatch_down_msg(MODULE_COM_PORT *dp, u_char *buf, int length);
static void proc_dev_message(MODULE_COM_PORT *dp, u_short dev_addr, struct EXT_ASDU *ext_asdu_p, u_short data_len);
static void proc_asdu21_message(MODULE_COM_PORT *dp, struct MODULE_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len);
static void proc_asdu10_message(MODULE_COM_PORT *dp, struct MODULE_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len);

void *mdl_modbus_serial_protocol_init (struct SYS_STRSTREAM *strp, int type, u_int  app_id, u_int group_id)
{
	int error_no;
    u_short	dev_addr[MODBUS_PROTO_MAX_DEV_NUM] ;
    u_char	ctrl_type[MODBUS_PROTO_MAX_DEV_NUM] ;
    int		ret ;
    MODULE_COM_PORT *dp;
    
    if (SYS_COM_PROTOCOL != type)
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: protocol type not suit,prog will exit\n") ;
        else mdl_pro_printf("[modbus串口]: 规约类型不符,程序即将退出 \n") ;

        sys_strclose(strp) ;
        sys_exitpro();
        return NULL;
    }

    dp = (MODULE_COM_PORT *) malloc (sizeof(MODULE_COM_PORT)) ;
    if (NULL == dp)
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: main sruct memory distributed failure ,prog will exit\n") ;
        else  mdl_pro_printf("[modbus串口]: 主结构内存分配失败,程序即将退出 \n") ;

        sys_exitpro() ;
        return NULL;
    }

	SYS_INIT_PROTOCOL_PARA(dp, type, app_id, group_id);    //赋值给dp

    if (CM_ERROR == init_com_para(dp, strp))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: serial port%dinitilization failure\n", dp->com_no) ;
        else  mdl_pro_printf("[modbus串口]: 串口%d初始化失败 \n", dp->com_no) ;

        sys_exitpro () ;
        return NULL;
    }

    if (CM_ERROR == sys_restore_ini_fp(strp))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: restore console pointer failure\n") ;
        else mdl_pro_printf("[modbus串口]: 复位组态指针失败 ") ;

        return NULL;
    }
	
	dp->comId = sys_com_init(dp->com_no);
	if (dp->comId < 0)
	{
		Init_printf("%d 串口打开失败 \n", dp->com_no);
		return NULL;
	}

    SYS_GET_DEV_ADDR (dp, dev_addr, struct MODULE_DEVICE) ;
    memset (ctrl_type, ASDU10_CTL, dp->dev_num) ;

	int	 i;
	struct	 SB_HEAD sb_head;
	if (0 == dp->dev_num)	
		return NULL;

	sb_head.source_app_id = app_id;
	sb_head.source_task_id = 1;
	sb_head.destination_app_id = RDB_APP_ID;
	sb_head.destination_task_id = 1;

	for (i = 0; i < dp->dev_num; i++)
	{
		rdb_proc_registerDevMsg(&sb_head, app_id, dp->task_id, dev_addr[i], ctrl_type[i]);    //???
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
	printf("################app_id=%d, dp->task_id=%d  msg=%p\n", app_id, dp->task_id, &dp->msg_cc);
	ret = SB_recv_register(app_id, dp->task_id, SB_MSGQ_TYPE, &dp->msg_cc, "modubs serial", &error_no);
	if (ret < 0)
	{
		if (sys_language_flag)
			Init_printf("protocol module register recv softbus error, error code = %d \n", error_no);
		else
			Init_printf("规约注册软总线接收模块失败, 错误编码=%d \n", error_no);
		return NULL;
	}
	sys_suspend_for_rdb(&sb_head);

	//create thread
	ret = sys_thread_creat((void *)&sys_protocol_task, dp, 50 * 1024, PTHREAD_PRIORITY);
	if (ret < 0) {
		Init_printf("规约创建任务失败. \n");
		return NULL;
	}

    if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:serial port=%d，initilization success \n", dp->com_no) ;
    else mdl_pro_printf("[modbus串口]:串口=%d，初始化成功 \n", dp->com_no) ;
    
    return NULL ;
}

//MODBUS命令包组成
int CodeReqBuf(u_char *byData, struct MODULE_DEVICE *pCurDev, u_char byFunCode, u_short usStartAdr, u_short usNumber)
{
	u_short usCheck;
	byData[0] = pCurDev->srlAddr;
	byData[1] = byFunCode;
	byData[2] = (usStartAdr >> 8) & 0xff;
	byData[3] = (usStartAdr)& 0xff;
	byData[4] = (usNumber >> 8) & 0xff;
	byData[5] = (usNumber)& 0xff;

	usCheck = sys_calc_chk_of_modbus(byData, 6);
	if (pCurDev->crc_endoan)
	{
		byData[6] = (usCheck)& 0xff;
		byData[7] = (usCheck >> 8) & 0xff;
	}
	else
	{
		byData[7] = (usCheck)& 0xff;
		byData[6] = (usCheck >> 8) & 0xff;
	}
	return 8;
}

//MODBUS命令包组成
//usNumber  寄存器个数
//iBytes  字节个数
int CodeReqBufM(u_char *byData, struct MODULE_DEVICE *pCurDev, u_char byFunCode, u_short usStartAdr, u_short usNumber,u_short iBytes,int iVal)
{
	u_short usCheck;
	byData[0] = pCurDev->srlAddr;
	byData[1] = byFunCode;
	byData[2] = (usStartAdr >> 8) & 0xff;
	byData[3] = (usStartAdr)& 0xff;
	byData[4] = (usNumber >> 8) & 0xff;
	byData[5] = (usNumber)& 0xff;
	byData[6] = iBytes;
	byData[7] = iVal;
	usCheck = sys_calc_chk_of_modbus(byData, 8);
	if (pCurDev->crc_endoan)
	{
		byData[8] = (usCheck)& 0xff;
		byData[9] = (usCheck >> 8) & 0xff;
	}
	else
	{
		byData[9] = (usCheck)& 0xff;
		byData[8] = (usCheck >> 8) & 0xff;
	}
	return 10;
}


static void sys_protocol_task(MODULE_COM_PORT *dp)
{
	int	len,iSendLen;
	u_char	buf[RDB_NET_MAX_MSG_LEN];
	u_char  aSendbuf[32];
	u_int	tag;

	struct MODULE_DEVICE *pCurDev = dp->dev_head;
	while (sys_device_protocol_running == SYS_ACTIVE)
	{
		time_t ldNow = time(NULL);
		if(pCurDev==0)
			pCurDev = dp->dev_head;
		else
			pCurDev = pCurDev->next;

#ifdef _FORLINX_PLF
		if (sys_wdt_fd > 0)
			sys_keepalive_wdt(sys_wdt_fd);
#endif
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
		if (pCurDev && (ldNow-pCurDev->requ_last)>2)
		{
			Modbus_FOR_DATA *pCommd = pCurDev->pCmd_for_data;
			for (; pCommd; pCommd= pCommd->pNext)
			{
				u_int iReaded = 0;
				u_int iReadOut = 0;
				u_int iIntvCount = 0;//两个命令之间的间隔
				dp->cdev_p = pCurDev;
				iSendLen = CodeReqBuf(aSendbuf, pCurDev,pCommd->fun, pCommd->addr, pCommd->words);
				//if (dp->com_no == 5)
				//	show_hexmsg("mdb send:", aSendbuf, iSendLen);
				board_send_com_watch_data(aSendbuf, iSendLen, 1, dp->com_no, pCurDev->dev_addr, pCurDev->dev_addr);  //调试信息打印
				//读出缓存中存在的无用数据***
				serialread(dp->comId, (char*)buf, sizeof(buf), 200);
				//发送循环命令
				iSendLen=sys_put_sio_msg(dp->com_no, aSendbuf, iSendLen);

				while (iSendLen > 0 && iReadOut<3)
				{
#if 0
					u_char aBuf[] = { 0x02, 0x03 ,0x06 ,0x01 ,0xcb ,0x01 ,0xd7 ,0x01 ,0xb2 ,0xa1 ,0xa5 };
					len = sizeof(aBuf);    /*串口接收数据*/
					memcpy(buf, aBuf, len);
					iReadOut = 4;
#else
					usleep(dp->recv_time_out_set);
					len = serialread(dp->comId, (char*)buf+ iReaded, sizeof(buf)- iReaded, dp->timer_send_dev_state_set);    /*串口接收数据*/
#endif
					if (len > 0)
					{
						iReaded += len;
						//if(dp->com_no==5)
						//	show_hexmsg("mdb recv:", buf, iReaded);
						board_send_com_watch_data(buf, iReaded, 1, dp->com_no, pCurDev->dev_addr, pCurDev->dev_addr);  //调试信息打印 
						if (sio_proc_message(dp, pCommd, buf, iReaded) <= 0)
							break;
					}
					iReadOut++;
				}

				for (iIntvCount = 0; iIntvCount < dp->oper_times_set; iIntvCount++)
				{//保证在请求数据的时候，有消息也及时处理
					len = FBReadElement(&dp->msg_cc, (char*)buf, RDB_NET_MAX_MSG_LEN);
					for (; len > 0; len = FBReadElement(&dp->msg_cc, (char*)buf, RDB_NET_MAX_MSG_LEN))
					{
						tag = sys_char_to_uint(buf);
						if (tag == SYS_SOFT_BUS_ID)
						{
							proc_dispatch_down_msg(dp, buf, len);
						}
					}
					usleep(10000);
				}
			}
			rdb_proc_set_dev_net_sta(&dp->sb_head, pCurDev->dev_addr, NET_A_USED, 2);
			pCurDev->requ_last = ldNow;
			usleep(10000);
		}
		else
	    	usleep(20000);		

		rdb_proc_set_com_sta(&dp->sb_head, dp->board_addr, dp->com_no, RDB_RET_NORMAL);
	}
}
//初始化窗口参数
static int init_com_para(MODULE_COM_PORT *dp, struct SYS_STRSTREAM *strp)
{
    int		dev_ix, dev_addr ;
    char	*p_com_ini, *p, key[64], str[64]  ;
    p_com_ini = (char *)malloc(MAX_INI_TXT_LEN) ;
    
    if (NULL == p_com_ini)
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:console memory distribute failure") ;
        else mdl_pro_printf("[modbus串口]: 组态内存分配失败 ") ;

        return CM_ERROR ;
    }
    
    if (CM_ERROR == sys_get_com_cfg(strp, p_com_ini, MAX_INI_TXT_LEN))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:console acquired failure") ;
        else mdl_pro_printf("[modbus串口]: 组态获取失败 ") ;

        free(p_com_ini) ;
        sys_restore_ini_fp(strp) ;
        return CM_ERROR ;
    }
    
    if (sys_language_flag)	sprintf (key, "Address") ;
    else			sprintf (key, "地址") ;
    dp->com_no		=	sys_read_ini_int_var (key, p_com_ini, 0) ;
    dp->com_state	=	RDB_RET_DISCONN ;
    
    if (sys_language_flag)	sprintf (key, "Com Recv Timeout(MS)(WORD)") ;
    else			sprintf (key, "串口接收超时(毫秒)(WORD)") ;
    dp->recv_time_out_set		=	sys_read_ini_int_var (key, p_com_ini, 4) ;
    dp->recv_time_out_set		*= 	1000;
	if (dp->recv_time_out_set < 5000)
		dp->recv_time_out_set = 5000;
    
    if (sys_language_flag)	sprintf (key, "Timer Send Comm State(Second)(WORD)") ;
    else			sprintf (key, "定时上送通讯状态(秒)(WORD)") ;
    dp->timer_send_dev_state_count	=	0 ;
    dp->timer_send_dev_state_set	=	sys_read_ini_int_var (key, p_com_ini, 2) ;
    dp->timer_send_dev_state_set 	*= 	1000;
    dp->timer_send_dev_state_set	/=	MODBUS_TIMER_BASE ;
    
    if (sys_language_flag)	sprintf (key, "Disp Inner Infor Timeout(Second)(WORD)") ;
    else			sprintf (key, "显示程序内部信息定时(秒)(WORD)") ;
    dp->dbg_out_infor_count	=	0 ;
    dp->dbg_out_infor_set	=	sys_read_ini_int_var (key, p_com_ini, 5) ;
    dp->dbg_out_infor_set 	*= 	1000;
    dp->dbg_out_infor_set	/=	MODBUS_TIMER_BASE ;
    dp->dbg_out_state		=	sys_can_disp_infor (SYS_COM_PROTOCOL, dp->com_no) ;
    
    if (sys_language_flag)	sprintf (str, "IED Number") ;
    else			sprintf (str, "装置数目") ;
    dp->dev_num			=	sys_read_ini_int_var (str, p_com_ini, 0) ;
    
    if (dp->dev_num > MODBUS_PROTO_MAX_DEV_NUM)
    {
        mdl_pro_printf("[modbus串口] 装置数目大于%d，强制为此数目", MODBUS_PROTO_MAX_DEV_NUM) ;
        dp->dev_num = MODBUS_PROTO_MAX_DEV_NUM ;
	}

	if (sys_language_flag)	sprintf(key, "IED Comm DisConn Timeout(Second)(WORD)");
	else			sprintf(key, "装置通讯中断超时(秒)(WORD)");
	dp->dev_comm_stop_set = sys_read_ini_int_var(key, p_com_ini, 100);
	dp->dev_comm_stop_set *= 1000;
	dp->dev_comm_stop_set /= MODBUS_TIMER_BASE;
	dp->dev_comm_stop_set *= dp->dev_num;/*为何要乘以装置数目*/

	if (sys_language_flag)	sprintf(key, "Display data infor of DOC(u_char)");
	else			sprintf(key, "显示文本定义数据处理信息(u_char)");
	dp->debug_display = sys_read_ini_int_var(key, p_com_ini, 0);

	if (sys_language_flag)	sprintf(key, "Display all Infor u_char with Failed on Verification of Crc or Endup(u_char)");
	else			sprintf(key, "校验码或结束符出错时显示完整报文(u_char)");
	dp->debug_crc_err = sys_read_ini_int_var(key, p_com_ini, 0);

	sprintf(key, "远方操作命令操时(秒)");
	dp->oper_times_set = sys_read_ini_int_var(key, p_com_ini, 2);
	if (dp->oper_times_set < 2)
		dp->oper_times_set = 2;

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
			dp->dev_head = (struct MODULE_DEVICE *)malloc(sizeof(struct MODULE_DEVICE));
			if (NULL == dp->dev_head)
			{
				mdl_pro_printf("[modbus串口] 装置链表表头创建失败");
				free(p_com_ini);
				return CM_ERROR;
			}
			dp->cdev_p = dp->dev_head;
		}
		else
		{
			dp->cdev_p->next = (struct MODULE_DEVICE *)malloc(sizeof(struct MODULE_DEVICE));
			if (NULL == dp->cdev_p->next)
			{
				mdl_pro_printf("[modbus串口] 装置链表数据创建失败");
				free(p_com_ini);
				return CM_ERROR;
			}
			dp->cdev_p = dp->cdev_p->next;
		}
		memset(dp->cdev_p, 0, sizeof(struct MODULE_DEVICE));
		if (CM_ERROR == sys_read_ini_dev_addr(key, p, &dev_addr, dev_ix))
		{
			if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]: read device address failure");
			else		mdl_pro_printf("[modbus串口]:  读取装置地址失败  ");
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
char *FetchForDataCmd(struct MODULE_DEVICE *pDev,char *pSrcData,char *pParamName,u_char iType)
{
	char *pTemp = pSrcData;
	char *pTemp2;
	while (pTemp != 0) //读遥信命令
	{
		int retRead;
		int aReadVal[8];
		pTemp2 = strstr(pTemp, pParamName);
		if (pTemp2 != 0)
		{
			pTemp = strstr(pTemp2, "=");
			if (pTemp != 0)
			{
				retRead = sscanf(pTemp, "=%d;%d;%d;%d;%d;%d;%d;%d", &aReadVal[0], &aReadVal[1], &aReadVal[2],
					&aReadVal[3], &aReadVal[4], &aReadVal[5], &aReadVal[6], &aReadVal[7]);
				if (retRead == 8)
				{
					Modbus_FOR_DATA *pCommad = (Modbus_FOR_DATA *)malloc(sizeof(Modbus_FOR_DATA));
					memset(pCommad, 0, sizeof(Modbus_FOR_DATA));
					pCommad->type = iType;
					pCommad->fun = aReadVal[0];
					pCommad->words = aReadVal[2];
					pCommad->addr = aReadVal[1];
					pCommad->chns = aReadVal[3];
					pCommad->iStart = aReadVal[4];
					pCommad->iGroupNo = aReadVal[5];
					pCommad->iResv[0] = aReadVal[6];
					pCommad->iResv[1] = aReadVal[7];
					pCommad->pNext = 0;
					pCommad->firstflag = CM_YES;
					pDev->cmd_for_data_num++;

					if (pDev->pCmd_for_data) //命令加入队列
					{
						Modbus_FOR_DATA *pHead = pDev->pCmd_for_data;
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
//遥控 遥调命令
char *FetchYoutCmd(struct MODULE_DEVICE *pDev, char *pSrcData, char *pParamName, u_char iType)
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
				retRead = sscanf(pTemp, "=%d;%d;%d;%x;%x;%d", &aReadVal[0], &aReadVal[1], &aReadVal[2],
					&aReadVal[3], &aReadVal[4], &aReadVal[5]);
				if (retRead == 6)
				{
					Modbus_Yout_DATA *pCommad = (Modbus_Yout_DATA *)malloc(sizeof(Modbus_Yout_DATA));
					memset(pCommad, 0, sizeof(Modbus_Yout_DATA));
					pCommad->type = iType;
					pCommad->fun = aReadVal[0];
					pCommad->iItemNo = aReadVal[2];
					pCommad->iAddr = aReadVal[1];
					pCommad->iOpenVal = aReadVal[3];
					pCommad->iCloseVal = aReadVal[4];
					pCommad->iItemFlag = aReadVal[5];
					pDev->cmd_yout_num++;

					if (pDev->pYout_data) //命令加入队列
					{
						Modbus_Yout_DATA *pHead = pDev->pYout_data;
						while (pHead->pNext)
							pHead = pHead->pNext;
						pHead->pNext = pCommad;
					}
					else
						pDev->pYout_data = pCommad;
				}
			}
		}
		else
			break;

	}
	return pTemp;
}
//初始化设备参数
static int init_dev_para(MODULE_COM_PORT *dp, struct SYS_STRSTREAM *strp)
{
    u_char	ix, grp_num, j, set ;
    char	*p_dev_ini, key[100] ;
	char    *pTemp;
    struct	MODULE_DEVICE *dev_p ;
    
    dev_p = dp->cdev_p ;
    
    p_dev_ini = (char *)malloc (MAX_INI_TXT_LEN) ;
    if (NULL == p_dev_ini)
    {
    	if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]:Device %d distribute console memory failure", dev_p->dev_addr) ;
    	else  mdl_pro_printf("[modbus串口] 装置%d分配装置组态内存失败", dev_p->dev_addr) ;
    	
    	free(p_dev_ini);
    	return CM_ERROR ;
    }
    
    if (CM_ERROR == sys_get_dev_cfg (strp, dev_p->dev_addr, p_dev_ini, MAX_INI_TXT_LEN))
    {
        if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]get device information failure(addr = %d)  \n", dev_p->dev_addr) ;
        else  mdl_pro_printf("[modbus串口] 获取装置信息失败(addr = %d)  \n", dev_p->dev_addr) ;

        free(p_dev_ini) ;
        return CM_ERROR ;
    }
	dev_p->yx.grp_num=rdb_get_dev_group(dev_p->dev_addr, "遥信", dev_p->yx.group_data, MODBUS_MAX_YX_GRP_NUM);
    if(0== dev_p->yx.grp_num)
    {
    	if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]Device %d binary group number reading failure or no binary input item", dev_p->dev_addr) ;
    	else  mdl_pro_printf("[modbus串口] 装置%d遥信组号读取失败, 或无遥信条目", dev_p->dev_addr) ;
    	
    	dev_p->yx.valid = 0 ;
    }
	else
	{
		dev_p->yx.valid = 1;

		for (ix = 0; ix < dev_p->yx.grp_num; ix++)
		{
			dev_p->yx.state[ix] = (u_char *)malloc(dev_p->yx.group_data[ix]->element_num);
			if (NULL == dev_p->yx.state[ix])
			{
				mdl_pro_printf("[modbus串口] 装置%d遥信内存分配失败", dev_p->dev_addr);
				return CM_ERROR;
			}
			memset(dev_p->yx.state[ix], 0, dev_p->yx.group_data[ix]->element_num);
		}
	}
    
    if(CM_ERROR == rdb_proc_get_protocol_infor(dev_p->dev_addr,"动作元件",
            &dev_p->yx_soe.grp_num,dev_p->yx_soe.grp,dev_p->yx_soe.item,
            20,MODBUS_MAX_SOE_GRP_NUM))
    {
    	if (sys_language_flag)	mdl_pro_printf("[input interaction protocol]Device %d operation group number reading failure or no binary input item", dev_p->dev_addr) ;
    	else  mdl_pro_printf("[modbus串口] 装置%d动作元件组号读取失败, 或无遥信动作元件条目", dev_p->dev_addr) ;
    	
    	dev_p->soe_def.valid = 0 ;
    }
    else
    {
    	dev_p->soe_def.valid = 1 ;
    	
    	for (ix = 0; ix < dev_p->yx_soe.grp_num; ix++)
        {
            dev_p->yx_soe.soe_item[ix] = (u_char *) malloc (dev_p->yx_soe.item[ix]) ;
            if (NULL == dev_p->yx_soe.soe_item[ix])
            {
                mdl_pro_printf("[modbus串口] 装置_%d动作元件组内存分配失败", dev_p->dev_addr) ;
                return CM_ERROR ;
            }
            memset (dev_p->yx_soe.soe_item[ix], 0, dev_p->yx_soe.item[ix]) ;
        
            /*dev_p->yx_soe.soe_grp[ix]	=	0xff ;*/
            dev_p->yx_soe.soe_off[ix]	=	NULL ;
        }
    }
	dev_p->yc.grp_num=rdb_get_dev_group(dev_p->dev_addr, "遥测"
		, dev_p->yc.group_data, MODBUS_MAX_YC_GRP_NUM);
	if (dev_p->yc.grp_num > 0)
	{
		for (ix = 0; ix < dev_p->yc.grp_num; ix++)
		{
			dev_p->yc.state[ix] = (float*)malloc(dev_p->yc.group_data[ix]->element_num * sizeof(float));
			if (NULL == dev_p->yc.state[ix])
			{
				mdl_pro_printf("[标准串口modbus装置规约] 装置%d遥测内存分配失败", dev_p->dev_addr);
				free(p_dev_ini);
				return CM_ERROR;
			}
			memset(dev_p->yc.state[ix], 0, dev_p->yc.group_data[ix]->element_num * sizeof(float));
		}
	}

	dev_p->ym.grp_num=rdb_get_dev_group(dev_p->dev_addr, "遥脉",
		dev_p->ym.group_data, MODBUS_MAX_YM_GRP_NUM);
    
	dev_p->yk.grp_num=rdb_get_dev_group(dev_p->dev_addr, "遥控",
		dev_p->yk.group_data, MODBUS_MAX_YK_GRP_NUM);
    
	dev_p->requ_last = 0;

	dev_p->yt.grp_num=rdb_get_dev_group(dev_p->dev_addr, "遥调"
		, dev_p->yt.group_data, MODBUS_MAX_YT_GRP_NUM);
	if (dev_p->yt.grp_num != 0)
	{
		strcpy(key, "遥调报文高字在前");
		dev_p->yt_wh_ahead = sys_read_ini_int_var(key, p_dev_ini, 0);
		strcpy(key, "遥调报文高字节在前");
		dev_p->yt_bh_ahead = sys_read_ini_int_var(key, p_dev_ini, 0);
	}
	//dev_p->yt_bh_ahead = 1; //tql 暂时
	//dev_p->yt_wh_ahead = 0;
    /*------读取定时下发报文数据------*/
    dev_p->sio_for_data_ix = 0xff;	/*++后，从1开始*/
/*    dev_p->sio_for_real_grp_num = 0;*/
    
	pTemp = strstr(p_dev_ini,"[相关信息]");
	pTemp=FetchForDataCmd(dev_p,pTemp,"遥信查询",1);
	pTemp=FetchForDataCmd(dev_p, pTemp, "遥测查询",2);
	pTemp=FetchForDataCmd(dev_p, pTemp, "遥脉查询",3);
	pTemp = FetchYoutCmd(dev_p, pTemp, "遥控请求", 1);
	pTemp = FetchYoutCmd(dev_p, pTemp, "遥调请求", 2);
    /*********YX_SOE********/
    if (dev_p->soe_def.valid)
    {
    	sprintf(key,"soe信号时间格式") ;
        set = sys_read_ini_int_array (key, p_dev_ini, dev_p->soe_def.format, 15, CM_YES, CM_NO) ;
        dev_p->soe_def.fmt_len = set ;
        
        sprintf(key,"soe信号时间格式开始位置") ;
        set = sys_read_ini_int_array (key, p_dev_ini, dev_p->soe_def.location, MAX_PER_GROUP_NUM, CM_YES, CM_NO) ;
        dev_p->soe_def.loc_num = set ;
        
        sprintf(key,"soe时间格式按BCD码处理") ;
        dev_p->soe_def.fmt_BCD = sys_read_ini_int_var (key, p_dev_ini, 0) ;
        
    	for (grp_num=0; grp_num<dev_p->yx_soe.grp_num; grp_num++)
    	{
    	    /*sprintf(key,"soe遥信对应动作元件组序号_%d",grp_num+1) ;*/
    	    /*dev_p->yx_soe.soe_grp = sys_read_ini_int_var (key, p_dev_ini, 0) - 1 ;*/
            
            sprintf(key,"soe遥信该组条目号列举_%d",grp_num+1) ;
            set = sys_read_ini_int_array (key, p_dev_ini, dev_p->yx_soe.soe_item[grp_num], dev_p->yx_soe.item[grp_num], CM_YES, CM_NO) ;
            dev_p->yx_soe.soe_num[grp_num] = set ;
            
            if (set > dev_p->yx_soe.item[grp_num])
            {
                mdl_pro_printf("[modbus串口]: %d组soe遥信配置失败，数目大于TXT文本条目数，请检查文本！", grp_num) ;
    	        return CM_ERROR ;
    	    }
        }
        
        sprintf(key,"soe遥信状态用独立字节表示") ;
        dev_p->soe_def.flag = sys_read_ini_int_var (key, p_dev_ini, 1) ;
    	
        if (dev_p->soe_def.flag == 1)
        {
            sprintf(key,"soe遥信状态字节动作返回定义") ;
            sys_read_ini_int_array (key, p_dev_ini, dev_p->soe_def.state, 2, CM_YES, CM_NO) ;
            
            sprintf(key,"soe遥信状态字节偏移数定义") ;
            dev_p->soe_def.addr = sys_read_ini_int_var (key, p_dev_ini, 1) ;
        }
        else
        {
            for (grp_num=0; grp_num<dev_p->yx_soe.grp_num; grp_num++)
    	    {
    	    	dev_p->yx_soe.soe_off[grp_num] = (u_char *) malloc (dev_p->yx_soe.item[grp_num]) ;
    	    	if (NULL == dev_p->yx_soe.soe_off[grp_num])
                {
                    mdl_pro_printf("[modbus串口] 装置_%d动作元件组返回状态内存分配失败", dev_p->dev_addr) ;
                    return CM_ERROR ;
                }
    	    	
    	    	memset (dev_p->yx_soe.soe_off[grp_num], 0, dev_p->yx_soe.item[grp_num]) ;
    	    	
    	    	sprintf(key,"soe遥信该组状态返回列举_%d",grp_num+1) ;
    	    	set = sys_read_ini_int_array (key, p_dev_ini, dev_p->yx_soe.soe_off[grp_num], dev_p->yx_soe.soe_num[grp_num], CM_YES, CM_NO) ;
    	    	
    	    	if (set != dev_p->yx_soe.soe_num[grp_num])
                {
                    mdl_pro_printf("[modbus串口]: %d组soe遥信配置失败，返回列举数与该组条目不等，请检查文本！", grp_num) ;
    	            return CM_ERROR ;
    	        }
            }
        }
    }
    /*********YX_SOE********/
    
    /****遥信复归模块定义***/
    sprintf(key,"接收复归帧时复归遥信功能投入") ;
    dev_p->reset_yx_on = sys_read_ini_int_var (key, p_dev_ini, 0) ;
    
    if (dev_p->reset_yx_on == 1)
    {
    	sprintf(key,"接收复归帧时复归全部遥信") ;
        dev_p->reset_yx.flag = sys_read_ini_int_var (key, p_dev_ini, 1) ;
        
        if (dev_p->reset_yx.flag != 1)
        {
            sprintf(key,"接收复归帧时复归遥信组序号") ;
            dev_p->reset_yx.num = sys_read_ini_int_array (key, p_dev_ini, dev_p->reset_yx.grp, MODBUS_MAX_YX_GRP_NUM, CM_YES, CM_NO) ;
            
            for (j = 0; j < dev_p->reset_yx.num; j++)
            {
            	if (dev_p->reset_yx.grp[j] > dev_p->yx.grp_num)
            	{
            	    mdl_pro_printf("[modbus串口]: 复归遥信组序号定义超范围，请检查文本！") ;
    	            return CM_ERROR ;
                }
            }
        }
    }
    /****遥信复归模块定义***/

	dev_p->srlAddr= sys_read_ini_int_var("Modbus串口地址(WORD)", p_dev_ini, 1);
    if (sys_language_flag)
    {
		dev_p->crc_endoan= sys_read_ini_int_var("crc low byte front(BYTE)", p_dev_ini, 0);
		dev_p->crc_type = sys_read_ini_int_var("crc type(BYTE)", p_dev_ini, 1);

		dev_p->yx_endian_word = sys_read_ini_int_var("yx high word front(BYTE)", p_dev_ini, 0);
		dev_p->yx_endian_byte = sys_read_ini_int_var("yx high byte front(BYTE)", p_dev_ini, 1);

        dev_p->dev_yc_highword_ahead = sys_read_ini_int_var ("Intiger high word front(BYTE)", p_dev_ini, 0) ;
        dev_p->dev_yc_highbyte_ahead = sys_read_ini_int_var ("Intiger high byte front(BYTE)", p_dev_ini, 1) ;
        ix = dev_p->dev_yc_highword_ahead ;
        dev_p->dev_float_highword_ahead = sys_read_ini_int_var ("Float high word front(BYTE)", p_dev_ini, ix) ;
        ix = dev_p->dev_yc_highbyte_ahead ;
        dev_p->dev_float_highbyte_ahead = sys_read_ini_int_var ("Float high byte front(BYTE)", p_dev_ini, ix) ;
    }
    else
    {
		strcpy(key, "遥控不经选择直接执行(BYTE)");
		dev_p->isFun = sys_read_ini_int_var(key, p_dev_ini, 1);

		dev_p->crc_endoan = sys_read_ini_int_var("校验码低字节在前(BYTE)", p_dev_ini, 0);
		dev_p->crc_type = sys_read_ini_int_var("校验码校验方式(BYTE)", p_dev_ini, 1);

		dev_p->yx_endian_word = sys_read_ini_int_var("遥信高字在前(BYTE)", p_dev_ini, 0);
		dev_p->yx_endian_byte = sys_read_ini_int_var("遥信高字节在前(BYTE)", p_dev_ini, 1);

        dev_p->dev_yc_highword_ahead = sys_read_ini_int_var ("整型高字在前(BYTE)", p_dev_ini, 0) ;
        dev_p->dev_yc_highbyte_ahead = sys_read_ini_int_var ("整型高字节在前(BYTE)", p_dev_ini, 1) ;
        ix = dev_p->dev_yc_highword_ahead ;
        dev_p->dev_float_highword_ahead = sys_read_ini_int_var ("浮点高字在前(BYTE)", p_dev_ini, ix) ;
        ix = dev_p->dev_yc_highbyte_ahead ;
        dev_p->dev_float_highbyte_ahead = sys_read_ini_int_var ("浮点高字节在前(BYTE)", p_dev_ini, ix) ;
    }
    
    dev_p->dev_yx_zero_on = sys_read_ini_int_var ("遥信状态合位用0表示", p_dev_ini, 0) ;
    
   
    if (sys_language_flag)	sprintf ((char *)key, "Metering As Float(ENUM)") ;
    else			sprintf ((char *)key, "遥测采用浮点数(ENUM)") ;
    dev_p->yc.is_float_type	=	sys_read_ini_enum_var (key, p_dev_ini, &true_false_mode[0], MODE_RANGE (true_false_mode)) ;
    
    if (sys_language_flag)	sprintf ((char *)key, "Com Query Circle(Second)(WORD)") ;
    else			sprintf ((char *)key, "串口查询周期(秒)(WORD)") ;
    dev_p->sio_send_for_data_set	=	sys_read_ini_int_var (key, p_dev_ini, 2) ;
    dev_p->sio_send_for_data_set	*=	1000 ;
    dev_p->sio_send_for_data_set	/=	MODBUS_TIMER_BASE ;
    
    if (sys_language_flag)	sprintf ((char *)key, "Setting Time Command Interval(second)(WORD)") ;
    else			sprintf ((char *)key, "对时命令定时(秒)(WORD)") ;
    dev_p->syn_time_set		=	sys_read_ini_int_var (key, p_dev_ini, 200) ;
    dev_p->syn_time_set		*=	1000 ;
    dev_p->syn_time_set		/=	MODBUS_TIMER_BASE ;
    dev_p->syn_time_count	=	0 ;
    
    if (sys_language_flag)	sprintf ((char *)key, "Telecontrol Timeout(second)(WORD)") ;
    else			sprintf ((char *)key, "遥控超时(秒)(WORD)") ;
   
	pTemp = strstr(p_dev_ini, "[可变信息2]");
	pTemp = FetchForDataCmd(dev_p, pTemp, "遥信命令", 1);
	pTemp = FetchForDataCmd(dev_p, pTemp, "遥测命令", 2);
	pTemp = FetchForDataCmd(dev_p, pTemp, "遥脉命令", 3);
	pTemp = FetchYoutCmd(dev_p, pTemp, "遥控命令", 1);
	pTemp = FetchYoutCmd(dev_p, pTemp, "遥调命令", 2);

    free (p_dev_ini) ;
    return CM_OK ;
}

void dbg_out_infor (MODULE_COM_PORT *dp)
{
    u_char	dev_ix = 0, ix , i;
    char	str[32], tmpbuf[512] ;
    struct MODULE_DEVICE *dev_p ;
    float   f_val ;
    
    if (sys_language_flag)
    {
    	sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n\n *input interaction protocol bin set V1.00  ＝＝》") ;
    	sprintf (tmpbuf, "detailed parameter ") ;
    	sprintf (str, "manage device addr=%d, ", sys_9798_addr) ;
    	strcat (tmpbuf, str) ;
    	sprintf (str, "board addr=%d, ", dp->board_addr) ;
    	strcat (tmpbuf, str) ;
    	sprintf (str, "serial port=%d, ", dp->com_no) ;
    	strcat (tmpbuf, str) ;
    	sprintf (str, "device num=%d", dp->dev_num) ;
    	strcat (tmpbuf, str) ;
    	sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
    	sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dp->recv_time_out_set, "serial recv overtime(second)", CM_NO) ;
    	
    }
    else
    {
    	sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n\n *modbus串口程序设置V1.00  ＝＝》") ;
    	sprintf (tmpbuf, "详解参数： ") ;
    	sprintf (str, "管理机地址=%d, ", sys_9798_addr) ;
    	strcat (tmpbuf, str) ;
    	sprintf (str, "板卡地址=%d, ", dp->board_addr) ;
    	strcat (tmpbuf, str) ;
    	sprintf (str, "通信口=%d, ", dp->com_no) ;
    	strcat (tmpbuf, str) ;
    	sprintf (str, "装置数=%d", dp->dev_num);
    	strcat (tmpbuf, str) ;
    	sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
    	sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dp->recv_time_out_set, "串口接收超时(秒)", CM_NO) ;
    	
    	dev_p = dp->dev_head ;
    	while (dev_ix++ < dp->dev_num)
    	{
    	    sprintf (tmpbuf, "\n 装置地址=%d参数如下: ", dev_p->dev_addr) ;
    	    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
    	    sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->sio_send_for_data_set*MODBUS_TIMER_BASE / 1000, "串口查询周期(秒)", CM_NO) ;
    	    sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->syn_time_set*MODBUS_TIMER_BASE / 1000, "对时命令定时(秒)", CM_NO) ;
    	    sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->yc.is_float_type, "遥测采用浮点数", CM_NO) ;
    	  
    	    sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->sio_for_data_ms_flag, "要数据时间单位采用ms", CM_NO) ;
    	    
    	    if (dev_p->yx.valid == 1)
    	    {
    	        sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /**************遥信参数**************/") ;
    	        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_yx_zero_on, "遥信状态合位用0表示", CM_NO) ;
    	        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->yx.grp_num, "遥信组数", CM_NO) ;
    	    
            }
            
            if (dev_p->yc.valid == 1)
            {
                sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /**************遥测参数**************/") ;
                f_val = 100 ;
                sprintf(tmpbuf,"浮点数 f_val=%f, buf[0-4]: _%x_%x_%x_%x", f_val, ((char*)&f_val)[0], ((char*)&f_val)[1], ((char*)&f_val)[2], ((char*)&f_val)[3]) ;
        	    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_yc_highword_ahead, "遥测高字在前", CM_NO) ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_yc_highbyte_ahead, "遥测高字节在前", CM_NO) ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_float_highword_ahead, "浮点遥测数据高字在前", CM_NO) ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_float_highbyte_ahead, "浮点遥测数据高字节在前", CM_NO) ;
               
            	sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
            }
            
            if (dev_p->ym.valid == 1)
            {
                sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /**************遥脉参数**************/") ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->ym.grp_num, "遥脉组数", CM_NO) ;
            }
            
            
            if (dev_p->yk.grp_num != 0)
            {
                sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /**************遥控参数**************/") ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->yk.grp_num, "遥控组数", CM_NO) ;
            }
           
            
            if (dev_p->yt.grp_num != 0)
            {
                sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /**************遥调参数**************/") ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->yt.grp_num, "遥调组数", CM_NO) ;
            }
   
            if (dev_p->soe_def.valid)
            {
                sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /************SOE遥信定义************/") ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->yx_soe.grp_num, "SOE遥信组数", CM_NO) ;
                
                sprintf(tmpbuf, "soe信号时间格式");
                sys_disp_buf (SYS_COM_PROTOCOL, dp->com_no, dev_p->soe_def.format, dev_p->soe_def.fmt_len, tmpbuf, CM_NO) ;
                
                sprintf(tmpbuf, "soe信号时间格式开始位置");
                sys_disp_buf (SYS_COM_PROTOCOL, dp->com_no, dev_p->soe_def.location, dev_p->soe_def.loc_num, tmpbuf, CM_NO) ;
                
                sprintf(tmpbuf, "soe信号时间格式按BCD码处理");
    	        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->soe_def.fmt_BCD, tmpbuf, CM_NO) ;
    	        
    	        sprintf(tmpbuf, "soe状态用独立字节表示");
    	        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->soe_def.flag, tmpbuf, CM_NO) ;
    	        
                for (ix = 0; ix < dev_p->yx_soe.grp_num; ix++)
                {
            	    sprintf(tmpbuf,"/****第%d组SOE遥信****/", ix + 1) ;
    	    	    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
    	    	    
    	    	    sprintf (tmpbuf, "SOE遥信组_%d : 组号=%d, 条目数=%d", ix + 1, dev_p->yx_soe.grp[ix], dev_p->yx_soe.item[ix]) ;
                    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                    
                    if (dev_p->yx_soe.soe_num[ix] != dev_p->yx_soe.item[ix])
                    {
                        sprintf(tmpbuf,"== 第%d组SOE遥信条目数与列举数目不匹配!!! ==", ix + 1) ;
                        sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                    }
                    
                    if (dev_p->soe_def.flag == 1)
                    {
                        sprintf (tmpbuf, " 条目号\t动作\t\t返回") ;
                        sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                        
                        for (i = 0; i < dev_p->yx_soe.soe_num[ix]; i++)
                        {
                    	    sprintf (tmpbuf, " %d\t\t%d\t\t%d",dev_p->yx_soe.soe_item[ix][i],dev_p->soe_def.state[0],dev_p->soe_def.state[1]) ;
                    	    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                        }
                    }
                    else
                    {
                        sprintf (tmpbuf, " 动作条目号\t返回条目号") ;
                        sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                        
                        for (i = 0; i < dev_p->yx_soe.soe_num[ix]; i++)
                        {
                    	    sprintf (tmpbuf, " %d\t\t%d",dev_p->yx_soe.soe_item[ix][i],dev_p->yx_soe.soe_off[ix][i]) ;
                    	    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, tmpbuf) ;
                        }
                    }
                }
            }
            
            if (dev_p->reset_yx_on == 1)
            {
                sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n /**********遥信复归模块定义**********/") ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->reset_yx_on, "接收复归帧时复归遥信功能投入", CM_NO) ;
                sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->reset_yx.flag, "接收复归帧时复归全部遥信", CM_NO) ;
                
                if (dev_p->reset_yx.flag != 1)
                {
                    sprintf(tmpbuf, "接收复归帧时复归遥信组序号");
                    sys_disp_buf (SYS_COM_PROTOCOL, dp->com_no, dev_p->reset_yx.grp, dev_p->reset_yx.num, tmpbuf, CM_NO) ;
                }
            }
            
            dev_p = dev_p->next ;
    	}
    }
    sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, "\n\n") ;
}


//检查上送设备通信状态
void period_check_device_para (MODULE_COM_PORT *dp)
{
    u_char ix = 0 ;
    struct MODULE_DEVICE *dev_p ;
    dev_p = dp->dev_head ;
    
    while (ix++ < dp->dev_num)
    {
        if (dev_p->syn_time_count < dev_p->syn_time_set)	
			dev_p->syn_time_count++ ;
        
        if (dev_p->sio_send_for_data_count < dev_p->sio_send_for_data_set)	
			dev_p->sio_send_for_data_count++ ;
        /*在有定时要报文count时，sio_send_for_data_count没有作用,否则会导致额外延时*/
        
        if (dev_p->dev_comm_stop_count < dp->dev_comm_stop_set)
        {
            dev_p->dev_comm_stop_count++ ;
        }
        else
        {
            if (RDB_RET_NORMAL == dev_p->dev_state)
            {
            	dev_p->dev_comm_stop_count = 0 ;
            	dev_p->dev_state = RDB_RET_DISCONN ;
            	sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_p->dev_addr, "装置通讯中断, 地址", CM_NO) ;
            	rdb_proc_set_dev_net_sta (&dp->sb_head, dev_p->dev_addr, NET_A_USED | NET_B_USED, dev_p->dev_state) ;
            }
        }
        
        dev_p = dev_p->next ;  
    }
}

//发送遥控命令
static int sio_send_for_yk(MODULE_COM_PORT *dp, Modbus_Yout_DATA *pYout, u_char iStatus)
{
	u_char aSendBuf[64];
	u_char aRecvBuf[64];
	short iSendLen;
	short iRecvLen;
	char iTimes = 3;  //重发3次

	if (pYout->fun == 0x10 || pYout->fun == 0x0f)
	{
		if (iStatus == 0x02)
			iSendLen = CodeReqBufM(aSendBuf, dp->cdev_p, pYout->fun, pYout->iAddr,1,1, pYout->iCloseVal);
		else
			iSendLen = CodeReqBufM(aSendBuf, dp->cdev_p, pYout->fun, pYout->iAddr,1,1, pYout->iOpenVal);
	}
	else
	{
		if (iStatus == 0x02)
			iSendLen = CodeReqBuf(aSendBuf, dp->cdev_p, pYout->fun, pYout->iAddr, pYout->iCloseVal);
		else
			iSendLen = CodeReqBuf(aSendBuf, dp->cdev_p, pYout->fun, pYout->iAddr, pYout->iOpenVal);
	}
	board_send_com_watch_data(aSendBuf, iSendLen, 1, dp->com_no, dp->cdev_p->dev_addr, dp->cdev_p->dev_addr);

	while (iTimes > 0)
	{
		iTimes--;
		iSendLen = sys_put_sio_msg(dp->com_no, aSendBuf, iSendLen);
		if (iSendLen < 0)
			continue;
		usleep(dp->recv_time_out_set);
		iRecvLen = serialread(dp->comId, (char*)aRecvBuf, sizeof(aRecvBuf), dp->timer_send_dev_state_set);
		
		board_send_com_watch_data(aRecvBuf, iRecvLen, 1, dp->com_no, dp->cdev_p->dev_addr, dp->cdev_p->dev_addr);

		if (iRecvLen == iSendLen && memcmp(aSendBuf, aRecvBuf, iRecvLen) == 0)
		{
			return 1;
		}
		else
			continue;
	}
	return 0;
}

//MODBUS命令包组成
int CodeReqYtCmd(MODULE_COM_PORT *dp, Modbus_Yout_DATA *pYout, union UINT_FLOAT  uiVal,u_char *byData)
{
	union UINT_FLOAT  utVal;
	int iSendLen = 0;
	u_short usCheck;
	byData[0] = dp->cdev_p->srlAddr;
	byData[1] = pYout->fun;
	byData[2] = (pYout->iAddr >> 8) & 0xff;
	byData[3] = (pYout->iAddr)& 0xff;
	byData[4] = 0x00;
	
	if (pYout->iItemFlag == 0)
	{
		utVal.suVal = uiVal.float_val;
		byData[5] = 0x01;
		byData[6] = 0x02;
	}
	else if (pYout->iItemFlag == 1)
	{
		utVal.sVal = uiVal.float_val;
		byData[5] = 0x01;
		byData[6] = 0x02;
	}
	else if (pYout->iItemFlag == 2) //  4字节无符号
	{
		utVal.ival = uiVal.float_val;
		byData[5] = 0x02;
		byData[6] = 0x04;
	}
	else if (pYout->iItemFlag == 3) // 4字节有符号
	{
		utVal.uint_val = uiVal.float_val;
		byData[5] = 0x02;
		byData[6] = 0x04;
	}
	else if (pYout->iItemFlag == 21) // 北京意科能源技术有限公司,逆变器
	{
		union UINT_FLOAT uQ;
		uQ.suVal = (u_short)(uiVal.float_val*0.19); //无功，固定取有功的0.19倍
		utVal.uint_val = uiVal.float_val; //有功
		utVal.avalue[2] = uQ.avalue[0];
		utVal.avalue[3] = uQ.avalue[1];
		byData[5] = 0x02;
		byData[6] = 0x04;
	}
	else //4字节浮点数
	{
		utVal.float_val = uiVal.float_val;
		byData[5] = 0x02;
		byData[6] = 0x04;
	}

	iSendLen = 7;
	if (byData[6] == 0x02)
	{
		if (dp->cdev_p->yt_bh_ahead)
		{
			byData[iSendLen++] = utVal.avalue[1];
			byData[iSendLen++] = utVal.avalue[0];
		}
		else
		{
			byData[iSendLen++] = utVal.avalue[0];
			byData[iSendLen++] = utVal.avalue[1];
		}
	}
	else
	{
		if (dp->cdev_p->yt_bh_ahead)
		{
			if (dp->cdev_p->yt_wh_ahead)
			{
				byData[iSendLen++] = utVal.avalue[3];
				byData[iSendLen++] = utVal.avalue[2];
				byData[iSendLen++] = utVal.avalue[1];
				byData[iSendLen++] = utVal.avalue[0];
			}
			else
			{
				byData[iSendLen++] = utVal.avalue[1];
				byData[iSendLen++] = utVal.avalue[0];
				byData[iSendLen++] = utVal.avalue[3];
				byData[iSendLen++] = utVal.avalue[2];
			}
		}
		else
		{
			if (dp->cdev_p->yt_wh_ahead)
			{
				byData[iSendLen++] = utVal.avalue[2];
				byData[iSendLen++] = utVal.avalue[3];
				byData[iSendLen++] = utVal.avalue[0];
				byData[iSendLen++] = utVal.avalue[1];
			}
			else
			{
				byData[iSendLen++] = utVal.avalue[0];
				byData[iSendLen++] = utVal.avalue[1];
				byData[iSendLen++] = utVal.avalue[2];
				byData[iSendLen++] = utVal.avalue[3];
			}
		}
	}

	usCheck = sys_calc_chk_of_modbus(byData, iSendLen);
	if (dp->cdev_p->crc_endoan)
	{
		byData[iSendLen++] = (usCheck)& 0xff;
		byData[iSendLen++] = (usCheck >> 8) & 0xff;
	}
	else
	{
		byData[iSendLen++] = (usCheck >> 8) & 0xff;
		byData[iSendLen++] = (usCheck)& 0xff;
	}
	return iSendLen;
}
int sio_send_for_yt(MODULE_COM_PORT *dp, Modbus_Yout_DATA *pYout, struct EXT_ASDU10 *pAsud10)
{
	int iRet = 0;
	u_char aSendBuf[64];
	u_char aRecvBuf[64];
	short iSendLen;
	short iRecvLen;
	union UINT_FLOAT  uVal;
	char iTimes = 3;  //重发3次

	if ((pAsud10->GDD0 == 7) && (pAsud10->GDD1 == 4) && (pAsud10->GDD2 == 1))
	{
		memcpy(uVal.avalue, pAsud10->GID, 4);
		printf("[提示]：遥调数据格式7-4-1,值为=%f \n", uVal.float_val);
		//sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, uVal.float_val, "[提示]：遥调数据格式7-4-1,值为", CM_NO);
	}
	else if ((pAsud10->GDD0 == 3) && (pAsud10->GDD1 == 2) && (pAsud10->GDD2 == 1))
	{
		uVal.uint_val = 0;
		uVal.avalue[0] = pAsud10->GID[0]; uVal.avalue[1] = pAsud10->GID[1];
		uVal.float_val = uVal.suVal;
		printf("[提示]：遥调数据格式3-2-1, dev=%d,值为=%f \n", dp->cdev_p->srlAddr, uVal.float_val);
		//sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, uVal.float_val, "[提示]：遥调数据格式3-2-1,值为", CM_NO);
	}
	else if ((pAsud10->GDD0 == 4) && (pAsud10->GDD1 == 2) && (pAsud10->GDD2 == 1))
	{
		uVal.uint_val = 0;
		uVal.avalue[0] = pAsud10->GID[0]; uVal.avalue[1] = pAsud10->GID[1];
		uVal.float_val = uVal.sVal;
		printf("[提示]：遥调数据格式4-2-1, dev=%d,值为=%f \n", dp->cdev_p->srlAddr, uVal.float_val);
		//sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, uVal.float_val, "[提示]：遥调数据格式4-2-1,值为", CM_NO);
	}
	else
	{
		sys_disp_str(SYS_COM_PROTOCOL, dp->com_no, "[告警]：遥调命令数据格式不为7-4-1或3-2-1，遥调报文不下发 ！！");
		return 0;
	}
#ifndef _WIN32
	//struct timespec tp;
	//clock_gettime(CLOCK_REALTIME, &tp);
	//printf("send yt:%ld,%ld  \n", tp.tv_sec, tp.tv_nsec);
#endif
	if (pYout->iItemFlag == 0) //  2字节无符号
	{
		u_short iuVal = uVal.float_val;
		if (pYout->fun == 0x10 || pYout->fun == 0x0f)
			iSendLen = CodeReqYtCmd(dp, pYout, uVal, aSendBuf);
		else
			iSendLen = CodeReqBuf(aSendBuf, dp->cdev_p, pYout->fun, pYout->iAddr, iuVal);
	}
	else if (pYout->iItemFlag == 1) //2字节有符号
	{
		short iVal = uVal.float_val;
		if (pYout->fun == 0x10 || pYout->fun == 0x0f)
			iSendLen = CodeReqYtCmd(dp, pYout, uVal, aSendBuf);
		else
			iSendLen = CodeReqBuf(aSendBuf, dp->cdev_p, pYout->fun, pYout->iAddr, iVal);
	}
	else if (pYout->iItemFlag == 21)  // 北京意科能源技术有限公司,逆变器
	{
		Modbus_Yout_DATA snYout;
		snYout.set = 0;
		snYout.type=1;
		snYout.fun=0x10;
		snYout.iItemNo=0;
		snYout.iAddr=0x03;
		snYout.iOpenVal=0;
		snYout.iCloseVal = 1;
		sio_send_for_yk(dp, &snYout, 1); //需要先使能

		iSendLen = CodeReqYtCmd(dp, pYout, uVal, aSendBuf);
	}
	else 
	{
		iSendLen = CodeReqYtCmd(dp, pYout, uVal, aSendBuf);
	}

	board_send_com_watch_data(aSendBuf, iSendLen, 1, dp->com_no, dp->cdev_p->dev_addr, dp->cdev_p->dev_addr);
	while (iTimes > 0)
	{
		u_short iCrc;
		iTimes--;
		iSendLen = sys_put_sio_msg(dp->com_no, aSendBuf, iSendLen);
		if (iSendLen < 0)
			continue;
		usleep(dp->recv_time_out_set);
		iRecvLen = serialread(dp->comId, (char*)aRecvBuf, sizeof(aRecvBuf), dp->timer_send_dev_state_set);
		board_send_com_watch_data(aRecvBuf, iRecvLen, 1, dp->com_no, dp->cdev_p->dev_addr, dp->cdev_p->dev_addr);
		if (iRecvLen <= 5)
			continue;
		//校验设备号 ，功能码
		if (aRecvBuf[0] != dp->cdev_p->srlAddr || aRecvBuf[1] != pYout->fun) {
			iRet = -1;
			continue;
		}
		//校验码
		iCrc = sys_calc_chk_of_modbus(aRecvBuf, iRecvLen - 2);
		if (dp->cdev_p->crc_endoan)
		{
			if ((iCrc >> 8) != aRecvBuf[iRecvLen - 1] || (iCrc & 0x00ff) != aRecvBuf[iRecvLen - 2]) {
				iRet = -2;
				continue;
			}
		}
		else
		{
			if ((iCrc >> 8) != aRecvBuf[iRecvLen - 2] || (iCrc & 0x00ff) != aRecvBuf[iRecvLen - 1]) {
				iRet = -2;
				continue;
			}
		}

		iRet = 1;
		break;
	}

	if (pYout->iItemFlag == 21)  // 北京意科能源技术有限公司,逆变器
	{
		Modbus_Yout_DATA snYout;
		snYout.set = 0;
		snYout.type = 1;
		snYout.fun = 0x10;
		snYout.iItemNo = 0;
		snYout.iAddr = 0x03;
		snYout.iOpenVal = 0;
		snYout.iCloseVal = 1;
		usleep(10000);
		printf("最后禁用,dev=%d,iRet=%d wwwwwwwwwwwwwwwwwwwwwwwww\n", dp->cdev_p->srlAddr, iRet);
		sio_send_for_yk(dp, &snYout, 0x02); //最后禁用
	}
	return iRet;
}


//接收信息处理
int sio_proc_message (MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd,
	u_char *pReadBuf,u_int iReadLen)
{
	struct SYS_TIME *time=0;
	u_char *sta=0;
	u_short iCrc;
   
	//校验长度
	if (iReadLen >= 3){
		if((pReadBuf[2]+5) > iReadLen)
			return 1;
	}
	else{
		return 1;
	}
	//校验设备号 ，功能码
	if (pReadBuf[0] != dp->cdev_p->srlAddr) 
	{
		return -1;
	}
	if (dp->cdev_p->isFun==1 && (pReadBuf[1] != pCommd->fun))
	{
		return -1;
	}
	//校验码
	if (dp->cdev_p->crc_type){
		iCrc = sys_calc_chk_of_modbus(pReadBuf, iReadLen - 2);
		if (dp->cdev_p->crc_endoan)
		{
			if ((iCrc >> 8) != pReadBuf[iReadLen - 1] || (iCrc & 0x00ff) != pReadBuf[iReadLen - 2]) {
				protocol_printf(SYS_COM_PROTOCOL, dp->com_no, "@@ 设备=%d，校验错 =%04x \n", dp->cdev_p->dev_addr, iCrc);
				return -1;
			}
		}
		else
		{
			if ((iCrc >> 8) != pReadBuf[iReadLen - 2] || (iCrc & 0x00ff) != pReadBuf[iReadLen - 1]) {
				protocol_printf(SYS_COM_PROTOCOL, dp->com_no, "@@2 设备=%d，校验错 =%04x \n", dp->cdev_p->dev_addr, iCrc);
				return -1;
			}
		}
	}
	switch (pCommd->type)
	{
	case 1:
		sio_proc_yx(dp, pCommd,pReadBuf, iReadLen);
		break;
	case 2:
		sio_proc_yc(dp, pCommd, pReadBuf, iReadLen);
		break;
	case 3:
		sio_proc_ym(dp, pCommd, pReadBuf, iReadLen);
		break;
	case 4:
		sio_proc_soe(dp, pReadBuf, sta, 1, time);
		break;
	default:
		break;
	}
   
	return 0;
}

static void sio_proc_yx (MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd,u_char *buf, u_char len)
{
    u_char	new_dpi[256], *p_old_dpi ;
    u_char	i,j,k, item_num ;
	u_char  num;
	u_char  *pTmpBuf = buf + 3;
	u_short iGroupNo = (buf[2] >> 1);
	u_char iStart= pCommd->iStart;

	num = pCommd->iGroupNo;
	item_num = pCommd->chns;
	if (num>=dp->cdev_p->yx.grp_num)
		return;  //组不存在
	if ((iStart + item_num) > dp->cdev_p->yx.group_data[num]->element_num)
		return; //元素不存在
    
	if (pCommd->iResv[1]==21)// 北京意科能源技术有限公司,逆变器
	{
		int idx = 3;
		pTmpBuf = buf + 19;
		if ((pTmpBuf[1] & 0x03) == 0) {
			new_dpi[0] = DPI_OFF_TYPE; new_dpi[1] = DPI_OFF_TYPE; new_dpi[2] = DPI_OFF_TYPE;
		}
		else if ((pTmpBuf[1] & 0x03) == 0x01) {
			new_dpi[0] = DPI_ON_TYPE; new_dpi[1] = DPI_OFF_TYPE; new_dpi[2] = DPI_OFF_TYPE;
		}
		else if ((pTmpBuf[1] & 0x03) == 0x02) {
			new_dpi[0] = DPI_OFF_TYPE; new_dpi[1] = DPI_ON_TYPE; new_dpi[2] = DPI_OFF_TYPE;
		}
		else {
			new_dpi[0] = DPI_OFF_TYPE; new_dpi[1] = DPI_OFF_TYPE; new_dpi[2] = DPI_ON_TYPE;
		}
		
		for (k = 3; k < 8; k++)
		{
			u_char uiSPI = (pTmpBuf[1] >> k) & 0x01;
			new_dpi[idx] = (uiSPI != 0) ? DPI_ON_TYPE : DPI_OFF_TYPE;
			idx++;
		}
		for (k = 0; k < 8; k++)
		{
			u_char uiSPI = (pTmpBuf[0] >> k) & 0x01;
			new_dpi[idx] = (uiSPI != 0) ? DPI_ON_TYPE : DPI_OFF_TYPE;
			idx++;
		}
	}
	else if (pCommd->iResv[1] == 22)// ZOF光伏逆变器
	{
		if ((pTmpBuf[0] & 0x03) == 0) {//运行
			new_dpi[0] = DPI_ON_TYPE; new_dpi[1] = DPI_OFF_TYPE; new_dpi[2] = DPI_OFF_TYPE; new_dpi[3] = DPI_OFF_TYPE;
		}
		else if ((pTmpBuf[0] & 0x03) == 0x01) {//停止
			new_dpi[0] = DPI_OFF_TYPE; new_dpi[1] = DPI_ON_TYPE; new_dpi[2] = DPI_OFF_TYPE; new_dpi[3] = DPI_OFF_TYPE;
		}
		else if ((pTmpBuf[0] & 0x03) == 0x02) {//待机
			new_dpi[0] = DPI_OFF_TYPE; new_dpi[1] = DPI_OFF_TYPE; new_dpi[2] = DPI_ON_TYPE; new_dpi[3] = DPI_OFF_TYPE;
		}
		else {//故障
			new_dpi[0] = DPI_OFF_TYPE; new_dpi[1] = DPI_OFF_TYPE; new_dpi[2] = DPI_OFF_TYPE; new_dpi[3] = DPI_ON_TYPE;
		}
		if ((pTmpBuf[0] & 0x0C) == 0x04) {//电网电压过高
			new_dpi[4] = DPI_OFF_TYPE; new_dpi[5] = DPI_ON_TYPE; new_dpi[6] = DPI_OFF_TYPE;
		}
		else if ((pTmpBuf[0] & 0x0C) == 0x08) {//低
			new_dpi[4] = DPI_OFF_TYPE; new_dpi[5] = DPI_OFF_TYPE; new_dpi[6] = DPI_ON_TYPE;
		}
		else {//正常
			new_dpi[4] = DPI_ON_TYPE; new_dpi[5] = DPI_OFF_TYPE; new_dpi[6] = DPI_OFF_TYPE;
		}
		new_dpi[7] = (pTmpBuf[0] & 0x10)? DPI_ON_TYPE:DPI_OFF_TYPE;
		new_dpi[8] = (pTmpBuf[0] & 0x40)? DPI_ON_TYPE:DPI_OFF_TYPE;
		if ((pTmpBuf[1] & 0x03) == 0x01) {//PV电压过高
			new_dpi[9] = DPI_OFF_TYPE; new_dpi[10] = DPI_ON_TYPE; new_dpi[11] = DPI_OFF_TYPE;
		}
		else if ((pTmpBuf[1] & 0x03) == 0x02) {//低
			new_dpi[9] = DPI_OFF_TYPE; new_dpi[10] = DPI_OFF_TYPE; new_dpi[11] = DPI_ON_TYPE;
		}
		else {//正常
			new_dpi[9] = DPI_ON_TYPE; new_dpi[10] = DPI_OFF_TYPE; new_dpi[11] = DPI_OFF_TYPE;
		}
		new_dpi[12] = (pTmpBuf[1] & 0x04)? DPI_ON_TYPE : DPI_OFF_TYPE;
		new_dpi[13] = (pTmpBuf[1] & 0x10) ? DPI_ON_TYPE : DPI_OFF_TYPE;
		new_dpi[14] = (pTmpBuf[1] & 0x40) ? DPI_ON_TYPE : DPI_OFF_TYPE;
	}
	else if (iGroupNo == item_num) //一个开关量占一个字
	{
		for (i = 0; i < item_num; i++)
		{
			u_short uiSPI = pTmpBuf[0];
			uiSPI = (uiSPI << 8) + pTmpBuf[1];
			new_dpi[i] = (uiSPI != 0) ? DPI_ON_TYPE : DPI_OFF_TYPE;
			pTmpBuf += 2;
		}
	}
	else if ((iGroupNo<<1) == item_num) //一个开关量占一个字节
	{
		for (i = 0; i < item_num; i++)
		{
			u_char uiSPI = (*(u_char *)pTmpBuf);
			new_dpi[i] = (uiSPI != 0) ? DPI_ON_TYPE : DPI_OFF_TYPE;
			pTmpBuf += 1;
		}
	}
	else
	{
		int idx = 0;
		for (i = 0; i < iGroupNo; i++)
		{
			for (j = 0; j < 2; j++)
			{
				u_char uiSPI,bySPI2;
				if (dp->cdev_p->yx_endian_byte) //根据字节序取字节
					bySPI2 = pTmpBuf[1 - j];
				else
					bySPI2 = pTmpBuf[j];
				for (k = 0; k < 8; k++)
				{
					if (idx >= item_num)
						break;
					uiSPI = (bySPI2 >> k) & 0x01;
					new_dpi[idx] = (uiSPI != 0) ? DPI_ON_TYPE : DPI_OFF_TYPE;
					idx++;
				}
			}
			pTmpBuf += 2;
		}
	}
	
    p_old_dpi = dp->cdev_p->yx.state[num]+ iStart;
    sys_compare_yx(&dp->sb_head,dp->cdev_p->dev_addr,item_num,&pCommd->firstflag,
		dp->cdev_p->yx.group_data[num]->group_no, iStart+1,p_old_dpi,new_dpi,SYS_COM_PROTOCOL,dp->com_no) ;
}

// ============================================================================
// 函数功能：转换遥测数值,本机为小端法
// 输入参数：byBuffer 缓存
//           iAvaLen   可用数据长度
//           HighwordAhead  字顺序
//           HighbyteAhead  字节顺序
//           iDataT   数据类型
// 输出参数：
// 返回值：  无
// ============================================================================
static float mdb_TransferValue(u_char *byBuffer, u_char HighwordAhead, u_char HighbyteAhead, u_char iDataT)
{
	union UINT_FLOAT  utVal;
	switch (iDataT)
	{
	case PE_INT8_TYPE:
		utVal.avalue[0] = byBuffer[0];
		return utVal.cVal;
	case PE_INT16_TYPE:
		if (HighbyteAhead) {
			utVal.avalue[0] = byBuffer[1];
			utVal.avalue[1] = byBuffer[0];
		}
		else {
			utVal.avalue[0] = byBuffer[0];
			utVal.avalue[1] = byBuffer[1];
		}
		return utVal.sVal;
	case PE_FLOAT_TYPE:
	case PE_INT32_TYPE:
	case PE_UINT32_TYPE:
		if (HighbyteAhead)
		{
			if (HighwordAhead) {
				utVal.avalue[0] = byBuffer[3];
				utVal.avalue[1] = byBuffer[2];
				utVal.avalue[2] = byBuffer[1];
				utVal.avalue[3] = byBuffer[0];
			}
			else {
				utVal.avalue[0] = byBuffer[1];
				utVal.avalue[1] = byBuffer[0];
				utVal.avalue[2] = byBuffer[3];
				utVal.avalue[3] = byBuffer[2];
			}
		}
		else
		{
			if (HighwordAhead) {
				utVal.avalue[0] = byBuffer[2];
				utVal.avalue[1] = byBuffer[3];
				utVal.avalue[2] = byBuffer[0];
				utVal.avalue[3] = byBuffer[1];
			}
			else {
				utVal.avalue[0] = byBuffer[0];
				utVal.avalue[1] = byBuffer[1];
				utVal.avalue[2] = byBuffer[2];
				utVal.avalue[3] = byBuffer[3];
			}
		}
		if (PE_FLOAT_TYPE == iDataT)
			return utVal.float_val;
		else if (PE_UINT32_TYPE == iDataT)
			return utVal.uint_val;
		else
			return utVal.ival;
	case PE_UINT8_TYPE:
		utVal.avalue[0] = byBuffer[0];
		return utVal.cuVal;
	case PE_UINT16_TYPE:
		if (HighbyteAhead) {
			utVal.avalue[0] = byBuffer[1];
			utVal.avalue[1] = byBuffer[0];
		}
		else {
			utVal.avalue[0] = byBuffer[0];
			utVal.avalue[1] = byBuffer[1];
		}
		return utVal.suVal;
	default:
		utVal.float_val = 0;
		return utVal.float_val;
	}
	return 0;
}

//处理遥测
static void sio_proc_yc (MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd, u_char *buf, u_char len)
{
    u_char	i, item_num;
	u_char  num;
    struct	PROTOCOL_YC_DATA data[256] ;
	struct	Modbus_YC	*yc_p = &dp->cdev_p->yc;
	u_short iDcdPos = 0;
	float* p_old_data;

	u_char  *pTmpBuf = buf + 3;
	u_char iStart = pCommd->iStart;
	num = pCommd->iGroupNo;
	item_num = pCommd->chns;
	if (num >= dp->cdev_p->yc.grp_num)
		return;  //组不存在
	if ((iStart + item_num) > dp->cdev_p->yc.group_data[num]->element_num)
		return; //元素不存在

    data[0].group = yc_p->group_data[num]->group_no;
    data[0].entry = iStart+1;
    
	for (i = 0; i < item_num; i++)//xx路yc
	{
		u_char  iDtype= yc_p->group_data[num]->element[iStart + i]->fun;  //符号
		if (iDtype< PE_FLOAT_TYPE || iDtype>PE_UINT32_TYPE)
			break;
		iDcdPos += g_aDTlen[iDtype];
		if (iDcdPos > len)
			break;
		if (iDtype == PE_FLOAT_TYPE)
			data[i].data.f_value = mdb_TransferValue(pTmpBuf, dp->cdev_p->dev_float_highword_ahead, dp->cdev_p->dev_float_highbyte_ahead, iDtype);
		else
			data[i].data.f_value = mdb_TransferValue(pTmpBuf, dp->cdev_p->dev_yc_highword_ahead, dp->cdev_p->dev_yc_highbyte_ahead, iDtype);

		pTmpBuf += g_aDTlen[iDtype];

		//if (pCommd->addr==1509 && 34 == (iStart + i))
		//{
		//	printf("dev_addr=%d , f_value=%f  \n", dp->cdev_p->dev_addr, data[i].data.f_value);
		//}
	}
	if (i != item_num)
		return;

	p_old_data = yc_p->state[num] + iStart;
	sys_compare_yc(&dp->sb_head, dp->cdev_p->dev_addr, item_num, &pCommd->firstflag,
		yc_p->group_data[num]->group_no, iStart + 1, p_old_data, data, SYS_COM_PROTOCOL, dp->com_no);
}
//处理遥脉
static void sio_proc_ym (MODULE_COM_PORT *dp, Modbus_FOR_DATA *pCommd, u_char *buf, u_char len)
{
	u_char	i, item_num;
	u_char  num;
    struct	PROTOCOL_YM_DATA data[64] ;
    struct	Modbus_YM	*ym_p =&dp->cdev_p->ym;
	u_short iDcdPos = 0;
	u_char  *pTmpBuf = buf + 3;
	u_char iStart = pCommd->iStart;  //从0开始

	num = pCommd->iGroupNo;
	item_num = pCommd->chns;
	if (num >= ym_p->grp_num)
		return;  //组不存在
	if ((iStart + item_num) > ym_p->group_data[num]->element_num)
		return; //元素不存在

	data[0].group = ym_p->group_data[num]->group_no;
	data[0].entry = iStart+1;

	if (pCommd->iResv[1] == 21)// 北京意科能源技术有限公司,逆变器
		pTmpBuf = buf + 29;

	for (i = 0; i < item_num; i++)//xx路yc
	{
		u_char  iDtype = ym_p->group_data[num]->element[iStart + i]->fun;  //符号
		if (iDtype< PE_FLOAT_TYPE || iDtype>PE_UINT32_TYPE)
			break;
		iDcdPos += g_aDTlen[iDtype];
		if (iDcdPos > len)
			break;
		data[i].data = mdb_TransferValue(pTmpBuf, dp->cdev_p->dev_yc_highword_ahead, dp->cdev_p->dev_yc_highbyte_ahead, iDtype);

		pTmpBuf += g_aDTlen[iDtype];
	}

    sys_send_ym(&dp->sb_head,dp->cdev_p->dev_addr,item_num,S_PERIOD_SEND_CODE,CONTINUE_TYPE,data,SYS_COM_PROTOCOL,dp->com_no) ;
}

static void sio_proc_soe (MODULE_COM_PORT *dp, u_char *buf, u_char *sta, u_char num, struct SYS_TIME *time)
{
    u_char	i, auto_return, item_num ;
    u_char	*pt1, *pt2;
    char	str[64] ;
    u_short	ms ; 
    struct	PROTOCOL_ACT_DATA cos ;
    
    item_num	=	dp->cdev_p->yx_soe.item[0] ;		/*暂时只支持一组动作元件定义, MODBUS_MAX_SOE_GRP_NUM*/
    
    cos.group	=	dp->cdev_p->yx_soe.grp[0] ;
    cos.cot	=	S_CHANGE_CODE ;
    
    cos.data.year_l	=	LSB(time->year) ;
    cos.data.month	=	time->month ;
    cos.data.day	=	time->day ;
    cos.data.hour	=	time->hour ;
    cos.data.minute	=	time->minute ;
    ms			= 	(time->second)*1000 + time->msecond ;
    cos.data.ms_l	=	LSB(ms) ;
    cos.data.ms_h	=	MSB(ms) ;
    
    auto_return = 0 ;
    
    pt1 = dp->cdev_p->yx_soe.soe_item[0];
    
    if (dp->cdev_p->soe_def.flag == 1)
    {
   	for (i = 0; i < item_num; i++)
    	{
    	    if (pt1[i] == buf[0])
    	    {
    	    	cos.entry = i + 1 ;
    	    	
    	    	if (dp->cdev_p->soe_def.state[0] == sta[0])
    	    	{
    	    	    cos.data.dpi = DPI_ON_TYPE ;
    	    	}
    	    	else if (dp->cdev_p->soe_def.state[1] == sta[0])
    	    	{
    	    	    cos.data.dpi = DPI_OFF_TYPE ;
    	    	}
    	    	else
    	    	{
    	    	    sprintf(str, "**soe遥信状态动作返回定义未知，读取内容：%d", sta[0]);
    	            sys_disp_str (SYS_COM_PROTOCOL, dp->com_no, str) ;
    	    	}
    	    	
    	    	break ;
    	    }
    	}
    }
    else
    {
    	pt2 = dp->cdev_p->yx_soe.soe_off[0];
    	
    	for (i = 0; i < item_num; i++)
    	{
    	    if (pt1[i] == buf[0])
    	    {
    	    	cos.entry = i + 1 ;
    	    	
    	    	cos.data.dpi = DPI_ON_TYPE ;
    	    	
    	    	if (pt2[i] == 0xff)	auto_return = 1 ;
    	    	
    	    	break ;
    	    }
    	    else if (pt2[i] == buf[0])
    	    {
    	    	cos.entry = i + 1 ;
    	    	
    	    	cos.data.dpi = DPI_OFF_TYPE ;
    	    	
    	    	break ;
    	    }
    	}
    }
    
    if (i >= item_num)	
		return ;
        
    sys_send_act(&dp->sb_head,dp->cdev_p->dev_addr,
        &cos,auto_return,SYS_COM_PROTOCOL,dp->com_no) ;
}

static void proc_dispatch_down_msg(MODULE_COM_PORT *dp, u_char *buf, int length)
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
			show_hexmsg("Modbus serial unknow msg", buf, length);
			break;
		}
	}
}

static void proc_dev_message (MODULE_COM_PORT *dp, u_short dev_addr, struct EXT_ASDU *ext_asdu_p, u_short data_len)
{
    struct MODULE_DEVICE *dev_p ;
    
	
    SYS_SEARCH_DEV (dp, dev_addr, dev_p, struct MODULE_DEVICE) ;
    if (NULL == dev_p)
    {
        sys_disp_data (SYS_COM_PROTOCOL, dp->com_no, dev_addr, " **装置地址未能找到**", CM_NO) ;
        return ;
    }
	dp->cdev_p = dev_p;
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

static Modbus_Yout_DATA *GetYKTControlObj(struct MODULE_DEVICE *dev_p, u_char entry, u_char type, u_char val)
{
	Modbus_Yout_DATA *pTmpCtrl = dev_p->pYout_data;
	for (; pTmpCtrl; pTmpCtrl= pTmpCtrl->pNext)
	{
		if (pTmpCtrl->type != type)
			continue;
		if (type == 1) //遥控
		{
			if (pTmpCtrl->iItemNo == entry)
			{
				if ((pTmpCtrl->iItemFlag == 0x7F)
					|| (pTmpCtrl->iItemFlag == val)){
					return pTmpCtrl;
				}
			}
		}
		else if (type == 2) //遥调
		{
			if (pTmpCtrl->iItemNo == entry){
				return pTmpCtrl;
			}
		}
	}
	return NULL;
}
static void proc_asdu10_message(MODULE_COM_PORT *dp, struct MODULE_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len)
{
	struct EXT_ASDU10	*ext_asdu10_p;
	u_char group, entry, send_buf[128];

	memcpy(send_buf, ext_asdu_p, data_len);
	sys_fill_ext_head((struct EXT_HEAD *)send_buf, (struct EXT_HEAD *)ext_asdu_p, dev_p->dev_addr, CM_NO);

	ext_asdu10_p = (struct EXT_ASDU10 *)send_buf;
	group = ext_asdu10_p->GIN[0];
	entry = ext_asdu10_p->GIN[1];

	if (group == 0)
	{
		sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：接收到软总线无效报文, 舍弃，GIN0为", CM_NO);
		return;
	}
	if (0xfe == ext_asdu10_p->fun && 0xf9 == ext_asdu10_p->inf) //选择
	{
		if (dev_p->yk.group_data[0]->group_no == group)
		{
			Modbus_Yout_DATA *pYout=GetYKTControlObj(dev_p, entry, 1, ext_asdu10_p->GID[0]);
			if (pYout){//肯定响应
				ext_asdu10_p->cot = 44;
				printf("遥控选择肯定...addr=%d, ov=%d,cv=%d \n", pYout->iAddr, pYout->iOpenVal, pYout->iCloseVal);
			}
			else{//否定响应
				ext_asdu10_p->cot = 41;
				printf("遥控选择否定...group=%d,entry=%d, ext_asdu10_p->GID[0]=%d \n", group, entry, ext_asdu10_p->GID[0]);
			}
		}
		else if (dev_p->yt.group_data[0]->group_no == group)
		{
			Modbus_Yout_DATA *pYout = GetYKTControlObj(dev_p, entry, 2, ext_asdu10_p->GID[0]);
			if (pYout){//肯定响应
				ext_asdu10_p->cot = 44;
				printf("遥调选择肯定...addr=%d, ov=%d,cv=%d \n", pYout->iAddr, pYout->iOpenVal, pYout->iCloseVal);
			}
			else{//否定响应
				ext_asdu10_p->cot = 41;
				printf("遥调选择否定...group=%d,entry=%d, ext_asdu10_p->GID[0]=%d \n", group, entry, ext_asdu10_p->GID[0]);
			}
		}
		else
		{
			ext_asdu10_p->cot = 41;
			sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：选择命令，遥控遥调组号不匹配, GIN0", CM_NO);
		}
	}
	else if (0xfe == ext_asdu10_p->fun && 0xfa == ext_asdu10_p->inf)/*针对调试工具或者主站下发遥控遥调直接执行的情况*/
	{
		if (dev_p->yk.group_data[0]->group_no == group)
		{
			Modbus_Yout_DATA *pYout = GetYKTControlObj(dev_p, entry, 1, ext_asdu10_p->GID[0]);
			if (pYout)
			{//执行
				if(sio_send_for_yk(dp, pYout, ext_asdu10_p->GID[0])<=0)
					ext_asdu10_p->cot = 41;
				else
			    	ext_asdu10_p->cot = 40;
			}
			else
			{//否定响应
				ext_asdu10_p->cot = 41;
			}
		}
		else if (dev_p->yt.group_data[0]->group_no == group)
		{
			Modbus_Yout_DATA *pYout = GetYKTControlObj(dev_p, entry, 2, ext_asdu10_p->GID[0]);
			if (pYout)
			{//执行
			    if(sio_send_for_yt(dp, pYout, ext_asdu10_p)<=0)
					ext_asdu10_p->cot = 41;
				else
			    	ext_asdu10_p->cot = 40;
			}
			else{//否定响应
				ext_asdu10_p->cot = 41;
			}
		}
		else
		{
			ext_asdu10_p->cot = 41;
			sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：执行命令，下发命令不匹配遥控遥调组号, GIN0", CM_NO);
		}
	}
	else if (0xfe == ext_asdu10_p->fun && 0xfb == ext_asdu10_p->inf)/*针对调试工具或者主站下发遥控遥调直接取消的情况*/
	{
		if (dev_p->yk.group_data[0]->group_no == group){
			ext_asdu10_p->cot = 40;
		}
		else if (dev_p->yt.group_data[0]->group_no == group){
			ext_asdu10_p->cot = 40;
		}
		else{
			ext_asdu10_p->cot = 41;
			sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：取消命令，下发命令不匹配遥控遥调组号, GIN0", CM_NO);
		}
	}
	else
	{
		ext_asdu10_p->cot = 41;
		sys_disp_data(SYS_COM_PROTOCOL, dp->com_no, group, "[提示]：通用分类服务命令报文FUN-INF未定义功能", CM_NO);
	}
	//tql_debug
	rdb_proc_dispatch_bottom(&dp->sb_head, data_len, send_buf);

	return;
}

static void proc_asdu21_message(MODULE_COM_PORT *dp, struct MODULE_DEVICE *dev_p, struct EXT_ASDU *ext_asdu_p, u_short data_len)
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


