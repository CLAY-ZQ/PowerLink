/****************************************************************
* FileName:	    mdl_STD_ModbusNet.c
* Description:	标准网络modbus装置规约(规约号421)
* Modify Log:
****************************************************************/

#include <math.h>

#include "mdl_STD_ModbusNet.h"
#include "rdb/rdb_dispatch.h"

#define MAX_PIPE_NUM    59

//#define _UDP_DEBUG_MODBUSNET_PRINTF_
static void init_protocol_para(struct MDSNETDATA_STR* dp, int type, u_int  app_id, u_int group_id);
static void init_protocol_for_ready(struct MDSNETDATA_STR* dp);
static int init_net_para(struct MDSNETDATA_STR* dp, struct SYS_STRSTREAM* strp);
static void ModbusNet_InitYkYtBuf(struct DEVICEMOD_STR* dev_p);
static void init_dev_var(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p);
static void init_net_protocol_cfg(struct MDSNETDATA_STR* dp, char* p_net_ini);
static void init_net_protocol_basic(struct MDSNETDATA_STR* dp, char* p_net_ini);
static void init_net_protocol_datalen(struct MDSNETDATA_STR* dp, char* p_net_ini);
static void init_net_protocol_datachk(struct MDSNETDATA_STR* dp, char* p_net_ini);
static int init_dev_para(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SYS_STRSTREAM* strp);
static struct SOCKET_STR* ModbusNet_InitDevSocket(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p);
static struct SOCKET_STR* ModbusNet_FindSocketbyIP(struct MDSNETDATA_STR* dp, u_int ip);
static void ModbusNet_InitSocketBuf(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p);
static  int init_dev_Cfg(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, char* p_dev_ini);
static void ModbusNet_TaskMain(struct MDSNETDATA_STR* dp);
static void ModbusNet_SendTask(struct MDSNETDATA_NO_STR* dp);
static void ModbusNet_SocketCloseClm(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p, u_char cot);
static void ModbusNet_ProcDevMessage(struct MDSNETDATA_STR* dp, u_short dev_addr, struct EXT_ASDU* ext_asdu_p, u_short data_len);
static  int ModbusNet_FindDevbyAddr(struct MDSNETDATA_STR* dp, u_short addr);
static void ModbusNet_ProcAsdu21Message(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU* ext_asdu_p, u_short data_len);
static void ModbusNet_ProcAsdu10Message(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU* ext_asdu_p, u_short data_len);
static  int ModbusNet_ProcAsdu10Check(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, u_short data_len);
static  int ModbusNet_ProcAsdu10ChkYk(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, struct SOCKET_STR* socket_p);
static  int ModbusNet_ProcAsdu10ChkYt(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, struct SOCKET_STR* socket_p);
static void ModbusNet_YkYtClear(struct DEVICEMOD_STR* dev_p);
static void ModbusNet_YkYtBackRDB(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_short len, u_char cot);
static void dbg_out_infor(struct MDSNETDATA_STR* dp);
static void ModbusNet_PeriodChk(struct MDSNETDATA_STR* dp);
static void ModbusNet_PeriodChkDevcount(struct MDSNETDATA_STR* dp);
static void ModbusNet_PeriodChkSendState(struct MDSNETDATA_STR* dp);
static  int ModbusNet_DevYkCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, struct SOCKET_STR* socket_p, Netmdb_Yout_DATA* pYout);
static  int CodeReqYtCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, Netmdb_Yout_DATA* pYout, union UINT_FLOAT  uiVal, u_char* byData);
static  int ModbusNet_DevYtCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* pAsud10, struct SOCKET_STR* socket_p, Netmdb_Yout_DATA* pYout);
static  int ModbusNet_PeriodChkDevTimeCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p);
static  int ModbusNet_PeriodChkDevSynTimeCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p);
static Netmdb_Yout_DATA* Netmdb_GetYKTControlObj(struct DEVICEMOD_STR* dev_p, u_char entry, u_char type, u_char val);

static  int ModbusNet_SendCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, u_char* Cmdstr, char Cmdlen, char* Descstr);
static  int ModbusNet_SendYtCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, u_char* Cmdstr, char Cmdlen, char* Descstr);
static  int ModbusNet_SendDataClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, char* Descstr);
static  int ModbusNet_SendYtDataClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, u_char* sbuf, char len, char* Descstr);
static void ModbusNet_RecvDataProcess(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p, u_char* mes, u_int len);
static  int ModbusNet_CheckMessage(struct MDSNETDATA_STR* dp, u_char* mes, u_int length);
static void ModbusNet_ReceDataClm(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p);
static void ModbusNet_ClrSendPara(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p);
static void ModbusNet_ClrRecvPara(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p);
static void ModbusNet_DealYxClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_char len, Netmdb_FOR_DATA* pCommd);
static void ModbusNet_DealYcClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_char len, Netmdb_FOR_DATA* pCommd);
static void ModbusNet_DealYmClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_char len, Netmdb_FOR_DATA* pCommd);
static void ModbusNet_ConnectTask(struct MDSNETDATA_STR* dp);
static u_short ModbusNet_FrmChk(struct MDSNETDATA_STR* dp, u_char* buf, u_short length, u_char chkmode);
static u_short ModbusNet_FrmChkCrc(u_char* buf, u_short length);
static u_short ModbusNet_FrmChkSum(u_char* buf, u_short length);
static u_short ModbusNet_FrmChkXor(u_char* buf, u_short length);
static void ModbusNet_PrintDebugInf(struct MDSNETDATA_STR* dp, const char* format, ...);

static void ModbusNet_PrintConfigBasic(struct MDSNETDATA_STR* dp);
static void ModbusNet_PrintConfigProBasic(struct MDSNETDATA_STR* dp);
static void ModbusNet_PrintConfigProDataLen(struct MDSNETDATA_STR* dp);
static void ModbusNet_PrintConfigProDataChk(struct MDSNETDATA_STR* dp);
static void ModbusNet_PrintDevBasicCFG(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p);
static void ModbusNet_PrintDevSynTimeCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p);
extern struct  RDB_DATABASE_STR* Rdb_database_p;

extern  void* mdl_ModbusNetDev_init(struct SYS_STRSTREAM* strp, int type, u_int  app_id, u_int group_id)
{
    struct	MDSNETDATA_STR* dp;
    struct MDSNETDATA_NO_STR* ndp;
    //struct	SYS_TIME t;
    int 	errorno, ret;
    //u_char  second;
    char    pipename[64];
    int i;

    if (SYS_NET_PROTOCOL != type)
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 规约类型不符,程序即将退出 \n");
        sys_strclose(strp);
        sys_exitpro();
        return NULL;
    }

    dp = (struct MDSNETDATA_STR*)malloc(sizeof(struct MDSNETDATA_STR));

    if (NULL == dp)
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 主结构内存分配失败,程序即将退出 \n");
        sys_exitpro();
        return NULL;
    }

    init_protocol_para(dp, type, app_id, group_id);

    if (CM_ERROR == init_net_para(dp, strp))
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 以太网口%d初始化失败 \n", dp->con_no);
        sys_exitpro();
        return NULL;
    }

    if (CM_ERROR == sys_restore_ini_fp(strp))
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 复位组态指针失败 ");
        sys_exitpro();
        return NULL;
    }

    //	sprintf(pipename, "./ModbusNetDev_con%d", dp->con_no);
    //	pipeDevCreate(pipename, MAX_PIPE_NUM, MAX_MSG_LEN);
    //	dp->pipe_id=open(pipename,2,0);
    FBInitCircle(&dp->cc_id, MAX_PIPE_NUM);

    ret = SB_register(dp->app_id, dp->group_id, &errorno);
    if (ret < 0) {
        mdl_pro_printf("[标准网络modbus装置规约] 规约模块注册软总线失败, 错误编码=%d \n", errorno);
        sys_exitpro();
        return NULL;
    }
    //ret = SB_recv_register(dp->app_id, dp->task_id, SYS_PIPE_TYPE, dp->pipe_id, MAX_PIPE_NUM, MAX_MSG_LEN, &errorno);
    sprintf(pipename, "ModbusNetDev_con%d", dp->con_no);
    ret = SB_recv_register(dp->app_id, dp->task_id, SYS_PIPE_TYPE, &dp->cc_id, pipename, &errorno);
    if (ret < 0) {
        mdl_pro_printf("[标准网络modbus装置规约] 规约注册软总线接收模块失败, 错误编码=%d \n", errorno);
        sys_exitpro();
        return NULL;
    }

    init_protocol_for_ready(dp);
    //create thread
    ret = sys_thread_creat((void*)&ModbusNet_TaskMain, dp, 50000, PTHREAD_PRIORITY);
    if (ret < 0) {
        mdl_pro_printf("[标准网络modbus装置规约] 规约创建主任务失败. \n");
        sys_exitpro();
        return NULL;
    }
    ret = sys_thread_creat((void*)&ModbusNet_ConnectTask, dp, 10000, PTHREAD_PRIORITY);
    if (ret < 0) {
        mdl_pro_printf("[标准网络modbus装置规约] 规约创建连接任务失败. \n");
        sys_exitpro();
        return NULL;
    }

    //针对每个socket_p创建一个发送线程
    struct      SOCKET_STR* socket_p;
    socket_p = dp->SocketHead;
    i = 0;
    while (socket_p != NULL)
    {
        ndp = (struct MDSNETDATA_NO_STR*)malloc(sizeof(struct MDSNETDATA_NO_STR));
        ndp->dp = dp;
        i++;
        ndp->socket_p = socket_p;
        pthread_mutex_create(&socket_p->mSendMutex);

        ret = sys_thread_creat((void*)&ModbusNet_SendTask, ndp, 10000, PTHREAD_PRIORITY);
        if (ret < 0) {
            mdl_pro_printf("[标准网络modbus装置规约] 规约创建-%d发送任务失败. \n", i);
            sys_exitpro();
            return NULL;
        }
        socket_p = socket_p->next;
    }

    mdl_pro_printf("[标准网络modbus装置规约]:以太网口=%d，初始化成功 \n", dp->con_no);
    return NULL;
}

static void init_protocol_para(struct MDSNETDATA_STR* dp, int type, u_int  app_id, u_int group_id)
{
    SYS_INIT_PROTOCOL_PARA(dp, type, app_id, group_id);
}

static void init_protocol_for_ready(struct MDSNETDATA_STR* dp)
{
    struct  DEVICEMOD_STR* dev_p;
    struct	SB_HEAD sb_head;
    int     i;

    sb_head.source_app_id = dp->app_id;
    sb_head.source_task_id = 1;
    sb_head.destination_app_id = RDB_APP_ID;
    sb_head.destination_task_id = 1;

    sys_suspend_for_rdb(&sb_head);
    //	sys_suspend_for_htdb_ready (&sb_head);
    //	sys_suspend_for_dccu_ready (&sb_head);

    for (i = 0; i < dp->dev_num; i++)
    {
        dev_p = &dp->dev[i];
        rdb_proc_registerDevMsg(&sb_head, dp->app_id, dp->task_id, dev_p->dev_addr, 0);
    }
}

static int init_net_para(struct MDSNETDATA_STR* dp, struct SYS_STRSTREAM* strp)
{
    int		dev_ix, dev_addr;
    char* p_net_ini, * p;
    char	key[64], str[64];
    struct	DEVICEMOD_STR* dev_p;

    p_net_ini = (char*)malloc(MAX_INI_TXT_LEN);

    if (NULL == p_net_ini)
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 组态内存分配失败 ");

        return CM_ERROR;
    }

    if (CM_ERROR == sys_get_com_cfg(strp, p_net_ini, MAX_INI_TXT_LEN))
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 组态获取失败 ");

        free(p_net_ini);
        sys_restore_ini_fp(strp);
        return CM_ERROR;
    }

    if (sys_language_flag)	sprintf(key, "Address");
    else			sprintf(key, "地址");
    dp->con_no = sys_read_ini_int_var(key, p_net_ini, 0);
    dp->comm_status = RDB_RET_DISCONN;

    dp->SocketHead = NULL;
    dp->dev_num = 0;

    init_net_protocol_cfg(dp, p_net_ini);
    init_net_protocol_basic(dp, p_net_ini);
    init_net_protocol_datalen(dp, p_net_ini);
    init_net_protocol_datachk(dp, p_net_ini);

    if (sys_language_flag)	sprintf(str, "IED Number");
    else			sprintf(str, "装置数目");
    dp->dev_num = sys_read_ini_int_var(str, p_net_ini, 0);

    if (dp->dev_num > STD_MODBUSNET_MAX_DEV_NUM)
    {
        mdl_pro_printf("[标准网络modbus装置规约] 装置数目大于%d，强制为此数目", STD_MODBUSNET_MAX_DEV_NUM);
        dp->dev_num = STD_MODBUSNET_MAX_DEV_NUM;
    }

    p = strstr(p_net_ini, str);
    if (NULL == p)	return CM_ERROR;

    if (sys_language_flag)	sprintf(key, "Address");
    else			sprintf(key, "地址");

    for (dev_ix = 0; dev_ix < dp->dev_num; dev_ix++)
    {
        u_short dummyaddr;
        if (CM_ERROR == sys_read_ini_dev_addr(key, p, &dev_addr, dev_ix))
        {
            mdl_pro_printf("[标准网络modbus装置规约]:  读取装置地址失败  ");
            return CM_ERROR;
        }

        dev_p = &dp->dev[dev_ix];

        if (rdb_proc_get_map_addr(dev_addr, &dummyaddr) < 0)
        {
            return CM_ERROR;
        }

        init_dev_var(dp, dev_p);
        dev_p->dev_addr = dev_addr;
        dev_p->dummy_addr = dummyaddr;

        if (CM_ERROR == init_dev_para(dp, dev_p, strp))
            return CM_ERROR;

        ModbusNet_InitYkYtBuf(dev_p);
    }

    free(p_net_ini);
    return  CM_OK;
}

static void ModbusNet_InitYkYtBuf(struct DEVICEMOD_STR* dev_p)
{
    dev_p->CmdSave.cmd_step = YKYT_STEP_NULL;
    dev_p->CmdSave.cmd_type = CMD_TYPE_NULL;

    dev_p->CmdSave.addr = 0;
    dev_p->CmdSave.group = 0;
    dev_p->CmdSave.entry = 0;
    dev_p->CmdSave.action = 0;
    dev_p->CmdSave.YtValue = 0;

    dev_p->YkYtTimeout = 0;
}

static void init_dev_var(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p)
{
    dev_p->dev_ptr = 0;
    dev_p->dev_addr = 0;
    dev_p->dev_state = RDB_RET_DISCONN;
    dev_p->ipaddr = 0;
    dev_p->DevCommStopCount = 0;

    dev_p->YcHighwordAhead = CM_YES;
    dev_p->YcHighbyteAhead = CM_YES;
    dev_p->YmHighwordAhead = CM_YES;
    dev_p->YmHighbyteAhead = CM_YES;

    dev_p->SynTimeFig = CM_NO;

    dev_p->AskDataNum = 0;
    dev_p->bYcYxBing = 0;
    dev_p->bYkYtBing = 0;
    //dev_p->AskDataPtr = 0;
    //dev_p->iYcYxPierod = 0;

    dev_p->yc.GrpNum = 0;
    dev_p->yx.GrpNum = 0;
    dev_p->ym.GrpNum = 0;
    dev_p->yk.GrpNum = 0;
    dev_p->yt.GrpNum = 0;

    dev_p->socket_p = NULL;

    dev_p->pCmd_for_data = 0;
    dev_p->pYout_data = 0;

    dev_p->uP1Grp = 0;
    dev_p->uP1Item = 0;
    dev_p->uP2Grp = 0;
    dev_p->uP2Item = 0;
    dev_p->uGenStatGrp = 0;
    dev_p->uGenStatItem = 0;
    dev_p->uPRetGrp = 0;
    dev_p->uPRetGrp = 0;
    dev_p->uLogicPeriod = 0;
    dev_p->uLogicTimeCnt = 0;
    dev_p->uP1TimeCnt = 0;
    dev_p->fP1Tld = 0;
    dev_p->uP1Timeout = 0;
    /*dev_p->next=NULL ;*/
}

