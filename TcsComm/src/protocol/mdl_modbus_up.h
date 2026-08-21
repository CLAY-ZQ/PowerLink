 /***********************************************************************************
 * Copyright (C), DIGIT POWER,2022-2030,All Right Reserved
 ***********************************************************************************
 * FILENAME:    mdl_modbus_up.h
 * DESCRIPTION: 
 * VERSION:     1.0
 * AUTHOR:      xxy
 *
 * HISTORY: 
 * <time>      <author>   <rev>   <desc>
 * ----------  --------   -----   --------------------------------------------------
 ***********************************************************************************/   
#ifndef _MDL_MODBUS_UP_H_
#define _MDL_MODBUS_UP_H_

#include <stdint.h>
#include "fbufcircle.h"

#ifndef DATA_TYPES
#define DATA_TYPES
typedef signed char     int8;
typedef unsigned char   Uint8;
typedef signed short	int16;
typedef unsigned short  Uint16;
typedef int			    int32;
typedef unsigned int	Uint32;
typedef float			float32;
typedef long long       int64;
typedef unsigned long long Uint64;
#endif

#define MAX_ITEM_NUM 4096

#define MAX_FD103       10
#define	MAX_BUF_LEN		4096
#define MAX_FD103_BUF_LEN       (16*1024)
#define MAXCLIENT                  8
#define MAX_TCP_RESEND_TIMES       5				// TCP报文重发次数
#define COMM_PORT_NUM              4                // 通讯口个数
#define MAXCONSOLE                 4
#define COMM_CONNECT_MAX          (COMM_PORT_NUM-1+MAXCONSOLE)
#define LIST_BUF_FRAME_NUM_MAX  2048
#define MAX_RS485     3
#define RS485_MODBUS               1				// old is RS485_LFP


#define ACTIVE_NOW		1
#define ACTIVE_LATER	0

#define MODBUS_FIFO_DATA_LENGTH        256
#define MODBUS_FIFO_LENGTH             (MODBUS_FIFO_DATA_LENGTH+5)

#define MODBUS_FIFO_START_FLAG         0xEB
#define MODBUS_FIFO_END_FLAG           0x90

#define SOCK_BUFFER_MAX_LENGTH     256

//modbus错误码
#define MODBUS_NO_EXCEPTION  0x00 
#define MODBUS_EXCEPTION_01  0x01 //非法的功能码
#define MODBUS_EXCEPTION_02  0x02 //非法地址
#define MODBUS_EXCEPTION_03  0x03 //非法数据
#define MODBUS_EXCEPTION_04  0x04 //装置异常
#define MODBUS_EXCEPTION_05  0x05 //未知异常

#define MODBUS_YX_START_ADDR     0x0000
#define MODBUS_YK_START_ADDR     0x1000
#define MODBUS_YC_START_ADDR     0x0000
#define MODBUS_YT_START_ADDR     0x3000

const char* modbus_protocal_info[] = { "                                     MODBUS通讯规约信息说明                        ",
                                      "                                 Modbus Protocol Reference Guide                   ",
                                      "                                 Modbus Protocol Reference Guide                   " };

const char* modbus_head_line_tab[] = { " ________________________________________________________________________________________________",
                                      " ________________________________________________________________________________________________",
                                      " ________________________________________________________________________________________________" };

const char* modbus_physical_layer[] = { "    ★ 串行物理层设置：1位起始位, 8位数据位, 无校验位, 1位停止位。(串口暂不支持)",
                                       "    Physical Layer Setup: RS485, 1 start bit, 8 data bits, no bit for parity, 1 stop bit.",
                                       "    Physical Layer Setup: RS485, 1 start bit, 8 data bits, no bit for parity, 1 stop bit." };

const char* modbus_tcp_layer[] = { "    ★ 网络端口号：",
                                       "    TCP Port: ",
                                       "    TCP Port: " };


const char* modbus_link_layer[] = { "    ★ 链路层设置：传输模式使用RTU模式（不支持ASCII模式）。",
                                   "    Link Layer Setup: Only RTU Mode Supported.",
                                   "    Link Layer Setup: Only RTU Mode Supported." };

const char* modbus_frame_limit[] = { "    ★ 帧长限制：256字节。",
                                    "    Frame Length Uplimit: 256 Bytes.",
                                    "    Frame Length Uplimit: 256 Bytes." };

const char* modbus_register_define[] = { "    寄存器地址定义：",
                                        "    Definition of the register address:",
                                        "    Definition of the register address:" };

