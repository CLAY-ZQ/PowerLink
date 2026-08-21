/***********************************************************************************
* Copyright (C), DIGIT POWER,2017-2020,All Right Reserved
***********************************************************************************/

#include "rdb/rdb_dispatch.h"
#include "rdb/rdb_init.h"
#include "rdb/rdb_define.h"
#include "sys_func.h"
#include "sys_protocol_interface.h"

#include "mdl_modbus_up.h"

static MODBUS_UP_STRUCT* dp;

static void modbus_up_task(MODBUS_UP_STRUCT* dp);
static void timetask(void);
static void linkProcess(MODBUS_UP_STRUCT* dp);
static int selectMax(int* p_fd, int num);
static void newNetModbus();
static int newAppModbus();
static void fd103Select();
static int modbusAddL1ListBufWithCheck(APPMODBUS* dpa, char* buf, int size);

static void getUpData(MODBUS_UP_STRUCT* dp);
static int MU_createIndexlist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type);
static int MU_createYclist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type);
static int MU_createYxlist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type);
static int MU_createYklist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type);
static int MU_createYtlist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type);
static u_char MU_YkYtCmdToSBus(MODBUS_UP_STRUCT* dp, MU_INDEX_ELEMENT* pControl, u_char iTbid, u_short iSqno);

static struct LBC* createListBuf(enum LBTYPE type, int max_buf);
static int    addListBuf(struct LBC* lbcp, void* bufp, int key, int size);
static void   delListBuf(struct LBC* lbcp);
static void   delListBufByPtr(struct LBC* lbcp, struct LBNODE* ptr);
static void   delListBuflAll(struct LBC* lbcp);
static struct LBNODE* searchNode(struct LBC* lbcp, unsigned int key);

static void updateFd103Set();
static int addFd103Node(int fd, void (*func)(void*), void* arg, int is_active_now);
static int delFd103Node(int fd);

static int modbusListenTcp();
static void modbusAcceptTcpClient();
static void modbusCloseTcpClient(struct CLIENT* client);
static struct CONSOLE* modbusAddClientToConsole(struct CLIENT* p_client);
static int fillAndCheckModbusFifo(MODBUS_RX_FIFO* app_rx_fifo, char* app_msg, int length, int port);
static void sendToModbusAppFifo(char* buf, int length, int port);
static int formModbusProtocolFile();

static int initAppModbus();
static void procModbusApp(APPMODBUS* dp, MODBUS_MSG* msg);
static void frameFunction(APPMODBUS* dp, MODBUS_MSG* msg);
static void initNetModbus();
static void appModbusProcess(FD103* dp);
static void modbusCloseAllConn();
static void modbusTcpReadMessage(FD103* dp);
static void modbusCheckMsgToSend();
static int modbusGetAsdu1(APPMODBUS* dp, char* asdu);
static int modbusSendTcpFrame(struct CONSOLE* console, char* asdu, int length);

static void readUartData(FD103* dp);
static void processUartData(FD103* dp, struct UART* p_uart);
static void procModbusFrame(struct UART* dp, unsigned char* buf);
static void newUart(MODBUS_UP_STRUCT* dp);
static int uartSet(struct UART* dp);
static void uartSetTimeTask();
static void modbus_rtu_check_timer(FD103* dp);
static void readSoftBus(MODBUS_UP_STRUCT* dp);
static inline unsigned char getChar(char* data, int* offset);

void* mdl_modbus_up_init(struct SYS_STRSTREAM* strp, int type, u_int  app_id, u_int group_id)
{
	MODBUS_UP_STRUCT* ndp;
    int ret, errorno, ptr, i;
    int iTmp = 0;
    int num;

	ndp = (MODBUS_UP_STRUCT*)malloc(sizeof(MODBUS_UP_STRUCT));
	if (ndp == NULL) {
		mdl_pro_printf("[MODBUS UP]: dp Memery allocate error, program exit");
		sys_exitpro();
	}

    dp = ndp;

    memset(dp, 0, sizeof(MODBUS_UP_STRUCT));
    dp->board_no = 1;
    dp->app_id = app_id;
    dp->group_id = group_id;
    dp->task_id = 1;
    dp->sh.source_app_id = app_id;
    dp->sh.source_task_id = 1;
    FBInitCircle(&dp->msg_cc, 128);

    ret = SB_register(dp->app_id, dp->group_id, &errorno);
    if (ret < 0)
    {
        printf("[MODBUS UP]:\tSB_register FAIL！\n");
        sys_exitpro();
    }
    ret = SB_recv_register(dp->app_id, dp->task_id, SYS_PIPE_TYPE, &dp->msg_cc, "fastfrequency", &errorno);
    if (ret < 0)
    {
        printf("[MODBUS UP]:\tSB_recv_register FAIL！\n");
        sys_exitpro();
    }
    newUart(dp);

    sys_strseeknext(strp);
    sys_strfind(strp, &strp->buf[strp->pos], "描述=网络");
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "地址=%d", &iTmp);
    dp->net_no = iTmp;
    printf("[MODBUS UP]:dp->net_no=%d\n", dp->net_no);
    sys_strseeknext(strp);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_strfind(strp, &strp->buf[strp->pos], "数目=") == CM_OK) {
        sscanf(&(strp->buf[strp->pos]), "数目=%d", &num);
    }
    if (sys_strfind(strp, &strp->buf[strp->pos], "Number=") == CM_OK) {
        sscanf(&(strp->buf[strp->pos]), "Number=%d", &num);
    }
    for (i = 0; i < num; i++) sys_strseeknext(strp);
    sys_checkRBrkt(strp);

    sys_strseeknext(strp);
    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_strfind(strp, &strp->buf[strp->pos], "数目") == CM_OK) {
        sscanf(&(strp->buf[strp->pos]), "数目=%d", &num);
    }
    if (sys_strfind(strp, &strp->buf[strp->pos], "Number") == CM_OK) {
        sscanf(&(strp->buf[strp->pos]), "Number=%d", &num);
    }
    sys_strseeknext(strp);//[可变信息1]
    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_strfind(strp, &strp->buf[strp->pos], "数目") == CM_OK) {
        sscanf(&(strp->buf[strp->pos]), "数目=%d,%d", &num, &i);
        for (ptr = 0; ptr < num; ptr++) {
            sys_strseeknext(strp);

            if (sys_strfind(strp, &strp->buf[strp->pos], "服务器端口号") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "服务器端口号(INT)=%d", &i) == 1)
                    dp->modbus_tcp_port_number = (u_short)i;
                continue;
            }

            if (sys_strfind(strp, &strp->buf[strp->pos], "心跳间隔(秒)(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "心跳间隔(秒)(INT)=%d", &i) == 1)
                    dp->keep_alive_interval = i;
                    continue;
            }

            if (sys_strfind(strp, &strp->buf[strp->pos], "浮点字节序(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "浮点字节序(INT)=%d", &i) == 1)
                    dp->modbus_float_byteorder = i;
                continue;
            }

            if (sys_strfind(strp, &strp->buf[strp->pos], "对上串口1的串口号(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "对上串口1的串口号(INT)=%d", &i) == 1)
                    dp->uart[0].com_id = i;
                continue;
            }
            if (sys_strfind(strp, &strp->buf[strp->pos], "对上串口1的波特率(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "对上串口1的波特率(INT)=%d", &i) == 1)
                    dp->uart[0].baudrate = i;
                continue;
            }
            if (sys_strfind(strp, &strp->buf[strp->pos], "对上串口1的地址(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "对上串口1的地址(INT)=%d", &i) == 1)
                    dp->uart[0].com_addr = i;
                continue;
            }

            if (sys_strfind(strp, &strp->buf[strp->pos], "对上串口2的串口号(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "对上串口2的串口号(INT)=%d", &i) == 1)
                    dp->uart[1].com_id = i;
                continue;
            }
            if (sys_strfind(strp, &strp->buf[strp->pos], "对上串口2的波特率(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "对上串口2的波特率(INT)=%d", &i) == 1)
                    dp->uart[1].baudrate = i;
                continue;
            }
            if (sys_strfind(strp, &strp->buf[strp->pos], "对上串口2的地址(INT)") == CM_OK) {
                if (sscanf(&(strp->buf[strp->pos]), "对上串口2的地址(INT)=%d", &i) == 1)
                    dp->uart[0].com_addr = i;
                continue;
            }
        }
    }

    sys_checkRBrkt(strp);
    sys_checkRBrkt(strp);

    sys_strseeknext(strp);//规约
    sys_strseeknext(strp);//端口号
    sys_strseeknext(strp);//IP地址
    sys_strseeknext(strp);//装置数目
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "引用表数目=%d", &iTmp);

    for (i = 0; i < iTmp; i++)
    {
        u_int list_no = 0;
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]), "引用表库号=%d", &list_no);
        switch (list_no)
        {
        case 0:
            MU_createYclist(dp, strp, COS_TYPE); //遥测
            break;
        case 1:
            MU_createYxlist(dp, strp, COS_DATA_TYPE); //遥信
            break;
        case 2:
            MU_createIndexlist(dp, strp, COS_TYPE); //遥脉
            break;
        case 3:
            MU_createYklist(dp, strp, ASK_TYPE); //遥控
            break;
        case 4:
            MU_createYtlist(dp, strp, ASK_TYPE); //遥调
            break;
        default:
            break;
        }
    }

    dp->modbus_tcp_port_number = 502;
    dp->language_type = 0;

#if 0
    //如果需要对上串口，需要配置对应参数
    dp->uart[0].com_id = 0;
    dp->uart[0].baudrate = 9600;
    dp->uart[0].com_addr = 1;
#endif
    memset(dp->modbus, 0x00, sizeof(APPMODBUS) * COMM_CONNECT_MAX);

    newNetModbus(dp);
    if (newAppModbus(dp) < 0)
    {
        printf("[MODBUS 对上]: MODBUS newAppModbus error!\n");
        sys_exitpro();
    }

    memset(dp->fdt_103, 0x00, MAX_FD103 * sizeof(FD103));

    dp->modbus_fifo_fd = socket(AF_INET, SOCK_DGRAM, 0);

    initNetModbus(dp);
    initAppModbus(dp);
    formModbusProtocolFile();

    rdb_proc_set_con_sta(&dp->sh, dp->board_no, dp->net_no, RDB_RET_NORMAL);

	//create thread
    ret = sys_thread_creat((void*)&linkProcess, dp, 200000, PTHREAD_PRIORITY);
    if (ret < 0) {
        mdl_pro_printf("[MODBUS 对上]: sys_thread_creat  linkProcess failed.");
        sys_exitpro(); 
    }

    //create thread
    ret = sys_thread_creat((void*)&readSoftBus, dp, 200000, PTHREAD_PRIORITY);
    if (ret < 0) {
        mdl_pro_printf("[MODBUS 对上]: readSoftBus  linkProcess failed.");
        sys_exitpro();
    }

	ret = sys_thread_creat((void*)&modbus_up_task, dp, 200000, PTHREAD_PRIORITY);
	if (ret < 0) {
		mdl_pro_printf("[MODBUS 对上]: sys_thread_creat  modbus_up_task failed.");
		sys_exitpro();
	}

    ret = sys_thread_creat((void*)&timetask, NULL, 200000, PTHREAD_PRIORITY);
    if (ret < 0) {
        mdl_pro_printf("[MODBUS 对上]: sys_thread_creat  timetask failed.");
        sys_exitpro();
    }


	return dp;
}