static void init_net_protocol_cfg(struct MDSNETDATA_STR* dp, char* p_net_ini)
{
    int     ret;
    char	enum_p[128], key[128];

    dp->RunMode = RUNMODE_RTU_TCP;
    dp->SevPort = 502;
    dp->TCPConnectSet = 2;
    dp->TCPDisconSet = 30 * 1000 / STD_MODBUSNET_TIMER_BASE;
    dp->AskTimeoutSet = 3 * 1000 / STD_MODBUSNET_TIMER_BASE;
    dp->comm_time = 9 * 1000 / STD_MODBUSNET_TIMER_BASE;
    dp->YkYtTimeset = 30 * 1000 / STD_MODBUSNET_TIMER_BASE;
    dp->SendDevStateSet = 10 * 1000 / STD_MODBUSNET_TIMER_BASE;
    dp->dbg_out_infor_set = 5 * 1000 / STD_MODBUSNET_TIMER_BASE;
    dp->DebugDisplay = CM_NO;
    dp->PeriodCmdTimeset = 25000; //25ms
    dp->WatiRecvTimeset = 20000; //20ms

    sprintf(key, "适用通信模式(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        if (strstr(enum_p, "普通点对点模式") != NULL)
        {
            dp->RunMode = RUNMODE_RTU_TCP;
        }
        else if (strstr(enum_p, "串口服务器模式") != NULL)
        {
            dp->RunMode = RUNMODE_SERVER_TCP;
        }
        else
        {
            dp->RunMode = RUNMODE_RTU_TCP;
        }
    }

    sprintf(key, "装置IP端口(WORD)");
    dp->SevPort = sys_read_ini_int_var(key, p_net_ini, 502);

    sprintf(key, "TCP连接周期(秒)(WORD)");
    dp->TCPConnectSet = sys_read_ini_int_var(key, p_net_ini, 2);

    sprintf(key, "命令发送周期(微秒)(INT)");
    dp->PeriodCmdTimeset = sys_read_ini_int_var(key, p_net_ini, 25000);

    sprintf(key, "等待接收超时(微秒)(INT)");
    dp->WatiRecvTimeset = sys_read_ini_int_var(key, p_net_ini, 20000);

    sprintf(key, "TCP连接超时中断(秒)(WORD)");
    dp->TCPDisconSet = sys_read_ini_int_var(key, p_net_ini, 30);
    dp->TCPDisconSet *= 1000ul;
    dp->TCPDisconSet /= STD_MODBUSNET_TIMER_BASE;

    sprintf(key, "报文接收超时(秒)(WORD)");
    dp->AskTimeoutSet = sys_read_ini_int_var(key, p_net_ini, 3);
    dp->AskTimeoutSet *= 1000ul;
    dp->AskTimeoutSet /= STD_MODBUSNET_TIMER_BASE;

    sprintf(key, "装置通讯中断超时(秒)(WORD)");
    dp->comm_time = sys_read_ini_int_var(key, p_net_ini, 9);
    dp->comm_time *= 1000ul;
    dp->comm_time /= STD_MODBUSNET_TIMER_BASE;

    sprintf(key, "遥控过程超时(秒)(WORD)");
    dp->YkYtTimeset = sys_read_ini_int_var(key, p_net_ini, 30);
    dp->YkYtTimeset *= 1000ul;
    dp->YkYtTimeset /= STD_MODBUSNET_TIMER_BASE;

    sprintf(key, "定时上送通讯状态(秒)(WORD)");
    dp->SendDevStateSet = sys_read_ini_int_var(key, p_net_ini, 10);
    dp->SendDevStateSet *= 1000;
    dp->SendDevStateSet /= STD_MODBUSNET_TIMER_BASE;
    dp->SendDevStateCount = 0;

    sprintf(key, "显示程序内部信息定时(秒)(WORD)");
    dp->dbg_out_infor_set = sys_read_ini_int_var(key, p_net_ini, 5);
    dp->dbg_out_infor_set *= 1000;
    dp->dbg_out_infor_set /= STD_MODBUSNET_TIMER_BASE;
    dp->dbg_out_infor_count = 0;
    dp->dbg_out_state = sys_can_disp_infor(SYS_NET_PROTOCOL, dp->con_no);

    sprintf(key, "显示文本定义数据处理信息(ENUM)");
    dp->DebugDisplay = sys_read_ini_enum_var(key, p_net_ini, yes_no_enum, 2);
}

static void init_net_protocol_basic(struct MDSNETDATA_STR* dp, char* p_net_ini)
{
    int		ret, value;
    char	enum_p[128], key[128];

    dp->basic.PosAddr = 6;
    dp->basic.PosFunc = 7;
    dp->basic.PosRecv = 7;

    sprintf(key, "地址码位置(相对首字节)(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        ret = sscanf(enum_p, "偏移%d个字节", &value);
        if (ret == 1) dp->basic.PosAddr = value;
    }

    sprintf(key, "功能码位置(相对首字节)(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        ret = sscanf(enum_p, "偏移%d个字节", &value);
        if (ret == 1) dp->basic.PosFunc = value;
    }

    if (dp->basic.PosFunc > dp->basic.PosAddr)
    {
        dp->basic.PosRecv = dp->basic.PosFunc;
    }
    else
    {
        dp->basic.PosRecv = dp->basic.PosAddr;
    }
}

static void init_net_protocol_datalen(struct MDSNETDATA_STR* dp, char* p_net_ini)
{
    int		ret, value;
    char	enum_p[128], key[128];
    u_char  PosRecv;

    dp->basic.DataNumAdd = 6;
    dp->basic.DataNumFig = CM_YES;
    dp->basic.DataNumFrm.NumPos = 4;
    dp->basic.DataNumFrm.NumByte = CM_YES;
    dp->basic.DataNumFrm.NumOrder = BYTEORDER_LITTLE;
    dp->basic.DataNumFrm.NumMode = TYPE_BYTE;

    sprintf(key, "应答报文附加长度字节数(WORD)");
    dp->basic.DataNumAdd = sys_read_ini_int_var(key, p_net_ini, 6);

    sprintf(key, "应答报文包含报文长度(ENUM)");
    dp->basic.DataNumFig = sys_read_ini_enum_var(key, p_net_ini, yes_no_enum, 2);

    sprintf(key, "应答报文长度位置(相对首字节)(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        ret = sscanf(enum_p, "偏移%d个字节", &value);
        if (ret == 1) dp->basic.DataNumFrm.NumPos = value;
    }

    sprintf(key, "应答报文长度占两个字节(ENUM)");
    dp->basic.DataNumFrm.NumByte = sys_read_ini_enum_var(key, p_net_ini, yes_no_enum, 2);

    sprintf(key, "应答报文长度字节顺序(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        if (strstr(enum_p, "从低到高") != NULL)
        {
            dp->basic.DataNumFrm.NumOrder = BYTEORDER_LITTLE;
        }
        else if (strstr(enum_p, "从高到低") != NULL)
        {
            dp->basic.DataNumFrm.NumOrder = BYTEORDER_BIG;
        }
        else
        {
            dp->basic.DataNumFrm.NumOrder = BYTEORDER_LITTLE;
        }
    }

    sprintf(key, "应答报文长度计算方式(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        if (strstr(enum_p, "按单字节") != NULL)
        {
            dp->basic.DataNumFrm.NumMode = TYPE_BYTE;
        }
        else if (strstr(enum_p, "按双字节") != NULL)
        {
            dp->basic.DataNumFrm.NumMode = TYPE_WORD;
        }
        else
        {
            dp->basic.DataNumFrm.NumMode = TYPE_BYTE;
        }
    }

    if (dp->basic.DataNumFig == CM_YES)
    {
        if (dp->basic.DataNumFrm.NumByte == CM_YES)
        {
            PosRecv = dp->basic.DataNumFrm.NumPos + 1;
        }
        else
        {
            PosRecv = dp->basic.DataNumFrm.NumPos;
        }

        if (PosRecv > dp->basic.PosRecv)
        {
            dp->basic.PosRecv = PosRecv;
        }
    }
}

static void init_net_protocol_datachk(struct MDSNETDATA_STR* dp, char* p_net_ini)
{
    int		ret, value;
    char	enum_p[128], key[128];


    dp->basic.TxChkFig = CM_NO;
    dp->basic.RxChkFig = CM_NO;
    dp->basic.DataChkFrm.ChkMode = CHKMODE_NULL;
    dp->basic.DataChkFrm.ChkBegin = 6;
    dp->basic.DataChkFrm.ChkEnd = 2;
    dp->basic.DataChkFrm.ChkPos = 1;
    dp->basic.DataChkFrm.ChkByte = TYPE_WORD;
    dp->basic.DataChkFrm.ChkOrder = BYTEORDER_LITTLE;

    sprintf(key, "校验发送报文(ENUM)");
    dp->basic.TxChkFig = sys_read_ini_enum_var(key, p_net_ini, yes_no_enum, 2);

    sprintf(key, "校验接收报文(ENUM)");
    dp->basic.RxChkFig = sys_read_ini_enum_var(key, p_net_ini, yes_no_enum, 2);

    sprintf(key, "报文校验模式(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        if (strstr(enum_p, "CRC模式") != NULL)
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_CRC;
        }
        else if (strstr(enum_p, "累加模式") != NULL)
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_SUM;
        }
        else if (strstr(enum_p, "异或模式") != NULL)
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_XOR;
        }
        else if (strstr(enum_p, "不校验、填充0000") != NULL)
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_NULL_0000;
        }
        else if (strstr(enum_p, "不校验、填充FFFF") != NULL)
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_NULL_FFFF;
        }
        else if (strstr(enum_p, "无校验码") != NULL)
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_NULL;
        }
        else
        {
            dp->basic.DataChkFrm.ChkMode = CHKMODE_NULL;
        }
    }

    sprintf(key, "校验开始位置(相对首字节)(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        ret = sscanf(enum_p, "偏移%d个字节", &value);
        if (ret == 1) dp->basic.DataChkFrm.ChkBegin = value;
    }

    sprintf(key, "校验结束位置(相对末字节)(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        ret = sscanf(enum_p, "偏移%d个字节", &value);
        if (ret == 1) dp->basic.DataChkFrm.ChkEnd = value;
    }

    sprintf(key, "校验码位置(相对末字节)(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        ret = sscanf(enum_p, "偏移%d个字节", &value);
        if (ret == 1) dp->basic.DataChkFrm.ChkPos = value;
    }

    sprintf(key, "校验码占两个字节(ENUM)");
    dp->basic.DataChkFrm.ChkByte = sys_read_ini_enum_var(key, p_net_ini, yes_no_enum, 2);

    sprintf(key, "校验码字节顺序(ENUM)");
    ret = sys_read_ini_str_var(key, p_net_ini, enum_p);
    if (ret >= 0)
    {
        if (strstr(enum_p, "从低到高") != NULL)
        {
            dp->basic.DataChkFrm.ChkOrder = BYTEORDER_LITTLE;
        }
        else if (strstr(enum_p, "从高到低") != NULL)
        {
            dp->basic.DataChkFrm.ChkOrder = BYTEORDER_BIG;
        }
        else
        {
            dp->basic.DataChkFrm.ChkOrder = BYTEORDER_LITTLE;
        }
    }
}