const char* modbus_realtime_status[] = { " 1. 实时离散量通讯说明：",
                                        " 1. Fetch realtime status (Binary):",
                                        " 1. Fetch realtime status (Binary):" };

const char* modbus_realtime_code[] = { "    通过功能02H [Read Input Status（1X reference）]实现。",
                                      "    Function Code: 02H.",
                                      "    Function Code: 02H." };

const char* modbus_metering_values[] = { " 2. 实时模拟量通讯说明：",
                                        " 2. Fetch metering values of equipment:",
                                        " 2. Fetch metering values of equipment:" };

const char* modbus_metering_code[] = { "    通过功能04H [ Read Input Registers（3X reference）]实现。",
                                      "    Function Code: 04H.",
                                      "    Function Code: 04H." };

const char* modbus_setting_values[] = { " 3. 定值通讯说明：",
                                       " 3. Fetch settings value of equipment:",
                                       " 3. Fetch settings value of equipment:" };

const char* modbus_setting_code[] = { "    通过功能03H [ Read Holding Registers（4X reference）]读多个寄存器。",
                                     "    Read Holding Registers: 03H.",
                                     "    Read Holding Registers: 03H." };

const char* modbus_preset_single_setting_code[] = { "    通过功能06H [ Preset Single Register]写单个寄存器。",
                                                   "    Preset Single Registers: 06H.",
                                                   "    Preset Single Registers: 06H." };

const char* modbus_preset_multiple_setting_code[] = { "    通过功能10H [ Preset Multiple Regs]写多个寄存器。",
                                                     "    Preset Multiple Regs: 10H.",
                                                     "    Preset Multiple Regs: 10H." };

const char* modbus_yt_values[] = { " 4. 遥调通讯说明：",
                                       " 4. Teleregulate:",
                                       " 4. Teleregulate:" };

const char* modbus_yt_code[] = { "    通过功能06H [ Preset Single Register（Preset Single Register）]实现。",
                                     "    Function Code: 06H.",
                                     "    Function Code: 06H." };

const char* modbus_yk_values[] = { " 5. 遥控通讯说明：",
                                       " 5. Force Single Coil:",
                                       " 5. Force Single Coil:" };

const char* modbus_yk_code[] = { "    通过功能05H [ Force Single Coil（0X reference）]实现。",
                                     "    Function Code: 05H.",
                                     "    Function Code: 05H." };

const char* modbus_trip_info[] = { "    遥信信息：",
                                    "    Yx Information:",
                                    "    Yx Information:" };

const char* modbus_selfsuperv_info[] = { "    自检信息：",
                                        "    Alarm  Information:",
                                        "    Alarm  Information:" };

const char* modbus_binchg_info[] = { "    变位信息：",
                                    "    Binary Input Information:",
                                    "    Binary Input Information:" };

const char* modbus_yt_info[] = { "    遥调信息：",
                                    "    Teleregulate Information:",
                                    "    Teleregulate Information:" };

const char* modbus_yk_info[] = { "    遥控信息：",
                                    "    Force Single Coil Information:",
                                    "    Force Single Coil Information:" };

const char* modbus_line_tab0[] = { "    *------*------------------------------------------------*--------------*--------*--------*",
                                  "    *------*------------------------------------------------*--------------*--------*--------*",
                                  "    *------*------------------------------------------------*--------------*--------*--------*" };
const char* modbus_line_tab1[] = { "    | 地址 |                      描述                      |   数据类型   |小数位数|  量纲  |",
                                  "    | Addr |                  Description                   |     Type     |Decimals|  Unit  |",
                                  "    | Addr |                  Description                   |     Type     |Decimals|  Unit  |" };

const char* modbus_datatype_bool[] = { "布尔","bool","bool" };
const char* modbus_datatype_float[] = { "浮点","float","float" };
const char* modbus_datatype_hex[] = { "十六进制数","hex","hex" };
const char* modbus_datatype_octal[] = { "八进制数","octal","octal" };
const char* modbus_datatype_uint[] = { "无符号整型","u int","u int" };
const char* modbus_datatype_int[] = { "有符号整型","s int","s int" };
const char* modbus_datatype_ulint[] = { "无符号长整型","u long int","u long int" };
const char* modbus_datatype_lint[] = { "有符号长整型","s long int","s long int" };
const char* modbus_datatype_string[] = { "字符串","string","string" };
const char* modbus_datatype_intlist[] = { "整型列表","int list","int list" };
const char* modbus_datatype_floatlist[] = { "浮点列表","float list","float list" };
const char* modbus_datatype_stringlist[] = { "字符串列表","string list","string list" };
const char* modbus_datatype_boollist[] = { "布尔列表","bool list","bool list" };
const char* modbus_datatype_null[] = { "空","NULL","NULL" };

