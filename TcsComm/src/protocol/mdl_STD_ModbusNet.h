/****************************************************************
* FileName:	    mdl_STD_ModbusNet.h
* Description:	标准网络modbus装置规约(规约号421)
* Modify Log:
****************************************************************/

#ifndef _STD_MODBUSNET_PROTOCOL_H_
#define _STD_MODBUSNET_PROTOCOL_H_

//#include <stdarg.h>
#include "sys_protocol_interface.h"
#include "fbufcircle.h" 
#include "rdb/rdb_init.h"

#define     TYPE_DPI_OFF    1
#define     TYPE_DPI_ON     2
#define     TYPE_DPI_INV    0x81

#define STD_MODBUSNET_MAX_DEV_NUM		50

#define STD_MODBUSNET_TIMER_BASE		100	/*毫秒*/

#define STD_MODBUSNET_MAX_YC_GRP_NUM		16
#define STD_MODBUSNET_MAX_YX_GRP_NUM		8
#define STD_MODBUSNET_MAX_YM_GRP_NUM		2
#define STD_MODBUSNET_MAX_YK_GRP_NUM		1
#define STD_MODBUSNET_MAX_YT_GRP_NUM		1

#define TCP_SENDERR_MAX_NUM     5
//#define MAX_MSG_LEN             2048
//#define MAX_DEBUG_LEN           1000
#define MAX_NET_RECV_BUF_LEN    1024

#define MAX_CMD_NUM             16
#define MAX_CMD_BYTE_NUM        32  /*要信号命令报文的最大长度*/
#define MAX_CMD_YKYT_NUM        64  /*控制命令报文的最大长度*/
#define MAX_CMD_DESC_NUM        32  /*要信号命令描述的最大长度*/
#define MAX_ENUM_YX_NUM         128 /*枚举遥信最大条目数*/
#define MAX_PER_GROUP_NUM       8   /*一帧报文包含的信号组数*/

#define YX_PER_SEND_BUFF_LEN    128
#define YT_SENDBUF_NUM          512

#define MD_SENDBUF_NUM          512
#define MD_SENDBUF_MAX_LEN      128

#ifndef _WIN32
#define Init_printf(fmt, args...)   ModbusNet_PrintDebugInf(dp,fmt, ## args)
#else
#define Init_printf
#endif

enum { CHKMODE_CRC, CHKMODE_SUM, CHKMODE_XOR, CHKMODE_NULL_0000, CHKMODE_NULL_FFFF, CHKMODE_NULL };
enum { YXTYPE_BYTE_LOWBIT, YXTYPE_BYTE_HIGHBIT, YXTYPE_BYTE_BYTE, YXTYPE_BYTE_ENUM, YXTYPE_WORD_WORD, YXTYPE_WORD_ENUM };
enum { YCTYPE_CHAR, YCTYPE_UNCHAR, YCTYPE_SHORT, YCTYPE_UNSHORT, YCTYPE_INT, YCTYPE_UNINT, YCTYPE_FLOAT };
enum { YMTYPE_UNINT };
//enum {TYPE_FUNC=0,TYPE_YX=1,TYPE_YC=2,TYPE_YM=3,TYPE_YK=4,TYPE_YT=5};
enum { RUNMODE_RTU_TCP, RUNMODE_SERVER_TCP };
enum { BYTEORDER_LITTLE, BYTEORDER_BIG };
enum { TYPE_BYTE, TYPE_WORD };
enum { TCP_CLOSE_SENDERR, TCP_CLOSE_REMOTE, TCP_CLOSE_TIMEOUT, TCP_CLOSE_RUNSTANDBY };
enum { YKYT_STEP_NULL, YKYT_STEP_SELECT_CMD, YKYT_STEP_SELECT_BACK, YKYT_STEP_EXECUTE_CMD, YKYT_STEP_EXECUTE_BACK, YKYT_STEP_CANCEL_CMD, YKYT_STEP_FINISH };
enum { SEND_STEP_NULL, SEND_STEP_READY, SEND_STEP_OK };
enum { TIME_NULL_00, TIME_YEAR_DH, TIME_YEAR_DL, TIME_YEAR_HH, TIME_YEAR_HL, TIME_MONTH, TIME_DAY, TIME_HOUR, TIME_MINUTE, TIME_SECOND, TIME_MSECOND_H, TIME_MSECOND_L };
enum { TIMER_MSG, PERIOD_CHECK_ID };
enum { CMD_TYPE_NULL = 0, CMD_TYPE_YK = 1, CMD_TYPE_YT = 2 };