//读相关信息中的命令
static char* Netmdb_FetchForDataCmd(struct DEVICEMOD_STR* pDev, char* pSrcData, char* pParamName, u_char iType)
{
    char* pTemp = pSrcData;
    char* pTemp2;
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
                    Netmdb_FOR_DATA* pCommad = (Netmdb_FOR_DATA*)calloc(sizeof(Netmdb_FOR_DATA), 1);
                    memset(pCommad, 0, sizeof(Netmdb_FOR_DATA));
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
                    pDev->AskDataNum++;

                    if (pDev->pCmd_for_data) //命令加入队列
                    {
                        Netmdb_FOR_DATA* pHead = pDev->pCmd_for_data;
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
static char* Netmdb_FetchYoutCmd(struct DEVICEMOD_STR* pDev, char* pSrcData, char* pParamName, u_char iType)
{
    char* pTemp = pSrcData;
    char* pTemp2;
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
                    Netmdb_Yout_DATA* pCommad = (Netmdb_Yout_DATA*)calloc(sizeof(Netmdb_Yout_DATA), 1);
                    memset(pCommad, 0, sizeof(Netmdb_Yout_DATA));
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
                        Netmdb_Yout_DATA* pHead = pDev->pYout_data;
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

static int init_dev_para(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SYS_STRSTREAM* strp)
{
    int     ix, ret;
    char* p_dev_ini;
    char* pTemp;

    p_dev_ini = (char*)malloc(MAX_INI_TXT_LEN);
    if (NULL == p_dev_ini)
    {
        mdl_pro_printf("[标准网络modbus装置规约] 装置%d分配装置组态内存失败", dev_p->dev_addr);

        free(p_dev_ini);
        return CM_ERROR;
    }

    if (CM_ERROR == sys_get_dev_cfg(strp, dev_p->dev_addr, p_dev_ini, MAX_INI_TXT_LEN))
    {
        mdl_pro_printf("[标准网络modbus装置规约] 获取装置信息失败(addr = %d)  \n", dev_p->dev_addr);

        free(p_dev_ini);
        return CM_ERROR;
    }

    if (CM_ERROR == rdb_proc_get_protocol_infor(dev_p->dev_addr, "遥信", &dev_p->yx.GrpNum,
        dev_p->yx.grp, dev_p->yx.item, 10, STD_MODBUSNET_MAX_YX_GRP_NUM))
    {
        dev_p->yx.grp[0] = 0;
        dev_p->yx.GrpNum = 0;
        mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥信组号读取失败, 或无遥信条目", dev_p->dev_addr);
    }
    else
    {
        for (ix = 0; ix < dev_p->yx.GrpNum; ix++)
        {
            //dev_p->yx.SendFig[ix] = CM_YES ;
            dev_p->yx.state[ix] = (u_char*)malloc(dev_p->yx.item[ix]);
            if (NULL == dev_p->yx.state[ix])
            {
                mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥信内存分配失败", dev_p->dev_addr);
                free(p_dev_ini);
                return CM_ERROR;
            }
            memset(dev_p->yx.state[ix], 0, dev_p->yx.item[ix]);
        }
    }
    dev_p->yc.GrpNum = rdb_get_dev_group(dev_p->dev_addr, "遥测"
        , dev_p->yc.group_data, STD_MODBUSNET_MAX_YC_GRP_NUM);
    if (dev_p->yc.GrpNum <= 0)
    {
        //dev_p->yc.grp[0]=0;
        dev_p->yc.GrpNum = 0;
        mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥测组号读取失败, 或无遥测条目", dev_p->dev_addr);
    }
    else
    {
        for (ix = 0; ix < dev_p->yc.GrpNum; ix++)
        {
            dev_p->yc.state[ix] = (float*)malloc(dev_p->yc.group_data[ix]->element_num * sizeof(float));
            if (NULL == dev_p->yc.state[ix])
            {
                mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥测内存分配失败", dev_p->dev_addr);
                free(p_dev_ini);
                return CM_ERROR;
            }
            memset(dev_p->yc.state[ix], 0, dev_p->yc.group_data[ix]->element_num * sizeof(float));
        }
    }
    dev_p->ym.GrpNum = rdb_get_dev_group(dev_p->dev_addr, "遥脉"
        , dev_p->ym.group_data, STD_MODBUSNET_MAX_YM_GRP_NUM);
    if (dev_p->ym.GrpNum <= 0)
    {
        dev_p->ym.GrpNum = 0;
        mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥脉组号读取失败, 或无遥脉条目", dev_p->dev_addr);
    }

    if (CM_ERROR == rdb_proc_get_protocol_infor(dev_p->dev_addr, "遥控", &dev_p->yk.GrpNum,
        dev_p->yk.grp, dev_p->yk.item, 80, STD_MODBUSNET_MAX_YK_GRP_NUM))
    {
        dev_p->yk.grp[0] = 0;
        dev_p->yk.GrpNum = 0;
        mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥控组号读取失败, 或无遥控条目", dev_p->dev_addr);
    }


    if (CM_ERROR == rdb_proc_get_protocol_infor(dev_p->dev_addr, "遥调", &dev_p->yt.GrpNum,
        dev_p->yt.grp, dev_p->yt.item, 90, STD_MODBUSNET_MAX_YT_GRP_NUM))
    {
        dev_p->yt.grp[0] = 0;
        dev_p->yt.GrpNum = 0;
        mdl_pro_printf("[标准网络modbus装置规约] 装置%d遥调组号读取失败, 或无遥调条目", dev_p->dev_addr);
    }
    //pTemp = strstr(p_dev_ini, "[相关信息]");

    ret = init_dev_Cfg(dp, dev_p, p_dev_ini);
    if (ret < 0)
    {
        mdl_pro_printf("[标准网络modbus装置规约]: 装置(%d)基本参数初始化失败", dev_p->dev_addr);
        free(p_dev_ini);
        return CM_ERROR;
    }

    pTemp = strstr(p_dev_ini, "[可变信息2]");
    pTemp = Netmdb_FetchForDataCmd(dev_p, pTemp, "遥信命令", 1);
    pTemp = Netmdb_FetchForDataCmd(dev_p, pTemp, "遥测命令", 2);
    pTemp = Netmdb_FetchForDataCmd(dev_p, pTemp, "遥脉命令", 3);
    pTemp = Netmdb_FetchYoutCmd(dev_p, pTemp, "遥控命令", 1);
    pTemp = Netmdb_FetchYoutCmd(dev_p, pTemp, "遥调命令", 2);
    dev_p->pCur_req = dev_p->pCmd_for_data;
    free(p_dev_ini);


    return CM_OK;
}

static struct SOCKET_STR* ModbusNet_InitDevSocket(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p)
{
    struct      SOCKET_STR* socket_p, * socket_tmp1, * socket_tmp2;
    u_int       ip;

    ip = dev_p->ipaddr;
    socket_tmp1 = ModbusNet_FindSocketbyIP(dp, ip);
    if (socket_tmp1 != NULL)
    {
        socket_tmp1->DevLink[socket_tmp1->DevNum] = dev_p;
        socket_tmp1->DevNum++;
        return socket_tmp1;
    }
    else
    {
        socket_p = (struct SOCKET_STR*)malloc(sizeof(struct  SOCKET_STR));
        if (socket_p == NULL)
        {
            mdl_pro_printf("[标准网络modbus装置规约]: malloc Socket memory err!\n");
            return NULL;
        }

        socket_p->SockIp = ip;
        socket_p->DataNumber = 0;
        socket_p->DevNum = 1;
        socket_p->DevPtr = -1;
        socket_p->DevLink[0] = dev_p;
        socket_p->next = NULL;
        ModbusNet_InitSocketBuf(dp, socket_p);

        if (dp->SocketHead == NULL)
        {
            dp->SocketHead = socket_p;
        }
        else
        {
            socket_tmp2 = dp->SocketHead;
            while (socket_tmp2->next != NULL)
            {
                socket_tmp2 = socket_tmp2->next;
            }
            socket_tmp2->next = socket_p;
        }

        return socket_p;
    }
}

static struct SOCKET_STR* ModbusNet_FindSocketbyIP(struct MDSNETDATA_STR* dp, u_int ip)
{
    struct  SOCKET_STR* socket_p;

    socket_p = dp->SocketHead;
    while (socket_p != NULL)
    {
        if (socket_p->SockIp == ip)
        {
            return socket_p;
        }
        socket_p = socket_p->next;
    }

    return NULL;
}

static void ModbusNet_InitSocketBuf(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p)
{
    socket_p->SockId = -1;
    socket_p->SockFig = CM_NO;
    socket_p->SockTimeout = 0;
    socket_p->SockErrNum = 0;
    socket_p->SockDev = NULL;
    socket_p->save.addr = 0;
    socket_p->save.func = 0;

    socket_p->dev_yk = NULL;
    socket_p->YkYtFig = SEND_STEP_NULL;

    socket_p->AskTimeoutCount = 0;
    socket_p->RecvDataLen = 0;
    socket_p->RecvLen = 0;
    socket_p->RecvHeadFig = CM_NO;
    socket_p->DevPtr = 0;
    socket_p->mSendBuffStr.write = 0;
    socket_p->mSendBuffStr.read = 0;
    memset(socket_p->RecvBuf, 0, MAX_NET_RECV_BUF_LEN);
}

static  int init_dev_Cfg(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, char* p_dev_ini)
{
    struct  SOCKET_STR* socket_p;
    char     key[128];

    sprintf(key, "装置IP地址1(STRING)");
    if (CM_ERROR == sys_read_ini_ip_addr(key, p_dev_ini, &dev_p->ipaddr))
    {
        mdl_pro_printf("[标准网络modbus装置规约] 读取装置%d的IP地址失败", dev_p->dev_addr);
        return -1;
    }

    socket_p = ModbusNet_InitDevSocket(dp, dev_p);
    if (socket_p == NULL)
    {
        return -1;
    }
    else
    {
        dev_p->socket_p = socket_p;
    }

    sprintf(key, "遥测浮点入库(ENUM)");
    dev_p->YcValueType = sys_read_ini_enum_var(key, p_dev_ini, &yes_no_enum[0], MODE_RANGE(yes_no_enum));

    sprintf(key, "遥测高字在前(ENUM)");
    dev_p->YcHighwordAhead = sys_read_ini_enum_var(key, p_dev_ini, &yes_no_enum[0], MODE_RANGE(yes_no_enum));
    sprintf(key, "遥测高字节在前(ENUM)");
    dev_p->YcHighbyteAhead = sys_read_ini_enum_var(key, p_dev_ini, &yes_no_enum[0], MODE_RANGE(yes_no_enum));
    sprintf(key, "遥脉高字在前(ENUM)");
    dev_p->YmHighwordAhead = sys_read_ini_enum_var(key, p_dev_ini, &yes_no_enum[0], MODE_RANGE(yes_no_enum));
    sprintf(key, "遥脉高字节在前(ENUM)");
    dev_p->YmHighbyteAhead = sys_read_ini_enum_var(key, p_dev_ini, &yes_no_enum[0], MODE_RANGE(yes_no_enum));


    sprintf(key, "功率指令1组号(WORD)");
    dev_p->uP1Grp = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率指令1条目号(WORD)");
    dev_p->uP1Item = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率指令2组号(WORD)");
    dev_p->uP2Grp = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率指令2条目号(WORD)");
    dev_p->uP2Item = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "停机指令组号(WORD)");
    dev_p->uGenStopGrp = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "停机指令条目号(WORD)");
    dev_p->uGenStopItem = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "机组状态组号(WORD)");
    dev_p->uGenStatGrp = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "机组状态条目号(WORD)");
    dev_p->uGenStatItem = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率反馈组号(WORD)");
    dev_p->uPRetGrp = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率反馈条目号(WORD)");
    dev_p->uPRetItem = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "判断周期(秒)(WORD)");
    dev_p->uLogicPeriod = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率指令1限值(千瓦)(FLOAT)");
    dev_p->fP1Tld = sys_read_ini_float_var(key, p_dev_ini, 0);
    sprintf(key, "功率指令1超时时间(秒)(WORD)");
    dev_p->uP1Timeout = sys_read_ini_int_var(key, p_dev_ini, 0);
    sprintf(key, "功率指令1厂站地址(WORD)");
    dev_p->uP1DevAddr = sys_read_ini_int_var(key, p_dev_ini, 0);

    return 0;
}

static void ModbusNet_SendTask(struct MDSNETDATA_NO_STR* ndp)
{
    struct MDSNETDATA_STR* dp = ndp->dp;
    int rptr, wptr, i;
    int index;
    struct SOCKET_STR* socket_p;
    char buf[YX_PER_SEND_BUFF_LEN];
    int len;
    int ret;
    char msg_buf[MAX_MSG_LEN];
    fd_set      fds;
    int         width;
    struct      timeval w_t;
    struct      DEVICEMOD_STR* dev_p;
    u_char      dataLen;
    char* dbuf;
    while (1)
    {
        socket_p = ndp->socket_p;
        pthread_mutex_take(&socket_p->mSendMutex);
        rptr = socket_p->mSendBuffStr.read;
        wptr = socket_p->mSendBuffStr.write;
        if (rptr == wptr)
        {
            pthread_mutex_give(&socket_p->mSendMutex);
            usleep(3000);
            continue;
        }

        index = socket_p->mSendBuffStr.read++;
        if (socket_p->mSendBuffStr.read >= YT_SENDBUF_NUM)
            socket_p->mSendBuffStr.read = 0;
        len = socket_p->mSendBuffStr.ilen[index];
        dev_p = socket_p->mSendBuffStr.dev_p[index];
        memcpy(buf, socket_p->mSendBuffStr.sbuf[index], len);
        socket_p->DataNumber++;
        buf[0] = MSB(socket_p->DataNumber);
        buf[1] = LSB(socket_p->DataNumber);
        pthread_mutex_give(&socket_p->mSendMutex);
        if (len <= 0) {
            ModbusNet_PrintDebugInf(dp, "dev_addr=%d 发送缓存长度为0, 返回.\n", socket_p->mSendBuffStr.dev_p[index]->dev_addr);
            continue;
        }
#ifdef _UDP_DEBUG_MODBUSNET_PRINTF_
        sprintf(dp->udpbuf, "22\n");
        sendto(dp->hUdpsk, dp->udpbuf, strlen(dp->udpbuf), 0, (struct sockaddr*)&dp->tUdpAddr, sizeof(struct sockaddr_in));
#endif
        ret = sys_tcp_send_data(socket_p->SockId, buf, len, dp->con_no, socket_p->SockIp, 0xffffffff, socket_p->mSendBuffStr.dev_p[index]->dev_addr);
        board_send_net_watch_data(buf, len, TCP_DATA, TX_DIR, dp->con_no, 0xffffffff, socket_p->SockIp, 0xff);
        if (buf[dp->basic.PosFunc] == 0x06 ||  buf[dp->basic.PosFunc] == 0x10)
            show_hexmsg("yt-06|10", buf, len);

        if (ret == -1)
        {
            socket_p->SockErrNum++;
            if (socket_p->SockErrNum >= TCP_SENDERR_MAX_NUM) {
                ModbusNet_SocketCloseClm(dp, socket_p, TCP_CLOSE_SENDERR);
            }

            ModbusNet_PrintDebugInf(dp, "CM_ERROR: TCP数据发送出错(%d).\n", socket_p->SockErrNum);
            continue;
        }
        else
        {
            socket_p->SockErrNum = 0;
            //等到发送回复
            FD_ZERO(&fds);
            if ((socket_p->SockFig == CM_YES) && (socket_p->SockId >= 0))
            {
                FD_SET(socket_p->SockId, &fds);
            }
            else
                continue;
            width = socket_p->SockId + 1;
            //w_t.tv_sec = dp->AskTimeoutSet * STD_MODBUSNET_TIMER_BASE / 1000;
            w_t.tv_sec = 0;
            w_t.tv_usec = dp->WatiRecvTimeset;

            ret = select(width, &fds, NULL, NULL, &w_t);
            if (ret > 0)
            {
                if (FD_ISSET(socket_p->SockId, &fds))
                {
                    
                    len = recv(socket_p->SockId, msg_buf, MAX_MSG_LEN, 0);
                    if (len > 0)
                    {
                        board_send_net_watch_data(msg_buf, len, TCP_DATA, RX_DIR, dp->con_no, 0xffffffff, socket_p->SockIp, 0xff);

                        //show_hexmsg("recv msg:", msg_buf, len);
                        ret = ModbusNet_CheckMessage(dp, msg_buf, len);
                        if (ret == 0)
                        {
                            socket_p->SockTimeout = 0;

                            if (dev_p->dummy_addr != msg_buf[dp->basic.PosAddr])
                            {
                                //dev_p->dev_state = RDB_RET_DISCONN;
                                //发送的报文和接收的报文序号不一致
                                printf("sendno=%d recv_no=%d\n", socket_p->DataNumber, msg_buf[0] * 256 + msg_buf[1]);
                                ModbusNet_PrintDebugInf(dp, "接收报文地址(%d)与装置地址(%d)不匹配(IP=%d.%d.%d.%d).\n", socket_p->save.addr, dev_p->dev_addr, (u_char)(socket_p->SockIp >> 24), (u_char)(socket_p->SockIp >> 16), (u_char)(socket_p->SockIp >> 8), (u_char)(socket_p->SockIp));
                                for (i = 0; i < socket_p->DevNum; i++)
                                {
                                    if (socket_p->DevLink[i]->dummy_addr == msg_buf[dp->basic.PosAddr])
                                    {
                                        dev_p = socket_p->DevLink[i];
                                        break;
                                    }
                                }

                                if(i == socket_p->DevNum)
                                    continue;
                            }

                            dev_p->DevCommStopCount = 0;
                            dev_p->dev_state = RDB_RET_NORMAL;

                            //遥调不处理
                            Netmdb_Yout_DATA* pYout = dev_p->pYout_data;
                            for (i = 0; pYout; pYout = pYout->pNext, i++)
                            {
                                if (pYout->fun == msg_buf[dp->basic.PosRecv])
                                {
                                    pYout->askFlag = 0;
                                    continue;
                                }
                            }
#ifdef _UDP_DEBUG_MODBUSNET_PRINTF_
                            sprintf(dp->udpbuf, "333\n");
                            sendto(dp->hUdpsk, dp->udpbuf, strlen(dp->udpbuf), 0, (struct sockaddr*)&dp->tUdpAddr, sizeof(struct sockaddr_in));
#endif
                            Netmdb_FOR_DATA* pCommd = dev_p->pCmd_for_data;
                            for (i = 0; pCommd; pCommd = pCommd->pNext, i++)
                            {
                                //比较寄存器个数
                                if (pCommd->fun == msg_buf[dp->basic.PosRecv] &&
                                    (msg_buf[dp->basic.PosRecv + 1] == pCommd->words * 2))
                                {
                                    dataLen = len - dp->basic.PosRecv;
                                    dbuf = &msg_buf[dp->basic.PosRecv];
                                    switch (pCommd->type)
                                    {
                                    case 1:
                                        ModbusNet_DealYxClm(dp, dev_p, dbuf, dataLen, pCommd);
                                        break;
                                    case 2:
                                        ModbusNet_DealYcClm(dp, dev_p, dbuf, dataLen, pCommd);
                                        break;
                                    case 3:
                                        ModbusNet_DealYmClm(dp, dev_p, dbuf, dataLen, pCommd);
                                        break;
                                    default:
                                        ModbusNet_PrintDebugInf(dp, "**未知报文类型**.\n");
                                        break;
                                    }
                                    pCommd->askFlag = 0;
                                    dev_p->bYcYxBing = 0;
                                    socket_p->AskTimeoutCount = 0;
                                    break;
                                }
                            }
                            ModbusNet_ClrSendPara(dp, socket_p);
                        }
                    }
                    else
                    {
                        ModbusNet_SocketCloseClm(dp, socket_p, TCP_CLOSE_REMOTE);
                    }
                }
            }
            else if (ret == 0)
            {
                //dev_p->dev_state = RDB_RET_DISCONN;
            }
            else 
            {
                ModbusNet_SocketCloseClm(dp, socket_p, TCP_CLOSE_REMOTE);
            }
        }

        socket_p->AskTimeoutCount = 0;
        socket_p->SockDev = socket_p->mSendBuffStr.dev_p[index];
        socket_p->save.addr = buf[dp->basic.PosAddr];
        socket_p->save.func = buf[dp->basic.PosFunc];

        usleep(3000);
    }
}