//创建列表
static int MU_createIndexlist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type)
{
    int	 item_num, i, list_no, ret, tmp[8];
    float afReadVal[2] = { 0,0 };
    char acTmp[64];
    struct SB_HEAD sh;
    MU_INDEX_ELEMENT* paElement;
    u_int fig = 0;
    list_no = 0;

    sh.source_app_id = dp->app_id;
    sh.source_task_id = dp->task_id;
    sh.destination_app_id = RDB_APP_ID;
    sh.destination_task_id = 1;

    //sys_strseeknext(strp);
    {
        //sscanf(&(strp->buf[strp->pos]), "引用表库号=%d", &list_no);
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &fig);
        sys_strseeknext(strp);
        //sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", acTmp);
        if (fig > 4)
            return -1;
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &item_num);
    }
    if (item_num > MAX_ITEM_NUM || item_num <= 0)
        return -1;
    paElement = calloc(item_num, sizeof(MU_INDEX_ELEMENT));
    switch (fig)
    {
    case 1:
        dp->paYxList = paElement;
        dp->iYxNums = item_num;
        break;
    case 2:
        dp->paYmList = paElement;
        dp->iYmNums = item_num;
        break;
    case 3:
        dp->paYkList = paElement;
        dp->iYkNums = item_num;
        break;
    case 4:
        dp->paYtList = paElement;
        dp->iYtNums = item_num;
        break;
    default:
        dp->paYcList = paElement;
        dp->iYcNums = item_num;
        break;
    }

    for (i = 0; i < item_num; i++) {
        sys_strseeknext(strp);
        if (fig == 0 || fig == 2 || fig == 4) {
            sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%f,%f,%s", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &afReadVal[0], &afReadVal[1], acTmp);
            paElement[i].iValType = 7;
        }
        else {
            sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%s", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], acTmp);
            paElement[i].iValType = 9;
        }
        paElement[i].iDevAddr = tmp[0];
        paElement[i].iGroup = tmp[1];
        paElement[i].iItemNo = tmp[2];
        paElement[i].iYb = tmp[3];
        paElement[i].fOffset = afReadVal[0];
        paElement[i].fCeo = afReadVal[1];
        paElement[i].uVal.float_val = 0;
        paElement[i].uVal.pp = paElement[i].uVal.avalue; //调试用
    }
    if (event_type != -1) {
        ret = rdb_proc_register_list_hook(&sh, dp->app_id, dp->task_id, 0, dp->app_id, list_no, event_type, 0, 0, NULL);
        if (ret != 0) {
            mdl_pro_printf("\n sys_createIndexlist err,the prog will exit ");
            sys_exitpro();
        }
    }
    return 0;
}
//创建列表
static int MU_createYclist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type)
{
    int	 item_num, i, list_no, ret, tmp[8];
    float afReadVal[2] = { 0,0 };
    char acTmp[64];
    struct SB_HEAD sh;
    MU_INDEX_ELEMENT* paElement;
    u_int fig = 0;
    list_no = 0;

    sh.source_app_id = dp->app_id;
    sh.source_task_id = dp->task_id;
    sh.destination_app_id = RDB_APP_ID;
    sh.destination_task_id = 1;

    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &fig);
    sys_strseeknext(strp);
    //sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", acTmp);
    if (fig > 4)
        return -1;
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &item_num);

    if (item_num > MAX_ITEM_NUM || item_num <= 0)
        return -1;
    paElement = calloc(item_num, sizeof(MU_INDEX_ELEMENT));

    dp->paYcList = paElement;
    dp->iYcNums = item_num;

    for (i = 0; i < item_num; i++) {
        sys_strseeknext(strp);

        sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%f,%f,%s", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &afReadVal[0], &afReadVal[1], acTmp);
        paElement[i].iValType = 7;

        paElement[i].iDevAddr = tmp[0];
        paElement[i].iGroup = tmp[1];
        paElement[i].iItemNo = tmp[2];
        paElement[i].iYb = tmp[3];
        paElement[i].fOffset = afReadVal[0];
        paElement[i].fCeo = afReadVal[1];
        paElement[i].uVal.float_val = 0;
        paElement[i].uVal.pp = paElement[i].uVal.avalue; //调试用
        paElement[i].iFirstTrigFlg = 0;
        sprintf(paElement[i].desc, acTmp);
    }
    if (event_type != -1) {
        ret = rdb_proc_register_list_hook(&sh, dp->app_id, dp->task_id, 0, dp->app_id, list_no, event_type, 0, 0, NULL);
        if (ret != 0) {
            mdl_pro_printf("\n sys_createIndexlist err,the prog will exit ");
            sys_exitpro();
        }
    }
    return 0;
}
//创建列表
static int MU_createYxlist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type)
{
    int	 item_num, i, list_no, ret, tmp[8];
    float afReadVal[2] = { 0,0 };
    char acTmp[64];
    struct SB_HEAD sh;
    MU_INDEX_ELEMENT* paElement;
    u_int fig = 0;
    list_no = 1;

    sh.source_app_id = dp->app_id;
    sh.source_task_id = dp->task_id;
    sh.destination_app_id = RDB_APP_ID;
    sh.destination_task_id = 1;

    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &fig);
    sys_strseeknext(strp);
    //sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", acTmp);
    if (fig > 4)
        return -1;
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &item_num);

    if (item_num > MAX_ITEM_NUM || item_num <= 0)
        return -1;
    paElement = calloc(item_num, sizeof(MU_INDEX_ELEMENT));

    dp->paYxList = paElement;
    dp->iYxNums = item_num;


    for (i = 0; i < item_num; i++) {
        sys_strseeknext(strp);

        sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%s", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], acTmp);
        paElement[i].iValType = 9;

        paElement[i].iDevAddr = tmp[0];
        paElement[i].iGroup = tmp[1];
        paElement[i].iItemNo = tmp[2];
        paElement[i].iYb = tmp[3];
        paElement[i].fOffset = afReadVal[0];
        paElement[i].fCeo = afReadVal[1];
        paElement[i].uVal.float_val = 0;
        paElement[i].uVal.pp = paElement[i].uVal.avalue; //调试用
        sprintf(paElement[i].desc, acTmp);

    }
    if (event_type != -1) {
        ret = rdb_proc_register_list_hook(&sh, dp->app_id, dp->task_id, 0, dp->app_id, list_no, event_type, 0, 0, NULL);
        if (ret != 0) {
            mdl_pro_printf("\n sys_createIndexlist err,the prog will exit ");
            sys_exitpro();
        }
    }
    return 0;
}
//创建列表
static int MU_createYtlist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type)
{
    int	 item_num, i, list_no, ret, tmp[8];
    float afReadVal[2] = { 0,0 };
    char acTmp[64];
    struct SB_HEAD sh;
    MU_INDEX_ELEMENT* paElement;
    u_int fig = 0;
    list_no = 4;

    sh.source_app_id = dp->app_id;
    sh.source_task_id = dp->task_id;
    sh.destination_app_id = RDB_APP_ID;
    sh.destination_task_id = 1;

    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &fig);
    sys_strseeknext(strp);
    //sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", acTmp);
    if (fig > 4)
        return -1;
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &item_num);

    if (item_num > MAX_ITEM_NUM || item_num <= 0)
        return -1;
    paElement = calloc(item_num, sizeof(MU_INDEX_ELEMENT));

    dp->paYtList = paElement;
    dp->iYtNums = item_num;

    for (i = 0; i < item_num; i++) {
        sys_strseeknext(strp);

        sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%f,%f,%s", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &afReadVal[0], &afReadVal[1], acTmp);
        paElement[i].iValType = 7;

        paElement[i].iDevAddr = tmp[0];
        paElement[i].iGroup = tmp[1];
        paElement[i].iItemNo = tmp[2];
        paElement[i].iYb = tmp[3];
        paElement[i].fOffset = afReadVal[0];
        paElement[i].fCeo = afReadVal[1];
        paElement[i].uVal.float_val = 0;
        paElement[i].uVal.pp = paElement[i].uVal.avalue; //调试用
        paElement[i].iFirstTrigFlg = 0;
        sprintf(paElement[i].desc, acTmp);
    }
    if (event_type != -1) {
        ret = rdb_proc_register_list_hook(&sh, dp->app_id, dp->task_id, 0, dp->app_id, list_no, event_type, 0, 0, NULL);
        if (ret != 0) {
            mdl_pro_printf("\n sys_createIndexlist err,the prog will exit ");
            sys_exitpro();
        }
    }
    return 0;
}

static int MU_createYklist(MODBUS_UP_STRUCT* dp, struct SYS_STRSTREAM* strp, int event_type)
{
    int	 item_num, i, list_no, ret, tmp[8];
    float afReadVal[2] = { 0,0 };
    char acTmp[64];
    struct SB_HEAD sh;
    MU_INDEX_ELEMENT* paElement;
    u_int fig = 0;
    list_no = 3;

    sh.source_app_id = dp->app_id;
    sh.source_task_id = dp->task_id;
    sh.destination_app_id = RDB_APP_ID;
    sh.destination_task_id = 1;

    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &fig);
    sys_strseeknext(strp);
    //sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", acTmp);
    if (fig > 4)
        return -1;
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &item_num);

    if (item_num > MAX_ITEM_NUM || item_num <= 0)
        return -1;
    paElement = calloc(item_num, sizeof(MU_INDEX_ELEMENT));

    dp->paYkList = paElement;
    dp->iYkNums = item_num;

    for (i = 0; i < item_num; i++) {
        sys_strseeknext(strp);

        sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%s", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], acTmp);
        paElement[i].iValType = 9;

        paElement[i].iDevAddr = tmp[0];
        paElement[i].iGroup = tmp[1];
        paElement[i].iItemNo = tmp[2];
        paElement[i].iYb = tmp[3];
        paElement[i].fOffset = afReadVal[0];
        paElement[i].fCeo = afReadVal[1];
        paElement[i].uVal.float_val = 0;
        paElement[i].uVal.pp = paElement[i].uVal.avalue; //调试用
        sprintf(paElement[i].desc, acTmp);
    }
    if (event_type != -1) {
        ret = rdb_proc_register_list_hook(&sh, dp->app_id, dp->task_id, 0, dp->app_id, list_no, event_type, 0, 0, NULL);
        if (ret != 0) {
            mdl_pro_printf("\n FF_createYklist err,the prog will exit ");
            sys_exitpro();
        }
    }
    return 0;
}