/*枚举遥信数据结构*/
struct ENUMYXFORM_STR
{
    u_char  Mode;                      /*信息xx=枚举遥信用列表表示_1=*/
    u_char  Array[MAX_ENUM_YX_NUM];     /*信息xx=枚举遥信条目定义_1=*/
    u_char  ArrayNum;                  /*枚举数目*/
    u_char  StartVal;                   /*枚举初值*/
    u_char  EndupVal;                   /*枚举终值*/
    u_char  StepVal;                    /*枚举步长*/
};

struct Netmdb_YX
{
    u_char  GrpNum;
    u_char  grp[STD_MODBUSNET_MAX_YX_GRP_NUM];
    u_char  item[STD_MODBUSNET_MAX_YX_GRP_NUM];
    //u_char  YxType[STD_MODBUSNET_MAX_YX_GRP_NUM] ;            /*遥测组数据类型默认为'遥信单字节按位解析'*/
    //u_char  SendFig[STD_MODBUSNET_MAX_YX_GRP_NUM] ;
    u_char* state[STD_MODBUSNET_MAX_YX_GRP_NUM];

    // u_char  EnumYxFig[STD_MODBUSNET_MAX_YX_GRP_NUM] ;         /*信息xx=枚举遥信组数=*/
    // struct  ENUMYXFORM_STR *EnumYx[STD_MODBUSNET_MAX_YX_GRP_NUM] ;  /*非枚举时为NULL，否则需要赋值*/
};

struct Netmdb_YC
{
    u_char  GrpNum;
    struct  GROUP_DATA* group_data[STD_MODBUSNET_MAX_YC_GRP_NUM];
    // u_char  grp[STD_MODBUSNET_MAX_YC_GRP_NUM] ;
    // u_char  item[STD_MODBUSNET_MAX_YC_GRP_NUM] ;
    u_char  SendFig[STD_MODBUSNET_MAX_YC_GRP_NUM];
    float* state[STD_MODBUSNET_MAX_YC_GRP_NUM];
    //  float   *Ratio[STD_MODBUSNET_MAX_YC_GRP_NUM];
    //  u_char  RatioNum;
};

struct Netmdb_YM
{
    u_char  GrpNum;
    struct  GROUP_DATA* group_data[STD_MODBUSNET_MAX_YC_GRP_NUM];
};

struct Netmdb_YK
{
    u_char  GrpNum;
    u_char  grp[STD_MODBUSNET_MAX_YK_GRP_NUM];
    u_char  item[STD_MODBUSNET_MAX_YK_GRP_NUM];
    u_char  YkType[STD_MODBUSNET_MAX_YK_GRP_NUM];
};

struct Netmdb_YT
{
    u_char  GrpNum;
    u_char  grp[STD_MODBUSNET_MAX_YT_GRP_NUM];
    u_char  item[STD_MODBUSNET_MAX_YT_GRP_NUM];
    u_char  YtType[STD_MODBUSNET_MAX_YT_GRP_NUM];
};


typedef struct 	/*暂时将每组的要信号命令最大组数定为MAX_PER_GROUP_NUM 5*/
{
    void* pNext;
    int     firstflag;            //第一次接收
    u_char  type;               //类型 1=遥信 2=遥测 3=遥调
    u_char	fun;                //功能码
    u_char  askFlag;
    u_char  words;              //字数
    unsigned short addr;               //地址
    unsigned short chns;              //通道数
    unsigned char iStart;             //起始序号,从0开始
    unsigned char iGroupNo;           //组号，从0开始
    unsigned short iResv[2];            //备用
}Netmdb_FOR_DATA;

typedef struct
{
    u_short iDevAddr;
    u_char  iGroup;    //设备中的组号
    u_char  iItemNo;   //设备中的条目号
    u_char  iValType;
    u_char	iFirstTrigFlg;		//第一次读取遥调值
    union 	UINT_FLOAT   uVal; //遥测值，遥信状态，遥控状态等
    float  fOldVal;//遥测
    float fCeo;   //遥测系数
    float fOffset;//遥测零漂，遥控超时计数，遥调超时计数
}Netmdb_INDEX_ELEMENT;

/*******操作命令数据结构*******/
typedef struct                 /*遥控命令数据结构*/
{
    void* pNext;
    u_char	askFlag;
    u_char  type;               //类型 1=遥控 2=遥调
    u_char	fun;                //功能码
    u_char  iItemNo;            //条目号
    u_short iAddr;            //mobus遥控地址
    u_short iOpenVal;        //遥控：分值    遥调：备用
    u_short iCloseVal;       //遥控：合值    遥调：备用
                             //遥控：条目标识，如果=0x7F 说明两个modbus遥控对于一个数据库遥控
                             //遥调：特殊标识
    u_short iItemFlag;
    u_short entry;
    float   yt_his[3];
}Netmdb_Yout_DATA;