static void ModbusNet_TaskMain(struct MDSNETDATA_STR* dp)
{
    struct      RDB_RESP_DATA* rdb_resp_data_p;
    struct      SOFT_BUS_HEAD* sb_head;
    struct      EXT_HEAD* ext_head_p;
    int         len;
    int         msg_head_id;
    u_short     data_len, dev_addr;
    char        msg_buf[MAX_MSG_LEN];

    struct timeval oldTval;
    struct timeval w_t;
    sys_get_tval(&oldTval);

#ifdef _UDP_DEBUG_MODBUSNET_PRINTF_
    dp->hUdpsk = socket(AF_INET, SOCK_DGRAM, 0);
    memset((char*)&dp->tUdpAddr, 0, sizeof(struct sockaddr_in));
    dp->tUdpAddr.sin_family = AF_INET;
    dp->tUdpAddr.sin_port = htons(6003);
    dp->tUdpAddr.sin_addr.s_addr = inet_addr("192.168.0.212");
#endif

    while (1)
    {

#ifdef _FORLINX_PLF
        if (sys_wdt_fd > 0)
            sys_keepalive_wdt(sys_wdt_fd);
#endif
        
        len = FBReadElement(&dp->cc_id, msg_buf, MAX_MSG_LEN);
        for (; len > 0; len = FBReadElement(&dp->cc_id, msg_buf, MAX_MSG_LEN))
        {
            //show_hexmsg("yt:", msg_buf, len);
            msg_head_id = msg_buf[0] * 0x1000000 + msg_buf[1] * 0x10000 + msg_buf[2] * 0x100 + msg_buf[3];
            switch (msg_head_id)
            {
            case   	0x68686868:
                sb_head = (struct  SOFT_BUS_HEAD*)msg_buf;
                if (sb_head->source_app_id == RDB_APP_ID)
                {
                    rdb_resp_data_p = (struct RDB_RESP_DATA*)&msg_buf[sizeof(struct SOFT_BUS_HEAD)];
                    switch (NTOHL(rdb_resp_data_p->interface_id))
                    {
                    case RDB_PROC_DISPATCH_TOP:
                    case RDB_PROC_REGISTER_DEVMSG:
                        data_len = NTOHS(rdb_resp_data_p->resp.dev_msg.len);
                        ext_head_p = (struct EXT_HEAD*)rdb_resp_data_p->resp.dev_msg.buf;
                        dev_addr = (ext_head_p->destination_dev_addr[0] << 8) | (ext_head_p->destination_dev_addr[1]);
                        ModbusNet_ProcDevMessage(dp, dev_addr, (struct EXT_ASDU*)ext_head_p, data_len);
                        break;
                    default:
                        break;
                    }
                }
                break;
            default:
                break;
            }
        }
        sys_get_tval(&w_t);
        if (sys_bigger_tval(&w_t, &oldTval))//周期任务
        {
            oldTval = sys_add_tvalUs(&w_t, dp->PeriodCmdTimeset);
            ModbusNet_PeriodChk(dp);
        }
        usleep(3000);
    }

    return;
}

static void ModbusNet_SocketCloseClm(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p, u_char cot)
{
    u_int   ip;
    int     i;

    ip = socket_p->SockIp;

    if (cot == TCP_CLOSE_SENDERR)
    {
        ModbusNet_PrintDebugInf(dp, "关闭TCP连接(远方IP=%d.%d.%d.%d),原因:TCP数据连续发送错误%d次.\n", (u_char)(ip >> 24), (u_char)(ip >> 16), (u_char)(ip >> 8), (u_char)(ip), TCP_SENDERR_MAX_NUM);
    }
    if (cot == TCP_CLOSE_REMOTE)
    {
        ModbusNet_PrintDebugInf(dp, "关闭TCP连接(远方IP=%d.%d.%d.%d),原因:被远方关闭.\n", (u_char)(ip >> 24), (u_char)(ip >> 16), (u_char)(ip >> 8), (u_char)(ip));
    }
    if (cot == TCP_CLOSE_RUNSTANDBY)
    {
        ModbusNet_PrintDebugInf(dp, "关闭TCP连接(远方IP=%d.%d.%d.%d),原因:本侧降为备机运行.\n", (u_char)(ip >> 24), (u_char)(ip >> 16), (u_char)(ip >> 8), (u_char)(ip));
    }
    if (cot == TCP_CLOSE_TIMEOUT)
    {
        ModbusNet_PrintDebugInf(dp, "关闭TCP连接(远方IP=%d.%d.%d.%d),原因:连接超时无响应.\n", (u_char)(ip >> 24), (u_char)(ip >> 16), (u_char)(ip >> 8), (u_char)(ip));
    }

    if (socket_p->SockId >= 0) {
        ts_close(socket_p->SockId);
    }

    ModbusNet_InitSocketBuf(dp, socket_p);

    for (i = 0; i < dp->dev_num; i++)
    {
        struct  DEVICEMOD_STR* dev_p = &dp->dev[i];
        if (dp->dev[i].socket_p == socket_p)
        {
            dp->dev[i].dev_state = RDB_RET_DISCONN;

            if (dev_p->CmdSave.cmd_step != YKYT_STEP_NULL)
            {
                ModbusNet_YkYtClear(dev_p);
            }
        }
    }

    return;
}

static void ModbusNet_ProcDevMessage(struct MDSNETDATA_STR* dp, u_short dev_addr, struct EXT_ASDU* ext_asdu_p, u_short data_len)
{
    struct  DEVICEMOD_STR* dev_p;
    int     ret;

    ret = ModbusNet_FindDevbyAddr(dp, dev_addr);
    if (ret == -1)
    {
        sys_disp_data(SYS_NET_PROTOCOL, dp->con_no, dev_addr, " **装置地址未能找到**", CM_NO);
        return;
    }
    dev_p = &dp->dev[ret];

    sys_disp_data(SYS_NET_PROTOCOL, dp->con_no, ext_asdu_p->asdu_type, " ******接收到软报文asdu", CM_NO);
    sys_disp_buf(SYS_NET_PROTOCOL, dp->con_no, (u_char*)&ext_asdu_p->asdu_type, sizeof(struct ASDU10), "报文", CM_NO);

    switch (ext_asdu_p->asdu_type)
    {
    case 21:
        ModbusNet_ProcAsdu21Message(dp, dev_p, ext_asdu_p, data_len);
        break;
    case 10:
        ModbusNet_ProcAsdu10Message(dp, dev_p, ext_asdu_p, data_len);
        break;
    default:
        break;
    }
}

static  int ModbusNet_FindDevbyAddr(struct MDSNETDATA_STR* dp, u_short addr)
{
    int     i;

    for (i = 0; i < dp->dev_num; i++)
    {
        if (dp->dev[i].dev_addr == addr)
        {
            return i;
        }
    }

    return -1;
}

static void ModbusNet_ProcAsdu21Message(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU* ext_asdu_p, u_short data_len)
{
    struct  EXT_ASDU21* ext_asdu21_p;

    ext_asdu21_p = (struct EXT_ASDU21*)ext_asdu_p;

    if (0xfe == ext_asdu21_p->fun && 0xf0 == ext_asdu21_p->inf)
    {
        sys_disp_data(SYS_NET_PROTOCOL, dp->con_no, dev_p->dev_addr, " -->软总线召唤组标题", CM_NO);
        sys_send_group_desc
        (
            &dp->sb_head, &ext_asdu21_p->head,
            dev_p->dev_addr, 0, ext_asdu21_p->RII,
            S_READ_CMD_VALID_CODE,
            NULL,
            SYS_NET_PROTOCOL,
            dp->con_no
        );
    }
}

static void ModbusNet_ProcAsdu10Message(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU* ext_asdu_p, u_short data_len)
{
    struct  EXT_ASDU10* asdu_p;
    //int     ret;
    //u_char  cot;

    asdu_p = (struct EXT_ASDU10*)ext_asdu_p;
    ModbusNet_ProcAsdu10Check(dp, dev_p, asdu_p, data_len);
    //if (ret==0)            /*命令加入链表等待执行*/
    //{
    //    memcpy(dev_p->YkYt_save, (u_char *)ext_asdu_p, data_len) ;
    //	dev_p->YkYt_len = data_len;
    //    return ;
    //}

    ModbusNet_YkYtBackRDB(dp, dev_p, (u_char*)ext_asdu_p, data_len, ext_asdu_p->cot);
}

static  int ModbusNet_ProcAsdu10Check(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, u_short data_len)
{
    struct      SOCKET_STR* socket_p;
    int         ret;
    u_short     dev_addr;
    u_char      group;

    dev_addr = dev_p->dev_addr;
    group = asdu_p->GIN[0];

    if (dev_p->dev_state != RDB_RET_NORMAL)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 装置(%d)不通, 失败.\n", dev_addr);
        return -1;
    }

    //socket_p=ModbusNet_FindSocketbyIP(dp, dev_p->ipaddr);
    socket_p = dev_p->socket_p;
    if (socket_p == NULL)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 根据装置(%d)IP找不到SOCKET链, 失败.\n", dev_addr);
        return -1;
    }
    if (socket_p->SockFig != CM_YES)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 装置(%d)的SOCKET连接无效, 失败.\n", dev_addr);
        return -1;
    }

    if ((dev_p->yk.GrpNum != 0) && (dev_p->yk.grp[0] == group))
    {
        ret = ModbusNet_ProcAsdu10ChkYk(dp, dev_p, asdu_p, socket_p);
        return (ret);
    }

    if ((dev_p->yt.GrpNum != 0) && (dev_p->yt.grp[0] == group))
    {
        ret = ModbusNet_ProcAsdu10ChkYt(dp, dev_p, asdu_p, socket_p);
        return (ret);
    }

    ModbusNet_PrintDebugInf(dp, "实时库命令, 命令过程未知 失败.\n");
    return -1;
}

static Netmdb_Yout_DATA* Netmdb_GetYKTControlObj(struct DEVICEMOD_STR* dev_p, u_char entry, u_char type, u_char val)
{
    Netmdb_Yout_DATA* pTmpCtrl = dev_p->pYout_data;
    for (; pTmpCtrl; pTmpCtrl = pTmpCtrl->pNext)
    {
        if (pTmpCtrl->type != type)
            continue;
        if (type == 1) //遥控
        {
            if (pTmpCtrl->iItemNo == entry)
            {
                if ((pTmpCtrl->iItemFlag == 0x7F)
                    || (pTmpCtrl->iItemFlag == val)) {
                    return pTmpCtrl;
                }
            }
        }
        else if (type == 2) //遥调
        {
            //特殊处理，3个遥调值同时发送
            if (pTmpCtrl->iItemFlag == 22)
            {
                if ((entry == pTmpCtrl->iItemNo) ||
                    (entry == (pTmpCtrl->iItemNo + 1)) ||
                    (entry == (pTmpCtrl->iItemNo + 2)))
                {
                    pTmpCtrl->entry = entry;
                    return pTmpCtrl;
                }
            }
            else
            {
                if (pTmpCtrl->iItemNo == entry) {
                    return pTmpCtrl;
                }
            }
        }
    }
    return NULL;
}


static  int ModbusNet_ProcAsdu10ChkYk(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, struct SOCKET_STR* socket_p)
{
    u_short dev_addr;
    u_char  group, entry;

    dev_addr = dev_p->dev_addr;
    group = asdu_p->GIN[0];
    entry = asdu_p->GIN[1];

    if (entry > dev_p->yk.item[0])
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥控条目号(%d)大于装置(%d)遥控条目(%d), 失败.\n", entry, dev_addr, dev_p->yk.item[0]);
        return -1;
    }

    if (0xfe == asdu_p->fun && 0xf9 == asdu_p->inf)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥控选择(%d-%d-%d).\n", dev_addr, group, entry);
        Netmdb_Yout_DATA* pYout = Netmdb_GetYKTControlObj(dev_p, entry, 1, asdu_p->GID[0]);
        if (pYout) {//肯定响应
            asdu_p->cot = 44;
            printf("遥控选择肯定...addr=%d, ov=%d,cv=%d \n", pYout->iAddr, pYout->iOpenVal, pYout->iCloseVal);
        }
        else {//否定响应
            asdu_p->cot = 41;
            printf("遥控选择否定...group=%d,entry=%d, ext_asdu10_p->GID[0]=%d \n", group, entry, asdu_p->GID[0]);
        }
    }
    else if (0xfe == asdu_p->fun && 0xfa == asdu_p->inf)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥控执行(%d-%d-%d).\n", dev_addr, group, entry);
        Netmdb_Yout_DATA* pYout = Netmdb_GetYKTControlObj(dev_p, entry, 1, asdu_p->GID[0]);
        if (pYout) {//肯定响应
            //ModbusNet_DevYkCmd(dp, socket_p->dev_yk, asdu_p, socket_p, pYout);
            ModbusNet_DevYkCmd(dp, dev_p, asdu_p, socket_p, pYout);
            asdu_p->cot = 44;
            printf("遥控执行肯定...addr=%d, ov=%d,cv=%d \n", pYout->iAddr, pYout->iOpenVal, pYout->iCloseVal);
        }
        else {//否定响应
            asdu_p->cot = 41;
            printf("遥控执行否定...group=%d,entry=%d, ext_asdu10_p->GID[0]=%d \n", group, entry, asdu_p->GID[0]);
        }
        return 0;
    }
    else if (0xfe == asdu_p->fun && 0xfb == asdu_p->inf)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥控撤消(%d-%d-%d).\n", dev_addr, group, entry);
        return 1;
    }
    else
    {
        ModbusNet_PrintDebugInf(dp, "实时库命令, 遥控命令fun-inf(%d-%d)未定义 失败.\n", dev_addr, asdu_p->fun, asdu_p->inf);
        return -1;
    }
    return 0;
}

static  int ModbusNet_ProcAsdu10ChkYt(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, struct SOCKET_STR* socket_p)
{
    u_short dev_addr;
    u_char  group, entry;

    dev_addr = dev_p->dev_addr;
    group = asdu_p->GIN[0];
    entry = asdu_p->GIN[1];

    if (entry > dev_p->yt.item[0])
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥调条目号(%d)大于装置(%d)遥调条目(%d), 失败.\n", entry, dev_addr, dev_p->yt.item[0]);
        return -1;
    }

    if (0xfe == asdu_p->fun && 0xf9 == asdu_p->inf)
    {
        Netmdb_Yout_DATA* pYout = Netmdb_GetYKTControlObj(dev_p, entry, 2, asdu_p->GID[0]);
        if (pYout) {//肯定响应
            asdu_p->cot = 44;
            printf("遥调选择肯定...addr=%d, ov=%d,cv=%d \n", pYout->iAddr, pYout->iOpenVal, pYout->iCloseVal);
        }
        else {//否定响应
            asdu_p->cot = 41;
            printf("遥调选择否定...group=%d,entry=%d, ext_asdu10_p->GID[0]=%d \n", group, entry, asdu_p->GID[0]);
        }
    }
    else if (0xfe == asdu_p->fun && 0xfa == asdu_p->inf)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥调执行(对象:%d-%d-%d 数值::%d-%d-%d).\n", dev_addr, group, entry, asdu_p->GDD0, asdu_p->GDD1, asdu_p->GDD2);
        Netmdb_Yout_DATA* pYout = Netmdb_GetYKTControlObj(dev_p, entry, 2, asdu_p->GID[0]);
        if (pYout) {//肯定响应
            //ModbusNet_DevYtCmd(dp, socket_p->dev_yk, asdu_p, socket_p, pYout);
            ModbusNet_DevYtCmd(dp, dev_p, asdu_p, socket_p, pYout);
            asdu_p->cot = 44;
            printf("遥调选择肯定...addr=%d, ov=%d,cv=%d \n", pYout->iAddr, pYout->iOpenVal, pYout->iCloseVal);
        }
        else {//否定响应
            asdu_p->cot = 41;
            printf("遥调选择否定...group=%d,entry=%d, ext_asdu10_p->GID[0]=%d \n", group, entry, asdu_p->GID[0]);
        }
        return 0;
    }
    else if (0xfe == asdu_p->fun && 0xfb == asdu_p->inf)
    {
        ModbusNet_PrintDebugInf(dp, "实时库YKYT, 遥调撤消(%d-%d-%d).\n", dev_addr, group, entry);
        return 1;
    }
    else
    {
        ModbusNet_PrintDebugInf(dp, "实时库命令, 遥调命令fun-inf(%d-%d)未定义 失败.\n", dev_addr, asdu_p->fun, asdu_p->inf);
        return -1;
    }

    return 0;
}