static void readSoftBus(MODBUS_UP_STRUCT* dp)
{
    while (1)
    {
        int len;
        int     msg_head_id;
        u_short	data_len, addr;
        struct  RDB_RESP_DATA* rdb_resp_data_p;
        struct  SOFT_BUS_HEAD* sb_head;
        struct	EXT_HEAD* ext_head_p;
        while (1)
        {
            len = FBReadElement(&dp->msg_cc, dp->msg_buf, MAX_MSG_LEN);
            for (; len > 0; len = FBReadElement(&dp->msg_cc, dp->msg_buf, MAX_MSG_LEN))
            {
                dp->msg_len = len;
                msg_head_id = dp->msg_buf[0] * 0x1000000 + dp->msg_buf[1] * 0x10000 + dp->msg_buf[2] * 0x100 + dp->msg_buf[3];
                switch (msg_head_id)
                {
                case   	0x68686868:
                    sb_head = (struct  SOFT_BUS_HEAD*)dp->msg_buf;
                    if (sb_head->source_app_id == RDB_APP_ID)
                    {
                        rdb_resp_data_p = (struct RDB_RESP_DATA*)&dp->msg_buf[sizeof(struct SOFT_BUS_HEAD)];
                        switch (NTOHL(rdb_resp_data_p->interface_id))
                        {
                        case RDB_PROC_DISPATCH_TOP:
                        case RDB_PROC_REGISTER_DEVMSG:
                            data_len = NTOHS(rdb_resp_data_p->resp.dev_msg.len);
                            ext_head_p = (struct EXT_HEAD*)rdb_resp_data_p->resp.dev_msg.buf;
                            addr = (ext_head_p->destination_dev_addr[0] << 8) | (ext_head_p->destination_dev_addr[1]);
                            //暂时不处理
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
            usleep(10000);
        }

        return;
    }
}

static void linkProcess(MODBUS_UP_STRUCT* dp)
{
    while (1)
    {
        fd103Select(dp);
    }
}

static void  modbusCheckSockActivity(void)
{
    int i;

    // 判断TCP超时断开连接
    for (i = 0; i < MAXCONSOLE; i++)               //timeout check
    {
        if (dp->tcp_console[i].used)
        {
            if (dp->keep_alive_interval == 0)
            {
                dp->tcp_console[i].tcp_timeout = 0;
            }
            else if (dp->tcp_console[i].tcp_timeout > (dp->keep_alive_interval * 1000 / TIMER_MS))
            {
                // 当TCP超时没有收到数据，关闭TCP连接，准备接收新的TCP连接
                printf("Error: Modbus Tcp timeout, console addr=%s will be disconnected!\n", inet_ntoa(dp->tcp_console[i].client[0]->client_addr));
                modbusCloseTcpClient(dp->tcp_console[i].client[0]);
                dp->tcp_console[i].tcp_timeout = 0;
            }
            else
            {
                dp->tcp_console[i].tcp_timeout++;
            }
        }
    }
    modbusCheckMsgToSend();
}

static void timetask(void)
{
    while (1)
    {
        modbusCheckSockActivity();      // 判断网口连接超时 及 定时发送心跳报文
        uartSetTimeTask();              // 防止修改串口规约时，一个进程没有关掉串口，另外一个进程打开串口失败，造成无法通讯 
        usleep(500000);
    }
}

static void modbus_up_task(MODBUS_UP_STRUCT* dp)
{
    fd_set read_set;
    int local_fd_num, local_fd[64], select_width, select_ready_num;
    struct timeval time_out;

    while (1)
    {
        time_out.tv_sec = 0;
        time_out.tv_usec = 500000;

        FD_ZERO(&read_set);
        local_fd_num = 0;

        FD_SET(dp->hUdpsk, &read_set);
        local_fd[local_fd_num++] = dp->hUdpsk;

        select_width = selectMax(local_fd, local_fd_num);

        // select操作在没有数据情况下会阻塞本线程,而使CPU去执行其他线程
        select_ready_num = select(select_width, &read_set, NULL, NULL, &time_out);

        // 没有接收到任何数据,则继续循环select等待
        if (select_ready_num <= 0) continue;

        // --------------处理TCP数据监听端口是否有收到新的连接--------------------------
        if (FD_ISSET(dp->hUdpsk, &read_set))
        {
            appModbusProcess(&dp->fdt_app);
        }
    }
}

static void appModbusProcess(FD103* fdp)
{
    int i, num, data_length, fifo_data_length;
    MODBUS_RX_FIFO* p_modbus_rx_fifo;
    Uint8 start_flag, end_flag;
    APPMODBUS* p_modbus = NULL;

    num = recv(fdp->fd, fdp->buf + fdp->rd_cursor, sizeof(fdp->buf) - fdp->rd_cursor, 0);
    if (num <= 0)
    {
        printf("[MODBUS UP]: ERROR fifo read\n");
        return;
    }

    fdp->rd_cursor += num;
    while (fdp->rd_cursor >= 6)
    {
        p_modbus_rx_fifo = (MODBUS_RX_FIFO*)fdp->buf;
        start_flag = p_modbus_rx_fifo->data.start_flag;
        data_length = p_modbus_rx_fifo->data.data_length_low + (p_modbus_rx_fifo->data.data_length_high << 8);
        if ((start_flag == MODBUS_FIFO_START_FLAG) && (data_length <= MODBUS_FIFO_DATA_LENGTH))
        {
            fifo_data_length = data_length + 5;
            if (fdp->rd_cursor >= fifo_data_length)
            {
                if (data_length == MODBUS_FIFO_DATA_LENGTH)
                    end_flag = p_modbus_rx_fifo->data.reserved_end_flag;
                else
                    end_flag = p_modbus_rx_fifo->data.app_buf[data_length];

                if (end_flag == MODBUS_FIFO_END_FLAG)
                {
                    // app103_rx_fifo数据块校验通过后执行应用层处理函数
                    p_modbus = &dp->modbus[(int)p_modbus_rx_fifo->data.port];
                    procModbusApp(p_modbus, (MODBUS_MSG*)p_modbus_rx_fifo->data.app_buf);

                    if (p_modbus->app_length)
                    {
                        modbusAddL1ListBufWithCheck(p_modbus, (char*)p_modbus->app_data, p_modbus->app_length);
                    }
                    fdp->rd_cursor -= fifo_data_length;
                    memmove(fdp->buf, fdp->buf + fifo_data_length, fdp->rd_cursor);
                    continue;
                }
                else    // 尾部标识字符错误
                {
                    printf("[MODBUS UP]:rx fifo tail char error!, rd_cursor=%d, data_length=%d, end_flag=0x%02x", fdp->rd_cursor, data_length, end_flag);

                    for (i = 1; i < fdp->rd_cursor; i++)     // 搜索新的头部标识字符（跳过第一个字符）
                    {
                        if (fdp->buf[i] == MODBUS_FIFO_START_FLAG)
                        {
                            memmove(fdp->buf, fdp->buf + i, fdp->rd_cursor - i);
                            break;
                        }
                    }

                    if (i >= fdp->rd_cursor)
                    {
                        fdp->rd_cursor = 0;
                    }
                    else
                    {
                        fdp->rd_cursor -= i;
                    }
                }
            }
            else    // 有效数据个数不满足暂时返回
            {
                break;
            }
        }
        else    // 头部标识字符或数据长度错误
        {
            printf("[MODBUS UP]: rx fifo head char error!, rd_cursor=%d, start_flag=0x%02x, data_length=%d", fdp->rd_cursor, start_flag, data_length);

            for (i = 1; i < fdp->rd_cursor; i++)     // 搜索新的头部标识字符（跳过第一个字符）
            {
                if (fdp->buf[i] == MODBUS_FIFO_START_FLAG)
                {
                    memmove(fdp->buf, fdp->buf + i, fdp->rd_cursor - i);
                    break;
                }
            }

            if (i >= fdp->rd_cursor)
            {
                fdp->rd_cursor = 0;
            }
            else
            {
                fdp->rd_cursor -= i;
            }
        }
    }

    return;
}

static int selectMax(int* p_fd, int num)
{
    int i, select_max_num;

    select_max_num = *p_fd;
    for (i = 1; i < num; i++)
    {
        if (select_max_num < *(p_fd + i))
            select_max_num = *(p_fd + i);
    }

    return (select_max_num + 1);
}

static void newNetModbus()
{
    int i;

    for (i = 0; i < MAXCLIENT; i++)
    {
        dp->tcp_client[i].iscon = 0;
        dp->tcp_client[i].fd = -1;
        dp->tcp_client[i].console = NULL;
    }
    for (i = 0; i < MAXCONSOLE; i++)
    {
        memset(&dp->tcp_console[i], 0x00, sizeof(struct  CONSOLE));
        dp->tcp_console[i].app_modbus = &dp->modbus[i + MAX_RS485];
    }
}

static int newAppModbus()
{
    int i;

    for (i = 0; i < COMM_CONNECT_MAX; i++)
    {
        dp->modbus[i].port = i;

        dp->modbus[i].l1_list_buf = createListBuf(APPEND, LIST_BUF_FRAME_NUM_MAX);
        if (dp->modbus[i].l1_list_buf == NULL)
        {
            printf("ERROR: MODBUS createListBuf l1_list_buf error!\n");
            return -1;
        }
        pthread_mutex_create(&(dp->modbus[i].l1_mutex));
        pthread_mutex_create(&(dp->modbus[i].msg_send_mutex));
    }

    return 0;
}

struct LBC* createListBuf(enum LBTYPE type, int max_buf)
{
    struct LBC* lbcp;
    lbcp = (struct LBC*)calloc(1, sizeof(struct LBC));
    if (lbcp == NULL)
    {
        perror("");
        return lbcp;
    }
    lbcp->head = NULL;
    lbcp->end = NULL;
    lbcp->type = type;
    lbcp->max_buf = max_buf;
    lbcp->buf_num = 0;
    return lbcp;
}

// 从尾部添加
int addListBuf(struct LBC* lbcp, void* bufp, int key, int size)
{
    struct LBNODE* lbp;
    char* buf = (char*)bufp;
    int            i;

    if (lbcp->type == REPLACE)
    {
        lbp = lbcp->head;
        while (lbp != NULL)
        {
            if (lbp->key != key)
            {
                lbp = lbp->next;
            }
            else
            {
                for (i = 0; i < lbp->size; i++) lbp->data[i] = buf[i];
                return 0;
            }
        }
    }
    if ((lbcp->buf_num + 1) >= lbcp->max_buf)
        return -1;

    lbp = (struct LBNODE*)malloc(sizeof(struct LBNODE) + size);// 此处相当于将lbp->data[1]扩充为size+1
    if (lbp == NULL)   return -1;
    lbp->prev = lbcp->end;
    lbp->next = NULL;
    lbp->size = size;
    lbp->key = key;
    for (i = 0; i < size; i++) lbp->data[i] = buf[i];
    if (lbcp->head == NULL)
    {
        lbcp->head = lbp;
        lbcp->end = lbp;
    }
    else
    {
        lbcp->end->next = lbp;
        lbcp->end = lbp;
    }
    lbcp->buf_num++;
    return 1;
}

// 从头部删除
void delListBuf(struct LBC* lbcp)
{
    struct LBNODE* lbp;
    if (!lbcp->head) return;

    lbp = lbcp->head;
    if (lbcp->head == lbcp->end)  //buf_num==1 or 0
    {
        lbcp->head = NULL;
        lbcp->end = NULL;
    }
    else
    {
        lbcp->head = lbcp->head->next;
        lbcp->head->prev = NULL;
    }
    lbcp->buf_num--;
    free(lbp);
    lbcp = 0;
}

void delListBufByPtr(struct LBC* lbcp, struct LBNODE* ptr)
{
    if (!lbcp || !ptr) return;

    if (!ptr->prev)
    {
        delListBuf(lbcp);
        return;
    }
    if (lbcp->end == ptr)lbcp->end = ptr->prev;
    ptr->prev->next = ptr->next;
    lbcp->buf_num--;
    free(ptr);
}

void delListBuflAll(struct LBC* lbcp)
{
    //    int cnt=0;
    //
    //    if(!lbcp->head) return;
    //
    //    while(lbcp->head && cnt<lbcp->max_buf)
    //    {
    //        delListBuf(lbcp);
    //        cnt++;
    //    }
    //
    //    if(lbcp->head || lbcp->buf_num)
    //        printf("ERROR: delListBuflAll\n");

    if (!lbcp->head) return;
    while (lbcp->head)
    {
        delListBuf(lbcp);
    }

    return;
}


struct LBNODE* searchNode(struct LBC* lbcp, unsigned int key)
{
    struct LBNODE* lbp;

    lbp = lbcp->head;
    while (lbp != NULL)
    {
        if (lbp->key == key)return lbp;
        lbp = lbp->next;
    }
    return NULL;
}

static void initNetModbus()
{
    if (modbusListenTcp() == 1)
    {
        addFd103Node(dp->modbus_tcplistensock, (void*)modbusAcceptTcpClient, NULL, ACTIVE_NOW);
    }
    else
    {
        if (dp->modbus_tcplistensock > 0)
            ts_close(dp->modbus_tcplistensock);
        dp->modbus_tcplistensock = -1;
    }

    return;
}

static int modbusListenTcp()
{
    struct sockaddr_in server;
    int i;

    if ((dp->modbus_tcplistensock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("[MODBUS UP]:modbusListenTcp socket()\n");
        return 0;
    }

    i = 1;
    if (setsockopt(dp->modbus_tcplistensock, SOL_SOCKET, SO_REUSEADDR, &i, sizeof(i)) < 0)
    {
        printf("[MODBUS UP]:modbusListenTcp setsockopt()");
        return 0;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(dp->modbus_tcp_port_number);
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(dp->modbus_tcplistensock, (struct sockaddr*)&server, sizeof(server)) < 0)
    {
        printf("[MODBUS UP]:modbusListenTcp bind()");
        return 0;
    }

    if (listen(dp->modbus_tcplistensock, 20) < 0)
    {
        printf("[MODBUS UP]:modbusListenTcp listen()");
        return 0;
    }

    return 1;
}

static void updateFd103Set()
{
    int i;

    dp->max_fd_103 = -1;
    FD_ZERO(&dp->read_set_save_103);

    for (i = 0; i < MAX_FD103; i++)
    {
        if ((dp->fdt_103[i].active == ACTIVE_NOW) && (dp->fdt_103[i].fd > 0))
        {
            FD_SET(dp->fdt_103[i].fd, &dp->read_set_save_103);
            if (dp->fdt_103[i].fd > dp->max_fd_103) dp->max_fd_103 = dp->fdt_103[i].fd;
        }
        else
        {
            dp->fdt_103[i].active = ACTIVE_LATER;
            dp->fdt_103[i].fd = -1;
        }
    }
}

static int addFd103Node(int fd, void (*func)(void*), void* arg, int is_active_now)
{
    int i;
    for (i = 0; i < MAX_FD103; i++)
    {
        if (dp->fdt_103[i].fd <= 0 && dp->fdt_103[i].active == ACTIVE_LATER)
        {
            dp->fdt_103[i].fd = fd;
            dp->fdt_103[i].read = func;
            dp->fdt_103[i].arg = arg;
            dp->fdt_103[i].last_active_time = sys_get_soft_timer();
            dp->fdt_103[i].rd_cursor = 0;
            dp->fdt_103[i].active = is_active_now;
            updateFd103Set(dp);
            return 1;
        }
    }
    if (i == MAX_FD103)
    {
        printf("[MODBUS up] ERROR: fd=%d over max\n", fd);
        return 0;
    }
}

static int delFd103Node(int fd)
{
    int i;
    for (i = 0; i < MAX_FD103; i++)
    {
        if (dp->fdt_103[i].fd == fd)
        {
            dp->fdt_103[i].fd = -1;
            dp->fdt_103[i].active = ACTIVE_LATER;
        }
    }
    updateFd103Set();

    return 1;
}

static void modbusAcceptTcpClient()
{
    struct  sockaddr_in addr;
    u_int   addrlength;
    int     i, conn, on;

    addrlength = sizeof(struct sockaddr_in);
    conn = accept(dp->modbus_tcplistensock, (struct sockaddr*)&addr, &addrlength);
    if (conn <= 0)
    {
        printf("[MODBUS UP]:modbus_tcplistensock accept()");
        modbusCloseAllConn();
        initNetModbus();
        return;
    }
    on = 1;
    setsockopt(conn, IPPROTO_TCP, TCP_NODELAY, (char*)&on, sizeof(on));
    on = 1;
    setsockopt(conn, SOL_SOCKET, SO_REUSEADDR, (char*)&on, sizeof(on));

    for (i = 0; i < MAXCLIENT; i++)
    {
        if (dp->tcp_client[i].iscon == 0)
        {
            printf("[MODBUS UP]: Tcp client %d connected, ip=%s\n", i, inet_ntoa(*((struct in_addr*)&addr.sin_addr.s_addr)));
            dp->tcp_client[i].client_addr = addr.sin_addr;
            dp->tcp_client[i].iscon = 1;
            dp->tcp_client[i].fd = conn;
            dp->tcp_client[i].console = NULL;

            addFd103Node(conn, (void*)modbusTcpReadMessage, &dp->tcp_client[i], ACTIVE_NOW);

            return;
        }
    }
    printf("[MODBUS UP]: reach client uplimit\n");
    ts_close(conn);

    return;
}

static void modbusCloseAllConn()
{
    int i;

    if (dp->modbus_tcplistensock > 0)
    {
        delFd103Node(dp->modbus_tcplistensock);
        ts_close(dp->modbus_tcplistensock);
        dp->modbus_tcplistensock = -1;
    }

    for (i = 0; i < MAXCLIENT; i++)
        modbusCloseTcpClient(&dp->tcp_client[i]);

    return;
}

static void modbusCloseTcpClient(struct CLIENT* client)
{
    if ((client != NULL) && (client->iscon == 1))
    {
        printf("[MODBUS UP]:MODBUS Tcp client disconnected\n");

        //删除对应的console
        if (client->console)
        {
            client->console->used = 0;
            client->console->app_modbus->active = 0;
            client->console->app_modbus->client_addr = 0;
            client->console->client[0] = NULL;
            client->console = NULL;
        }

        if (client->fd > 0)
        {
            delFd103Node(client->fd);
            ts_close(client->fd);
        }

        client->fd = -1;
        client->iscon = 0;
        client = NULL;
    }

    return;
}

static void modbusTcpReadMessage(FD103* fdp)
{
    int num, offset;
    Uint16 tid, pid, length;
    Uint8 uid;
    struct CLIENT* client;

    client = (struct CLIENT*)(fdp->arg);
    if (client == NULL)
    {
        printf("[MODBUS UP]:client == NULL");
        return;
    }

    if (fdp->rd_cursor >= sizeof(fdp->buf))
    {
        printf("[MODBUS UP]:receive_buffer is full");
        fdp->rd_cursor = 0;
        return;
    }

    if (fdp->fd <= 0)
    {
        printf("[MODBUS UP]:error fd <= 0");
        return;
    }

    num = recv(fdp->fd, fdp->buf + fdp->rd_cursor, sizeof(fdp->buf) - fdp->rd_cursor, 0);

    if (num > 0)
    {
        board_send_net_watch_data(fdp->buf + fdp->rd_cursor, num, TCP_DATA, RX_DIR, dp->net_no, 0xffffffff,
            0xffffffff, 0xaaaa);

        fdp->rd_cursor += num;

        if (fdp->rd_cursor >= sizeof(fdp->buf))
        {
            printf("[MODBUS UP]:receive_buffer is full");
            fdp->rd_cursor = 0;
            return;
        }

        while (fdp->rd_cursor >= 12)
        {
            offset = 0;
            tid = (getChar(fdp->buf, &offset) << 8) + getChar(fdp->buf, &offset);        //Transaction Identifier
            pid = (getChar(fdp->buf, &offset) << 8) + getChar(fdp->buf, &offset);         //Protocol Identifier
            length = (getChar(fdp->buf, &offset) << 8) + getChar(fdp->buf, &offset);      //Length
            uid = getChar(fdp->buf, &offset);         //Unit Identifier
            if ((length + 6) > sizeof(fdp->buf))
            {
                fdp->rd_cursor = 0;
                printf("[MODBUS UP]:(receice_length=%d) > (buffer_max_length=%d)", (length + 6), MAX_FD103_BUF_LEN);
                return;
            }

            if (fdp->rd_cursor >= (length + 6))
            {
                if (client->console == NULL)
                {
                    client->console = modbusAddClientToConsole(client);
                    if (client->console == NULL) return;         //add to console failed
                }
                client->console->tid = tid;        //Transaction Identifier
                client->console->pid = pid;        //Protocol Identifier
                client->console->length = length;  //Length
                client->console->uid = uid;        //Unit Identifier
                client->console->tcp_timeout = 0;  //timeout register

                // linkprocess 与 app之间使用fifo通信                
                sendToModbusAppFifo(fdp->buf + 7, length - 1, client->console->app_modbus->port);
                client->console->app_modbus->received_frame++;

                // 若不加入本判断会导致非法退出(HTM RELEASE)
                if (fdp->rd_cursor >= (length + 6))
                {
                    fdp->rd_cursor -= (length + 6);
                    memmove(fdp->buf, fdp->buf + length + 6, fdp->rd_cursor);
                }
            }
            else
            {
                break;
            }
        }
    }
    else if (num == 0)
    {
        printf("[MODBUS UP]:read(), passive close\n");
        modbusCloseTcpClient(client);
    }
    else if (num < 0)
    {
        if (errno != EINTR && errno != EAGAIN)
        {
            printf("[MODBUS UP]: read() other err\n");
            modbusCloseTcpClient(client);
        }
    }

    return;
}

static inline unsigned char getChar(char* data, int* offset)
{
    unsigned char value;

    value = *(unsigned char*)(data + *offset);
    (*offset)++;

    return value;
}

static struct CONSOLE* modbusAddClientToConsole(struct CLIENT* p_client)
{
    int i;

    for (i = 0; i < MAXCONSOLE; i++)
    {
        if ((dp->tcp_console[i].used == 1) && (dp->tcp_console[i].addr == p_client->client_addr.s_addr)
            && (dp->tcp_console[i].client[0] != NULL))
        {
            printf("[MODBUS UP]: reconnect ipaddr %s\n", inet_ntoa(dp->tcp_console[i].client[0]->client_addr));
            printf("[MODBUS UP]: console %d net A disconnected\n", i);
            modbusCloseTcpClient(dp->tcp_console[i].client[0]);
            break;
        }
    }

    for (i = 0; i < MAXCONSOLE; i++)
    {
        if ((dp->tcp_console[i].used == 0) && (dp->tcp_console[i].client[0] == NULL))
        {
            dp->tcp_console[i].used = 1;
            dp->tcp_console[i].client[0] = p_client;       // 只连A网
            dp->tcp_console[i].addr = p_client->client_addr.s_addr;
            dp->tcp_console[i].app_modbus->active = 1;
            dp->tcp_console[i].app_modbus->client_addr = p_client->client_addr.s_addr;
            printf("[MODBUS UP]: console %d net A connected\n", i);
            return &dp->tcp_console[i];
        }
    }
    // 达到节点连接上限
    printf("[MODBUS UP]: reach console uplimit\n");
    modbusCloseTcpClient(p_client);

    return NULL;
}

static void sendToModbusAppFifo(char* buf, int length, int port)
{
    if (fillAndCheckModbusFifo(&(dp->app_rx_fifo), buf, length, port) < 0) return;

    if (dp->modbus_fifo_fd > 0)
    {
        memset((char*)&dp->tUdpAddr, 0, sizeof(struct sockaddr_in));
        dp->tUdpAddr.sin_family = AF_INET;
        dp->tUdpAddr.sin_port = htons(6002);
        dp->tUdpAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
        sendto(dp->modbus_fifo_fd, dp->app_rx_fifo.buf, (length + 5), 0,(struct sockaddr*) & dp->tUdpAddr, sizeof(struct sockaddr_in));
    }
    else
    {
        printf("[MODBUS UP]: error modbus_fifo_fd <= 0");
    }

    return;
}

static int fillAndCheckModbusFifo(MODBUS_RX_FIFO* app_rx_fifo, char* app_msg, int length, int port)
{
    if (length > MODBUS_FIFO_DATA_LENGTH)
    {
        printf("[MODBUS UP]:app frame length=%d > APP103_FIFO_DATA_LENGTH(=%d)\n", length, MODBUS_FIFO_DATA_LENGTH);
        return -1;
    }

    app_rx_fifo->data.port = port;
    app_rx_fifo->data.start_flag = MODBUS_FIFO_START_FLAG;
    app_rx_fifo->data.data_length_low = length & 0xff;
    app_rx_fifo->data.data_length_high = (length >> 8) & 0xff;
    memcpy(app_rx_fifo->data.app_buf, app_msg, length);

    if (length == MODBUS_FIFO_DATA_LENGTH)
        app_rx_fifo->data.reserved_end_flag = MODBUS_FIFO_END_FLAG;
    else
        app_rx_fifo->data.app_buf[length] = MODBUS_FIFO_END_FLAG;

    return 0;
}

static void fd103Select()
{
    int i, fd_num;
    struct timeval tv;

    tv.tv_sec = 0;
    tv.tv_usec = 100000;

    dp->read_set_103 = dp->read_set_save_103;
    fd_num = select(dp->max_fd_103 + 1, &dp->read_set_103, NULL, NULL, &tv);

    for (i = 0; i < MAX_FD103; i++)
    {
        if ((dp->fdt_103[i].active == ACTIVE_NOW) && (dp->fdt_103[i].fd > 0) && (dp->fdt_103[i].read == dp->modbus_rtu_readUartData_fun))
        {
            modbus_rtu_check_timer(&dp->fdt_103[i]);
        }
    }

    if (fd_num <= 0) return;

    for (i = 0; i < MAX_FD103; i++)
    {
        if ((dp->fdt_103[i].active == ACTIVE_NOW) && (dp->fdt_103[i].fd > 0))
        {
            if (FD_ISSET(dp->fdt_103[i].fd, &dp->read_set_103))
            {
                dp->fdt_103[i].read(&dp->fdt_103[i]);
                fd_num--;
                if (fd_num == 0) break;
            }
        }
    }
}

static int initAppModbus()
{
    dp->hUdpsk = socket(AF_INET, SOCK_DGRAM, 0);
    memset((char*)&dp->tUdpAddr, 0, sizeof(struct sockaddr_in));
    dp->tUdpAddr.sin_family = AF_INET;
    dp->tUdpAddr.sin_port = htons(6002);
    dp->tUdpAddr.sin_addr.s_addr = INADDR_ANY;
    bind(dp->hUdpsk, (const struct sockaddr*)&dp->tUdpAddr, sizeof(dp->tUdpAddr));

    dp->fdt_app.fd = dp->hUdpsk;
    dp->fdt_app.read = (void*)appModbusProcess;
    dp->fdt_app.arg = NULL;
    dp->fdt_app.rd_cursor = 0;
    dp->fdt_app.active = ACTIVE_NOW;

    return 0;
}

static int modbusAddL1ListBufWithCheck(APPMODBUS* dpa, char* buf, int size)
{

    if (dpa->active)
    {
        pthread_mutex_take(&(dpa->l1_mutex));
        addListBuf(dpa->l1_list_buf, buf, 0, size);
        pthread_mutex_give(&(dpa->l1_mutex));
    }

    modbusCheckMsgToSend();

    return 0;
}

static int modbusSendTcpFrame(struct CONSOLE* console, char* asdu, int length)
{
    int32 lv_resend_times;
    int32 lv_client_send_length;
    char const* lv_client_p_msg;
    struct in_addr* lv_clientip;
    struct MODBUS_TCPMSG msg;
    int ret, errsv;

    if (console == NULL)
    {
        printf("[MODBUS UP]: console == NULL");
        return -1;
    }
    msg.tid[0] = MSB(console->tid);
    msg.tid[1] = LSB(console->tid);
    msg.pid[0] = MSB(console->pid);
    msg.pid[1] = LSB(console->pid);
    msg.length[0] = MSB(length + 1);
    msg.length[1] = LSB(length + 1);
    msg.uid = console->uid;
    memcpy(msg.data, asdu, length);

    // 重发次数清零
    lv_resend_times = 0;

    // 初始化发送长度及发送指针
    lv_client_send_length = length + 7;
    lv_client_p_msg = (char const*)&msg;

    do
    {
        // 当前client发送成功标识为0,则发送数据
        if ((NULL != console) && (NULL != console->client[0]) && (console->client[0]->fd > 0))
        {
            // 发送数据,若失败则置失败标识,成功置当前client成功标识为1
            ret = send(console->client[0]->fd, lv_client_p_msg, lv_client_send_length, 0);
            if (ret <= 0)
            {
                errsv = errno;
                printf("[MODBUS UP] :sendTcpFrame 0\n");
                if ((console != NULL) && (console->client[0] != NULL))
                {
                    lv_clientip = (struct in_addr*)&(console->client[0]->client_addr);
                    printf("client[0](%s):", inet_ntoa(*lv_clientip));
                    if ((ECONNRESET == errsv) || (EPIPE == errsv))
                    {
                        printf("encounter ECONNRESET or EPIPE (errno=%d), close the connection\n", errsv);
                        modbusCloseTcpClient(console->client[0]);
                        return -1;
                    }
                    else if (lv_resend_times > MAX_TCP_RESEND_TIMES)
                    {
                        printf("resend times=%ld > MAX_TCP_RESEND_TIMES, close the connection\n", lv_resend_times);
                        modbusCloseTcpClient(console->client[0]);
                        return -1;
                    }
                    else
                    {
                        printf("resend_times=%ld\n", lv_resend_times);
                        // 等待100ms后重发
                        usleep(100000);
                        lv_resend_times++;// 
                    }
                }
                else
                {
                    printf("client has been closed\n");
                    return -1;
                }
            }
            else
            {
                board_send_net_watch_data(lv_client_p_msg, lv_client_send_length, TCP_DATA, TX_DIR, dp->net_no, 0xffffffff,
                    0xffffffff, 0xaaaa);
                lv_client_send_length -= ret;
                if (lv_client_send_length > 0)
                {
                    lv_client_p_msg += ret;

                    // 等待100ms后继续发
                    usleep(100000);
                    lv_resend_times = 0;// 重发计数清0
                }
            }
        }

    } while (lv_client_send_length > 0);

    return 0;
}

static int modbusGetAsdu1(APPMODBUS* dp, char* asdu)
{
    int size = 0;

    pthread_mutex_take(&(dp->l1_mutex));

    // 本句必须放入互斥保护中，否则fd103任务和fd任务可能同时访问
    // (在应用收发程序放入到fd103后，由于checkMsgToSend在fd和fd103都可能调用)
    // 实际在不放入互斥保护时，2个任务同时判断buf_num为1，一个先执行后调用delListBuf，结果app103->l1_list_buf->head为NULL
    // 第2个任务再访问时出现HTM RELEASE
    if (dp->l1_list_buf->buf_num)
    {
        size = dp->l1_list_buf->head->size;
        memcpy(asdu, dp->l1_list_buf->head->data, size);
        delListBuf(dp->l1_list_buf);
    }
    pthread_mutex_give(&(dp->l1_mutex));

    return size;
}


static void modbusCheckMsgToSend()
{
    static char asdu[SOCK_BUFFER_MAX_LENGTH];
    int msg_cnt = 0, i;
    int  asdu_len;
    APPMODBUS* dpa;

    // 发送可能有的数据
    for (i = 0; i < MAXCLIENT; i++)
    {
        if (dp->tcp_client[i].console)
        {
            dpa = dp->tcp_client[i].console->app_modbus;
            pthread_mutex_take(&(dpa->msg_send_mutex));
            while ((msg_cnt < 20) && (dp->tcp_client[i].console))
            {
                asdu_len = modbusGetAsdu1(dp->tcp_client[i].console->app_modbus, asdu);
                if (asdu_len <= 0) break;

                if (modbusSendTcpFrame(dp->tcp_client[i].console, asdu, asdu_len) < 0)
                {
                    printf("[MODBUS UP]: sendTcpFrame failed");
                    pthread_mutex_give(&(dpa->msg_send_mutex));
                    return;
                }
                msg_cnt++;
                if (msg_cnt == 20)
                {
                    pthread_mutex_give(&(dpa->msg_send_mutex));
                    return;
                }
            }
            pthread_mutex_give(&(dpa->msg_send_mutex));
        }
    }
    return;
}

// Read Input Registers(3X)--读实时模拟量(NO Broadcast)
Uint8 frame04Common(APPMODBUS* adp, MODBUS_MSG* msg)
{
    int i = 0;
    Uint16 in_addr_start, in_number;
    int start_index;
    double local_double_value;
    FloatLongType float_tmp_val;
    int wr_index = 0;
    u_char state;

    if (adp->listen_only_mode) return 0;

    in_addr_start = (msg->start_addr_h << 8) | (msg->start_addr_l);
    in_number = (msg->no_point_h << 8) | (msg->no_point_l);

    if (in_addr_start >= MODBUS_YC_START_ADDR)
    {
        if (in_number > dp->iYcNums * 2)
        {
            adp->exception = MODBUS_EXCEPTION_03;
            return 0;
        }
        if (in_number % 2 != 0 || in_addr_start % 2 != 0)
        {
            adp->exception = MODBUS_EXCEPTION_03;
            return 0;
        }

        for (i = 0; i < dp->iYcNums; i++)
        {
            rdb_proc_get_dev_sta2(dp->paYcList[i].iDevAddr, &state); //获得通信状态
            if ((state & 0xf0) == 0x50) //中断
            {
                adp->exception = MODBUS_EXCEPTION_04;
                return 0;
            }
        }

        getUpData(dp);
        start_index = (in_addr_start - MODBUS_YC_START_ADDR) / 2;
        for (i = start_index; i < dp->iYcNums; i++)
        {
            if (wr_index == in_number * 2)
                break;
            local_double_value = dp->paYcList[i].uVal.float_val;
            float_tmp_val.fdata = (float)local_double_value;

            if (dp->modbus_float_byteorder == 0)
            {
                //ABCD
                adp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
            }
            else if (dp->modbus_float_byteorder == 1)
            {
                //BADC
                adp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
            }
            else if (dp->modbus_float_byteorder == 2)
            {
                //DCBA
                adp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
            }
            else if (dp->modbus_float_byteorder == 3)
            {
                //CDAB
                adp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
                adp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
            }
        }
    }
    else
    {
        adp->exception = MODBUS_EXCEPTION_02;
        return 0;
    }

    if (wr_index >= 252)
    {
        adp->exception = MODBUS_EXCEPTION_03;
        adp->app_length = 0;
    }
    else
    {
        adp->app_data[0] = msg->fun_code;
        adp->app_data[1] = wr_index;

        adp->app_length = wr_index + 2;
    }
    return adp->app_length;
}

// Force Single Coil(0X)--写线圈(NO Broadcast)
Uint8 frame05Common(APPMODBUS* adp, MODBUS_MSG* msg)
{
    Uint16 in_addr, cmd, local_cmd, local_index;
    int start_addr, total_num;
    Uint8 error_flag = 0;
    u_char state;
    struct timespec lv_elapse_time;

    if (adp->listen_only_mode) return 0;

    in_addr = (msg->start_addr_h << 8) | (msg->start_addr_l);
    cmd = (msg->no_point_h << 8) | (msg->no_point_l);

    start_addr = MODBUS_YK_START_ADDR;
    total_num = dp->iYkNums;

    if ((in_addr - start_addr + 1) > total_num)
    {
        adp->exception = MODBUS_EXCEPTION_02;
        return 0;
    }

    local_index = in_addr - start_addr;

    if (in_addr >= MODBUS_YK_START_ADDR)    //遥控开关
    {
        if ((cmd != 0x0000) && (cmd != 0xff00))
        {
            adp->exception = MODBUS_EXCEPTION_03;
            return 0;
        }

        if (cmd == 0xff00)
            local_cmd = 0x2;
        else
            local_cmd = 0x1;

        rdb_proc_get_dev_sta2(dp->paYkList[local_index].iDevAddr, &state); //获得通信状态
        if ((state & 0xf0) == 0x50) //中断
        {
            error_flag = 1;
        }
        else
        {
            dp->paYkList[local_index].uVal.avalue[0] = local_cmd;
            dp->paYkList[local_index].iStatus = 3;
            MU_YkYtCmdToSBus(dp, &dp->paYkList[local_index], 4, local_index);
        }

        if (error_flag)
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
        else
        {
            adp->app_length = sizeof(MODBUS_MSG);
            memcpy(adp->app_data, msg, adp->app_length);
            return adp->app_length;
        }

    }
    else 
    {
        adp->exception = MODBUS_EXCEPTION_02;
        return 0;

    }
    return 0;
}

// Read Input Status(0X)--读实时离散量(NO Broadcast)
Uint8 frame01Common(APPMODBUS* dp, MODBUS_MSG* msg)
{
    int i, wr_index = 0;
    Uint16 in_number;

    if (dp->listen_only_mode) return 0;
    in_number = (msg->no_point_h << 8) | (msg->no_point_l);

    for (i = 0; i < in_number; i++)
    {
        dp->app_data[2 + wr_index] |= (1 << (i & 0x07));
        // 逢满字节 或 最后一个且不是满字节 ，则++
        if (((i + 1) % 8 == 0) || (i == (in_number - 1))) wr_index++;
    }

    dp->app_data[0] = msg->fun_code;
    dp->app_data[1] = wr_index;

    dp->app_length = wr_index + 2;

    return dp->app_length;
}

// Read Input Status(1X)--读实时离散量(NO Broadcast)
Uint8 frame02Common(APPMODBUS* adp, MODBUS_MSG* msg)
{
    int i, j;
    Uint16 in_addr_start, in_number;
    int start_addr, total_num;
    int start_index;
    u_char state;
    int cnt;
    Uint8 send_buf[256] = { 0 };
    Uint8 app_data_cnt;

    if (adp->listen_only_mode) return 0;

    in_addr_start = (msg->start_addr_h << 8) | (msg->start_addr_l);
    in_number = (msg->no_point_h << 8) | (msg->no_point_l);

    start_addr = MODBUS_YX_START_ADDR;
    total_num = dp->iYxNums;

    start_index = in_addr_start - start_addr;

    if (in_number == 0)
    {
        adp->exception = MODBUS_EXCEPTION_03;
        return 0;
    }

    if (start_index >= total_num)
    {
        adp->exception = MODBUS_EXCEPTION_02;
        return 0;
    }

    for (i = 0; i < dp->iYxNums; i++)
    {
        rdb_proc_get_dev_sta2(dp->paYxList[i].iDevAddr, &state); //获得通信状态
        if ((state & 0xf0) == 0x50) //中断
        {
            adp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
    }

    getUpData(dp);

    app_data_cnt = in_number % 8;
    if (app_data_cnt == 0)
    {
        app_data_cnt = in_number / 8;
    }
    else
    {
        app_data_cnt = in_number / 8 + 1;
    }
    if (app_data_cnt > 252)
    {
        adp->exception = MODBUS_EXCEPTION_03;
        adp->app_length = 0;
        return dp->app_length;
    }
    for (i = start_index, cnt = 0; i < dp->iYxNums; i++, cnt++)
    {
        if (dp->paYxList[i].uVal.cuVal == 2)
            send_buf[cnt / 8] |= (1 << (cnt & 0x07));
        else if (dp->paYxList[i].uVal.cuVal == 1)
            send_buf[cnt / 8] &= ~(1 << (cnt & 0x07));
    }
    memcpy(&adp->app_data[2], send_buf, app_data_cnt);

    adp->app_data[0] = msg->fun_code;
    adp->app_data[1] = app_data_cnt;

    adp->app_length = app_data_cnt + 2;

    return adp->app_length;
}

// Read Holding Registers(4X)--读单个或多个定值或报文(NO Broadcast)
Uint8 frame03Common(APPMODBUS* dp, MODBUS_MSG* msg)
{
#if 0
    int i = 0, j, k, group_index = 0, index_count = 0, wr_index = 0, sum_index = 0, num_ld_set = 0, set_index[256], is_unsigned;
    Uint16 in_addr_start, in_number, uint16_value, addr_start, addr_end, addr_offset;
    Uint8 lsw_flag[256];
    Uint32 uint32_value;
    DESCRIPTION* p_signal_desc;
    char* p_char_value = NULL;
    char mm, nn;
    double* p_local_double_value, local_double_value;
    FloatLongType float_tmp_val;
    OBJ_TIME time;
    char tmp_buf[MODBUS_STRING_REGNUM * 2];

    if (dp->listen_only_mode) return 0;

    in_addr_start = (msg->start_addr_h << 8) | (msg->start_addr_l);
    in_number = (msg->no_point_h << 8) | (msg->no_point_l);

    //读取时间信息
    if (in_addr_start == MODBUS_TMCK_START_ADDR)
    {
        in_number = (msg->no_point_h << 8) | (msg->no_point_l); //寄存器个数
        if (in_number != 4)
        {
            dp->exception = MODBUS_EXCEPTION_03;
            return 0;
        }
        getSysTime(&time);
        getTimeFromObj(&time, &(dp->app_data[2]));
        wr_index = 8;
        dp->app_data[0] = msg->fun_code;
        dp->app_data[1] = wr_index;
        dp->app_length = wr_index + 2;
        return dp->app_length;
    }

    for (i = 0; i < (pModbus->sys_to_app.p_settinggrps->group_num - 1); i++) // -1为去掉内部参数
    {
        if ((in_addr_start >= (i * 0x100)) && (in_addr_start < (i + 1) * 0x100))
        {
            group_index = i;
            break;
        }
    }

    if (i == (pModbus->sys_to_app.p_settinggrps->group_num - 1))   // 非法地址
    {
        dp->exception = MODBUS_EXCEPTION_02;
        return 0;
    }
    else
    {
        addr_start = in_addr_start - group_index * 0x100;
        addr_end = addr_start + in_number;

        if ((addr_start >= 256) || (addr_end >= 256))  // 非法地址
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }

        addr_offset = 0;
        index_count = 0;

        for (i = 0; i < group_index; i++)
        {
            sum_index += pModbus->p_setting_content_num[i + 1];
        }
        for (i = 0; i < pModbus->p_setting_content_num[group_index + 1]; i++)
        {
            p_signal_desc = pModbus->setting_description[sum_index + i];
            if ((p_signal_desc->type == INT32_TYPE) || (p_signal_desc->type == NET_ADDR_TYPE) || (p_signal_desc->type == FLOAT_TYPE))       // 统计32位数据类型定值的个数
            {
                num_ld_set++;                                       // num_ld_set用于修正本组定值的Modbus尾地址

                if ((addr_offset >= addr_start) && (addr_offset < addr_end))
                {
                    set_index[index_count] = sum_index + i;
                    lsw_flag[index_count] = 0;
                    index_count++;
                }
                addr_offset++;

                if ((addr_offset >= addr_start) && (addr_offset < addr_end))
                {
                    set_index[index_count] = sum_index + i;
                    lsw_flag[index_count] = 1;
                    index_count++;
                }
                addr_offset++;
            }
            else if (p_signal_desc->type == STRING_TYPE)
            {
                num_ld_set += (MODBUS_STRING_REGNUM - 1);
                if ((addr_offset >= addr_start) && (addr_offset < addr_end))
                {
                    for (k = 0; k < MODBUS_STRING_REGNUM; k++)
                    {
                        set_index[index_count] = sum_index + i;
                        index_count++;
                    }
                }
                addr_offset += MODBUS_STRING_REGNUM;
            }
            else
            {
                if ((addr_offset >= addr_start) && (addr_offset < addr_end))
                {
                    set_index[index_count] = sum_index + i;
                    lsw_flag[index_count] = 1;
                    index_count++;
                }
                addr_offset++;
            }
        }

        if ((index_count != in_number)
            || (addr_start > (pModbus->p_setting_content_num[group_index + 1] + num_ld_set)) // +1为去掉内部参数
            || (addr_end > (pModbus->p_setting_content_num[group_index + 1] + num_ld_set)))
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
    }

    // int float 四个字节，其他包含字符串全占两个字节
    for (i = 0; i < index_count; i++)
    {
        p_signal_desc = pModbus->setting_description[set_index[i]];
        if (0 == (p_signal_desc->show_attr & (1 << FORMAT_CTRL_IEC103)))
        {
            //备用
            dp->app_data[2 + wr_index++] = 0;
            dp->app_data[2 + wr_index++] = 0;

            continue;
        }
        p_local_double_value = getCurentSectionSettingInPool(pModbus->sys_to_app.p_settinggrps, set_index[i], pModbus->p_set_buf[set_index[i]]);
        p_char_value = (char*)p_local_double_value;

        is_unsigned = judgeDescSign(p_signal_desc);

        if ((p_signal_desc->type == BITS_TYPE)
            || (p_signal_desc->type == INT8_TYPE)
            || (p_signal_desc->type == INT16_TYPE)
            || (p_signal_desc->type == INT32_TYPE)
            || (p_signal_desc->type == NET_ADDR_TYPE))
        {
            local_double_value = *p_local_double_value;

            //定值不判NORM PRM值
            if (strchr(p_signal_desc->format, 'f'))
            {
                getPrecisionFromFormat(p_signal_desc, &mm, &nn);
                local_double_value *= pow(10, nn);
            }
            if (strcmp(p_signal_desc->unit, mS_str) == 0)
            {
                local_double_value /= 1000.0;
            }

            if ((p_signal_desc->type == INT32_TYPE) || (p_signal_desc->type == NET_ADDR_TYPE))
            {
                if (is_unsigned == 1)
                {
                    uint32_value = (Uint32)rint(local_double_value);
                }
                else
                {
                    uint32_value = (int32)rint(local_double_value);
                }
                if (lsw_flag[i] == 0)                     // 判断取高字还是低字
                {
                    dp->app_data[2 + wr_index++] = LMSB(uint32_value);
                    dp->app_data[2 + wr_index++] = LNMSB(uint32_value);
                }
                else
                {
                    dp->app_data[2 + wr_index++] = LNLSB(uint32_value);
                    dp->app_data[2 + wr_index++] = LLSB(uint32_value);
                }
            }
            else
            {
                if (is_unsigned == 1)
                {
                    uint16_value = (Uint16)rint(local_double_value);
                }
                else
                {
                    uint16_value = (int16)rint(local_double_value);
                }

                dp->app_data[2 + wr_index++] = MSB(uint16_value);
                dp->app_data[2 + wr_index++] = LSB(uint16_value);
            }
        }
        else if (p_signal_desc->type == FLOAT_TYPE)
        {
            local_double_value = *p_local_double_value;

            //定值不判NORM PRM值
            /*
            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
            local_double_value *= pow(10,nn);
            if( strcmp(p_signal_desc->unit,mS_str)==0 )
            {
                local_double_value /= 1000.0;
            }
            if (is_unsigned==1)
            {
                uint16_value = (Uint16)(rint(local_double_value));
            }
            else
            {
                uint16_value = (int16)(rint(local_double_value));
            }
            dp->app_data[2+wr_index++] = MSB(uint16_value);
            dp->app_data[2+wr_index++] = LSB(uint16_value);
            */
            //浮点数
            if (lsw_flag[i] == 0)
                continue;

            float_tmp_val.fdata = (float)local_double_value;
            if (modbus_float_byteorder == 0)
            {
                //ABCD
                dp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
            }
            else if (modbus_float_byteorder == 1)
            {
                //BADC
                dp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
            }
            else if (modbus_float_byteorder == 2)
            {
                //DCBA
                dp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
            }
            else if (modbus_float_byteorder == 3)
            {
                //CDAB
                dp->app_data[2 + wr_index++] = LNMSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LMSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LLSB(float_tmp_val.ldata);
                dp->app_data[2 + wr_index++] = LNLSB(float_tmp_val.ldata);
            }
        }
        else if (p_signal_desc->type == STRING_TYPE)
        {
            //          for(j=0;j<strlen(p_set_value->value.s_value);j++)
            k = strlen(p_char_value) > MODBUS_STRING_REGNUM * 2 ? MODBUS_STRING_REGNUM * 2 : strlen(p_char_value);
            memset(tmp_buf, 0x00, sizeof(tmp_buf));
            memcpy(tmp_buf, p_char_value, k);
            for (j = 0; j < MODBUS_STRING_REGNUM * 2; j++) // 由于MODBUS规定每个寄存器占2个字节,若字符串长度变化,则寄存器地址不能离线指定,故对字符串类型,固定上送16个字节
            {
                dp->app_data[2 + wr_index++] = tmp_buf[j];

            }

            i += (MODBUS_STRING_REGNUM - 1);
        }
        else if ((p_signal_desc->type == INT32_LIST_TYPE)
            || (p_signal_desc->type == FLOAT_LIST_TYPE)
            || (p_signal_desc->type == STRING_LIST_TYPE)
            || (p_signal_desc->type == BIT_LIST_TYPE))
        {
            uint16_value = (Uint16)(rint(*p_local_double_value));
            dp->app_data[2 + wr_index++] = MSB(uint16_value);
            dp->app_data[2 + wr_index++] = LSB(uint16_value);
        }
        else
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
    }

    if (wr_index >= 252)
    {
        dp->exception = MODBUS_EXCEPTION_03;
        dp->app_length = 0;
    }
    else
    {
        dp->app_data[0] = msg->fun_code;
        dp->app_data[1] = wr_index;

        dp->app_length = wr_index + 2;
    }
#endif

    return dp->app_length;
}

Uint8 frame08Common(APPMODBUS* dp, MODBUS_MSG* msg)
{
    Uint16 in_sub_function;

    in_sub_function = (msg->start_addr_h << 8) | (msg->start_addr_l);

    if ((dp->listen_only_mode) && (in_sub_function != 0x01)) return 0;

    // 下面4句给switch大多数使用
    dp->app_data[0] = msg->fun_code;
    dp->app_data[1] = msg->start_addr_h;
    dp->app_data[2] = msg->start_addr_l;
    dp->app_length = 5;

    switch (in_sub_function)
    {
    case 0x01:       // 复位通讯
        dp->received_frame = 0;
        dp->crc_error_frame = 0;
        dp->exception_frame = 0;
        dp->selforbroad_frame = 0;
        dp->noresponse_frame = 0;
        if (dp->listen_only_mode)
        {
            dp->listen_only_mode = 0;
            dp->app_length = 0;
        }
        else
        {
            dp->app_data[3] = msg->no_point_h;
            dp->app_data[4] = msg->no_point_l;
        }
        break;
    case 0x04:       // 进入仅听模式
        dp->listen_only_mode = 1;
        dp->app_length = 0;
        break;
    case 0x00:       // 查询链路状态
        dp->app_data[3] = msg->no_point_h;
        dp->app_data[4] = msg->no_point_l;
        break;
    case 0x0b:       // 返回装置已经监测到的帧个数
        dp->app_data[3] = LSB(dp->received_frame);
        dp->app_data[4] = MSB(dp->received_frame);
        break;
    case 0x0c:       // 返回装置接收到错误的CRC帧个数
        dp->app_data[3] = LSB(dp->crc_error_frame);
        dp->app_data[4] = MSB(dp->crc_error_frame);
        break;
    case 0x0d:       // 返回装置产生的异常帧个数
        dp->app_data[3] = LSB(dp->exception_frame);
        dp->app_data[4] = MSB(dp->exception_frame);
        break;
    case 0x0e:      // 返回发给本装置或广播报文,且本装置已经处理的帧个数
        dp->app_data[3] = LSB(dp->selforbroad_frame);
        dp->app_data[4] = MSB(dp->selforbroad_frame);
        break;
    case 0x0f:      // 返回装置产生的无响应帧个数
        dp->app_data[3] = LSB(dp->noresponse_frame);
        dp->app_data[4] = MSB(dp->noresponse_frame);
        break;
    default:
        dp->exception = MODBUS_EXCEPTION_02;
        dp->app_length = 0;
        break;
    }

    return dp->app_length;
}


// Preset Single Register(4X)--设置单个寄存器(NO Broadcast)
// Preset Multiple Registers(4X)--设置多个寄存器(NO Broadcast)
// 20131126增加遥调  周进
Uint8 frame0610Common(APPMODBUS* dp, MODBUS_MSG* msg)
{
#if 0
    int i = 0, j, group_index = 0, index_count = 0, sum_index = 0, num_ld_set = 0, set_index[256], is_unsigned;
    Uint16 in_addr_start, in_number, addr_start, addr_end, addr_offset, in_value;
    Uint8 lsw_flag[256], in_bytes, data_index, act_write_num;
    Uint32 uint32_value;
    DESCRIPTION** pp_signal_desc, * p_signal_desc;
    char mm, nn;
    double* p_local_double_value, local_double_value;
    VALUE  set_write_value, * p_local_setting_value;
    Uint16 reg_values[256];
    Uint16 error_flag = 0, cur_section;
    int start_addr, total_num, local_index;
    float ctrl_value;
    FloatLongType float_tmp_val;
    OBJ_TIME time;

    if (dp->listen_only_mode) return 0;

    // 远控投入有信号连接并且输入为0时不允许远方切区、远方修改定值、远方投退软压板
    if (pModbus->p_remote_control_input != (Uint8*)null_value)
    {
        getInVarVal((void*)pModbus->p_remote_control_input);
        if (*pModbus->p_remote_control_input == 0)
        {
            printf("MODBUS: remote_control_input is 0\n");
            dp->exception = MODBUS_EXCEPTION_05;
            return 0;
        }
    }

    in_addr_start = (msg->start_addr_h << 8) | (msg->start_addr_l); //起始地址

    //对时处理
    if (in_addr_start == MODBUS_TMCK_START_ADDR)
    {
        in_number = (msg->no_point_h << 8) | (msg->no_point_l); //寄存器个数
        in_bytes = *((char*)msg + 5);                        //字节个数
        if (in_number != 4 && in_bytes != 8)
        {
            dp->exception = MODBUS_EXCEPTION_03;
            return 0;
        }
        data_index = 6;                                       //有效数据的起始索引
        if (getObjTimeFromBuff(&time, (char*)msg + data_index) < 0)
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
        setSysTime(&time);
        dp->app_length = sizeof(MODBUS_MSG);
        memcpy(dp->app_data, msg, dp->app_length);
        return dp->app_length;
    }

    //遥调,此处只考虑遥调为2个寄存器的情况
    if (in_addr_start >= MODBUS_YT_START_ADDR)
    {
        if (msg->fun_code != 0x10)
        {
            printf("Function code of yt should be 0x10\n");
            dp->exception = MODBUS_EXCEPTION_02;
            return 0;
        }
        start_addr = MODBUS_YT_START_ADDR;
        total_num = pModbus->yt_refer_table->num;
        local_index = in_addr_start - start_addr / 2;


        if ((in_addr_start - start_addr + 1) > total_num * 2)
        {
            dp->exception = MODBUS_EXCEPTION_02;
            return 0;
        }

        in_number = (msg->no_point_h << 8) | (msg->no_point_l); //寄存器个数
        in_bytes = *((char*)msg + 5);                        //字节个数
        data_index = 6;                                       //有效数据的起始索引
        //个数小于120，并且为偶数，并且不小于寄存器个数
        if ((in_number > 120) || (in_bytes != in_number * 2))
        {
            dp->exception = MODBUS_EXCEPTION_03;
            return 0;
        }
        for (i = 0; i < in_bytes; )
        {
            reg_values[i / 2] = (*((char*)msg + data_index + i) << 8) | *((char*)msg + data_index + i + 1);
            i += 2;
        }
        pp_signal_desc = pModbus->yt_description;
        for (i = 0; i < in_number / 2; i++)
        {
            p_signal_desc = pp_signal_desc[local_index + i];
            if ((p_signal_desc == NULL)
                || (0 == (p_signal_desc->show_attr & (1 << FORMAT_CTRL_IEC103))))
            {
                continue;
            }
            float_tmp_val.ldata = 0;

            if (modbus_float_byteorder == 0)
            {
                //ABCD
                float_tmp_val.ldata = LONGSWAP((reg_values[i] << 16) + reg_values[i + 1]);
            }
            else if (modbus_float_byteorder == 1)
            {
                //BADC
                float_tmp_val.ldata = (reg_values[i + 1] << 16) + reg_values[i];
            }
            else if (modbus_float_byteorder == 2)
            {
                //DCBA
                float_tmp_val.ldata = ((reg_values[i]) << 16) + reg_values[i + 1];
            }
            else if (modbus_float_byteorder == 3)
            {
                //CDAB
                float_tmp_val.ldata = (BYTESWAP(reg_values[i]) << 16) + BYTESWAP(reg_values[i + 1]);
            }

            local_double_value = float_tmp_val.fdata;

            ctrl_value = local_double_value;

            if (getYtResult(dp, SELECT, 0x04, ctrl_value, local_index + i) == -1)
            {
                printf("MODBUS: yt[%d] sel error\n", local_index + i);
                error_flag |= 0x01;
            }
            else if (getYtResult(dp, OPERATE, 0x04, ctrl_value, local_index + i) == -1)
            {
                printf("MODBUS: yt op error\n", local_index + i);
                error_flag |= 0x02;
            }
        }

        if (error_flag)
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
        else
        {
            dp->app_length = sizeof(MODBUS_MSG);
            memcpy(dp->app_data, msg, dp->app_length);
            return dp->app_length;
        }
    }

    //远方修改定值软压板未投入
    if (0 == pModbus->remote_modify_set)
    {
        printf("MODBUS: remote_modify_set is 0\n");
        dp->exception = MODBUS_EXCEPTION_05;
        return 0;
    }

    if (msg->fun_code == 0x10)    //写多个定值
    {
        in_number = (msg->no_point_h << 8) | (msg->no_point_l); //寄存器个数
        in_bytes = *((char*)msg + 5);                        //字节个数
        data_index = 6;                                       //有效数据的起始索引
    }
    else                       //写单个定值
    {
        in_number = 1;  //寄存器个数
        in_bytes = 2;   //字节个数
        data_index = 3; //有效数据的起始索引
    }

    //个数小于120，并且为偶数，并且不小于寄存器个数
    if ((in_number > 120) || (in_bytes != in_number * 2))
    {
        dp->exception = MODBUS_EXCEPTION_03;
        return 0;
    }

    //定值不允许修改到遥调范围
    if (in_addr_start + in_number >= MODBUS_YT_START_ADDR)
    {
        dp->exception = MODBUS_EXCEPTION_03;
        return 0;
    }

    for (i = 0; i < in_bytes; )
    {
        reg_values[i / 2] = (*((char*)msg + data_index + i) << 8) | *((char*)msg + data_index + i + 1);
        i += 2;
    }

    for (i = 0; i < (pModbus->sys_to_app.p_settinggrps->group_num - 1); i++)  // -1为去掉内部参数
    {
        if ((in_addr_start >= (i * 0x100)) && (in_addr_start < (i + 1) * 0x100))
        {
            group_index = i;
            break;
        }
    }

    // 非法地址
    if (i == (pModbus->sys_to_app.p_settinggrps->group_num - 1))
    {
        dp->exception = MODBUS_EXCEPTION_04;
        return 0;
    }

    //该组不可远方修改
    if ((pModbus->sys_to_app.p_settinggrps->group[group_index + 1].multi_set & SETGROUP_REMOTE_MODIFY) == 0)
    {
        printf("MODBUS: the group is readonly\n");
        dp->exception = MODBUS_EXCEPTION_05;
        return 0;
    }

    addr_start = in_addr_start - group_index * 0x100;
    addr_end = addr_start + in_number;

    if ((addr_start >= 256) || (addr_end >= 256))  // 非法地址
    {
        dp->exception = MODBUS_EXCEPTION_04;
        return 0;
    }

    for (i = 0; i < group_index; i++)
    {
        sum_index += pModbus->p_setting_content_num[i + 1];
    }

    addr_offset = 0;
    index_count = 0;

    for (i = 0; i < pModbus->p_setting_content_num[group_index + 1]; i++)
    {
        //找到当前寄存器地址所对应于定值的index
        p_signal_desc = pModbus->setting_description[sum_index + i];
        if (p_signal_desc->name[0] != 0x00 && strstr(p_signal_desc->name, "tm_chk") != NULL)
            continue;
        if ((p_signal_desc->type == INT32_TYPE) || (p_signal_desc->type == NET_ADDR_TYPE) || (p_signal_desc->type == FLOAT_TYPE))       // 统计32位数据类型定值的个数
        {
            num_ld_set++;                                       // num_ld_set用于修正本组定值的Modbus尾地址

            if ((addr_offset >= addr_start) && (addr_offset < addr_end))
            {
                set_index[index_count] = sum_index + i;
                lsw_flag[index_count] = 0;
                index_count++;
            }
            addr_offset++;

            if ((addr_offset >= addr_start) && (addr_offset < addr_end))
            {
                set_index[index_count] = sum_index + i;
                lsw_flag[index_count] = 1;
                index_count++;
            }
            addr_offset++;
        }
        else if (p_signal_desc->type == STRING_TYPE)
        {
            num_ld_set += (MODBUS_STRING_REGNUM - 1);

            for (j = 0; j < MODBUS_STRING_REGNUM; j++)
            {
                if ((addr_offset >= addr_start) && (addr_offset < addr_end))
                {
                    set_index[index_count] = sum_index + i;
                    lsw_flag[index_count] = j;
                    index_count++;
                }
                addr_offset++;
            }
        }
        else
        {
            if ((addr_offset >= addr_start) && (addr_offset < addr_end))
            {
                set_index[index_count] = sum_index + i;
                lsw_flag[index_count] = 1;
                index_count++;
            }
            addr_offset++;
        }
    }

    if ((index_count != in_number)
        || (addr_start > (pModbus->p_setting_content_num[group_index + 1] + num_ld_set)) // +1为去掉内部参数
        || (addr_end > (pModbus->p_setting_content_num[group_index + 1] + num_ld_set)))
    {
        dp->exception = MODBUS_EXCEPTION_04;
        error_flag |= 0x01;
        return 0;
    }
    act_write_num = 0;
    for (i = 0; i < index_count; i++)
    {
        in_value = reg_values[i];

        p_signal_desc = pModbus->setting_description[set_index[i]];
        if (p_signal_desc == NULL)
        {
            dp->exception = MODBUS_EXCEPTION_04;
            return 0;
        }
        if (0 == (p_signal_desc->show_attr & (1 << FORMAT_CTRL_IEC103)))
        {
            continue;
        }

        if ((pModbus->remote_modify_set_grp == group_index + 1)
            && (pModbus->remote_modify_set_inf == set_index[i] - sum_index))
        {
            dp->exception = MODBUS_EXCEPTION_04;
            error_flag |= 0x04;
            break;
        }

        else if ((pModbus->remote_control_vlink_grp == group_index + 1)
            && (pModbus->remote_control_vlink_inf == set_index[i] - sum_index))
        {
            dp->exception = MODBUS_EXCEPTION_04;
            error_flag |= 0x08;
            break;
        }
        else if ((pModbus->remote_control_setno_grp == group_index + 1)
            && (pModbus->remote_control_setno_inf == set_index[i] - sum_index))
        {
            dp->exception = MODBUS_EXCEPTION_04;
            error_flag |= 0x10;
            break;
        }

        is_unsigned = judgeDescSign(p_signal_desc);

        if ((p_signal_desc->type == BITS_TYPE)
            || (p_signal_desc->type == INT8_TYPE)
            || (p_signal_desc->type == INT16_TYPE)
            || (p_signal_desc->type == INT32_TYPE)
            || (p_signal_desc->type == NET_ADDR_TYPE))
        {
            if ((p_signal_desc->type == INT32_TYPE) || (p_signal_desc->type == NET_ADDR_TYPE))
            {
                p_local_double_value = getCurentSectionSettingInPool(pModbus->sys_to_app.p_settinggrps, set_index[i], pModbus->p_set_buf[set_index[i]]);
                local_double_value = *p_local_double_value;

                //定值不判NORM PRM值
                if (strchr(p_signal_desc->format, 'f'))
                {
                    getPrecisionFromFormat(p_signal_desc, &mm, &nn);
                    local_double_value *= pow(10, nn);
                }
                if (strcmp(p_signal_desc->unit, mS_str) == 0)
                {
                    local_double_value /= 1000.0;
                }
                if (is_unsigned == 1)
                {
                    uint32_value = (Uint32)rint(local_double_value);
                }
                else
                {
                    uint32_value = (int32)rint(local_double_value);
                }

                if (lsw_flag[i] == 0)                     // 高字
                {
                    if (i < (index_count - 1))    //后来一个字
                    {
                        uint32_value = (reg_values[i] << 16) + reg_values[i + 1];
                        i++;
                    }
                    else
                    {
                        uint32_value = (uint32_value & 0xffff) | (in_value << 16);
                    }
                }
                else
                {
                    if (i == 0)   //低字并且高字已经取值，则拿历史值，只会在第一个word出现
                    {
                        uint32_value = (uint32_value & 0xffff0000) | (in_value);
                    }
                    else  //正常处理逻辑下不会出现
                    {
                        dp->exception = MODBUS_EXCEPTION_04;
                        error_flag |= 0x20;
                        break;
                    }
                }
                if (is_unsigned == 1)
                    local_double_value = (Uint32)uint32_value;
                else
                    local_double_value = (int32)uint32_value;
            }
            else
            {
                if (is_unsigned == 1)
                    local_double_value = (Uint16)in_value;
                else
                    local_double_value = (int16)in_value;
            }

            //定值不判NORM PRM值
            if (strchr(p_signal_desc->format, 'f'))
            {
                getPrecisionFromFormat(p_signal_desc, &mm, &nn);
                local_double_value /= pow(10, nn);
            }
            if (strcmp(p_signal_desc->unit, mS_str) == 0)
            {
                local_double_value *= 1000.0;
            }
            set_write_value.value.f_value = local_double_value;
        }
        else if (p_signal_desc->type == FLOAT_TYPE)
        {
            /*
            if (is_unsigned==1)
                local_double_value = (Uint16)in_value;
            else
                local_double_value = (int16)in_value;

            //定值不判NORM PRM值
            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
            local_double_value /= pow(10,nn);
            if( strcmp(p_signal_desc->unit,mS_str)==0 )
            {
                local_double_value *= 1000.0;
            }
            set_write_value.value.f_value = local_double_value;
            */
            //取俩个寄存器
            if (lsw_flag[i] == 0)
            {
                float_tmp_val.ldata = 0;

                if (modbus_float_byteorder == 0)
                {
                    //ABCD
                    float_tmp_val.ldata = LONGSWAP((reg_values[i] << 16) + reg_values[i + 1]);
                }
                else if (modbus_float_byteorder == 1)
                {
                    //BADC
                    float_tmp_val.ldata = (reg_values[i + 1] << 16) + reg_values[i];
                }
                else if (modbus_float_byteorder == 2)
                {
                    //DCBA
                    float_tmp_val.ldata = ((reg_values[i]) << 16) + reg_values[i + 1];
                }
                else if (modbus_float_byteorder == 3)
                {
                    //CDAB
                    float_tmp_val.ldata = (BYTESWAP(reg_values[i]) << 16) + BYTESWAP(reg_values[i + 1]);
                }

                local_double_value = float_tmp_val.fdata;
                //定值不判NORM PRM值
                //getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                //local_double_value /= pow(10,nn);
                if (strcmp(p_signal_desc->unit, mS_str) == 0)
                {
                    local_double_value *= 1000.0;
                }
                set_write_value.value.f_value = local_double_value;
            }
            else
                continue;
        }
        else if (p_signal_desc->type == STRING_TYPE)
        {
            if (lsw_flag[i] == 0)
            {
                if ((index_count - i) >= MODBUS_STRING_REGNUM)
                {
                    memset(set_write_value.value.s_value, 0x00, sizeof(set_write_value));
                    for (j = 0; j < MODBUS_STRING_REGNUM; j++)
                    {
                        set_write_value.value.s_value[j * 2] = MSB(reg_values[i + j]);
                        set_write_value.value.s_value[j * 2 + 1] = LSB(reg_values[i + j]);
                    }
                }
                else
                    continue;
            }
            else
                continue;
        }
        else if ((p_signal_desc->type == INT32_LIST_TYPE)
            || (p_signal_desc->type == FLOAT_LIST_TYPE)
            || (p_signal_desc->type == STRING_LIST_TYPE)
            || (p_signal_desc->type == BIT_LIST_TYPE))
        {
            set_write_value.value.f_value = in_value;
        }
        else
        {
            dp->exception = MODBUS_EXCEPTION_04;
            error_flag |= 0x40;
            break;
        }

        if (pModbus->sys_to_app.p_settinggrps->group[group_index + 1].section_num > 1)
            cur_section = pModbus->sys_to_app.p_settinggrps->current_section;
        else
            cur_section = 1;

        act_write_num++;
        p_local_setting_value = setDeviceSettingValue(group_index + 1, cur_section
            , set_index[i] - sum_index, &set_write_value);
        if (p_local_setting_value == NULL)
        {
            printf("MODBUS: write setting setDeviceSettingValue error\n");
            dp->exception = MODBUS_EXCEPTION_04;
            error_flag |= 0x80;
            break;
        }

    }

    //只写了一个定值，并且这个定值为隐含，则报错
    if ((error_flag) || (act_write_num == 0))
    {
        printf("MODBUS: write setting error code : 0x%x\n", error_flag);
        dp->exception = MODBUS_EXCEPTION_04;
        if (act_write_num)
            saveSettingValue(0);
        return 0;
    }
    else if (saveSettingValue(1) < 0)
    {
        printf("MODBUS: write setting saveSettingValue error\n");
        dp->exception = MODBUS_EXCEPTION_04;
        return 0;
    }

    dp->app_length = 5;
    memcpy(dp->app_data, msg, dp->app_length);
#endif
    return dp->app_length;

}

void frameXX(APPMODBUS* dp, MODBUS_MSG* msg)
{
    dp->app_data[0] = msg->fun_code | 0x80;
    dp->app_data[1] = dp->exception;

    dp->app_length = 2;

    return;
}

static void frameFunction(APPMODBUS* dp, MODBUS_MSG* msg)
{
    Uint8 len = 0;

    if (msg->fun_code == 0x01) len = frame01Common(dp, msg);
    else if (msg->fun_code == 0x02) len = frame02Common(dp, msg);
    //else if (msg->fun_code == 0x03) len = frame03Common(dp, msg);
    else if (msg->fun_code == 0x04) len = frame04Common(dp, msg);
    else if (msg->fun_code == 0x05) len = frame05Common(dp, msg);
    //else if (msg->fun_code == 0x06) len = frame0610Common(dp, msg);
    //else if (msg->fun_code == 0x08) len = frame08Common(dp, msg);
    //else if (msg->fun_code == 0x10) len = frame0610Common(dp, msg);
    else dp->exception = MODBUS_EXCEPTION_01;

    if (dp->exception)
    {
        dp->exception_frame++;
        frameXX(dp, msg);
    }
    else if (len == 0) dp->noresponse_frame++;

    return;
}


static void procModbusApp(APPMODBUS* dp, MODBUS_MSG* msg)
{
    dp->selforbroad_frame++;
    dp->exception = MODBUS_NO_EXCEPTION;
    dp->app_length = 0;
    switch (msg->fun_code)
    {
    case 0x01:               // Read Input Status(0X)--读实时离散量(NO Broadcast) 
    case 0x02:               // Read Input Status(1X)--读实时离散量(NO Broadcast)
    case 0x03:               // Read Holding Registers(4X)--读单个或多个定值或报文(NO Broadcast)
    case 0x04:               // Read Input Registers(3X)--读实时模拟量(NO Broadcast)
    case 0x05:               // Force Single Coil(0X)--写线圈(NO Broadcast)
    case 0x06:               // Preset Single Register(4X)--设置单个寄存器(NO Broadcast)
    case 0x08:               // Diagnostics--诊断(NO Broadcast)
    case 0x10:               // Preset Multiple Registers(4X)--设置多个寄存器(NO Broadcast)
        frameFunction(dp, msg);
        break;
    default:
        dp->exception_frame++;
        dp->exception = MODBUS_EXCEPTION_01;
        frameXX(dp, msg);     // Exception
        break;
    }

    return;
}

static void fwirteOneRow(FILE* fp, MU_INDEX_ELEMENT *mie, int no, int item_index, int start_no)
{
    char buf[256], str[256], null_str[64], nn;
    int i, k, len;
    LIST_ITEM* p_list_item;
    char* local_desc_str = NULL;
    char mm;

    sprintf(buf, "    |%04XH ", start_no + item_index);

    mie->modbus_addr = start_no + item_index;

    sprintf(str, "|    ");
    strcat(buf, str);

    sprintf(str, "%s", mie[no].desc);
    len = strlen(str);
    if (len > 44)
    {
        printf("MODBUS: strlen( %s ) = %d > 44\n", str, strlen(str));
        len = 44;
        str[44] = '\0';
    }
    for (k = 0; k < 48 - 4 - len; k++)
        null_str[k] = ' ';
    null_str[k] = '\0';
    strcat(str, null_str);
    strcat(buf, str);

    sprintf(str, "|  ");
    strcat(buf, str);
    nn = 0;
    if (mie[no].iValType == 7)
    {
        sprintf(str, "浮点");
    }
    else
    {
        str[0] = '\0';
    }
    
    len = strlen(str);

    if (len > 12)
    {
        printf("MODBUS: strlen( %s ) = %d > 12\n", str, strlen(str));
        len = 12;
        str[12] = '\0';
    }
    for (k = 0; k < 14 - 2 - len; k++)
        null_str[k] = ' ';
    null_str[k] = '\0';
    strcat(str, null_str);
    strcat(buf, str);

    if (mie[no].iValType == 7)
    {
        nn = 2;
        sprintf(str, "|    %1d   ", nn);
    }
    else
        strcpy(str, "|        ");
    strcat(buf, str);

    sprintf(str, "| ");
    strcat(buf, str);
    
    str[0] = '\0';
    len = strlen(str);

    if (len > 7)
    {
        printf("MODBUS: strlen( %s ) = %d > 7\n", str, strlen(str));
        len = 7;
        str[7] = '\0';
    }
    for (k = 0; k < 8 - 1 - len; k++)
        null_str[k] = ' ';
    null_str[k] = '\0';
    strcat(str, null_str);
    strcat(buf, str);

    sprintf(str, "|");
    strcat(buf, str);
    if (mie[no].iValType == 7)
    {
        sprintf(str, "%s", modbus_tow_registers[dp->language_type]);
        strcat(buf, str);
    }
    else
        strcpy(str, "|        ");
    sprintf(str, "\n");
    strcat(buf, str);

    fprintf(fp, "%s", buf);

    return;
}

static int formModbusProtocolFile()
{
    int i, j, sum_index, offset;
    char buf[256], * p_char, * p_char_end;
    FILE* fp;
    char local_buf[64];
    Uint8 readonly_flag, multizone_flag;
    Uint8 tm_chk_num = 0;

    fp = fopen("./ccu/MODBUS_INFO.txt", "w+");
    if (fp == NULL)
    {
        printf("[MODBUS UP]: open MODBUS_INFO.txt failed\n");
        return -1;
    }

    // 如果规约内容规则改变，则增加该版本号
    fprintf(fp, "<version=\"1.00\" encoding=\"GB18030\">\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_protocal_info[dp->language_type]);
    fprintf(fp, "%s\n", modbus_head_line_tab[dp->language_type]);
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_physical_layer[dp->language_type]);
    fprintf(fp, "%s%d\n", modbus_tcp_layer[dp->language_type], dp->modbus_tcp_port_number);
    fprintf(fp, "%s\n", modbus_link_layer[dp->language_type]);
    fprintf(fp, "%s\n", modbus_frame_limit[dp->language_type]);
    fprintf(fp, "\n");

    fprintf(fp, "%s\n", modbus_realtime_status[dp->language_type]);
    fprintf(fp, "%s\n", modbus_realtime_code[dp->language_type]);
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_register_define[dp->language_type]);

    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_trip_info[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab1[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);

    for (i = 0; i < dp->iYxNums; i++)
    {
        fwirteOneRow(fp, dp->paYxList, i, i, MODBUS_YX_START_ADDR);
    }
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);

   
    fprintf(fp, "\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_metering_values[dp->language_type]);
    //fprintf(fp," 2. 实时模拟量通讯说明：\n");
    fprintf(fp, "%s\n", modbus_metering_code[dp->language_type]);
    //fprintf(fp,"    通过功能04H [ Read Input Registers（3X reference）]实现。\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_register_define[dp->language_type]);
    //fprintf(fp,"    寄存器地址定义：\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab1[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    offset = 0;
    for (i = 0; i < dp->iYcNums; i++)
    {
        fwirteOneRow(fp, dp->paYcList, i, i+offset, MODBUS_YC_START_ADDR);
        offset++;
    }
    fprintf(fp, modbus_line_tab0[dp->language_type]);
    fprintf(fp, "\n");
    fprintf(fp, "\n");

    fprintf(fp, "%s\n", modbus_yt_values[dp->language_type]);
    //fprintf(fp," 4. 遥调通讯说明：\n");
    fprintf(fp, "%s\n", modbus_yt_code[dp->language_type]);
    //fprintf(fp,"    通过功能10H [ Write Input Registers（4X reference）]实现。\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_register_define[dp->language_type]);
    //fprintf(fp,"    寄存器地址定义：\n");

    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_yt_info[dp->language_type]);
    //fprintf(fp,"    遥调信息：\n");
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab1[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    offset = 0;
    for (i = 0; i < dp->iYtNums; i++)
    {
        fwirteOneRow(fp, dp->paYtList, i, i + offset, MODBUS_YT_START_ADDR);
        //默认只处理浮点数
        offset++;
    }
    fprintf(fp, modbus_line_tab0[dp->language_type]);
    fprintf(fp, "\n");

    fprintf(fp, "\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_yk_values[dp->language_type]);
    //fprintf(fp," 3. 遥控通讯说明：\n");
    fprintf(fp, "%s\n", modbus_yk_code[dp->language_type]);
    //fprintf(fp,"    通过功能05H [ Force Single Coil（0X reference）]实现。\n");
    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_register_define[dp->language_type]);
    //fprintf(fp,"    寄存器地址定义：\n");

    fprintf(fp, "\n");
    fprintf(fp, "%s\n", modbus_yk_info[dp->language_type]);
    //fprintf(fp,"    遥控信息：\n");
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab1[dp->language_type]);
    fprintf(fp, "%s\n", modbus_line_tab0[dp->language_type]);
    for (i = 0; i < dp->iYkNums; i++)
    {
        fwirteOneRow(fp, dp->paYkList, i, i, MODBUS_YK_START_ADDR);
    }

    fprintf(fp, modbus_line_tab0[dp->language_type]);

    fprintf(fp, "\n");
    fprintf(fp, "\n");

    fclose(fp);
    return 0;
}

static void getUpData(MODBUS_UP_STRUCT* dp)
{
    int i, j;
    double unit, tmp;
    uint32_t bnum, iStNum = 0;
    float fdatap[256];
    uint8_t cdatap[256];
    uint8_t quality[256];
    int ret = -1;

    bnum = (dp->iYcNums - iStNum);
    while (bnum > 0)
    {
        bnum = (bnum > 256) ? 256 : bnum;
        ret = rdb_proc_readYC_float(&(dp->sh), dp->app_id, 0,
            iStNum, bnum, &bnum, fdatap, quality);
        if (ret < 0)
            break;
        for (i = 0; i < bnum; i++)
        {
            MU_INDEX_ELEMENT* pElement = &(dp->paYcList[i + iStNum]);
            pElement->uVal.float_val = fdatap[i]; //fdatap[i] * pElement->fCeo + pElement->fOffset;
        }

        iStNum += bnum;
        bnum = (dp->iYcNums - iStNum);
    }

    iStNum = 0;
    bnum = (dp->iYxNums - iStNum);
    while (bnum > 0)
    {
        bnum = (bnum > 256) ? 256 : bnum;
        ret = rdb_proc_readYX(&(dp->sh), dp->app_id, 1,
            iStNum, bnum, &bnum, cdatap);
        if (ret < 0)
            break;
        for (i = 0; i < bnum; i++)
        {
            MU_INDEX_ELEMENT* pElement = &(dp->paYxList[i + iStNum]);
            pElement->uVal.cuVal = cdatap[i];
        }

        iStNum += bnum;
        bnum = (dp->iYxNums - iStNum);
    }
}

static u_char MU_YkYtCmdToSBus(MODBUS_UP_STRUCT* dp, MU_INDEX_ELEMENT* pControl, u_char iTbid, u_short iSqno)
{
    u_char send_buf[300];
    int ret, length;
    struct  EXT_ASDU10* asdu10_p;
    asdu10_p = (struct EXT_ASDU10*)send_buf;
    asdu10_p->head.source_factory_addr[0] = MSB(sys_factory_addr);
    asdu10_p->head.source_factory_addr[1] = LSB(sys_factory_addr);
    asdu10_p->head.source_dev_addr[0] = 0;
    asdu10_p->head.source_dev_addr[1] = iTbid;  //表号
    asdu10_p->head.destination_factory_addr[0] = MSB(sys_factory_addr);
    asdu10_p->head.destination_factory_addr[1] = LSB(sys_factory_addr);
    asdu10_p->head.cpu_no = 0x80;
    asdu10_p->head.sec_no = 0xfe;
    asdu10_p->head.reserve[0] = 0x01; //直控
    asdu10_p->head.reserve[1] = LSB(iSqno);
    asdu10_p->head.destination_dev_addr[0] = MSB(pControl->iDevAddr);
    asdu10_p->head.destination_dev_addr[1] = LSB(pControl->iDevAddr);
    asdu10_p->asdu_type = 10;
    asdu10_p->vsq = 0x81;
    asdu10_p->cot = 40;
    asdu10_p->address = LSB(pControl->iDevAddr);
    if (pControl->iStatus == 1) {
        asdu10_p->fun = 254;
        asdu10_p->inf = 249;
    }
    else if (pControl->iStatus == 3) {
        asdu10_p->fun = 254;
        asdu10_p->inf = 250;
    }
    else if (pControl->iStatus == 5) {
        asdu10_p->fun = 254;
        asdu10_p->inf = 251;
    }
    else
    {
    }
    asdu10_p->RII = 0x00;
    asdu10_p->NGD = 1;
    asdu10_p->GIN[0] = pControl->iGroup;
    asdu10_p->GIN[1] = pControl->iItemNo;
    asdu10_p->KOD = 1;
    asdu10_p->GDD0 = pControl->iValType;  //数据类型
    asdu10_p->GDD2 = 1;   //数据个数

    float flt_val;
    flt_val = *((float*)pControl->uVal.pp);
    flt_val = flt_val * pControl->fCeo + pControl->fOffset;
    memcpy(pControl->uVal.pp, &flt_val, 4);

    if (pControl->iValType == 3)  //无符号整数 整数
    {
        asdu10_p->GDD1 = 2;   //数据宽度
        memcpy(&(asdu10_p->GID[0]), pControl->uVal.pp, 2);
    }
    else if (pControl->iValType == 7)  //浮点数
    {
        asdu10_p->GDD1 = 4;
        //memcpy(&(asdu10_p->GID[0]), pControl->uVal.pp, 4);
        memcpy(&(asdu10_p->GID[0]), pControl->uVal.pp, 4);
    }
    else if (pControl->iValType == 9) //单点，双点
    {
        asdu10_p->GDD1 = 1;
        memcpy(&(asdu10_p->GID[0]), pControl->uVal.avalue, 1);
    }
    else
    {
        asdu10_p->GDD0 = 0;
        asdu10_p->GDD1 = 0;
        printf("NNNNNNNNNNNo support fast frequency data type! \n");
    }
    //printf("dev info =%d group=%d item=%d \n", asdu10_p->address, asdu10_p->GIN[0], asdu10_p->GIN[1]);
    length = sizeof(struct EXT_ASDU10) + asdu10_p->GDD1 - 1;

    ret = rdb_proc_dispatch_top(&(dp->sh), 0, length, send_buf);
    if (ret < 0) {
        return(CM_NO);
    }
    else {
        return(CM_YES);
    }
}

static void readUartData(FD103* dp)
{
    int length;
    struct UART* p_uart;

    p_uart = (struct UART*)(dp->arg);
    length = read(dp->fd, dp->buf + dp->rd_cursor, sizeof(dp->buf) - dp->rd_cursor);
    if (length <= 0)
    {
        perror("MODBUS SYS: uart read");
        return;
    }

    p_uart->recv_data++;

    dp->rd_cursor += length;

    if (p_uart->protocol == RS485_MODBUS)
    {
        processUartData(dp, p_uart);
    }
    else         // 不支持的通讯协议
        dp->rd_cursor = 0;

    return;
}

void processUartData(FD103* dp, struct UART* p_uart)
{
    int i;

    Uint16 crc_sum;
    Uint8 fun_code;
    Uint8 crc_pos;

    while (dp->rd_cursor >= 8)
    {
        if (dp->buf[0] == p_uart->com_addr)
        {
            if (p_uart->wait_recvall_flag == 0)
            {
                p_uart->wait_recvall_flag = 1;
                sys_get_tval(&p_uart->check_time);
                p_uart->check_time = sys_add_tvalUs(&p_uart->check_time, 300000);
            }

            fun_code = dp->buf[1];
            if (fun_code == 0x10)
            {
                crc_pos = 7 + dp->buf[6];
                if ((crc_pos + 2) > dp->rd_cursor)
                {
                    break;
                }
            }
            else
            {
                crc_pos = 6;
            }

            if (dp->rd_cursor >= crc_pos + 2)
            {
                p_uart->wait_recvall_flag = 0;

                p_uart->app_modbus->received_frame++;
                crc_sum = 0xFFFF;
                for (i = 0; i < crc_pos; i++)
                    crc_sum = CRC16(dp->buf[i], crc_sum);
                if ((LSB(crc_sum) == dp->buf[crc_pos])
                    && (MSB(crc_sum) == dp->buf[crc_pos + 1]))
                {
                    procModbusFrame(p_uart, (Uint8*)(dp->buf + 1));  //跳过slave_addr
                    dp->rd_cursor -= (crc_pos + 2);
                    memmove(dp->buf, dp->buf + crc_pos + 2, dp->rd_cursor);
                }
                else
                {
                    dp->buf[0] = 0xFF;
                    p_uart->app_modbus->crc_error_frame++;
                    goto Error_Modbus;
                }
            }
            else
            {
                break;
            }
        }
        else
        {
        Error_Modbus:

            for (i = 0; i < dp->rd_cursor; i++)
            {
                if (dp->buf[i] == p_uart->com_addr)
                {
                    memmove(dp->buf, dp->buf + i, dp->rd_cursor - i);
                    break;
                }
            }

            if (i >= dp->rd_cursor) dp->rd_cursor = 0;
            else dp->rd_cursor -= i;
        }
    }
}

static void procModbusFrame(struct UART* dp, unsigned char* buf)
{
    Uint16 send_crc = 0xFFFF;
    int i;

    procModbusApp(dp->app_modbus, (MODBUS_MSG*)buf);

    if (dp->app_modbus->app_length)
    {
        dp->send_buf[0] = dp->com_addr;
        send_crc = CRC16(dp->com_addr, send_crc);

        for (i = 0; i < dp->app_modbus->app_length; i++)
        {
            dp->send_buf[1 + i] = dp->app_modbus->app_data[i];
            send_crc = CRC16(dp->app_modbus->app_data[i], send_crc);
        }
        dp->send_buf[1 + dp->app_modbus->app_length] = LSB(send_crc);
        dp->send_buf[2 + dp->app_modbus->app_length] = MSB(send_crc);

        dp->send_length = dp->app_modbus->app_length + 3;
        usleep(dp->delay_time);
        
        write(dp->wr_fd, dp->send_buf, dp->send_length);
    }

}

static void newUart(MODBUS_UP_STRUCT* dp)
{
    int i;

    for (i = 0; i < MAX_RS485 - 1; i++)
    {
        dp->uart[i].com_id = -1;
        dp->uart[i].protocol = RS485_MODBUS;
        dp->uart[i].app_modbus = &dp->modbus[i];
        dp->uart[i].com_fd = -1;
        dp->uart[i].last_baudrate = 0xFFFFFFFF;
        dp->uart[i].last_protocol = 0xFFFFFFFF;
        dp->uart[i].com_addr = 0;
        dp->uart[i].delay_time = 10000;

        dp->uart[i].wait_recvall_flag = 0;
    }

    //增加modbus配置参数初始化

    dp->uart[0].com_fd = -1;
    dp->uart[1].com_fd = -1;

    dp->modbus_rtu_readUartData_fun = readUartData;

    return;
}

static int uartSet(struct UART* dp)
{
    struct	SYS_COM_INIT com_info;

    if (dp->com_id < 0)
        return -1;

    if (dp->protocol != RS485_MODBUS)
    {
        if (dp->com_fd > 0)
        {
            delFd103Node(dp->com_fd);
            close(dp->com_fd);
            dp->com_fd = -1;
        }
        dp->last_baudrate = dp->baudrate;
        dp->last_protocol = dp->protocol;
        return 0;
    }

    dp->last_baudrate = dp->baudrate;
    dp->last_protocol = dp->protocol;

    // 等待500ms后打开
    usleep(500000);

    if (dp->com_fd > 0) return 0;

    com_info.bps = dp->last_baudrate;
    com_info.parity = 0;
    com_info.data = 8;
    com_info.stop = 1;
    dp->com_fd = init_uart(dp->com_id, &com_info);
    dp->wr_fd = dp->com_fd;// 对于RS485A,RS485B而言,读写fd为相同的
    if (dp->com_fd < 0)
    {
        perror("MODBUS SYS: uart open()");
        return -1;
    }

    addFd103Node(dp->com_fd, (void*)readUartData, dp, ACTIVE_NOW);

    return 0;
}

static void uartSetTimeTask()
{
    int i;
    for (i = 0; i < MAX_RS485 - 1; i++)
    {
        if (dp->uart[i].protocol == RS485_MODBUS)
        {
            if (dp->uart[i].com_fd < 0)
            {
                uartSet(&dp->uart[i]);
            }
        }
    }

    return;
}

static void modbus_rtu_check_timer(FD103* dp)
{
    struct UART* p_uart;
    struct timeval cur_t;

    p_uart = (struct UART*)(dp->arg);

    if (p_uart->wait_recvall_flag == 0)
        return;

    sys_get_tval(&cur_t);
    if (sys_bigger_tval(&cur_t, &p_uart->check_time))
    {
        dp->buf[0] = 0xFF;
        p_uart->wait_recvall_flag = 0;
        processUartData(dp, p_uart);
        p_uart->check_time = sys_add_tvalUs(&p_uart->check_time, 300000);
    }
}