typedef struct
{
    char iSendTimes; //发送次数
    unsigned int iPoint;// 遥调点号
    unsigned int iTimeOut; //超时记录
    float      fSetVal;
}Nmt_NoticePg;
#define CN_NOTICEPG_N  4

struct  YKSAVE_STR
{
    /*对上信息*/
    int         cmd_step;
    int         cmd_type;

    /*对下信息*/
    u_short     addr;
    u_char      group;
    u_char      entry;
    u_char      action;         /*合分表示*/
    float       YtValue;        /*遥调值*/

//	struct      SOCKET_STR      *socket_yk;
};

struct	DEVICEMOD_STR
{
    u_short	dev_addr;
    u_short dummy_addr;  //映射地址
    u_char	dev_ptr;
    u_char	dev_state;

    int     YcValueType;        /*遥测入库数据类型*/
    u_char	YxHighwordAhead;    /*遥信高字在前*/
    u_char	YxHighbyteAhead;    /*遥信高字节在前*/
    u_char	YcHighwordAhead;    /*遥测高字在前*/
    u_char	YcHighbyteAhead;    /*遥测高字节在前*/
    u_char	YmHighwordAhead;    /*遥脉高字在前*/
    u_char	YmHighbyteAhead;    /*遥脉高字节在前*/

    u_int   ipaddr;
    u_int	DevCommStopCount;   /*装置通讯中断计数*/

    u_char  SynTimeFig;         /*对时功能启用*/

    u_char  bYkYtBing;   //当前请求类型 =0无，=1
    u_char  bYcYxBing;   //当前请求类型 =0无，=1
    //u_short  iYcYxPierod;  //

    u_char	AskDataNum;         /*定时命令组数*/
    Netmdb_FOR_DATA* pCur_req;
    Netmdb_FOR_DATA* pCmd_for_data;

    u_char cmd_yout_num;
    Netmdb_Yout_DATA* pYout_data;

    struct	Netmdb_YC	yc;
    struct	Netmdb_YX	yx;
    struct	Netmdb_YM	ym;
    struct	Netmdb_YK	yk;
    struct	Netmdb_YT	yt;

    struct  SOCKET_STR* socket_p;

    struct      YKSAVE_STR      CmdSave;
    int     YkYtTimeout;
    u_char  YkYt_save[MAX_MSG_LEN];
    u_short YkYt_len;

    u_short     uP1Grp;
    u_short     uP1Item;
    u_short     uP2Grp;
    u_short     uP2Item;
    u_short     uGenStopGrp;
    u_short     uGenStopItem;
    u_short     uGenStatGrp;
    u_short     uGenStatItem;
    u_short     uPRetGrp;
    u_short     uPRetItem;
    u_short     uLogicPeriod;
    float       fP1Tld;
    u_short     uP1Timeout;
    u_short     uP1DevAddr;

    float       fP1Val;
    float       fPRetVal;
    float       fP2Val;
    int         iGenStat;
    u_int       uLogicTimeCnt;
    u_int       uYcToYtTime;
    u_int       uP1TimeCnt;
    Netmdb_INDEX_ELEMENT sYcEle;

    struct  INDEX_LIST* sDevLists;
    struct  LIST* sDevList;
    struct  ELEMENT* sDevEntry;
};

struct MD_SEND_BUFF_STR
{
    u_char  sbuf[MD_SENDBUF_NUM][MD_SENDBUF_MAX_LEN];
    int     read;
    int     write;
    int     ilen[MD_SENDBUF_NUM];
    struct DEVICEMOD_STR* dev_p[MD_SENDBUF_NUM];
};

struct	SOCKETSAVE_PTR
{
    u_short addr;
    u_char  func;
};

struct SOCKET_STR
{
    u_int   SockIp;         /*服务器端IP*/
    int     SockId;         /*连接id*/
    int     SockFig;        /*连接是否有效*/
    int     SockTimeout;    /*连接超时计数*/
    u_int   SockErrNum;     /*数据发送出错计数*/

    int     YkYtFig;        /*是否有遥控命令*/
    u_short DataNumber;     /*TCP数据编号*/

    int     AskTimeoutCount;

    int		RecvDataLen;
    int		RecvLen;
    u_char  RecvBuf[MAX_NET_RECV_BUF_LEN];
    u_char  RecvHeadFig;