static void ModbusNet_YkYtClear(struct DEVICEMOD_STR* dev_p)
{
    dev_p->YkYtTimeout = 0;

    dev_p->CmdSave.cmd_step = YKYT_STEP_NULL;
    dev_p->CmdSave.cmd_type = CMD_TYPE_NULL;

    dev_p->CmdSave.addr = 0;
    dev_p->CmdSave.group = 0;
    dev_p->CmdSave.entry = 0;
    dev_p->CmdSave.action = 0;
    dev_p->CmdSave.YtValue = 0;

}

static void ModbusNet_YkYtBackRDB(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_short len, u_char cot)
{
    struct  EXT_ASDU* asdu_p;
    u_char  sbuf[MAX_MSG_LEN];

    memcpy(sbuf, buf, len);
    sys_fill_ext_head((struct EXT_HEAD*)sbuf, (struct EXT_HEAD*)buf, dev_p->dev_addr, CM_NO);

    asdu_p = (struct EXT_ASDU*)sbuf;
    asdu_p->cot = cot;

    rdb_proc_dispatch_bottom(&dp->sb_head, len, sbuf);
}

static void dbg_out_infor(struct MDSNETDATA_STR* dp)
{
    struct  DEVICEMOD_STR* dev_p;
    int     i;
    char	str[32], tmpbuf[256];

    sys_disp_str(SYS_NET_PROTOCOL, dp->con_no, "\n\n *标准网络modbus装置规约.00  ＝＝》");
    sprintf(tmpbuf, "详解参数： ");
    sprintf(str, "管理机地址=%d, ", sys_9798_addr);
    strcat(tmpbuf, str);
    sprintf(str, "板卡地址=%d, ", dp->board_addr);
    strcat(tmpbuf, str);
    sprintf(str, "通信口=%d, ", dp->con_no);
    strcat(tmpbuf, str);
    sprintf(str, "装置数=%d", dp->dev_num);
    strcat(tmpbuf, str);
    sys_disp_str(SYS_NET_PROTOCOL, dp->con_no, tmpbuf);

    ModbusNet_PrintConfigBasic(dp);
    ModbusNet_PrintConfigProBasic(dp);
    ModbusNet_PrintConfigProDataLen(dp);
    ModbusNet_PrintConfigProDataChk(dp);

    Init_printf("  /******装置配置******/");
    for (i = 0; i < dp->dev_num; i++)
    {
        dev_p = &dp->dev[i];

        Init_printf("    装置(%d)参数如下", dev_p->dev_addr);
        ModbusNet_PrintDevBasicCFG(dp, dev_p);
        ModbusNet_PrintDevSynTimeCmd(dp, dev_p);
    }
}

static void ModbusNet_PeriodChk(struct MDSNETDATA_STR* dp)
{
    struct	SOCKET_STR* socket_p;
    struct	DEVICEMOD_STR* dev_p;

    //ModbusNet_PeriodChkDevcount(dp);
    ModbusNet_PeriodChkSendState(dp);

    SYS_DBG_OUT_INFOR(dp, SYS_NET_PROTOCOL, dp->con_no);

    socket_p = dp->SocketHead;
    while (socket_p != NULL)
    {
        if (socket_p->SockFig == CM_YES)
        {
            dev_p = socket_p->DevLink[socket_p->DevPtr];
            //一次只允许一个请求
            ModbusNet_PeriodChkDevTimeCmd(dp, dev_p, socket_p);
        }
        socket_p = socket_p->next;
    }
}

static void ModbusNet_PeriodChkDevcount(struct MDSNETDATA_STR* dp)
{
    struct	DEVICEMOD_STR* dev_p;
    struct SOCKET_STR* socket_p;
    u_int   TimeSet;
    int 	i, valid;

    TimeSet = dp->comm_time * dp->dev_num;

    valid = CM_NO;
    for (i = 0; i < dp->dev_num; i++)
    {
        dev_p = &dp->dev[i];

        /*遥控过程超时*/
        if (dev_p->CmdSave.cmd_step != YKYT_STEP_NULL)
        {
            dev_p->YkYtTimeout++;
            if (dev_p->YkYtTimeout >= dp->YkYtTimeset)
            {
                ModbusNet_PrintDebugInf(dp, "遥控过程超时, 清除过程标识.\n");

                /*防止遥控返校导致信号误报*/
                socket_p = dev_p->socket_p;
                if ((socket_p->YkYtFig == SEND_STEP_OK) && (socket_p->SockDev == socket_p->dev_yk))
                {
                    ModbusNet_ClrSendPara(dp, socket_p);
                }
                ModbusNet_YkYtClear(dev_p);
            }
        }

        if (dev_p->DevCommStopCount < TimeSet)
        {
            dev_p->DevCommStopCount++;
        }
        else
        {
            if (RDB_RET_DISCONN != dev_p->dev_state)
            {
                dev_p->DevCommStopCount = 0;
                dev_p->dev_state = RDB_RET_DISCONN;
                rdb_proc_set_dev_net_sta(&dp->sb_head, dev_p->dev_addr, NET_A_USED | NET_B_USED, dev_p->dev_state);
                ModbusNet_PrintDebugInf(dp, "装置地址(%d)通讯中断.\n", dev_p->dev_addr);
            }
        }

        if (RDB_RET_DISCONN != dev_p->dev_state)
        {
            valid = CM_YES;
        }
    }

    if (valid == CM_YES)
    {
        if (dp->comm_status != RDB_RET_NORMAL)
        {
            dp->comm_status = RDB_RET_NORMAL;
            rdb_proc_set_con_sta(&dp->sb_head, dp->board_addr, dp->con_no, dp->comm_status);
            ModbusNet_PrintDebugInf(dp, "网络连接.正常.\n");
        }
    }
    else
    {
        if (dp->comm_status != RDB_RET_DISCONN)
        {
            dp->comm_status = RDB_RET_DISCONN;
            rdb_proc_set_con_sta(&dp->sb_head, dp->board_addr, dp->con_no, dp->comm_status);
            ModbusNet_PrintDebugInf(dp, "网络连接.中断.\n");
        }
    }
}

static void ModbusNet_PeriodChkSendState(struct MDSNETDATA_STR* dp)
{
    int     i, valid;

    if (dp->SendDevStateCount < dp->SendDevStateSet)
    {
        dp->SendDevStateCount++;
    }
    else
    {
        dp->SendDevStateCount = 0;
        valid = CM_NO;
        for (i = 0; i < dp->dev_num; i++)
        {
            rdb_proc_set_dev_net_sta(&dp->sb_head, dp->dev[i].dev_addr, NET_A_USED | NET_B_USED, dp->dev[i].dev_state);

            if (dp->dev[i].dev_state == RDB_RET_NORMAL)
            {
                valid = CM_YES;
            }
        }

        if (valid == CM_YES)
        {
            dp->comm_status = RDB_RET_NORMAL;
            rdb_proc_set_con_sta(&dp->sb_head, dp->board_addr, dp->con_no, dp->comm_status);
        }
        else
        {
            dp->comm_status = RDB_RET_DISCONN;

            rdb_proc_set_con_sta(&dp->sb_head, dp->board_addr, dp->con_no, dp->comm_status);
        }
    }
}

static  int ModbusNet_DevYkCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* asdu_p, struct SOCKET_STR* socket_p, Netmdb_Yout_DATA* pYout)
{
    int     ret;
    int     snLen = 7;
    char    str[64];
    char    snBuf[64];

    snBuf[2] = 0; snBuf[3] = 0;
    snBuf[4] = 0;
    snBuf[6] = dev_p->dummy_addr;
    snBuf[7] = pYout->fun;
    snBuf[8] = (pYout->iAddr >> 8) & 0xff;
    snBuf[9] = (pYout->iAddr) & 0xff;
    //snBuf[10] = 0;
    //snBuf[11] = 1;
    //snBuf[12] = 1;

    if (asdu_p->GID[0] == 2)
    {
        snBuf[10] = pYout->iCloseVal;
        sprintf(str, "遥控合闸命令：(%d-%d-%d)", pYout->iAddr, pYout->fun, pYout->iItemNo);

    }
    else //if (dp->CmdSave.action==RDB_YKACT_OPEN)
    {
        snBuf[10] = pYout->iOpenVal;
        sprintf(str, "遥控分闸命令：(%d-%d-%d)", pYout->iAddr, pYout->fun, pYout->iItemNo);
    }
    snBuf[11] = 0;
    snLen = 12;
    snBuf[5] = snLen - 6;

    ret = ModbusNet_SendYtCmd(dp, dev_p, socket_p, (u_char*)snBuf, snLen, str);
    pYout->askFlag = 1;
    return (ret);

}

//MODBUS命令包组成
static int CodeReqYtCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, Netmdb_Yout_DATA* pYout, union UINT_FLOAT  uiVal, u_char* byData)
{
    union UINT_FLOAT  utVal;
    union UINT_FLOAT  fVal1, fVal2;
    unsigned char dtype = 0;

    int iSendLen = 0;
    byData[0] = dev_p->dummy_addr;
    byData[1] = pYout->fun;
    byData[2] = (pYout->iAddr >> 8) & 0xff;
    byData[3] = (pYout->iAddr) & 0xff;
    byData[4] = 0x00;

    if (pYout->iItemFlag == 0)
    {
        utVal.suVal = uiVal.float_val;
        dtype = 0x02;
        byData[5] = 0x01;
        byData[6] = 0x02;
    }
    else if (pYout->iItemFlag == 1)
    {
        utVal.sVal = uiVal.float_val;
        dtype = 0x02;
        byData[5] = 0x01;
        byData[6] = 0x02;
    }
    else if (pYout->iItemFlag == 3) //  4字节有符号
    {
        utVal.ival = uiVal.float_val;
        dtype = 0x04;
        byData[5] = 0x02;
        byData[6] = 0x04;
    }
    else if (pYout->iItemFlag == 2) // 4字节无符号
    {
        utVal.uint_val = uiVal.float_val;
        dtype = 0x04;
        byData[5] = 0x02;
        byData[6] = 0x04;
    }
    else if (pYout->iItemFlag == 21) // 北京意科能源技术有限公司,逆变器
    {
        union UINT_FLOAT uQ;
        uQ.suVal = (u_short)(uiVal.float_val * 0.19); //无功，固定取有功的0.19倍
        utVal.uint_val = uiVal.float_val; //有功
        utVal.avalue[2] = uQ.avalue[0];
        utVal.avalue[3] = uQ.avalue[1];
        byData[5] = 0x02;
        byData[6] = 0x04;
    }
    else if (pYout->iItemFlag == 22)
    {
        utVal.float_val = uiVal.float_val;
        byData[5] = 0x06;
        byData[6] = 0x0C;
    }
    else //4字节浮点数
    {
        utVal.float_val = uiVal.float_val;
        dtype = 0x04;
        byData[5] = 0x02;
        byData[6] = 0x04;
    }

    iSendLen = 7;
    if (dtype == 0x02)
    {
        //06功能码不发寄存器个数和字节数
        if (pYout->fun == 0x06)
        {
            iSendLen = 4;
        }
        if (dev_p->YcHighbyteAhead)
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
        if (dev_p->YcHighbyteAhead)
        {
            if (dev_p->YcHighwordAhead)
            {
                if (pYout->iItemFlag == 22)
                {
                    if (pYout->entry == pYout->iItemNo)
                    {
                        pYout->yt_his[0] = utVal.float_val;
                        fVal1.float_val = pYout->yt_his[1];
                        fVal2.float_val = pYout->yt_his[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[0];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 1))
                    {
                        pYout->yt_his[1] = utVal.float_val;
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[0];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 2))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[1];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[0];
                        if ((fabs(utVal.float_val - 0) < 1e-5) &&
                            (fabs(pYout->yt_his[2] - 1) < 1e-5))
                        {
                            pYout->yt_his[0] = 0;
                            pYout->yt_his[1] = 0;
                        }
                        pYout->yt_his[2] = utVal.float_val;
                    }
                }
                else
                {
                    byData[iSendLen++] = utVal.avalue[3];
                    byData[iSendLen++] = utVal.avalue[2];
                    byData[iSendLen++] = utVal.avalue[1];
                    byData[iSendLen++] = utVal.avalue[0];
                }
            }
            else
            {
                if (pYout->iItemFlag == 22)
                {
                    if (pYout->entry == pYout->iItemNo)
                    {
                        pYout->yt_his[0] = utVal.float_val;
                        fVal1.float_val = pYout->yt_his[1];
                        fVal2.float_val = pYout->yt_his[2];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[2];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 1))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[2];
                        pYout->yt_his[1] = utVal.float_val;
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[2];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 2))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[1];
                        byData[iSendLen++] = fVal1.avalue[1];;
                        byData[iSendLen++] = fVal1.avalue[0];;
                        byData[iSendLen++] = fVal1.avalue[3];;
                        byData[iSendLen++] = fVal1.avalue[2];;
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[2];

                        if ((fabs(utVal.float_val - 0) < 1e-5) &&
                            (fabs(pYout->yt_his[2] - 1) < 1e-5))
                        {
                            pYout->yt_his[0] = 0;
                            pYout->yt_his[1] = 0;
                        }
                        pYout->yt_his[2] = utVal.float_val;
                    }
                }
                else
                {
                    byData[iSendLen++] = utVal.avalue[1];
                    byData[iSendLen++] = utVal.avalue[0];
                    byData[iSendLen++] = utVal.avalue[3];
                    byData[iSendLen++] = utVal.avalue[2];
                }
            }
        }
        else
        {
            if (dev_p->YcHighwordAhead)
            {
                if (pYout->iItemFlag == 22)
                {
                    if (pYout->entry == pYout->iItemNo)
                    {
                        pYout->yt_his[0] = utVal.float_val;
                        fVal1.float_val = pYout->yt_his[1];
                        fVal2.float_val = pYout->yt_his[2];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[1];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 1))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[2];
                        pYout->yt_his[1] = utVal.float_val;
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[1];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 2))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[1];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[1];
                        if ((fabs(utVal.float_val - 0) < 1e-5) &&
                            (fabs(pYout->yt_his[2] - 1) < 1e-5))
                        {
                            pYout->yt_his[0] = 0;
                            pYout->yt_his[1] = 0;
                        }
                        pYout->yt_his[2] = utVal.float_val;
                    }
                }
                else
                {
                    byData[iSendLen++] = utVal.avalue[2];
                    byData[iSendLen++] = utVal.avalue[3];
                    byData[iSendLen++] = utVal.avalue[0];
                    byData[iSendLen++] = utVal.avalue[1];
                }
            }
            else
            {
                if (pYout->iItemFlag == 22)
                {
                    if (pYout->entry == pYout->iItemNo)
                    {
                        fVal1.float_val = pYout->yt_his[1];
                        fVal2.float_val = pYout->yt_his[2];
                        pYout->yt_his[0] = utVal.float_val;
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[3];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 1))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[2];
                        pYout->yt_his[1] = utVal.float_val;
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[3];
                    }
                    else if (pYout->entry == (pYout->iItemNo + 2))
                    {
                        fVal1.float_val = pYout->yt_his[0];
                        fVal2.float_val = pYout->yt_his[1];
                        byData[iSendLen++] = fVal1.avalue[0];
                        byData[iSendLen++] = fVal1.avalue[1];
                        byData[iSendLen++] = fVal1.avalue[2];
                        byData[iSendLen++] = fVal1.avalue[3];
                        byData[iSendLen++] = fVal2.avalue[0];
                        byData[iSendLen++] = fVal2.avalue[1];
                        byData[iSendLen++] = fVal2.avalue[2];
                        byData[iSendLen++] = fVal2.avalue[3];
                        byData[iSendLen++] = utVal.avalue[0];
                        byData[iSendLen++] = utVal.avalue[1];
                        byData[iSendLen++] = utVal.avalue[2];
                        byData[iSendLen++] = utVal.avalue[3];
                        if ((fabs(utVal.float_val - 0) < 1e-5) &&
                            (fabs(pYout->yt_his[2] - 1) < 1e-5))
                        {
                            pYout->yt_his[0] = 0;
                            pYout->yt_his[1] = 0;
                        }
                        pYout->yt_his[2] = utVal.float_val;
                    }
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
    }

    return iSendLen;
}