const char* modbus_var_backup[] = { "备用","Reserve","Reserve" };
const char* modbus_tow_registers[] = { "两位寄存器","Two Registers","Two Registers" };
const char* modbus_eight_registers[] = { "八位寄存器","Eight Registers","Eight Registers" };

const char* modbus_des_signalreset[] = { "信号复归","Signal_Reset","Signal_Reset" };
//const char *modbus_des_cleardemond[]        = {"电度清零","Clear Demond","Clear Demond"};


#ifndef NAME_STRING_LEN
#define NAME_STRING_LEN 50			// 字符串的最大长度
#endif

#define MSB(x)  (((x) >> 8) & 0xff)   /* most signif byte of 2-byte integer */
#define LSB(x)  ((x) & 0xff)          /* least signif byte of 2-byte integer*/
#define MSW(x) (((x) >> 16) & 0xffff) /* most signif word of 2-word integer */
#define LSW(x) ((x) & 0xffff)         /* least signif byte of 2-word integer*/

/* swap the MSW with the LSW of a 32 bit integer */
#define WORDSWAP(x) (MSW(x) | (LSW(x) << 16))
#define BYTESWAP(x) (MSB(x) | (LSB(x) << 8))

#define LLSB(x) ((x) & 0xff)        /* 32bit word byte/word swap macros */
#define LNLSB(x) (((x) >> 8) & 0xff)
#define LNMSB(x) (((x) >> 16) & 0xff)
#define LMSB(x)  (((x) >> 24) & 0xff)
#define LONGSWAP(x) ((LLSB(x) << 24) | \
             (LNLSB(x) << 16)| \
             (LNMSB(x) << 8) | \
             (LMSB(x)))

#define TIMER_MS                500

typedef union
{
    float fdata;
    unsigned long ldata;
}FloatLongType;

typedef struct
{
    char str_list_value[3][NAME_STRING_LEN];
}LIST_ITEM;

struct LBNODE
{
    struct LBNODE* prev;
    struct LBNODE* next;
    unsigned int   key;
    int    size;
    unsigned char   data[1];
};

enum LBTYPE { REPLACE, APPEND };

struct LBC
{
    struct LBNODE* head;
    struct LBNODE* end;
    int           buf_num;
    int           max_buf;
    enum   LBTYPE type;
};

struct MODBUS_TCPMSG
{
    Uint8 tid[2];                          // 传输标志
    Uint8 pid[2];                          // 协议标志
    Uint8 length[2];                       // 数据长度
    Uint8 uid;                             // 单元标志
    unsigned char data[256];
};

typedef struct
{
    //Uint8 slave_addr;
    Uint8 fun_code;
    Uint8 start_addr_h;
    Uint8 start_addr_l;
    Uint8 no_point_h;
    Uint8 no_point_l;
    //Uint8 crc_l;
    //Uint8 crc_h;
} MODBUS_MSG;

typedef struct
{
    unsigned char  active;
    Uint8  addr;
    int port;
    struct CONSOLE* console;
    Uint8  enable_hmip;
    Uint32 client_addr;

    Uint16 selforbroad_frame;
    Uint16 received_frame;
    Uint16 crc_error_frame;
    Uint16 exception_frame;
    Uint16 noresponse_frame;
    Uint8 listen_only_mode;
    Uint8 exception;

    // 应用层发送数据
    Uint8 app_data[400];
    Uint8 app_length;

    struct LBC* l1_list_buf;
    pthread_mutex_t l1_mutex;
    pthread_mutex_t msg_send_mutex;
} APPMODBUS;

struct UART
{
    APPMODBUS* app_modbus;
    int     com_fd;              // 打开通讯串口返回的文件描述符,读入
    int     wr_fd;               // 打开通讯串口返回的文件描述符,写出
    int     timeout;
    Uint8   com_addr;
    int     com_id;
    Uint32  baudrate;
    Uint32  last_baudrate;
    Uint32  delay_time;         // 485口读写转换延时时间，单位us
    Uint32  protocol;
    Uint32  last_protocol;
    Uint16  recv_data;          //通讯口通讯状态

    // 串口链路层
    Uint8  send_buf[400];
    int    send_length;