    struct	SOCKETSAVE_PTR  save;
    int     DevNum;         /*装置链数目*/
    int     DevPtr;         /*装置链指针*/
    struct	DEVICEMOD_STR* DevLink[STD_MODBUSNET_MAX_DEV_NUM];   /*装置链表头*/
    struct  DEVICEMOD_STR* dev_yk;    /*遥控时装置指针*/
    struct  DEVICEMOD_STR* SockDev;   /*发送报文的装置指针*/
    struct  MD_SEND_BUFF_STR mSendBuffStr;
    struct  SOCKET_STR* next;
    pthread_mutex_t mSendMutex;
};

struct DATANUM_STR
{
    u_char	NumPos;	    /*接收报文数据长度位置=1,相对报文头偏移字节数*/
    u_char	NumByte;	/*接收报文数据长度占两个字节=1*/
    u_char	NumOrder;	/*接收报文数据长度低字节在前=1*/
    u_char	NumMode;	/*接收报文数据长度按字节统计=1*/
};

struct DATACHECK_STR
{
    u_char	ChkBegin;   /*报文校验开始位置=xx,相对报文头偏移字节数*/
    u_char	ChkEnd;     /*报文校验结束位置=xx,相对报文尾偏移字节数*/
    u_char	ChkPos;	    /*报文校验码位置=0,相对报文尾偏移字节数*/
    u_char	ChkByte;	/*校验码占用两个字节=1*/
    u_char	ChkOrder;	/*校验码低字节在前=1*/
    u_char	ChkMode;	/*校验方式=1, modbus等*/
};

struct BASICPARA_STR
{
    u_char	PosAddr;    /*报文装置地址位置=0,相对报文头偏移字节数*/
    u_char	PosFunc;    /*报文命令码位置=1,相对报文头偏移字节数*/
    u_char	PosRecv;    /*地址码和功能码的大值，判断接收缓存用*/

    int     DataNumAdd;	/*报文数据长度统计外字节数=5,报文中数据长度统计之外的字节数目*/
    int     DataNumExp;	/*从接受报文读取中读取的数据长度，报文长度=append_num+recv_num*/

    u_char	DataNumFig;	/*接收报文包含数据长度=1*/
    struct  DATANUM_STR DataNumFrm;

    u_char	TxChkFig;   /*发送报文需要校验=1*/
    u_char	RxChkFig;   /*接收报文需要校验=1*/
    struct  DATACHECK_STR DataChkFrm;
};

struct MDSNETDATA_STR
{
    struct  SB_HEAD	sb_head;
    FBufCircle    cc_id;
    u_int   app_id;
    u_int   group_id;
    u_int   task_id;
    u_char  protocol_type;
    u_char  board_addr;

    int     con_no;
    int		timerId;

    u_int   local_ip;   /*本地IP*/
    u_int   local_mask; /*本地IP子网掩码*/
    u_int   SevPort;    /*服务器端口,装置侧的监听端口*/
    u_int   start_time; /*通信响应启动延时*/
    u_int   comm_time;  /*通信中断判断时限*/
    u_int   AskTimeoutSet;  /*装置接收命令超时*/
    u_int   TCPDisconSet;   /*TCP连接中断超时*/
    u_int   TCPConnectSet;  /*TCP连接周期*/
    u_char  EnableFig;  /*规约模块启用*/
    u_char  RunMode;    /*串口服务器模式或单装置模式*/
    u_char  comm_status;

    u_int   SendDevStateSet;        /*定时上送通讯状态*/
    u_int   SendDevStateCount;      /*定时上送通讯状态*/
    u_int   dbg_out_infor_set;      /*显示程序内部信息定时*/
    u_int   dbg_out_infor_count;    /*显示程序内部信息定时*/
    int	    dbg_out_state;

    u_short dev_num;
    int     YkYtTimeset;
    u_char  DebugDisplay;

    u_char  sbuf[MAX_NET_RECV_BUF_LEN];
    int     slen;

    struct      BASICPARA_STR   basic;
    struct      SOCKET_STR* SocketHead;
    struct      DEVICEMOD_STR   dev[STD_MODBUSNET_MAX_DEV_NUM];
    int         PeriodCmdTimeset;
    int         WatiRecvTimeset;

    u_int     hUdpsk;
    struct sockaddr_in  tUdpAddr;
    char udpbuf[32];
};

struct MDSNETDATA_NO_STR
{
    struct MDSNETDATA_STR* dp;
    struct SOCKET_STR* socket_p;
};



#ifdef _FORLINX_PLF
extern int sys_wdt_fd;
#endif
#endif