static  int ModbusNet_DevYtCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct EXT_ASDU10* pAsud10, struct SOCKET_STR* socket_p, Netmdb_Yout_DATA* pYout)
{
    int     ret;
    char    str[64];
    u_char  snBuf[MAX_CMD_YKYT_NUM + 8];
    int   snLen = 0;
    union UINT_FLOAT  uVal;

    if ((pAsud10->GDD0 == 7) && (pAsud10->GDD1 == 4) && (pAsud10->GDD2 == 1))
    {
        memcpy(uVal.avalue, pAsud10->GID, 4);
        printf("[提示]：遥调数据格式7-4-1,值为=%f \n", uVal.float_val);
        //sys_disp_data(SYS_NET_PROTOCOL, dp->com_no, uVal.float_val, "[提示]：遥调数据格式7-4-1,值为", CM_NO);
    }
    else if ((pAsud10->GDD0 == 3) && (pAsud10->GDD1 == 2) && (pAsud10->GDD2 == 1))
    {
        uVal.uint_val = 0;
        uVal.avalue[0] = pAsud10->GID[0]; uVal.avalue[1] = pAsud10->GID[1];
        uVal.float_val = uVal.suVal;
        printf("[提示]：遥调数据格式3-2-1, dev=%d,值为=%f \n", dev_p->dummy_addr, uVal.float_val);
        //sys_disp_data(SYS_NET_PROTOCOL, dp->com_no, uVal.float_val, "[提示]：遥调数据格式3-2-1,值为", CM_NO);
    }
    else if ((pAsud10->GDD0 == 4) && (pAsud10->GDD1 == 2) && (pAsud10->GDD2 == 1))
    {
        uVal.uint_val = 0;
        uVal.avalue[0] = pAsud10->GID[0]; uVal.avalue[1] = pAsud10->GID[1];
        uVal.float_val = uVal.sVal;
        printf("[提示]：遥调数据格式4-2-1, dev=%d,值为=%f \n", dev_p->dummy_addr, uVal.float_val);
        //sys_disp_data(SYS_NET_PROTOCOL, dp->com_no, uVal.float_val, "[提示]：遥调数据格式4-2-1,值为", CM_NO);
    }
    else
    {
        sys_disp_str(SYS_NET_PROTOCOL, dp->con_no, "[告警]：遥调命令数据格式不为7-4-1或3-2-1，遥调报文不下发 ！！");
        return 0;
    }

    //获取功率指令1,不下发功率指令1的值
    if (dev_p->uP1Item != 0 && dev_p->uP1Item == 221)
    {
        if (pYout->iItemNo == dev_p->uP1Item)
        {
            dev_p->fP1Val = uVal.float_val;
            return 0;
        }
    }

    snBuf[2] = 0;
    snBuf[3] = 0;
    snBuf[4] = 0;

    snLen = CodeReqYtCmd(dp, dev_p, pYout, uVal, &snBuf[6]);
    snBuf[5] = snLen;
    sprintf(str, "遥调命令：(%d-%d-%d)", pYout->iAddr, pYout->fun, pYout->iItemNo);
    ret = ModbusNet_SendYtCmd(dp, dev_p, socket_p, snBuf, snLen + 6, str);
    pYout->askFlag = 1;
    return (ret);
}
//循环请求命令
static  int ModbusNet_PeriodChkDevTimeCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p)
{
    int   ret;
    char  snBuf[64];
    char  snLen = 0;

    if (dev_p->SynTimeFig == CM_YES)
    {
        ret = ModbusNet_PeriodChkDevSynTimeCmd(dp, dev_p, socket_p);
        if (ret != 1)
        {
            return 0;
        }
    }

    Netmdb_FOR_DATA* pCommd = dev_p->pCur_req;
    if (pCommd)
    {
        snBuf[2] = 0; snBuf[3] = 0;
        snBuf[4] = 0; snBuf[5] = 6;
        snBuf[6] = dev_p->dummy_addr;
        snBuf[7] = pCommd->fun;
        snBuf[8] = (pCommd->addr >> 8) & 0xff;
        snBuf[9] = (pCommd->addr) & 0xff;
        snBuf[10] = 0;
        snBuf[11] = (pCommd->words);
        snLen = 12;
#ifdef _UDP_DEBUG_MODBUSNET_PRINTF_
        sprintf(dp->udpbuf, "1\n");
        sendto(dp->hUdpsk, dp->udpbuf, strlen(dp->udpbuf), 0, (struct sockaddr*)&dp->tUdpAddr, sizeof(struct sockaddr_in));
#endif
        ModbusNet_SendYtDataClm(dp, dev_p, socket_p, (u_char*)snBuf, snLen, "w");
        pCommd->askFlag = 1;
        dev_p->pCur_req = pCommd->pNext;
        if (dev_p->pCur_req == 0)
        {
            dev_p->pCur_req = dev_p->pCmd_for_data;
            socket_p->DevPtr++;
            if (socket_p->DevPtr >= socket_p->DevNum)
            {
                socket_p->DevPtr = 0;
            }
        }

        dev_p->bYcYxBing = 1;
    }
    return -1;
}

static  int ModbusNet_PeriodChkDevSynTimeCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p)
{
    //int     ret ;
    //u_char  buf[MAX_CMD_YKYT_NUM+8];
    //char    str[128];

    //if (dev_p->SynTimeStep==SEND_STEP_READY)
    //{
    //    ModbusNet_PeriodFormSynTimeCmd (dp, dev_p->SynTimeData, buf, str);
    //    
    //    ret=ModbusNet_SendCmd(dp, dev_p, socket_p, buf, dev_p->SynTimeData->TimeCmdLen, str);
    //    if (ret<0)
    //    {
    //        dev_p->SynTimeStep=SEND_STEP_NULL;
    //    }
    //    else
    //    {
    //        dev_p->SynTimeStep=SEND_STEP_OK;
    //    }
    //    
    //    return 0;
    //}

    return 1;
}

static  int ModbusNet_SendCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, u_char* Cmdstr, char Cmdlen, char* Descstr)
{
    int		len, ret;
    u_short chkval;
    u_char	chkbegin, chkend, chkpos;
    u_char	chkorder, chkmode, chkbyte;

    dp->slen = Cmdlen;
    memcpy(dp->sbuf, Cmdstr, Cmdlen);

    socket_p->DataNumber++;
    dp->sbuf[0] = MSB(socket_p->DataNumber);
    dp->sbuf[1] = LSB(socket_p->DataNumber);
    dp->sbuf[dp->basic.PosAddr] = dev_p->dummy_addr;

    if (dp->basic.TxChkFig == CM_YES)
    {
        if (dp->basic.DataChkFrm.ChkMode != CHKMODE_NULL)
        {
            chkbegin = dp->basic.DataChkFrm.ChkBegin;
            chkend = dp->basic.DataChkFrm.ChkEnd;
            chkpos = dp->basic.DataChkFrm.ChkPos;
            chkmode = dp->basic.DataChkFrm.ChkMode;
            chkbyte = dp->basic.DataChkFrm.ChkByte;
            chkorder = dp->basic.DataChkFrm.ChkOrder;

            len = Cmdlen - chkbegin - chkend;
            chkval = ModbusNet_FrmChk(dp, &dp->sbuf[chkbegin], len, chkmode);
            if (chkorder == BYTEORDER_LITTLE)
            {
                if (chkbyte == TYPE_WORD)
                {
                    dp->sbuf[chkpos] = (u_char)chkval;
                    dp->sbuf[chkpos + 1] = (u_char)(chkval >> 8);
                }
                else
                {
                    dp->sbuf[chkpos] = (u_char)chkval;
                }
            }
            else
            {
                if (chkbyte == TYPE_WORD)
                {
                    dp->sbuf[chkpos] = (u_char)(chkval >> 8);
                    dp->sbuf[chkpos + 1] = (u_char)chkval;
                }
                else
                {
                    dp->sbuf[chkpos] = (u_char)(chkval >> 8);
                }
            }
        }
    }

    ret = ModbusNet_SendDataClm(dp, dev_p, socket_p, Descstr);
    return (ret);
}

static  int ModbusNet_SendYtCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, u_char* Cmdstr, char Cmdlen, char* Descstr)
{
    int		len, ret;
    u_short chkval;
    u_char	chkbegin, chkend, chkpos;
    u_char	chkorder, chkmode, chkbyte;

    dp->slen = Cmdlen;
    memcpy(dp->sbuf, Cmdstr, Cmdlen);

    socket_p->DataNumber++;
    dp->sbuf[0] = MSB(socket_p->DataNumber);
    dp->sbuf[1] = LSB(socket_p->DataNumber);
    dp->sbuf[dp->basic.PosAddr] = dev_p->dummy_addr;

    if (dp->basic.TxChkFig == CM_YES)
    {
        if (dp->basic.DataChkFrm.ChkMode != CHKMODE_NULL)
        {
            chkbegin = dp->basic.DataChkFrm.ChkBegin;
            chkend = dp->basic.DataChkFrm.ChkEnd;
            chkpos = dp->basic.DataChkFrm.ChkPos;
            chkmode = dp->basic.DataChkFrm.ChkMode;
            chkbyte = dp->basic.DataChkFrm.ChkByte;
            chkorder = dp->basic.DataChkFrm.ChkOrder;

            len = Cmdlen - chkbegin - chkend;
            chkval = ModbusNet_FrmChk(dp, &dp->sbuf[chkbegin], len, chkmode);
            if (chkorder == BYTEORDER_LITTLE)
            {
                if (chkbyte == TYPE_WORD)
                {
                    dp->sbuf[chkpos] = (u_char)chkval;
                    dp->sbuf[chkpos + 1] = (u_char)(chkval >> 8);
                }
                else
                {
                    dp->sbuf[chkpos] = (u_char)chkval;
                }
            }
            else
            {
                if (chkbyte == TYPE_WORD)
                {
                    dp->sbuf[chkpos] = (u_char)(chkval >> 8);
                    dp->sbuf[chkpos + 1] = (u_char)chkval;
                }
                else
                {
                    dp->sbuf[chkpos] = (u_char)(chkval >> 8);
                }
            }
        }
    }

    ret = ModbusNet_SendYtDataClm(dp, dev_p, socket_p, dp->sbuf, dp->slen, Descstr);
    return (ret);
}

static  int ModbusNet_SendYtDataClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, u_char* sbuf, char slen, char* Descstr)
{
    int     wptr;
    if (slen <= 0) {
        ModbusNet_PrintDebugInf(dp, "发送遥调缓存长度为0, 返回.\n");
        return -1;
    }
    if(strstr(Descstr, "遥调"))
        ModbusNet_PrintDebugInf(dp, "装置(%d)输出==>%s.\n", dev_p->dev_addr, Descstr);

    pthread_mutex_take(&socket_p->mSendMutex);
    wptr = socket_p->mSendBuffStr.write++;
    memcpy(socket_p->mSendBuffStr.sbuf[wptr], sbuf, slen);
    socket_p->mSendBuffStr.ilen[wptr] = slen;
    socket_p->mSendBuffStr.dev_p[wptr] = dev_p;
    if (socket_p->mSendBuffStr.write >= YT_SENDBUF_NUM)
        socket_p->mSendBuffStr.write = 0;

    pthread_mutex_give(&socket_p->mSendMutex);
    return 0;
}

static  int ModbusNet_SendDataClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, struct SOCKET_STR* socket_p, char* Descstr)
{
    int     ret;
    if (dp->slen <= 0) {
        ModbusNet_PrintDebugInf(dp, "发送缓存长度为0, 返回.\n");
        return -1;
    }
    ModbusNet_PrintDebugInf(dp, "装置(%d)输出==>%s.\n", dev_p->dev_addr, Descstr);

    ret = sys_tcp_send_data(socket_p->SockId, dp->sbuf, dp->slen, dp->con_no, socket_p->SockIp, 0xffffffff, dev_p->dev_addr);
    board_send_net_watch_data(dp->sbuf, dp->slen, TCP_DATA, TX_DIR, dp->con_no, 0xffffffff, socket_p->SockIp, 0xff);

    if (ret == -1)
    {
        socket_p->SockErrNum++;
        if (socket_p->SockErrNum >= TCP_SENDERR_MAX_NUM) {
            ModbusNet_SocketCloseClm(dp, socket_p, TCP_CLOSE_SENDERR);
        }

        ModbusNet_PrintDebugInf(dp, "CM_ERROR: TCP数据发送出错(%d).\n", socket_p->SockErrNum);
        return -1;
    }
    else
    {
        socket_p->SockErrNum = 0;
    }

    socket_p->AskTimeoutCount = 0;
    socket_p->SockDev = dev_p;
    socket_p->save.addr = dp->sbuf[dp->basic.PosAddr];
    socket_p->save.func = dp->sbuf[dp->basic.PosFunc];
    dp->slen = 0;

    return 0;
}
//分析收到的报文，找到完整帧
static void ModbusNet_RecvDataProcess(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p, u_char* mes, u_int len)
{
    int     i = 0, ret;
    u_int   DataLen;
    u_char  PosRecv, NumPos;

    board_send_net_watch_data(mes, len, TCP_DATA, RX_DIR, dp->con_no, 0xffffffff, socket_p->SockIp, 0xff);

    PosRecv = dp->basic.PosRecv;
    if (socket_p->RecvLen < (PosRecv))
    {
        NumPos = (PosRecv - socket_p->RecvLen);
        if (len < NumPos)
            NumPos = len;
        memcpy(&socket_p->RecvBuf[socket_p->RecvLen], mes, NumPos);
        socket_p->RecvLen += NumPos;
        i = NumPos;
    }
    for (; i < len; i++)
    {
        if (socket_p->RecvHeadFig == CM_NO)
        {
            socket_p->RecvBuf[PosRecv] = mes[i];

            if ((socket_p->RecvBuf[0] == MSB(socket_p->DataNumber)) && (socket_p->RecvBuf[1] == LSB(socket_p->DataNumber)) &&
                (socket_p->RecvBuf[dp->basic.PosAddr] == socket_p->save.addr) && ((socket_p->RecvBuf[dp->basic.PosFunc] & 0x7f) == socket_p->save.func))
            {
                socket_p->RecvHeadFig = CM_YES;
                socket_p->RecvLen = PosRecv + 1;
                /*socket_p->RecvDataLen=6+socket_p->RecvBuf[4]*0x100+socket_p->RecvBuf[5] ;*/
                if (dp->basic.DataNumFig == CM_YES)
                {
                    NumPos = dp->basic.DataNumFrm.NumPos;

                    if (dp->basic.DataNumFrm.NumByte == CM_YES)
                    {
                        if (dp->basic.DataNumFrm.NumOrder == BYTEORDER_BIG)
                        {
                            DataLen = socket_p->RecvBuf[NumPos] * 0x100 + socket_p->RecvBuf[NumPos + 1];
                        }
                        else
                        {
                            DataLen = socket_p->RecvBuf[NumPos] + socket_p->RecvBuf[NumPos + 1] * 0x100;
                        }

                        if (dp->basic.DataNumFrm.NumMode == TYPE_BYTE)
                        {
                            DataLen = DataLen + dp->basic.DataNumAdd;
                        }
                        else
                        {
                            DataLen = DataLen * 2 + dp->basic.DataNumAdd;
                        }
                    }
                    else
                    {
                        DataLen = socket_p->RecvBuf[NumPos];

                        if (dp->basic.DataNumFrm.NumMode == TYPE_BYTE)
                        {
                            DataLen = DataLen + dp->basic.DataNumAdd;
                        }
                        else
                        {
                            DataLen = DataLen * 2 + dp->basic.DataNumAdd;
                        }
                    }
                }
                else
                {
                    DataLen = dp->basic.DataNumAdd;
                }

                socket_p->RecvDataLen = DataLen;
                if (socket_p->RecvDataLen > MAX_NET_RECV_BUF_LEN)
                {
                    ModbusNet_ClrRecvPara(dp, socket_p);
                }
            }
            else
            {
                socket_p->RecvBuf[0] = socket_p->RecvBuf[1]; socket_p->RecvBuf[1] = socket_p->RecvBuf[2];
                socket_p->RecvBuf[2] = socket_p->RecvBuf[3]; socket_p->RecvBuf[3] = socket_p->RecvBuf[4];
                socket_p->RecvBuf[4] = socket_p->RecvBuf[5]; socket_p->RecvBuf[5] = socket_p->RecvBuf[6];
                socket_p->RecvBuf[6] = socket_p->RecvBuf[7];
            }
        }
        else
        {
            socket_p->RecvBuf[socket_p->RecvLen] = mes[i];
            socket_p->RecvLen++;
            if (socket_p->RecvLen >= socket_p->RecvDataLen)
            {
                ret = ModbusNet_CheckMessage(dp, socket_p->RecvBuf, socket_p->RecvLen);
                if (ret == 0)
                {
                    ModbusNet_ReceDataClm(dp, socket_p);
                    ModbusNet_ClrSendPara(dp, socket_p);
                }
                ModbusNet_ClrRecvPara(dp, socket_p);
            }
        }
    }
}