    // 时间判断相关
    struct timeval  check_time;
    int             wait_recvall_flag;
};

struct CONSOLE
{
    APPMODBUS* app_modbus;
    struct  CLIENT* client[4];
    Uint32  addr;                          // 该节点的源IP地址
    Uint16  tcp_timeout;                   // 该节点tcp端口超时没有接收到数据的时间计数器

    char    used;
    Uint16  tid;                           // 传输标志
    Uint16  pid;                           // 协议标志
    Uint16  length;                        // 数据长度
    Uint8   uid;                           // 单元标志
};

typedef struct
{
    int		active;
    int		fd;
    int     start;
    int		rd_cursor;
    char	buf[MAX_BUF_LEN];
    void	(*read)(void*);
    void* arg;
    time_t	last_active_time;
}FD;

struct CLIENT
{
    FD* fdp;
    struct  CONSOLE* console;
    struct  in_addr client_addr;
    int     fd;
    Uint8   iscon;
};

typedef struct
{
    int     active;
    int     fd;
    int     rd_cursor;
    char    buf[MAX_FD103_BUF_LEN];
    void    (*read)(void*);
    void*   arg;
    time_t  last_active_time;
}FD103;

typedef struct
{
    char desc[64];
    u_short iDevAddr;
    u_char iStatus;  //0=没有，=1 正在选择，=2 选择成功 ，=3 正在执行, =5 正在撤消
    u_char  iGroup;    //设备中的组号
    u_char  iItemNo;   //设备中的条目号
    u_char  iValType;
    u_char  iYb;       //是否样板
    u_char	iFirstTrigFlg;		//第一次读取遥调值
    u_int   iActCnt;
    union 	UINT_FLOAT   uVal; //遥测值，遥信状态，遥控状态等
    float  fOldVal;//保持上一次的遥调值
    float fCeo;   //遥测系数,
    float fOffset;//遥测零漂，遥控超时计数，遥调超时计数
    u_int modbus_addr;
}MU_INDEX_ELEMENT;

union _MODBUS_RX_FIFO
{
    Uint8 buf[MODBUS_FIFO_LENGTH];
    struct
    {
        Uint8 start_flag;
        Uint8 data_length_low;
        Uint8 data_length_high;
        Uint8 port;              // 指明是给哪个后台端口的
        Uint8 app_buf[MODBUS_FIFO_DATA_LENGTH];
        Uint8 reserved_end_flag;       // 预留给app_buf满载时的end_flag
    }data;
};

typedef union _MODBUS_RX_FIFO MODBUS_RX_FIFO;

typedef struct
{
    struct SB_HEAD sh;
    u_int	app_id;                          //任务模块标示
    u_int	group_id;                        //组标示
    u_int	task_id;                          // 
    FBufCircle msg_cc;                         //任务消息表示
    u_char	net_no;                          //使用物理网口号
    u_char	board_no;                        //所属板卡地址号

    struct  CLIENT  tcp_client[MAXCLIENT];
    FD103  fdt_app;
    FD103   fdt_103[MAX_FD103];
    int max_fd_103;
    fd_set read_set_103;
    fd_set read_set_save_103;

    int modbus_fifo_fd;
    MODBUS_RX_FIFO app_rx_fifo;
	APPMODBUS modbus[COMM_CONNECT_MAX];
    struct  CONSOLE tcp_console[MAXCONSOLE];

    int modbus_tcplistensock;
    int modbus_tcp_port_number;
    uint32_t  modbus_float_byteorder;

    u_int     hUdpsk;
    struct sockaddr_in  tUdpAddr;
    char udpbuf[512];
    u_int     hSendUdpsk;

    Uint16 selforbroad_frame;
    Uint8 exception;
    // 应用层发送数据
    Uint8 app_data[400];
    Uint8 app_length;
    Uint8 language_type;
    Uint32 keep_alive_interval;

    u_short iYcNums;
    u_short iYxNums;
    u_short iYmNums;
    u_short iYkNums;
    u_short iYtNums;
    MU_INDEX_ELEMENT* paYcList;
    MU_INDEX_ELEMENT* paYxList;
    MU_INDEX_ELEMENT* paYmList;
    MU_INDEX_ELEMENT* paYkList;
    MU_INDEX_ELEMENT* paYtList;

    struct UART uart[MAX_RS485];
    void* modbus_rtu_readUartData_fun;

    char msg_buf[MAX_MSG_LEN];
    u_short msg_len;
} MODBUS_UP_STRUCT;
#endif