static  int ModbusNet_CheckMessage(struct MDSNETDATA_STR* dp, u_char* mes, u_int length)
{
    int		len;
    u_short chkval;
    u_char	chkbegin, chkend, chkpos;
    u_char	chkorder, chkmode, chkbyte;

    if (dp->basic.RxChkFig == CM_YES)
    {
        if (dp->basic.DataChkFrm.ChkMode != CHKMODE_NULL)
        {
            chkbegin = dp->basic.DataChkFrm.ChkBegin;
            chkend = dp->basic.DataChkFrm.ChkEnd;
            chkpos = dp->basic.DataChkFrm.ChkPos;
            chkmode = dp->basic.DataChkFrm.ChkMode;
            chkbyte = dp->basic.DataChkFrm.ChkByte;
            chkorder = dp->basic.DataChkFrm.ChkOrder;

            len = length - chkbegin - chkend;
            chkval = ModbusNet_FrmChk(dp, &mes[chkbegin], len, chkmode);
            if (chkorder == BYTEORDER_LITTLE)
            {
                if (chkbyte == TYPE_WORD)
                {
                    if ((mes[chkpos] != LSB(chkval)) || (mes[chkpos + 1] = MSB(chkval)))
                    {
                        ModbusNet_PrintDebugInf(dp, "error: 帧校验错误,收到%02x_%02x, 应该是%02x_%02x.\n", mes[chkpos], mes[chkpos + 1], LSB(chkval), MSB(chkval));
                        return -1;
                    }
                }
                else
                {
                    if (mes[chkpos] != LSB(chkval))
                    {
                        ModbusNet_PrintDebugInf(dp, "error: 帧校验错误,收到%02x, 应该是%02x.\n", mes[chkpos], LSB(chkval));
                        return -1;
                    }
                }
            }
            else
            {
                if (chkbyte == TYPE_WORD)
                {
                    if ((mes[chkpos] != MSB(chkval)) || (mes[chkpos + 1] = LSB(chkval)))
                    {
                        ModbusNet_PrintDebugInf(dp, "error: 帧校验错误,收到%02x_%02x, 应该是%02x_%02x.\n", mes[chkpos], mes[chkpos + 1], MSB(chkval), LSB(chkval));
                        return -1;
                    }
                }
                else
                {
                    if (mes[chkpos] != MSB(chkval))
                    {
                        ModbusNet_PrintDebugInf(dp, "error: 帧校验错误,收到%02x, 应该是%02x.\n", mes[chkpos], MSB(chkval));
                        return -1;
                    }
                }
            }
        }
    }

    return 0;
}

static void ModbusNet_ReceDataClm(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p)
{
    struct      DEVICEMOD_STR* dev_p;
    int         i;
    u_char* buf;
    u_char       dataLen;

    socket_p->SockTimeout = 0;
    if (dp->comm_status != RDB_RET_NORMAL)
    {
        dp->comm_status = RDB_RET_NORMAL;
        rdb_proc_set_con_sta(&dp->sb_head, dp->board_addr, dp->con_no, dp->comm_status);
        ModbusNet_PrintDebugInf(dp, "网络连接恢复正常.\n");
    }

    dev_p = socket_p->SockDev;
    if (dev_p->dummy_addr != socket_p->save.addr)
    {
        ModbusNet_PrintDebugInf(dp, "接收报文地址(%d)与装置地址(%d)不匹配(IP=%d.%d.%d.%d), 舍弃.\n", socket_p->save.addr, dev_p->dev_addr, (u_char)(socket_p->SockIp >> 24), (u_char)(socket_p->SockIp >> 16), (u_char)(socket_p->SockIp >> 8), (u_char)(socket_p->SockIp));
        return;
    }

    dev_p->DevCommStopCount = 0;
    if (RDB_RET_NORMAL != dev_p->dev_state)
    {
        dev_p->dev_state = RDB_RET_NORMAL;
        rdb_proc_set_dev_net_sta(&dp->sb_head, dev_p->dev_addr, NET_A_USED | NET_B_USED, dev_p->dev_state);
        ModbusNet_PrintDebugInf(dp, "装置(%d)通讯恢复正常.\n", dev_p->dev_addr);

    }

    //遥调不处理

    Netmdb_FOR_DATA* pCommd = dev_p->pCmd_for_data;
    for (i = 0; pCommd; pCommd = pCommd->pNext, i++)
    {
        //比较寄存器个数
        if (pCommd->fun == socket_p->RecvBuf[dp->basic.PosRecv] &&
            (socket_p->RecvBuf[dp->basic.PosRecv + 1] == pCommd->words * 2))
        {
            dataLen = socket_p->RecvDataLen - dp->basic.PosRecv;
            buf = &socket_p->RecvBuf[dp->basic.PosRecv];
            switch (pCommd->type)
            {
            case 1:
                ModbusNet_DealYxClm(dp, dev_p, buf, dataLen, pCommd);
                break;
            case 2:
                ModbusNet_DealYcClm(dp, dev_p, buf, dataLen, pCommd);
                break;
            case 3:
                ModbusNet_DealYmClm(dp, dev_p, buf, dataLen, pCommd);
                break;
            default:
                ModbusNet_PrintDebugInf(dp, "**未知报文类型**.\n");
                break;
            }
            pCommd->askFlag = 0;
            dev_p->bYcYxBing = 0;
            socket_p->AskTimeoutCount = 0;
            break;
        }
    }
}

static void ModbusNet_ClrSendPara(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p)
{
    socket_p->AskTimeoutCount = 0;
    //socket_p->SockDev=NULL;
    socket_p->save.addr = 0;
    socket_p->save.func = 0;
}

static void ModbusNet_ClrRecvPara(struct MDSNETDATA_STR* dp, struct SOCKET_STR* socket_p)
{
    socket_p->RecvBuf[0] = 0;
    socket_p->RecvBuf[1] = 0;
    socket_p->RecvBuf[dp->basic.PosAddr] = 0;
    socket_p->RecvBuf[dp->basic.PosFunc] = 0;
    socket_p->RecvHeadFig = CM_NO;
    socket_p->RecvLen = 0;
    socket_p->RecvDataLen = 0;
}

static void ModbusNet_DealYxClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_char len, Netmdb_FOR_DATA* pCommd)
{
    u_char	data[256], * p_old_dpi;
    u_char	ix, item_num, YxType;
    u_short state, OnCode, OffCode;

    u_char* pTmpBuf = buf + 2;
    u_char iStart = pCommd->iStart;
    int num = pCommd->iGroupNo;
    item_num = pCommd->chns;
    if (num >= dev_p->yx.GrpNum)
        return;  //组不存在
    if ((iStart + item_num) > dev_p->yx.item[num])
        return; //元素不存在
    memset(data, 0, sizeof(data));
    YxType = pCommd->iResv[0];
    OnCode = 1;
    OffCode = 0;

    ix = 0;
    if (YxType == YXTYPE_BYTE_LOWBIT)       /*遥信按位处理,由低到高*/
    {
        for (ix = 0; ix < item_num; ix++)
        {
            if (ix / 8 >= len)	break;

            if ((pTmpBuf[ix / 8] >> (ix % 8)) & 0x01)
            {
                data[ix] = TYPE_DPI_ON;
            }
            else
            {
                data[ix] = TYPE_DPI_OFF;
            }
        }
    }
    else if (YxType == YXTYPE_BYTE_HIGHBIT) /*遥信按位处理,由高到低*/
    {
        for (ix = 0; ix < item_num; ix++)
        {
            if (ix / 8 >= len)	break;

            if ((pTmpBuf[ix / 8] << (ix % 8)) & 0x80)
            {
                data[ix] = TYPE_DPI_ON;
            }
            else
            {
                data[ix] = TYPE_DPI_OFF;
            }
        }
    }
    else if (YxType == YXTYPE_BYTE_BYTE)    /*遥信按单字节处理*/
    {
        for (ix = 0; ix < item_num; ix++)
        {
            if (ix >= len)	break;

            if (pTmpBuf[ix] == OnCode)
            {
                data[ix] = TYPE_DPI_ON;
            }
            else if (pTmpBuf[ix] == OffCode)
            {
                data[ix] = TYPE_DPI_OFF;
            }
            else
            {
                data[ix] = TYPE_DPI_INV;
            }
        }
    }
    else if (YxType == YXTYPE_BYTE_BYTE)    /*遥信按双字节处理*/
    {
        for (ix = 0; ix < item_num; ix++)
        {
            if (ix * 2 >= len)	break;

            state = pTmpBuf[ix * 2] * 0x100 + pTmpBuf[ix * 2 + 1];
            if (state == OnCode)
            {
                data[ix] = TYPE_DPI_ON;
            }
            else if (state == OffCode)
            {
                data[ix] = TYPE_DPI_OFF;
            }
            else
            {
                data[ix] = TYPE_DPI_INV;
            }
        }
    }
    else if ((YxType == YXTYPE_BYTE_ENUM) || (YxType == YXTYPE_WORD_ENUM))	/*遥信按enum处理*/
    {
        if (YxType == YXTYPE_BYTE_ENUM)
        {
            state = pTmpBuf[0];
        }
        else
        {
            state = pTmpBuf[0] * 0x100 + pTmpBuf[1];
        }
        if (state == pCommd->iResv[1])
        {
            data[ix] = TYPE_DPI_ON;
        }
        else
        {
            data[ix] = TYPE_DPI_OFF;
        }
    }
    else
    {
        ModbusNet_PrintDebugInf(dp, "遥信组(%d)数据格式未定义.\n", num);
        return;
    }

    p_old_dpi = dev_p->yx.state[num] + iStart;
    sys_compare_yx(&dp->sb_head, dev_p->dev_addr, item_num, &pCommd->firstflag,
        dev_p->yx.grp[num], iStart + 1, p_old_dpi, data, SYS_NET_PROTOCOL, dp->con_no);

    //dev_p->yx.SendFig[num] = CM_NO ;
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
static float Netmdb_TransferValue(u_char* byBuffer, u_char HighwordAhead, u_char HighbyteAhead, u_char iDataT)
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

static void ModbusNet_DealYcClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_char len, Netmdb_FOR_DATA* pCommd)
{
    u_char	i, item_num;
    u_char  num;
    struct	PROTOCOL_YC_DATA data[256];
    float* p_old_data;
    struct	Netmdb_YC* yc_p = &dev_p->yc;

    u_short iDcdPos = 2;
    u_char* pTmpBuf = buf + 2;
    u_char iStart = pCommd->iStart;
    num = pCommd->iGroupNo;
    item_num = pCommd->chns;
    if (num >= dev_p->yc.GrpNum)
        return;  //组不存在
    if ((iStart + item_num) > dev_p->yc.group_data[num]->total_num)
        return; //元素不存在

    //memset(&data,0, sizeof(data));
    data[0].group = yc_p->group_data[num]->group_no;
    data[0].entry = iStart + 1;

    for (i = 0; i < item_num; i++)//xx路yc
    {
        u_char  iDtype = yc_p->group_data[num]->element[iStart + i]->fun;  //类型
        if (iDtype< PE_FLOAT_TYPE || iDtype>PE_UINT32_TYPE)
            break;
        iDcdPos += g_aDTlen[iDtype];
        if (iDcdPos > len)
            break;
        data[i].data.f_value = Netmdb_TransferValue(pTmpBuf, dev_p->YcHighwordAhead, dev_p->YcHighbyteAhead, iDtype);
        pTmpBuf += g_aDTlen[iDtype];
        if (dev_p->uP1Grp != 0)
        {
            struct  ELEMENT* ele;
            ele = yc_p->group_data[num]->element[iStart + i];
            if ((MSB(LSW(ele->index)) == dev_p->uPRetGrp) && (LSB(LSW(ele->index)) == dev_p->uPRetItem))
            {
                //功率反馈
                dev_p->fPRetVal = data[i].data.f_value;
                //printf("%d dev_p->fPRetVal:%.3f\n", ele->index, dev_p->fPRetVal);
            }
            if ((MSB(LSW(ele->index)) == dev_p->uGenStatGrp) && (LSB(LSW(ele->index)) == dev_p->uGenStatItem))
            {
                //风机状态
                dev_p->iGenStat = (int)data[i].data.f_value;
                //初始化
                if (dev_p->iGenStat <= 3)
                {
                    dev_p->fP1Val = -1000000;
                    dev_p->fP2Val = 0;
                    dev_p->uLogicTimeCnt = 0;
                    dev_p->uP1TimeCnt = 0;
                }

            }
        }
        //if (pCommd->addr==1509 && 34 == (iStart + i))
        //{
        //	printf("dev_addr=%d , f_value=%f  \n", dp->cdev_p->dev_addr, data[i].data.f_value);
        //}
    }
    if (i != item_num)
        return;
    p_old_data = yc_p->state[num] + iStart;

    sys_compare_yc(&dp->sb_head, dev_p->dev_addr, item_num, &pCommd->firstflag,
        yc_p->group_data[num]->group_no, iStart + 1, p_old_data, data, SYS_NET_PROTOCOL, dp->con_no);
}

static void ModbusNet_DealYmClm(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p, u_char* buf, u_char len, Netmdb_FOR_DATA* pCommd)
{
    struct	PROTOCOL_YM_DATA data[256];
    u_char	ix, item_num;
    u_char* pTmpBuf = buf + 2;
    u_char iStart = pCommd->iStart;  //从0开始
    u_short iDcdPos = 2;

    int num = pCommd->iGroupNo;
    item_num = pCommd->chns;
    if (num >= dev_p->ym.GrpNum)
        return;  //组不存在
    if ((iStart + item_num) > dev_p->ym.group_data[num]->element_num)
        return; //元素不存在

    data[0].group = dev_p->ym.group_data[num]->group_no;
    data[0].entry = iStart + 1;

    for (ix = 0; ix < item_num; ix++)
    {
        u_char  iDtype = dev_p->ym.group_data[num]->element[iStart + ix]->fun;  //类型
        if (iDtype< PE_FLOAT_TYPE || iDtype>PE_UINT32_TYPE)
            break;
        iDcdPos += g_aDTlen[iDtype];
        if (iDcdPos > len)
            break;
        data[ix].data = Netmdb_TransferValue(pTmpBuf, dev_p->YcHighwordAhead, dev_p->YcHighbyteAhead, iDtype);
        pTmpBuf += g_aDTlen[iDtype];
    }

    if (ix != item_num)
        return;
    sys_send_ym(&dp->sb_head, dev_p->dev_addr, item_num, S_PERIOD_SEND_CODE, CONTINUE_TYPE, data, SYS_NET_PROTOCOL, dp->con_no);

    return;
}

static void ModbusNet_ConnectTask(struct MDSNETDATA_STR* dp)
{
    u_int       ip, port;
    int         ret;
    struct      SOCKET_STR* socket_p;

    /*sleep(dp->start_time);*/

    socket_p = dp->SocketHead;
    while (1)
    {
        sleep(dp->TCPConnectSet);

        if (socket_p == NULL)
        {
            socket_p = dp->SocketHead;
        }

        if (socket_p != NULL)
        {
            if (socket_p->SockFig != CM_YES)
            {
                ip = socket_p->SockIp;
                port = dp->SevPort;

                ret = sys_get_tcp_connected_id(port, ip);
                if (ret != -1)
                {
                    socket_p->SockId = ret;
                    socket_p->SockFig = CM_YES;
                    socket_p->SockTimeout = 0;
                    socket_p->SockErrNum = 0;
                    ModbusNet_PrintDebugInf(dp, "连接IP(%d.%d.%d.%d,Port:%d)成功, ID=%d.\n", MSB(MSW(ip)), LSB(MSW(ip)), MSB(LSW(ip)), LSB(LSW(ip)), port, ret);
                }
                else
                {
                    ModbusNet_PrintDebugInf(dp, "连接IP(%d.%d.%d.%d,Port:%d)失败.\n", MSB(MSW(ip)), LSB(MSW(ip)), MSB(LSW(ip)), LSB(LSW(ip)), port);
                }
            }

            socket_p = socket_p->next;
        }
    }

    mdl_pro_printf("[标准网络modbus装置规约]: Connect Task is Over .\n");
}

static u_short ModbusNet_FrmChk(struct MDSNETDATA_STR* dp, u_char* buf, u_short length, u_char chkmode)
{
    u_short chkval = 0;

    if (chkmode == CHKMODE_CRC) {
        chkval = ModbusNet_FrmChkCrc(buf, length);
    }
    else if (chkmode == CHKMODE_SUM) {
        chkval = ModbusNet_FrmChkSum(buf, length);
    }
    else if (chkmode == CHKMODE_XOR) {
        chkval = ModbusNet_FrmChkXor(buf, length);
    }
    else if (chkmode == CHKMODE_NULL_0000) {
        chkval = 0x0000;
    }
    else if (chkmode == CHKMODE_NULL_FFFF) {
        chkval = 0xFFFF;
    }
    return(chkval);
}

/*计算modbus和*/
static u_short ModbusNet_FrmChkCrc(u_char* buf, u_short length)
{
    u_short i, j;
    u_short val = 0xffff, poly = 0xa001;

    for (i = 0; i < length; i++)
    {
        val ^= buf[i];
        for (j = 0; j < 8; j++)
        {
            if ((val & 0x0001) > 0)
            {
                val >>= 1;
                val ^= poly;
            }
            else
            {
                val >>= 1;
            }
        }
    }
    return val;
}

/*计算累加和*/
static u_short ModbusNet_FrmChkSum(u_char* buf, u_short length)
{
    u_short i, val = 0;

    for (i = 0; i < length; i++)
    {
        val += buf[i];
    }
    return val;
}

/*计算异或和*/
static u_short ModbusNet_FrmChkXor(u_char* buf, u_short length)
{
    u_short i, val = 0;

    for (i = 0; i < length; i++)
    {
        val ^= buf[i];
    }
    return val;
}

static void ModbusNet_PrintDebugInf(struct MDSNETDATA_STR* dp, const char* format, ...)
{
    char str[MAX_DEBUG_LEN];
    va_list _ap;
    int len;

    memset(str, 0, MAX_DEBUG_LEN);
    va_start(_ap, format);
    /*len=vsprintf(str,MAX_DEBUG_LEN,format, _ap);*/
    len = vsprintf(str, format, _ap);
    va_end(_ap);
    if (len == 0) {
        return;
    }

    if (dp == NULL) {
        mdl_pro_printf("[标准网络modbus装置规约]: %s\n", str);
        return;
    }
    else {
        sys_disp_str(SYS_NET_PROTOCOL, dp->con_no, str);
    }

    return;
}

static void ModbusNet_PrintConfigBasic(struct MDSNETDATA_STR* dp)
{
    Init_printf("  /****基本参数****/");
    if (dp->RunMode == RUNMODE_RTU_TCP) {
        Init_printf("\t 适用通信模式=普通点对点模式");
    }
    else if (dp->RunMode == RUNMODE_SERVER_TCP) {
        Init_printf("\t 适用通信模式=串口服务器模式");
    }
    else {
        Init_printf("\t 适用通信模式=NULL");
    }

    Init_printf("\t 装置IP端口=%d", dp->SevPort);

    Init_printf("\t TCP连接周期(秒)=%d", dp->TCPConnectSet);
    Init_printf("\t TCP连接中断超时(秒)=%d", dp->TCPDisconSet / 10);
    Init_printf("\t 报文接收超时(秒)=%d", dp->AskTimeoutSet / 10);
    Init_printf("\t 装置通讯中断超时(秒)=%d", dp->comm_time / 10);
    Init_printf("\t 遥控过程超时(秒)=%d", dp->YkYtTimeset / 10);
    Init_printf("\t 定时上送通讯状态(秒)=%d", dp->SendDevStateSet / 10);
    Init_printf("\t 显示程序内部信息定时(秒)=%d", dp->dbg_out_infor_set / 10);

    if (dp->DebugDisplay == CM_YES) {
        Init_printf("\t 显示文本定义数据处理信息=CM_YES");
    }
    else if (dp->DebugDisplay == CM_NO) {
        Init_printf("\t 显示文本定义数据处理信息=CM_NO");
    }
    else {
        Init_printf("\t 显示文本定义数据处理信息=NULL");
    }
}

static void ModbusNet_PrintConfigProBasic(struct MDSNETDATA_STR* dp)
{
    Init_printf("  /****规约格式配置****/");

    Init_printf("\t 地址码位置(相对首字节)=偏移%d个字节", dp->basic.PosAddr);
    Init_printf("\t 功能码位置(相对首字节)=偏移%d个字节", dp->basic.PosFunc);
}

static void ModbusNet_PrintConfigProDataLen(struct MDSNETDATA_STR* dp)
{
    Init_printf("  /****规约长度配置****/");

    Init_printf("\t 应答报文附加长度字节数=%d", dp->basic.DataNumAdd);

    if (dp->basic.DataNumFig == CM_YES) {
        Init_printf("\t 应答报文包含报文长度=CM_YES");
    }
    else if (dp->basic.DataNumFig == CM_NO) {
        Init_printf("\t 应答报文包含报文长度=CM_NO");
    }
    else {
        Init_printf("\t 应答报文包含报文长度=NULL");
    }
    Init_printf("\t 应答报文长度位置(相对首字节)=偏移%d个字节", dp->basic.DataNumFrm.NumPos);

    if (dp->basic.DataNumFrm.NumByte == CM_YES) {
        Init_printf("\t 应答报文长度占两个字节=CM_YES");
    }
    else if (dp->basic.DataNumFrm.NumByte == CM_NO) {
        Init_printf("\t 应答报文长度占两个字节=CM_NO");
    }
    else {
        Init_printf("\t 应答报文长度占两个字节=NULL");
    }

    if (dp->basic.DataNumFrm.NumOrder == BYTEORDER_LITTLE) {
        Init_printf("\t 应答报文长度字节顺序=从低到高");
    }
    else if (dp->basic.DataNumFrm.NumOrder == BYTEORDER_BIG) {
        Init_printf("\t 应答报文长度字节顺序=从高到低");
    }
    else {
        Init_printf("\t 应答报文长度字节顺序=NULL");
    }

    if (dp->basic.DataNumFrm.NumMode == TYPE_BYTE) {
        Init_printf("\t 应答报文长度计算方式=按单字节");
    }
    else if (dp->basic.DataNumFrm.NumMode == TYPE_WORD) {
        Init_printf("\t 应答报文长度计算方式=按双字节");
    }
    else {
        Init_printf("\t 应答报文长度计算方式=NULL");
    }
}

static void ModbusNet_PrintConfigProDataChk(struct MDSNETDATA_STR* dp)
{
    Init_printf("  /****规约校验配置****/");

    if (dp->basic.TxChkFig == CM_YES) {
        Init_printf("\t 校验发送报文=CM_YES");
    }
    else if (dp->basic.TxChkFig == CM_NO) {
        Init_printf("\t 校验发送报文=CM_NO");
    }
    else {
        Init_printf("\t 校验发送报文=NULL");
    }
    if (dp->basic.RxChkFig == CM_YES) {
        Init_printf("\t 校验接收报文=CM_YES");
    }
    else if (dp->basic.RxChkFig == CM_NO) {
        Init_printf("\t 校验接收报文=CM_NO");
    }
    else {
        Init_printf("\t 校验接收报文=NULL");
    }

    if (dp->basic.DataChkFrm.ChkMode == CHKMODE_CRC) {
        Init_printf("\t 报文校验模式=CRC模式");
    }
    else if (dp->basic.DataChkFrm.ChkMode == CHKMODE_SUM) {
        Init_printf("\t 报文校验模式=累加模式");
    }
    else if (dp->basic.DataChkFrm.ChkMode == CHKMODE_XOR) {
        Init_printf("\t 报文校验模式=异或模式");
    }
    else if (dp->basic.DataChkFrm.ChkMode == CHKMODE_NULL_0000) {
        Init_printf("\t 报文校验模式=不校验、填充0000");
    }
    else if (dp->basic.DataChkFrm.ChkMode == CHKMODE_NULL_FFFF) {
        Init_printf("\t 报文校验模式=不校验、填充FFFF");
    }
    else if (dp->basic.DataChkFrm.ChkMode == CHKMODE_NULL) {
        Init_printf("\t 报文校验模式=无校验码");
    }
    else {
        Init_printf("\t 报文校验模式=NULL");
    }

    Init_printf("\t 校验开始位置(相对首字节)=偏移%d个字节", dp->basic.DataChkFrm.ChkBegin);
    Init_printf("\t 校验结束位置(相对末字节)=偏移%d个字节", dp->basic.DataChkFrm.ChkEnd);
    Init_printf("\t 校验码位置(相对末字节)=偏移%d个字节", dp->basic.DataChkFrm.ChkPos);

    if (dp->basic.DataChkFrm.ChkByte == CM_YES) {
        Init_printf("\t 校验码占两个字节=CM_YES");
    }
    else if (dp->basic.DataChkFrm.ChkByte == CM_NO) {
        Init_printf("\t 校验码占两个字节=CM_NO");
    }
    else {
        Init_printf("\t 校验码占两个字节=NULL");
    }

    if (dp->basic.DataChkFrm.ChkOrder == BYTEORDER_LITTLE) {
        Init_printf("\t 报文校验值字节顺序=从低到高");
    }
    else if (dp->basic.DataChkFrm.ChkOrder == BYTEORDER_BIG) {
        Init_printf("\t 报文校验值字节顺序=从高到低");
    }
    else {
        Init_printf("\t 报文校验值字节顺序=NULL");
    }
}

static void ModbusNet_PrintDevBasicCFG(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p)
{
    Init_printf("\t /=====基本参数配置=====/");

    Init_printf("\t     装置IP地址=%d.%d.%d.%d", (u_char)(dev_p->ipaddr >> 24), (u_char)(dev_p->ipaddr >> 16), (u_char)(dev_p->ipaddr >> 8), (u_char)(dev_p->ipaddr));

    if (dev_p->YcValueType == CM_TRUE)
    {
        Init_printf("\t     遥测采用浮点入库=CM_TRUE");
    }
    else if (dev_p->YcValueType == CM_FALSE)
    {
        Init_printf("\t     遥测采用浮点入库=CM_FALSE");
    }
    else
    {
        Init_printf("\t     遥测采用浮点入库=NULL");
    }

    if ((dev_p->YcHighbyteAhead == CM_YES) && (dev_p->YcHighwordAhead = CM_YES))
    {
        Init_printf("\t     遥测字节顺序=高字节在前、高字在前");
    }
    else if ((dev_p->YcHighbyteAhead == CM_YES) && (dev_p->YcHighwordAhead = CM_NO))
    {
        Init_printf("\t     遥测字节顺序=高字节在前、低字在前");
    }
    else if ((dev_p->YcHighbyteAhead == CM_NO) && (dev_p->YcHighwordAhead = CM_YES))
    {
        Init_printf("\t     遥测字节顺序=低字节在前、高字在前");
    }
    else if ((dev_p->YcHighbyteAhead == CM_NO) && (dev_p->YcHighwordAhead = CM_NO))
    {
        Init_printf("\t     遥测字节顺序=低字节在前、低字在前");
    }
    else
    {
        Init_printf("\t     遥测字节顺序=NULL");
    }

    if ((dev_p->YmHighbyteAhead == CM_YES) && (dev_p->YmHighwordAhead = CM_YES))
    {
        Init_printf("\t     遥脉字节顺序=高字节在前、高字在前");
    }
    else if ((dev_p->YmHighbyteAhead == CM_YES) && (dev_p->YmHighwordAhead = CM_NO))
    {
        Init_printf("\t     遥脉字节顺序=高字节在前、低字在前");
    }
    else if ((dev_p->YmHighbyteAhead == CM_NO) && (dev_p->YmHighwordAhead = CM_YES))
    {
        Init_printf("\t     遥脉字节顺序=低字节在前、高字在前");
    }
    else if ((dev_p->YmHighbyteAhead == CM_NO) && (dev_p->YmHighwordAhead = CM_NO))
    {
        Init_printf("\t     遥脉字节顺序=低字节在前、低字在前");
    }
    else
    {
        Init_printf("\t     遥脉字节顺序=NULL");
    }
}

static void ModbusNet_PrintDevSynTimeCmd(struct MDSNETDATA_STR* dp, struct DEVICEMOD_STR* dev_p)
{
    //struct  SYNTIME_STR *syntime_p;
    //char  	key[128];

    if (dev_p->SynTimeFig == CM_YES)
    {
        Init_printf("\t /====对时功能启用=CM_YES====/");
    }
    else
    {
        Init_printf("\t /====对时功能启用=CM_NO====/");
    }


}


