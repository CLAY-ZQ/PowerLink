
#ifndef _WIN32
#include <arpa/inet.h>
#endif
#include <ctype.h>
#include "sys_define.h"
#include "rdb_prop.h"
#include    "rdb_init.h"

#ifdef CN_LFAST_FREQ
#include "uapcslave.h"
#endif

static void 	Rdb_printf(const char* format, ...);
static int rdb_init_database(void);
static void rdb_period_task(void);
static void period_send_stat(void);
static void send_all_dev_stat(void);
static void send_all_conn_stat(void);
//static void check_dev_sta(void);
static  void  config(void);
//static  int rdb_encode_back_softbus_head(struct SOFT_BUS_HEAD *recv_data, struct SOFT_BUS_HEAD *send_data);
static  void  create_timersource(struct SYS_STRSTREAM* strp);
static  void  create_timersourceEN(struct SYS_STRSTREAM* strp);
static  struct  DEV_TAB* create_dev_tab(struct SYS_STRSTREAM* strp);
static struct  EQUIPMENT_TAB* create_bay(struct SYS_STRSTREAM* strp);
static struct  EQUIPMENT_TAB* create_bay_data(struct SYS_STRSTREAM* strp);
static int parse_prop(struct SYS_STRSTREAM* strp, struct  EQUIPMENT_DATA* equip_data_p, char* name);
static u_int search_prop_id(char* filed_name, char* prop_name);
static u_int search_filed_id(char* filed_name);
//static int search_type_by_name(char * type_name,u_char * gdd0,u_char * gdd1,u_char * gdd2);
static struct  EQUIPMENT* get_equip(struct  EQUIPMENT_TAB* equip_tab, char* name);
static struct  DATABASE* createRDB(struct SYS_STRSTREAM* strp);
static struct  DEV_DATA* createDevDB(struct SYS_STRSTREAM* strp);
static  void  rdb_entry_scanf(struct SYS_STRSTREAM* strp, struct  DEV_DATA* dev_p, struct ELEMENT* entry_p);
static struct  INDEX_LIST* create_index_list(struct SYS_STRSTREAM* strp);
static void set_group_DataValidFlag(u_short dev_addr, u_char group);
static void clear_group_DataValidFlag(u_short dev_addr, u_char group);
static  void init_dev_run_sta(void);
static  void  register_cmd_id(u_int app_id, u_int task_id, u_int cmd_id);
static  struct  CMD_ID_CHAIN* search_cmd_id(u_int cmd_id);
static int myf(char* string, u_char* buf);
static struct  LIST* rdb_proc_search_list(/*in*/u_int appid,                        /*规约的APP_ID*/
    /*in*/u_int list_no);                      /*引用表号*/

extern	void	my_printf(const char* format, ...);
extern void rdb_init_dispatch(void);
extern  void  createExpLists(struct SYS_STRSTREAM* strp);
extern  void  yx_soe(u_short dev_addr, u_char group, u_char entry, u_char state, int time);
extern  int send_msg_to_dev(u_short dev_addr, u_char* buf, u_int  length);

struct  RDB_DATABASE_STR* Rdb_database_p;

static char	group_type_decs[8][10] =
{
    "遥测",
    "遥信",
    "遥脉",
    "遥控",
    "遥调",
    "遥步",
    "遥信/遥控",
    "其他",
};


static u_char state_str[5][14] = {
  "             ",
  "UNUSED       ",
  "CONNECT      ",
  "DISCONNECT   ",
  "ERR          ",
};

extern  struct  RDB_DISPATCH_STR* Rdb_dispatch_p;

/*******************************************************************************
* Description: 去除字符串的前导和后续空格
* RETURNS:
*/
extern void sys_str_trim(char* strToTrim)
{
    int         i;
    register    char* strCursor = NULL;

    strCursor = strToTrim + strlen(strToTrim) - 1;

    while (strCursor > strToTrim)
    {
        if ((((int)(*strCursor)) == '\0') || (((int)(*strCursor)) == '\t'))
            strCursor--;
        else
            break;
    }

    if ((strCursor == strToTrim) && (isspace((int)(*strCursor))))
    {
        *strCursor = CM_EOS;
    }
    *(strCursor + 1) = CM_EOS;

    strCursor = strToTrim;

    while (strCursor <= (strToTrim + strlen(strToTrim)))
    {
        if ((((int)(*strCursor)) == ' ') || (((int)(*strCursor)) == '\t'))
            strCursor++;
        else
            break;
    }

    if (strCursor > strToTrim + strlen(strToTrim))
    {
        *strCursor = CM_EOS;
        return;
    }

    for (i = 0; i < strlen(strCursor) + 1; i++)
    {
        *(strToTrim + i) = *(strCursor + i);
    }
    return;
}

/*******************************************************************************
* Description: 字符串转浮点数
* RETURNS:
*/
static int myf(char* string, u_char* buf)
{
    float   f;

    buf[0] = 0;
    buf[1] = 0;
    buf[2] = 0;
    buf[3] = 0;

    if (strlen((char*)string) > 20)
    {
        return CM_ERROR;
    }
    if (sscanf((char*)string, "%f", &f) < 1)
    {
        return CM_ERROR;
    }

#ifdef BIG_ENDIAN
    buf[0] = *((u_char*)&f + 3);
    buf[1] = *((u_char*)&f + 2);
    buf[2] = *((u_char*)&f + 1);
    buf[3] = *((u_char*)&f + 0);
#else
    buf[0] = *((u_char*)&f + 0);
    buf[1] = *((u_char*)&f + 1);
    buf[2] = *((u_char*)&f + 2);
    buf[3] = *((u_char*)&f + 3);
#endif

    return CM_OK;
}


/*实时数据库初始化*/
extern int realDB_Init()
{

    configed = CM_NO;

    Rdb_database_p = NULL;

    rdb_init_dispatch();
    rdb_init_database();

    return (CM_OK);
}


/*******************************************************************************
* Description: 获取数据库锁
* RETURNS:
*/
extern u_char  take_database_sem(void)
{
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);

    return(0);
}
/*******************************************************************************
* Description: 释放数据库锁
* RETURNS:
*/
extern u_char  give_database_sem(void)
{
    sys_sem_give(&(Rdb_database_p->database_sem));

    return(0);
}


static int rdb_plt_init(struct RDB_DATABASE_STR* dp)
{
    return 0;
}
/*******************************************************************************
* Description: 初始化数据库(解析配置文本,创建数据库)
* RETURNS:
*/
static int rdb_init_database(void)
{
    int     i, ret;

    Rdb_database_p = (struct RDB_DATABASE_STR*)malloc(sizeof(struct RDB_DATABASE_STR));
    if (Rdb_database_p == NULL)
    {
        Init_printf("malloc Rdb_database_p failed.");
        sys_exitpro();
        return -1;
    }
    memset(Rdb_database_p, 0, sizeof(struct RDB_DATABASE_STR));

    //    ret=sys_sem_create(&(Rdb_database_p->database_sem), 0);
    ret = sys_sem_create(&(Rdb_database_p->database_sem), 1);
    if (-1 == ret)
    {
        Init_printf("Rdb_database sys_sem_create failed.");
        sys_exitpro();
        return -1;
    }
    //    ret=sys_sem_create(&(Rdb_database_p->ccu_ini_sem), 0);
    //    if (-1 == ret)
    //    {
    //        sys_exitpro();
    //    }

    configed = CM_NO;
    for (i = 0; i < SYS_DEV_NUM; i++)
    {
        Rdb_database_p->dev_sta[i] = 0x50 | DEV_STA_RUN;
        Rdb_database_p->dev_sta_b[i] = Rdb_database_p->dev_sta[i];
        Rdb_database_p->dev_count[i] = 30;
    }

    config();
    for (i = 0; i < dev_tab_ptr->dev_num; i++)
    {
        if (dev_tab_ptr->dev[i].addr >= 65530)
        {
            Rdb_database_p->dev_sta[i] = 0;
            Rdb_database_p->dev_sta[i] = 0xa0 | DEV_STA_RUN;
            Rdb_database_p->dev_sta_b[i] = Rdb_database_p->dev_sta[i];
        }
    }
    init_dev_run_sta();
    configed = CM_YES;

#ifdef CN_LFAST_FREQ
    //定义连接和装置状态
    Rdb_database_p->type_name = "PowerLink";
    Rdb_database_p->parent = 0;
    Rdb_database_p->name = "PowerLink";
    Rdb_database_p->InitComponent = rdb_plt_init;
    defineComponent((Component*)Rdb_database_p);

    char local_buf[128];
    sprintf(local_buf, "dev104_send_interval type=cu default=0 option=1");
    defineParameter((Component*)Rdb_database_p, (void*)&(Rdb_database_p->dev104_send_interval), local_buf);

    sprintf(local_buf, "modbus_tcp_yt type=f default=0.05 unit=s option=1");
    defineParameter((Component*)Rdb_database_p, (void*)&(Rdb_database_p->modbus_tcp_yt), local_buf);
#endif

    //create thread
    ret = sys_thread_creat((void*)&rdb_period_task, NULL, 30000, PTHREAD_PRIORITY);
    if (ret < 0) {
        Init_printf("Rdb_database sys_thread_creat rdb_period_task failed.");
        sys_exitpro();
        return -1;
    }

    return CM_YES;
}

static void rdb_period_task(void)
{
    int     itcount = 0;

    while (1)
    {
        sleep(1);
        itcount++;
        if ((itcount % 20) == 1)
        {
            if (configed == CM_NO) {
                continue;
            }

            //check_dev_sta();
        }


        if (configed == CM_NO) {
            continue;
        }

        period_send_stat();
    }
}

static void period_send_stat(void)
{
    send_all_dev_stat();
    send_all_conn_stat();
}

static void send_all_dev_stat(void)
{
    struct  RDB_REG_STRUCT* rhp;
    u_char  send_buf[1000];
    struct  RDB_RESP_DATA* resp_data;
    struct  SOFT_BUS_HEAD* send_data;
    u_int   app_id, task_id, return_id, num;
    int     no, i;
    u_char  state, next_flag = 1;
    int     errorno;
    u_short dev_addr;
    struct  SOURCE_ID* source_p;

    source_p = Rdb_database_p->rdb_dev_sta_source_p;
    //source_bak_p=source_p;
    while (NULL != source_p)
    {
        next_flag = 1;
        source_p->count++;
        if (source_p->count >= ((int)(source_p->period / 1000)))	/*秒*/
        {
            source_p->count = 0;

            return_id = 0;
            rhp = reg_dev_sta_head;
            while (rhp != NULL)
            {
                if ((rhp->app_id == source_p->app_id) && (rhp->task_id == source_p->task_id))
                {
                    return_id = rhp->return_id;
                    break;
                }
                rhp = rhp->next;
            }
            app_id = source_p->app_id;
            task_id = source_p->task_id;

            send_data = (struct SOFT_BUS_HEAD*)send_buf;
            send_data->first_tag = 0x68686868;
            send_data->second_tag = 0x68686868;
            send_data->service_type = 1;
            send_data->source_app_id = RDB_APP_ID;                /*源组件的ID*/
            send_data->source_task_id = 0;                        /*数据源任务ID*/
            send_data->invoke_id = 0;                             /*无效*/
            send_data->destination.app_id = app_id;
            send_data->destination_task_id = task_id;             /*目的任务ID*/
            send_data->event_id = 0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
            send_data->user_id = 0;                               /*用户自用，会在返回报文中原样返回*/
            send_data->reserval = 0;                              /*保留,将来使用*/

            resp_data = ((struct RDB_RESP_DATA*)&send_buf[SOFT_BUS_HEAD_LEN]);
            resp_data->result = HTONL(0);
            resp_data->interface_id = HTONL(RDB_PROC_DEV_STA_MSG);
            resp_data->resp.dev_sta_msg.return_id = HTONL(return_id);

            num = 0;
            for (i = 0; i < dev_tab_ptr->dev_num; i++)
            {
                dev_addr = dev_tab_ptr->dev[i].addr;
                resp_data->resp.dev_sta_msg.devs_sta.dev_sta[num].dev_addr = HTONS(dev_addr);

                no = i;
                resp_data->resp.dev_sta_msg.devs_sta.dev_sta[num].dev_no = HTONS(no);

                state = 0;
                if (no < SYS_DEV_NUM)
                {
                    if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
                    {
                        state = Rdb_database_p->dev_sta_b[no];
                    }
                    else
                    {
                        state = Rdb_database_p->dev_sta[no];
                    }
                }
                resp_data->resp.dev_sta_msg.devs_sta.dev_sta[num].state = state;
                num++;
                if (num > 50)
                {
                    resp_data->resp.dev_sta_msg.devs_sta.num = HTONL(num);
                    send_data->length = SOFT_BUS_HEAD_LEN - SOFT_BUS_TAG_LEN + sizeof(struct DEV_STA_MSG_RESP) + (num - 1) * sizeof(struct DEV_STA_ENTRY) + RESP_HEAD_LEN;
                    if (SBA_send((struct  SOFT_BUS_HEAD*)send_buf, &errorno) < 0)
                    {
                        Rdb_printf("send_all_dev_stat, sdb send err.");
                    }
                    sleep(1);
                    num = 0;
                }
            }
            if (num > 0)
            {
                resp_data->resp.dev_sta_msg.devs_sta.num = HTONL(num);
                send_data->length = SOFT_BUS_HEAD_LEN - SOFT_BUS_TAG_LEN + sizeof(struct DEV_STA_MSG_RESP) + (num - 1) * sizeof(struct DEV_STA_ENTRY) + RESP_HEAD_LEN;
                if (SBA_send((struct  SOFT_BUS_HEAD*)send_buf, &errorno) < 0)
                {
                    Rdb_printf("send_all_dev_stat, sdb send err1.");
                }
            }
        }

        if (0 == source_p->period)/*只送一次*/
        {
            source_p->count = -10;
        }

        if (next_flag)
        {
            //source_bak_p=source_p;
            source_p = source_p->next;
        }
        else
        {
            Rdb_printf("send_all_dev_stat, 本次source_p指针不变.");
        }
    }
}

static void send_all_conn_stat(void)
{
    u_char  send_buf[1000];
    struct  RDB_RESP_DATA* resp_data;
    struct  SOFT_BUS_HEAD* send_data;
    u_int   app_id, task_id, return_id, num;
    int     i, j;
    u_char  board_no, con_no, type;
    u_char  state, next_flag = 1;
    int     errorno;
    struct  SOURCE_ID* source_p;

    source_p = Rdb_database_p->rdb_conn_sta_source_p;
    //source_bak_p=source_p;
    while (NULL != source_p)
    {
        next_flag = 1;
        source_p->count++;
        if (source_p->count >= ((int)(source_p->period / 1000)))	/*秒*/
        {
            source_p->count = 0;
            resp_data = ((struct RDB_RESP_DATA*)&send_buf[SOFT_BUS_HEAD_LEN]);
            return_id = 0;
            app_id = source_p->app_id;
            task_id = source_p->task_id;

            resp_data->result = HTONL(0);
            resp_data->interface_id = HTONL(RDB_PROC_CONN_STA_MSG);
            resp_data->resp.conn_sta_msg.return_id = HTONL(return_id);

            num = 0;
            for (i = 0; i < rdb_config_data.board_num; i++)
            {
                board_no = i;
                for (j = 0; j < rdb_config_data.board_data[i].com_num; j++)
                {
                    type = 0;
                    con_no = j;

                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].board_no = board_no;
                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].con_no = con_no;
                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].type = type;

                    if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
                    {
                        state = rdb_config_data.board_data[i].com_sta_b[j];
                    }
                    else
                    {
                        state = rdb_config_data.board_data[i].com_sta[j];
                    }

                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].state = state;

                    num++;
                    if (num > 200)
                    {
                        break;
                    }
                }

                for (j = 0; j < rdb_config_data.board_data[i].con_num; j++)
                {
                    type = 1;
                    con_no = j;

                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].board_no = board_no;
                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].con_no = con_no;
                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].type = type;

                    if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
                    {
                        state = rdb_config_data.board_data[i].con_sta_b[j];
                    }
                    else
                    {
                        state = rdb_config_data.board_data[i].con_sta[j];
                    }

                    resp_data->resp.conn_sta_msg.conn_sta.conn_sta[num].state = state;

                    num++;
                    if (num > 200)
                    {
                        break;
                    }
                }
            }

            resp_data->resp.conn_sta_msg.conn_sta.num = HTONL(num);
            send_data = (struct SOFT_BUS_HEAD*)send_buf;
            send_data->first_tag = 0x68686868;
            send_data->length = SOFT_BUS_HEAD_LEN - SOFT_BUS_TAG_LEN + sizeof(struct CONN_STA_MSG_RESP) + (num - 1) * sizeof(struct CONN_STA_ENTRY) + RESP_HEAD_LEN;                            /*数据长度，下面数据的长度*/
            send_data->second_tag = 0x68686868;
            send_data->service_type = 1;

            send_data->source_app_id = RDB_APP_ID;                /*源组件的ID*/
            send_data->source_task_id = 0;                        /*数据源任务ID*/
            send_data->invoke_id = 0;                             /*无效*/
            send_data->destination.app_id = app_id;
            send_data->destination_task_id = task_id;             /*目的任务ID*/
            send_data->event_id = 0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
            send_data->user_id = 0;                               /*用户自用，会在返回报文中原样返回*/
            send_data->reserval = 0;                              /*保留,将来使用*/

            if (SBA_send((struct  SOFT_BUS_HEAD*)send_buf, &errorno) < 0)
            {
                Rdb_printf("send_all_conn_stat, sdb send err.");
            }
        }

        if (0 == source_p->period)/*只送一次*/
        {
            source_p->count = -10;
        }

        if (next_flag)
        {
            //source_bak_p=source_p;
            source_p = source_p->next;
        }
        else
        {
            Rdb_printf("send_all_conn_stat, 本次source_p指针不变.");
        }
    }
}

/*******************************************************************************
* Description: 检查装置通讯状态
* RETURNS:
*/
//static void check_dev_sta(void)
//{
//    int     i,j;
//    //u_char  str[100];
//    
//    if(sys_ccu_running==SYS_INACTIVE)
//    {
//        return;
//    }
//    
//    for(i=0;i<rdb_config_data.board_num;i++)
//    {
//        for(j=0;j<rdb_config_data.board_data[i].com_num;j++) 
//        {
//            if(rdb_config_data.board_data[i].com_use_flag[j]>0)
//            {
//                rdb_config_data.board_data[i].com_count[j]+=CHECK_DEV_STA_PERIOD;
//                if(rdb_config_data.board_data[i].com_count[j]>180)
//                {
//                    rdb_proc_set_com_sta2(i+1,j,RDB_RET_DISCONN);  
//                }
//            }
//        }
//        
//        for(j=0;j<rdb_config_data.board_data[i].con_num;j++) 
//        {
//            if(rdb_config_data.board_data[i].con_use_flag[j]>0)
//            {
//                rdb_config_data.board_data[i].con_count[j]+=CHECK_DEV_STA_PERIOD;
//                if(rdb_config_data.board_data[i].con_count[j]>180)
//                {
//                    rdb_proc_set_con_sta2(i+1,j,RDB_RET_DISCONN);  
//                }
//            }
//        }
//    }
//    
//    for(i=0;i<dev_tab_ptr->dev_num;i++) 
//    {
//        if(dev_tab_ptr->dev[i].addr<65530) 
//        {
//            if(Rdb_database_p->dev_count[dev_tab_ptr->dev[i].dev_no]<CHECK_DEV_STA_TIMEOUT)  
//            {
//                Rdb_database_p->dev_count[dev_tab_ptr->dev[i].dev_no]=Rdb_database_p->dev_count[dev_tab_ptr->dev[i].dev_no]+CHECK_DEV_STA_PERIOD;
//            }
//            if(Rdb_database_p->dev_count[dev_tab_ptr->dev[i].dev_no]>=CHECK_DEV_STA_TIMEOUT)
//            {
//                if(0xa0&Rdb_database_p->dev_sta[dev_tab_ptr->dev[i].dev_no])
//                {
//                    Rdb_printf("装置%d设置通讯状态超时-通讯中断", dev_tab_ptr->dev[i].addr) ;
//                }
//                
//                rdb_proc_set_dev_net_sta2(dev_tab_ptr->dev[i].addr,3,RDB_RET_DISCONN);
//            }
//        }
//    }
//} 

/*******************************************************************************
* Description: 读配置文本,创建数据库
* RETURNS:
*/
static  void  config(void)
{
    char    proj_name[80];
    int     i, j;
    int     temp[10];
    struct  SYS_STRSTREAM* strp;

    if (1)
    {
        strp = sys_openstream(sys_ccu_ini_path, "r+");
        if (strp == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("can't open %s", sys_ccu_ini_path);
#endif

            sys_exitpro();
        }

        if (sys_language_flag == 1) {
            sys_strseeknext(strp);
            sys_strfind(strp, &(strp->buf[strp->pos]), "[BOF]");
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "Format=%d", &temp[0]);
            sys_strseeknext(strp);
            sys_strfind(strp, &(strp->buf[strp->pos]), "[Project ID]");
            sys_checkLBrkt(strp);
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "Project Name=%s", &proj_name[0]);
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "Host Addr=%d", &temp[0]);
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "Updated at=%d-%d-%d %d:%d:%d", &temp[0], &temp[1], &temp[2], &temp[3], &temp[4], &temp[5]);
            sys_checkRBrkt(strp);
        }
        else
        {
            sys_strseeknext(strp);
            sys_strfind(strp, &(strp->buf[strp->pos]), "[组态文件开始]");
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "格式=%d", &temp[0]);
            sys_strseeknext(strp);
            sys_strfind(strp, &(strp->buf[strp->pos]), "[工程标识]");
            sys_checkLBrkt(strp);
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "工程名称=%s", &proj_name[0]);
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "管理机地址=%d", &temp[0]);
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "工程时间=%d-%d-%d %d:%d:%d", &temp[0], &temp[1], &temp[2], &temp[3], &temp[4], &temp[5]);
            sys_checkRBrkt(strp);
        }
        if (sys_language_flag == 1)
            create_timersourceEN(strp);                   /*创建对时源配置*/
        else
            create_timersource(strp);

        dev_tab_ptr = create_dev_tab(strp);           /*创建装置总表*/

        rdb_equip_ptr = create_bay(strp);             /*创建间隔配置*/

        rdbPtr = createRDB(strp);                     /*创建数据库*/

        index_head = create_index_list(strp);         /*创建引用表*/

        createExpLists(strp);                       /*创建复合信号*/

        sys_strclose(strp);
        for (i = 0; i < rdb_config_data.board_num; i++)
        {
            for (j = 0; j < rdb_config_data.board_data[i].com_num; j++)
            {
                rdb_config_data.board_data[i].com_count[j] = 0;
                if (rdb_config_data.board_data[i].com_use_flag[j] == 0)
                {
                    rdb_config_data.board_data[i].com_sta[j] = RDB_RET_NOTCARE;
                    rdb_config_data.board_data[i].com_sta_b[j] = RDB_RET_NOTCARE;
                }
                else
                {
                    rdb_config_data.board_data[i].com_sta[j] = RDB_RET_DISCONN;
                    rdb_config_data.board_data[i].com_sta_b[j] = RDB_RET_DISCONN;
                }
            }
        }

        for (i = 0; i < rdb_config_data.board_num; i++)
        {
            for (j = 0; j < rdb_config_data.board_data[i].con_num; j++)
            {
                rdb_config_data.board_data[i].con_count[j] = 0;
                if (rdb_config_data.board_data[i].con_use_flag[j] == 0)
                {
                    rdb_config_data.board_data[i].con_sta[j] = RDB_RET_NOTCARE;
                    rdb_config_data.board_data[i].con_sta_b[j] = RDB_RET_NOTCARE;
                }
                else
                {
                    rdb_config_data.board_data[i].con_sta[j] = RDB_RET_DISCONN;
                    rdb_config_data.board_data[i].con_sta_b[j] = RDB_RET_DISCONN;
                }
            }
        }
    }
}


/*******************************************************************************
* Description: 返回数据软总线编码
* RETURNS:
*/
//static  int rdb_encode_back_softbus_head(struct SOFT_BUS_HEAD *recv_data, struct SOFT_BUS_HEAD *send_data)       
//{       
//    memcpy((u_char *)send_data,(u_char *)recv_data,SOFT_BUS_HEAD_LEN);  
//    send_data->source_app_id=recv_data->destination.app_id;
//    send_data->source_task_id=recv_data->destination_task_id;
//    send_data->destination_task_id=recv_data->source_task_id;
//    send_data->destination.app_id=recv_data->source_app_id;
//    if(recv_data->service_type==4)
//    {
//        send_data->service_type=5;
//    }
//    return 0;
//}

/*----------------------------解析组态文本------------------------------*/

/*******************************************************************************
* Description: 对时源配置
* RETURNS:
*/
static  void  create_timersource(struct SYS_STRSTREAM* strp)
{
    u_int   tmp[10];
    int     num;
    int     i;

    Init_printf("搜索 [对时配置]  line=%d", strp->line);
    do
    {
        sys_strseeknext(strp);
    } while ((sys_strfind(strp, &(strp->buf[strp->pos]), "[对时配置]")) == CM_ERROR);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "数目=%d", &num);
    if (num <= 0) {
        sys_checkRBrkt(strp);
        return;
    }
    time_ptr = (struct TIME_SOURCES*)malloc(sizeof(struct TIME_SOURCES) + sizeof(struct TIME_SOURCE) * (num - 1));
    if (time_ptr == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[create_timersource]: 内存分配出错!");
#endif
        sys_exitpro();
    }

    time_ptr->num = num;
    for (i = 0; i < num; i++)
    {
        sys_strseeknext(strp);
        /*序号，板卡地址，串口（或网络标识，串口=1，网络=2），串口号（或连接号），对时优选级*/
        sscanf(&(strp->buf[strp->pos]), "对时源=%d,%d,%d,%d,%d", &tmp[4], &tmp[3], &tmp[2], &tmp[1], &tmp[0]);
        time_ptr->sources[i].app_id = tmp[3] * 1024 + (tmp[2] - 1) * 256 + tmp[1] + 1;
        time_ptr->sources[i].time_out = 600;                       /*超时时间*/
        time_ptr->sources[i].time_remain = 600;                    /*剩余时间*/
        time_ptr->sources[i].priority = tmp[0];                    /*对时源的优先级*//* 0-255  0优先级最高*/
        time_ptr->sources[i].flag = CM_YES;                           /*有效标志*/
        time_ptr->sources[i].active = CM_NO;                          /*活动标志*/
    }
    sys_checkRBrkt(strp);
}

static  void  create_timersourceEN(struct SYS_STRSTREAM* strp)
{
    u_int   tmp[10];
    int     num;
    int     i;

    do
    {
        sys_strseeknext(strp);
    } while ((sys_strfind(strp, &(strp->buf[strp->pos]), "[Clock Source]")) == CM_ERROR);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    sscanf(&(strp->buf[strp->pos]), "Number=%d", &num);
    time_ptr = (struct TIME_SOURCES*)malloc(sizeof(struct TIME_SOURCES) + sizeof(struct TIME_SOURCE) * (num - 1));
    if (time_ptr == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[create_timersource]: malloc fail !");
#endif
        sys_exitpro();
    }

    time_ptr->num = num;
    for (i = 0; i < num; i++)
    {
        sys_strseeknext(strp);
        /*序号，板卡地址，串口（或网络标识，串口=1，网络=2），串口号（或连接号），对时优选级*/
        sscanf(&(strp->buf[strp->pos]), "Source=%d,%d,%d,%d,%d", &tmp[4], &tmp[3], &tmp[2], &tmp[1], &tmp[0]);
        time_ptr->sources[i].app_id = tmp[3] * 1024 + (tmp[2] - 1) * 256 + tmp[1] + 1;
        time_ptr->sources[i].time_out = 600;                       /*超时时间*/
        time_ptr->sources[i].time_remain = 600;                    /*剩余时间*/
        time_ptr->sources[i].priority = tmp[0];                    /*对时源的优先级*//* 0-255  0优先级最高*/
        time_ptr->sources[i].flag = CM_YES;                           /*有效标志*/
        time_ptr->sources[i].active = CM_NO;                          /*活动标志*/
    }
    sys_checkRBrkt(strp);
}


/*******************************************************************************
* Description: 创建装置总表
* RETURNS:
*/
static  struct  DEV_TAB* create_dev_tab(struct SYS_STRSTREAM* strp)
{
    int     i, k, dev_num, board_addr, addr, dummy_addr;
    char    type[SYS_MAX_PER_LIN], des_tmp[64];
    struct  DEV_TAB* dp;
    u_char  temp;
    int     com_type;
    int     com_no;

    //taskLock();
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[IED List]");
    else strcpy(des_tmp, "[装置信息表]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &dev_num);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &dev_num);
    if (dev_num > 0)
    {
        //dp=(struct DEV_TAB *)malloc(sizeof(struct DEV_TAB)*dev_num);
        dp = (struct DEV_TAB*)malloc(sizeof(struct DEV_TAB) + sizeof(struct  DEV_TAB_DATA) * dev_num);
        if (dp == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_dev_tab]: malloc fail !");
#endif
            sys_exitpro();
        }
        dp->dev_num = dev_num;

        for (i = 0; i < dev_num; i++)
        {
            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "IED=%d,%d,%d,%d,%d", &board_addr, &com_type, &com_no, &addr, &dummy_addr);
            else sscanf(&(strp->buf[strp->pos]), "描述=%d,%d,%d,%d,%d", &board_addr, &com_type, &com_no, &addr, &dummy_addr);
            board_addr++;
            dp->dev[i].addr = addr;
            dp->dev[i].dummy_addr = dummy_addr;
            dp->dev[i].board_addr = board_addr;
            dp->dev[i].com_type = com_type;
            dp->dev[i].com_no = com_no;
            dp->dev[i].dev_no = i;

            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                if (strp->buf[strp->pos++] == ',')
                    break;
            }
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                if (strp->buf[strp->pos++] == ',')
                    break;
            }
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                if (strp->buf[strp->pos++] == ',')
                    break;
            }
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                if (strp->buf[strp->pos++] == ',')
                    break;
            }
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                if (strp->buf[strp->pos++] == ',')
                    break;
            }
            type[0] = '\0';                                     /*装置类型*/
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                temp = strp->buf[strp->pos++];
                type[k] = temp;
                if (temp == ',' || k >= (SYS_MAX_CHAR_LENGTH - 1))
                {
                    type[k] = '\0';
                    break;
                }
            }
            sys_str_trim(type);

            if ((strcmp(type, "Virtual Device") == 0) || (strcmp(type, "虚拟装置") == 0))
            {
                dp->dev[i].dev_type = DEV_DUMMY;
            }
            else if ((strcmp(type, "Protective Relay") == 0) || (strcmp(type, "保护装置") == 0))
            {
                dp->dev[i].dev_type = DEV_BH;
            }
            else if ((strcmp(type, "Bay Control Unit") == 0) || (strcmp(type, "测控装置") == 0))
            {
                dp->dev[i].dev_type = DEV_CK;
            }
            else if ((strcmp(type, "Management Relay") == 0) || (strcmp(type, "保护测控") == 0))
            {
                dp->dev[i].dev_type = DEV_BH_CK;
            }
            else if ((strcmp(type, "Disturbance Recorder") == 0) || (strcmp(type, "故障录波装置") == 0))
            {
                dp->dev[i].dev_type = DEV_LUBO;
            }
            else if ((strcmp(type, "Meter") == 0) || (strcmp(type, "计量装置") == 0))
            {
                dp->dev[i].dev_type = DEV_JILIANG;
            }
            else if ((strcmp(type, "Interlocking Device") == 0) || (strcmp(type, "防误校验装置") == 0))
            {
                dp->dev[i].dev_type = DEV_FW;
            }
            else if ((strcmp(type, "Other") == 0) || (strcmp(type, "其他") == 0))
            {
                dp->dev[i].dev_type = DEV_OTHER;
            }
            else
            {
                dp->dev[i].dev_type = DEV_OTHER;
            }

            type[0] = '\0';                                   /*版本号*/
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                temp = strp->buf[strp->pos++];
                type[k] = temp;
                if (temp == ',' || k >= (SYS_MAX_CHAR_LENGTH - 1))
                {
                    type[k] = '\0';
                    break;
                }
            }
            sys_str_trim(type);
            strcpy(dp->dev[i].version, type);

            type[0] = '\0';                                   /*装置型号*/
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                temp = strp->buf[strp->pos++];
                type[k] = temp;
                if (temp == ',' || k >= (SYS_MAX_CHAR_LENGTH - 1))
                {
                    type[k] = '\0';
                    break;
                }
            }
            sys_str_trim(type);
            strcpy(dp->dev[i].type_name, type);

            type[0] = '\0';                                   /*装置描述*/
            for (k = 0; k < SYS_MAX_PER_LIN; k++)
            {
                temp = strp->buf[strp->pos++];
                type[k] = temp;
                if (temp == ',' || temp == 0x0a || temp == 0x0d || k >= (SYS_MAX_CHAR_LENGTH - 1))
                {
                    type[k] = '\0';
                    break;
                }
            }
            sys_str_trim(type);
            strcpy(dp->dev[i].description, type);
        }
    }
    else {
        dp = (struct DEV_TAB*)malloc(sizeof(struct DEV_TAB));
        if (dp == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_dev_tab]: malloc fail 0 dev !");
#endif
            sys_exitpro();
        }
        dp->dev_num = 0;
    }

    sys_checkRBrkt(strp);
    //taskUnlock();
    return  dp;
}

/*******************************************************************************
* Description: 创建间隔配置
* RETURNS:
*/
static struct  EQUIPMENT_TAB* create_bay(struct SYS_STRSTREAM* strp)
{
    char    decs[100], path[100], des_tmp[64];
    struct  SYS_STRSTREAM* strp_bay;
    struct  EQUIPMENT_TAB* equip_tab;

    equip_tab = NULL;
    //taskLock();
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)
        strcpy(des_tmp, "[Bay Configuration File]");
    else
        strcpy(des_tmp, "[间隔配置]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);
    sys_checkLBrkt(strp);

    sys_strseeknext(strp);
    memset(decs, 0, 100);
    if (sys_language_flag == 1)
        sscanf(&(strp->buf[strp->pos]), "File=%s", decs);
    else
        sscanf(&(strp->buf[strp->pos]), "描述=%s", decs);
    strp_bay = NULL;
    if (strlen(decs) > 0)
    {
        sprintf(path, "%s/", SYS_CCU_PATH);
        strcat(path, decs);
        strp_bay = sys_openstream(path, "r+");
        if (strp_bay == NULL)
        {
            Init_printf("can't open file [%s]!", path);
            sys_exitpro();
        }
    }
    sys_checkRBrkt(strp);

    equip_tab = create_bay_data(strp_bay);

    //taskUnlock();
    return equip_tab;
}

/*******************************************************************************
* Description:解析间隔配置
* RETURNS:
*/
static struct  EQUIPMENT_TAB* create_bay_data(struct SYS_STRSTREAM* strp)
{
    int     i, j, k, m, n, xx, temp[10];
    int     ret, vol_num, dev_num, bay_num, board_addr, addr, dummy_addr;
    int     bay_id, dev_id;
    char    vol_level_name[40], bay_name[40], type[40], dev_name[40], dev_type_name[40], des_tmp[64];
    struct  EQUIPMENT_TAB* equip_tab;
    int     com_type, com_no;
    struct  EQUIPMENT* equip_p;
    struct  EQUIPMENT_DATA* equip_data_p;
    struct  PROPERTY* prop_p;
    u_char  dev_type;
    u_int   vol_id, filed_id;

    equip_tab = (struct  EQUIPMENT_TAB*)malloc(sizeof(struct  EQUIPMENT_TAB) + sizeof(struct  EQUIPMENT*) * (rdb_prop_table.num - 1));
    if (equip_tab == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[create_bay_data]: malloc fail !");
#endif
        return NULL;
    }
    equip_tab->num = 0;
    for (i = 0; i < rdb_prop_table.num; i++)
    {
        equip_tab->equip[i] = NULL;
    }
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[IED List]");
    else strcpy(des_tmp, "[装置信息表]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &dev_num);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &dev_num);
    if (dev_num == 0)
    {
        dev_num = 1;
    }
    equip_p = (struct EQUIPMENT*)malloc(sizeof(struct EQUIPMENT) + sizeof(struct  EQUIPMENT_DATA*) * (dev_num - 1));
    if (equip_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[create_bay_data]: malloc fail !");
#endif
        sys_exitpro();
    }
    equip_p->num = 0;
    equip_p->id = 0x5500;
    strcpy(equip_p->type_name, "装置配置");
    equip_tab->equip[equip_tab->num++] = equip_p;
    for (i = 0; i < dev_num; i++)
    {
        equip_data_p = (struct  EQUIPMENT_DATA*)malloc(sizeof(struct  EQUIPMENT_DATA));
        if (equip_data_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        filed_id = search_filed_id("装置配置");
        equip_data_p->id = filed_id;                  /*设备类型id*/
        equip_data_p->num = 0;                      /* 属性数目*/
        equip_p->equip_data[equip_p->num] = equip_data_p;
        equip_p->num++;

        sys_strseeknext(strp);
        if (sys_language_flag == 1) sscanf(&(strp->buf[strp->pos]), "IED=%d,%d,%d,%d,%d", &board_addr, &com_type, &com_no, &addr, &dummy_addr);
        else sscanf(&(strp->buf[strp->pos]), "描述=%d,%d,%d,%d,%d", &board_addr, &com_type, &com_no, &addr, &dummy_addr);
        board_addr++;

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 01;                        /*板卡地址*/
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 2;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = LSB(addr);
        prop_p->gid[1] = MSB(addr);
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 02;                        /*通讯口类型*/
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 1;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = com_type;
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data] malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 03;                        /*通讯口号*/
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 1;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = com_no;
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 04;                        /*实际地址*/
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 2;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = LSB(addr);
        prop_p->gid[1] = MSB(addr);
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 05;                        /*映射地址*/
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 2;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = LSB(dummy_addr);
        prop_p->gid[1] = MSB(dummy_addr);
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            if (strp->buf[strp->pos++] == ',')
                break;
        }
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            if (strp->buf[strp->pos++] == ',')
                break;
        }
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            if (strp->buf[strp->pos++] == ',')
                break;
        }
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            if (strp->buf[strp->pos++] == ',')
                break;
        }
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            if (strp->buf[strp->pos++] == ',')
                break;
        }
        type[0] = '\0';                                     /*装置类型*/
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            temp[0] = strp->buf[strp->pos++];
            type[k] = temp[0];
            if (temp[0] == ',' || k >= (SYS_MAX_CHAR_LENGTH - 1))
            {
                type[k] = '\0';
                break;
            }
        }
        sys_str_trim(type);

        if ((strcmp(type, "Virtual Device") == 0) || (strcmp(type, "虚拟装置") == 0))
        {
            dev_type = DEV_DUMMY;
        }
        else if ((strcmp(type, "Protective Relay") == 0) || (strcmp(type, "保护装置") == 0))
        {
            dev_type = DEV_BH;
        }
        else if ((strcmp(type, "Bay Control Unit") == 0) || (strcmp(type, "测控装置") == 0))
        {
            dev_type = DEV_CK;
        }
        else if ((strcmp(type, "Management Relay") == 0) || (strcmp(type, "保护测控") == 0))
        {
            dev_type = DEV_BH_CK;
        }
        else if ((strcmp(type, "Disturbance Recorder") == 0) || (strcmp(type, "故障录波装置") == 0))
        {
            dev_type = DEV_LUBO;
        }
        else if ((strcmp(type, "Meter") == 0) || (strcmp(type, "计量装置") == 0))
        {
            dev_type = DEV_JILIANG;
        }
        else if ((strcmp(type, "Interlocking Device") == 0) || (strcmp(type, "防误校验装置") == 0))
        {
            dev_type = DEV_FW;
        }
        else if ((strcmp(type, "Other") == 0) || (strcmp(type, "其他") == 0))
        {
            dev_type = DEV_OTHER;
        }
        else
        {
            dev_type = DEV_OTHER;
        }

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 0x06;                        /*类型编号*/
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 1;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = dev_type;
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        type[0] = '\0';                                   /*版本号*/
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            temp[0] = strp->buf[strp->pos++];
            type[k] = temp[0];
            if (temp[0] == ',' || k >= (SYS_MAX_CHAR_LENGTH - 1))
            {
                type[k] = '\0';
                break;
            }
        }
        sys_str_trim(type);
        type[39] = '\0';
        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data] malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 07;                                  /*版本号*/
        prop_p->gdd[0] = 1;
        prop_p->gdd[1] = strlen(type);
        prop_p->gdd[2] = 1;
        memcpy(&(prop_p->gid[0]), type, strlen(type));
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        type[0] = '\0';                                   /*装置型号*/
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            temp[0] = strp->buf[strp->pos++];
            type[k] = temp[0];
            if (temp[0] == ',' || k >= (SYS_MAX_CHAR_LENGTH - 1))
            {
                type[k] = '\0';
                break;
            }
        }
        sys_str_trim(type);

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data] malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 8;                                 /*装置型号*/
        prop_p->gdd[0] = 1;
        prop_p->gdd[1] = strlen(type);
        prop_p->gdd[2] = 1;
        memcpy(&(prop_p->gid[0]), type, strlen(type));
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        type[0] = '\0';                                   /*装置描述*/
        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            temp[0] = strp->buf[strp->pos++];
            type[k] = temp[0];
            if (temp[0] == ',' || temp[0] == 0x0a || temp[0] == 0x0d || k >= (SYS_MAX_CHAR_LENGTH - 1))
            {
                type[k] = '\0';
                strp->pos--;
                break;
            }
        }
        sys_str_trim(type);

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 0x5503;                                  /*装置描述*/
        prop_p->gdd[0] = 1;
        prop_p->gdd[1] = strlen(type);
        prop_p->gdd[2] = 1;
        memcpy(&(prop_p->gid[0]), type, strlen(type));
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num++] = prop_p;

        for (k = 0; k < SYS_MAX_PER_LIN; k++)
        {
            if ((strp->buf[strp->pos] == 0x0a) || (strp->buf[strp->pos] == 0x0d))
            {
                break;
            }
            if ((strp->buf[strp->pos] == ','))
            {
                parse_prop(strp, equip_p->equip_data[i], "装置配置");
            }
            else
            {
                strp->pos++;
            }
        }
    }

    sys_checkRBrkt(strp);
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[Bay Configuration]");
    else strcpy(des_tmp, "[间隔配置]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);
    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
    vol_num = temp[0];
    if (vol_num == 0)
    {
        equip_p = (struct EQUIPMENT*)malloc(sizeof(struct EQUIPMENT));
        if (equip_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
    }
    else
    {
        equip_p = (struct EQUIPMENT*)malloc(sizeof(struct EQUIPMENT) + sizeof(struct  EQUIPMENT_DATA*) * (vol_num - 1));
        if (equip_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
    }
    equip_p->num = 0;
    equip_p->id = 0x0001;
    strcpy(equip_p->type_name, "电压等级");

    equip_tab->equip[equip_tab->num++] = equip_p;

    equip_p = (struct EQUIPMENT*)malloc(sizeof(struct EQUIPMENT) + sizeof(struct  EQUIPMENT_DATA*) * 999);
    if (equip_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[create_bay_data]: malloc fail !");
#endif
        sys_exitpro();
    }
    equip_p->num = 0;
    equip_p->id = 0x0002;
    strcpy(equip_p->type_name, "间隔");

    equip_tab->equip[equip_tab->num] = equip_p;
    equip_tab->num++;

    vol_id = 0;
    for (i = 0; i < vol_num; i++)              /*电压等级*/
    {
        equip_p = get_equip(equip_tab, "电压等级");
        if (equip_p == NULL)
        {
            sys_exitpro();
        }
        equip_data_p = (struct  EQUIPMENT_DATA*)malloc(sizeof(struct  EQUIPMENT_DATA));
        if (equip_data_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        equip_data_p->id = 0x0001;                  /*设备类型id*/
        equip_data_p->num = 0;                      /* 属性数目*/
        equip_p->equip_data[equip_p->num] = equip_data_p;
        equip_p->num++;
        sys_strseeknext(strp);
        if (sys_strcpy(strp, &strp->buf[strp->pos], vol_level_name) == CM_ERROR)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay]: config file err: !line=%d", strp->line);
#endif
            sys_exitpro();
        }

        if (strcmp(vol_level_name, "6kv") == 0)
        {
            vol_id = 0;
        }
        else if (strcmp(vol_level_name, "10kv") == 0)
        {
            vol_id = 1;
        }
        else if (strcmp(vol_level_name, "35kv") == 0)
        {
            vol_id = 2;
        }
        else if (strcmp(vol_level_name, "66kv") == 0)
        {
            vol_id = 3;
        }
        else if (strcmp(vol_level_name, "110kv") == 0)
        {
            vol_id = 4;
        }
        else if (strcmp(vol_level_name, "220kv") == 0)
        {
            vol_id = 5;
        }
        else if (strcmp(vol_level_name, "330kv") == 0)
        {
            vol_id = 6;
        }
        else if (strcmp(vol_level_name, "500kv") == 0)
        {
            vol_id = 7;
        }

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }
        prop_p->id = 01;
        prop_p->gdd[0] = 3;
        prop_p->gdd[1] = 2;
        prop_p->gdd[2] = 1;
        prop_p->gid[0] = LSB(vol_id);
        prop_p->gid[1] = MSB(vol_id);
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num] = prop_p;
        equip_p->equip_data[i]->num++;

        prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
        if (prop_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[create_bay_data]: malloc fail !");
#endif
            sys_exitpro();
        }

        vol_level_name[39] = '\0';
        prop_p->id = 02;
        prop_p->gdd[0] = 1;
        prop_p->gdd[1] = strlen(vol_level_name);
        prop_p->gdd[2] = 1;
        memcpy(&(prop_p->gid[0]), vol_level_name, strlen(vol_level_name));
        equip_p->equip_data[i]->prop[equip_p->equip_data[i]->num] = prop_p;
        equip_p->equip_data[i]->num++;

        sys_checkLBrkt(strp);
        sys_strseeknext(strp);
        memset(des_tmp, 0, 64);
        if (sys_language_flag == 1)strcpy(des_tmp, "[Configurable Info]");
        else strcpy(des_tmp, "[可变信息]");
        if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
        {
            sys_checkLBrkt(strp);                   /*[可变信息]*/
            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
            else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
            for (j = 0; j < temp[0]; j++)
            {
                sys_strseeknext(strp);
                if (sys_language_flag == 1)ret = sys_strfind(strp, &strp->buf[strp->pos], "[Configurable Info");
                else ret = sys_strfind(strp, &strp->buf[strp->pos], "[可变信息");
                if (ret != 0)
                {
                    sys_strclose(strp);
                    sys_exitpro();
                }
                sys_checkLBrkt(strp);
                sys_strseeknext(strp);
                if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[1]);
                else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[1]);
                for (k = 0; k < temp[1]; k++)
                {
                    sys_strseeknext(strp);
                    parse_prop(strp, equip_p->equip_data[i], "电压等级");
                }
                sys_checkRBrkt(strp);
            }
            sys_checkRBrkt(strp);                   /*end of [可变信息]*/
        }

        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
        bay_num = temp[0];
        for (j = 0; j < bay_num; j++)            /*间隔*/
        {
            sys_strseeknext(strp);
            if (sys_language_flag == 1) ret = sys_strfind(strp, &strp->buf[strp->pos], "[Bay");
            else ret = sys_strfind(strp, &strp->buf[strp->pos], "[间隔");
            if (ret == CM_ERROR)
            {
                sys_strclose(strp);
                sys_exitpro();
            }

            equip_p = get_equip(equip_tab, "间隔");
            if (equip_p == NULL)
            {
                sys_exitpro();
            }

            equip_data_p = (struct  EQUIPMENT_DATA*)malloc(sizeof(struct  EQUIPMENT_DATA));
            if (equip_data_p == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[create_bay_data]: malloc fail !");
#endif
                sys_exitpro();
            }
            equip_data_p->id = 0x0002;                  /*设备类型id*/
            equip_data_p->num = 0;                      /* 属性数目*/
            equip_p->equip_data[equip_p->num] = equip_data_p;
            bay_id = equip_p->num;
            equip_p->num++;
            sys_checkLBrkt(strp);
            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Description=%d,%s", &temp[0], bay_name);
            else sscanf(&(strp->buf[strp->pos]), "描述=%d,%s", &temp[0], bay_name);

            prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
            if (prop_p == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[create_bay_data]: malloc fail !");
#endif
                sys_exitpro();
            }
            prop_p->id = 01;
            prop_p->gdd[0] = 3;
            prop_p->gdd[1] = 2;
            prop_p->gdd[2] = 1;
            prop_p->gid[0] = LSB(bay_id);
            prop_p->gid[1] = MSB(bay_id);
            equip_p->equip_data[bay_id]->prop[equip_p->equip_data[bay_id]->num] = prop_p;
            equip_p->equip_data[bay_id]->num++;

            prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
            if (prop_p == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[create_bay_data]: malloc fail !");
#endif
                sys_exitpro();
            }

            vol_level_name[39] = '\0';
            prop_p->id = 02;
            prop_p->gdd[0] = 1;
            prop_p->gdd[1] = strlen(bay_name);
            prop_p->gdd[2] = 1;
            memcpy(&(prop_p->gid[0]), bay_name, strlen(bay_name));
            equip_p->equip_data[bay_id]->prop[equip_p->equip_data[bay_id]->num] = prop_p;
            equip_p->equip_data[bay_id]->num++;

            sys_strseeknext(strp);
            memset(des_tmp, 0, 64);
            if (sys_language_flag == 1)strcpy(des_tmp, "[Configurable Info]");
            else strcpy(des_tmp, "[可变信息]");
            if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
            {
                sys_checkLBrkt(strp);                   /*[可变信息]*/
                sys_strseeknext(strp);
                if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
                else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
                for (k = 0; k < temp[0]; k++)
                {
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)ret = sys_strfind(strp, &strp->buf[strp->pos], "[Configurable Info");
                    else ret = sys_strfind(strp, &strp->buf[strp->pos], "[可变信息");
                    if (ret == CM_ERROR)
                    {
                        sys_strclose(strp);
                        sys_exitpro();
                    }
                    sys_checkLBrkt(strp);
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[1]);
                    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[1]);
                    for (m = 0; m < temp[1]; m++)
                    {
                        sys_strseeknext(strp);
                        parse_prop(strp, equip_p->equip_data[bay_id], "间隔");
                    }
                    sys_checkRBrkt(strp);
                }
                sys_checkRBrkt(strp);                   /*end of [可变信息]*/
            }

            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
            else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
            dev_num = temp[0];
            for (k = 0; k < dev_num; k++)
            {
                sys_strseeknext(strp);
                if (sys_language_flag == 1)ret = sys_strfind(strp, &strp->buf[strp->pos], "[Apparatus");
                else ret = sys_strfind(strp, &strp->buf[strp->pos], "[设备");
                sys_checkLBrkt(strp);
                sys_strseeknext(strp);
                if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Description=%d,", &temp[0]);
                else sscanf(&(strp->buf[strp->pos]), "描述=%d,", &temp[0]);
                dev_id = temp[0];
                for (xx = 0; xx < SYS_MAX_PER_LIN; xx++)
                {
                    if (strp->buf[strp->pos++] == ',')
                        break;
                }

                dev_type_name[0] = '\0';                                   /*设备类型*/
                for (xx = 0; xx < SYS_MAX_PER_LIN; xx++)
                {
                    temp[0] = strp->buf[strp->pos++];
                    dev_type_name[xx] = temp[0];
                    if (temp[0] == ',' || temp[0] == 0x0a || temp[0] == 0x0d || xx >= (SYS_MAX_CHAR_LENGTH - 1))
                    {
                        dev_type_name[xx] = '\0';
                        break;
                    }
                }
                sys_str_trim(dev_type_name);

                dev_name[0] = '\0';                                   /*设备名称*/
                for (xx = 0; xx < SYS_MAX_PER_LIN; xx++)
                {
                    temp[0] = strp->buf[strp->pos++];
                    dev_name[xx] = temp[0];
                    if (temp[0] == ',' || temp[0] == 0x0a || temp[0] == 0x0d || xx >= (SYS_MAX_CHAR_LENGTH - 1))
                    {
                        dev_name[xx] = '\0';
                        break;
                    }
                }
                sys_str_trim(dev_name);


                equip_p = get_equip(equip_tab, dev_type_name);
                if (equip_p == NULL)
                {
                    sys_exitpro();
                }
                equip_data_p = (struct  EQUIPMENT_DATA*)malloc(sizeof(struct  EQUIPMENT_DATA));
                if (equip_data_p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[create_bay_data]: malloc fail !");
#endif
                    sys_exitpro();
                }

                filed_id = search_filed_id(dev_type_name);
                equip_data_p->id = filed_id;                  /*设备类型id*/
                equip_data_p->num = 0;                      /* 属性数目*/
                equip_p->equip_data[equip_p->num] = equip_data_p;
                dev_id = equip_p->num;
                equip_p->num++;

                prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
                if (prop_p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[create_bay_data] malloc fail !");
#endif
                    sys_exitpro();
                }
                prop_p->id = 01;
                prop_p->gdd[0] = 3;
                prop_p->gdd[1] = 2;
                prop_p->gdd[2] = 1;
                prop_p->gid[0] = LSB(dev_id);
                prop_p->gid[1] = MSB(dev_id);
                equip_p->equip_data[dev_id]->prop[equip_p->equip_data[dev_id]->num] = prop_p;
                equip_p->equip_data[dev_id]->num++;

                prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
                if (prop_p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[create_bay_data]: malloc fail !");
#endif
                    sys_exitpro();
                }

                vol_level_name[39] = '\0';
                prop_p->id = 02;
                prop_p->gdd[0] = 1;
                prop_p->gdd[1] = strlen(dev_name);
                prop_p->gdd[2] = 1;
                memcpy(&(prop_p->gid[0]), dev_name, strlen(dev_name));
                equip_p->equip_data[dev_id]->prop[equip_p->equip_data[dev_id]->num] = prop_p;
                equip_p->equip_data[dev_id]->num++;

                /*-----可变信息-------*/
                sys_strseeknext(strp);
                memset(des_tmp, 0, 64);
                if (sys_language_flag == 1)strcpy(des_tmp, "[Configurable Info]");
                else strcpy(des_tmp, "[可变信息]");
                if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
                {
                    sys_checkLBrkt(strp);                   /*[可变信息]*/
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
                    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
                    for (m = 0; m < temp[0]; m++)
                    {
                        sys_strseeknext(strp);
                        if (sys_language_flag == 1)ret = sys_strfind(strp, &strp->buf[strp->pos], "[Configurable Info");
                        else ret = sys_strfind(strp, &strp->buf[strp->pos], "[可变信息");
                        if (ret == CM_ERROR)
                        {
                            sys_strclose(strp);
                            sys_exitpro();
                        }
                        sys_checkLBrkt(strp);
                        sys_strseeknext(strp);
                        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[1]);
                        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[1]);
                        for (n = 0; n < temp[1]; n++)
                        {
                            sys_strseeknext(strp);
                            parse_prop(strp, equip_p->equip_data[dev_id], dev_type_name);
                        }
                        sys_checkRBrkt(strp);
                    }
                    sys_checkRBrkt(strp);                   /*end of [可变信息]*/
                }

                /*-----关联装置-------*/
                sys_strseeknext(strp);
                memset(des_tmp, 0, 64);
                if (sys_language_flag == 1)strcpy(des_tmp, "[Relevant IED]");
                else strcpy(des_tmp, "[关联装置]");
                if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
                {
                    sys_checkLBrkt(strp);                   /*[关联装置]*/
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
                    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
                    for (m = 0; m < temp[0]; m++)
                    {
                        sys_strseeknext(strp);
                        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Address=%d", &temp[1]);
                        else sscanf(&(strp->buf[strp->pos]), "地址=%d", &temp[1]);
                    }
                    sys_checkRBrkt(strp);                   /*end of [关联装置]*/
                }

                /*-----关联条目-------*/
                sys_strseeknext(strp);
                memset(des_tmp, 0, 64);
                if (sys_language_flag == 1)strcpy(des_tmp, "[Relevant Info Subset]");
                else strcpy(des_tmp, "[关联条目]");
                if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
                {
                    sys_checkLBrkt(strp);                   /*[关联条目]*/
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
                    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
                    for (m = 0; m < temp[0]; m++)
                    {
                        sys_strseeknext(strp);
                        if (sys_language_flag == 1)ret = sys_strfind(strp, &strp->buf[strp->pos], "[SubSet");
                        else ret = sys_strfind(strp, &strp->buf[strp->pos], "[引用表");
                        if (ret == CM_ERROR)
                        {
                            sys_strclose(strp);
                            sys_exitpro();
                        }
                        sys_checkLBrkt(strp);
                        sys_strseeknext(strp);
                        if (sys_language_flag == 1)
                        {
                            sscanf(&(strp->buf[strp->pos]), "Type of Info Subset=%d", &temp[1]);
                            sys_strseeknext(strp);
                            sscanf(&(strp->buf[strp->pos]), "Name of Info Subset=%s", type);
                            sys_strseeknext(strp);
                            sscanf(&(strp->buf[strp->pos]), "Number of Info Entry=%d", &temp[1]);
                        }
                        else {
                            sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &temp[1]);
                            sys_strseeknext(strp);
                            sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", type);
                            sys_strseeknext(strp);
                            sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &temp[1]);
                        }
                        for (n = 0; n < temp[1]; n++)
                        {
                            sys_strseeknext(strp);
                            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Entry=%d,%d,%d,%d,%d", &temp[2], &temp[3], &temp[4], &temp[5], &temp[6]);
                            else sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d", &temp[2], &temp[3], &temp[4], &temp[5], &temp[6]);
                        }
                        sys_checkRBrkt(strp);
                    }
                    sys_checkRBrkt(strp);                   /*end of [关联条目]*/
                }
                sys_checkRBrkt(strp);
            }
            sys_checkRBrkt(strp);
        }
        sys_checkRBrkt(strp);
    }

    sys_checkRBrkt(strp);
    sys_strclose(strp);

    return equip_tab;
}

/*******************************************************************************
* Description:查找数据类型
* RETURNS:
*/
static int parse_prop(struct SYS_STRSTREAM* strp, struct  EQUIPMENT_DATA* equip_data_p, char* name)
{
    int     i, len;
    char  	des[50], type_name[50];
    struct  PROPERTY* prop_p;
    u_int   id;
    char  str[50], temp;
    u_int   uival;
    int     ival;
    float   fval;
    double  dval;
    int     tmp[4];


    prop_p = (struct  PROPERTY*)malloc(sizeof(struct  PROPERTY));
    if (prop_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[create_bay_data] malloc fail !");
#endif
        return -1;
    }
    prop_p->gdd[0] = 0;
    prop_p->gdd[1] = 0;
    prop_p->gdd[2] = 0;
    prop_p->gid[0] = 0x80;

    des[0] = '\0';
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        temp = strp->buf[strp->pos++];
        if ((temp == 0x0a) || (temp == 0x0d))
        {
            if (prop_p != NULL)
            {
                free(prop_p);
                prop_p = NULL;
            }
            strp->pos--;
            return -1;
        }
        if (temp == ',')
        {
            i--;
            continue;
        }
        des[i] = temp;
        if (temp == '(' || i >= 49)
        {
            des[i] = '\0';
            break;
        }
    }

    id = search_prop_id(name, des);
    if (id == 0)
    {
        //Rdb_printf("unkown perporty[%s-%s]\n",name,des);  del by tql
        if (prop_p != NULL)
        {
            free(prop_p);
            prop_p = NULL;
        }
        return -1;
    }
    prop_p->id = id;

    type_name[0] = '\0';
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        temp = strp->buf[strp->pos++];
        type_name[i] = temp;
        if (temp == ')' || i >= 49)
        {
            type_name[i] = '\0';
            break;
        }
    }

    for (i = 0; i < rdb_prop_table.rdb_type_table->num; i++)
    {
        if (strcmp(rdb_prop_table.rdb_type_table->type[i].name, type_name) == 0)
        {
            prop_p->gdd[0] = rdb_prop_table.rdb_type_table->type[i].gdd0;
            prop_p->gdd[1] = rdb_prop_table.rdb_type_table->type[i].gdd1;
            prop_p->gdd[2] = rdb_prop_table.rdb_type_table->type[i].gdd2;
        }
    }

    switch (prop_p->gdd[0])
    {
    case 0:
        break;
    case 1:
        str[0] = '\0';
        strp->pos++;
        for (i = 0; i < SYS_MAX_PER_LIN; i++)
        {
            temp = strp->buf[strp->pos++];
            str[i] = temp;
            if ((temp == '\t') || (temp == 0x0a) || (temp == 0x0d) || (temp == ',') || (temp == ' ') || (i >= 49))
            {
                str[i] = '\0';
                strp->pos--;
                break;
            }
        }
        len = strlen(str);
        if (len > 39)
        {
            len = 39;
        }
        prop_p->gdd[1] = len;
        memcpy(&(prop_p->gid[0]), str, len);
        break;
    case 2:
        break;
    case 3:
        i = sscanf(&(strp->buf[strp->pos]), "=%d", &uival);
        if (i != 1)
        {
            uival = 0;
        }
        if (prop_p->gdd[1] == 1)
        {
            prop_p->gid[0] = LSB(LSW(uival));
        }
        else if (prop_p->gdd[1] == 2)
        {
            prop_p->gid[0] = LSB(LSW(uival));
            prop_p->gid[1] = MSB(LSW(uival));
        }
        break;
    case 4:
        i = sscanf(&(strp->buf[strp->pos]), "=%d", &ival);
        if (i != 1)
        {
            ival = 0;
        }
        if (prop_p->gdd[1] == 1)
        {
            prop_p->gid[0] = LSB(LSW(ival));
        }
        else if (prop_p->gdd[1] == 2)
        {
            prop_p->gid[0] = LSB(LSW(ival));
            prop_p->gid[1] = MSB(LSW(ival));
        }
        else if (prop_p->gdd[1] == 4)
        {
            prop_p->gid[0] = LSB(LSW(ival));
            prop_p->gid[1] = MSB(LSW(ival));
            prop_p->gid[2] = LSB(MSW(ival));
            prop_p->gid[3] = MSB(MSW(ival));
        }
        break;
    case 5:
        break;
    case 6:
        break;
    case 7:
        i = sscanf(&(strp->buf[strp->pos]), "=%f", &fval);
        if (i != 1)
        {
            fval = 0;
        }
        prop_p->gid[0] = LSB(LSW((u_int)fval));
        prop_p->gid[1] = MSB(LSW((u_int)fval));
        prop_p->gid[2] = LSB(MSW((u_int)fval));
        prop_p->gid[3] = MSB(MSW((u_int)fval));
        break;
    case 8:
        i = sscanf(&(strp->buf[strp->pos]), "=%lf", &dval);
        if (i != 1)
        {
            dval = 0;
        }
        prop_p->gid[0] = LSB(LSW((u_int)dval));
        prop_p->gid[1] = MSB(LSW((u_int)dval));
        prop_p->gid[2] = LSB(MSW((u_int)dval));
        prop_p->gid[3] = MSB(MSW((u_int)dval));
        prop_p->gid[4] = LSB(LSW((u_int)dval >> 4));
        prop_p->gid[5] = MSB(LSW((u_int)dval >> 4));
        prop_p->gid[6] = LSB(MSW((u_int)dval >> 4));
        prop_p->gid[7] = MSB(MSW((u_int)dval >> 4));
        break;
    case 9:
        i = sscanf(&(strp->buf[strp->pos]), "=%d", &ival);
        if (i != 1)
        {
            ival = 0;
        }
        prop_p->gid[0] = LSB(LSW(ival));
        break;
    case 10:
        i = sscanf(&(strp->buf[strp->pos]), "=%d", &ival);
        if (i != 1)
        {
            ival = 0;
        }
        prop_p->gid[0] = LSB(LSW(ival));
        break;
    case 15:
        i = sscanf(&(strp->buf[strp->pos]), "=%d-%d-%d", &tmp[0], &tmp[1], &tmp[2]);
        if (i == 3)
        {
            prop_p->gid[0] = MSB(LSW((u_int)tmp[0]));
            prop_p->gid[1] = LSB(LSW((u_int)tmp[0]));
            prop_p->gid[2] = tmp[1];
            prop_p->gid[3] = tmp[2];
        }
        else
        {
            prop_p->gid[0] = 0;
            prop_p->gid[1] = 0;
            prop_p->gid[2] = 0;
            prop_p->gid[3] = 0;
        }
        break;
    case 17:
        i = sscanf(&(strp->buf[strp->pos]), "=%d", &uival);
        if (i != 1)
        {
            uival = 0;
        }
        prop_p->gid[0] = MSB(LSW(uival));
        prop_p->gid[1] = LSB(LSW(uival));
        break;
    default:
        break;
    }

    equip_data_p->prop[equip_data_p->num++] = prop_p;
    return 0;
}

/*******************************************************************************
* Description:查找属性id
* RETURNS:
*/
static u_int search_prop_id(char* filed_name, char* prop_name)
{
    int i, j;

    for (i = 0; i < rdb_prop_table.num; i++)
    {
        if ((strcmp(rdb_prop_table.filed[i]->name, filed_name) == 0) || (strcmp(rdb_prop_table.filed[i]->ENname, filed_name) == 0))
        {
            for (j = 0; j < rdb_prop_table.filed[i]->num; j++)
            {
                if ((strcmp(rdb_prop_table.filed[i]->prop[j].name, prop_name) == 0) || (strcmp(rdb_prop_table.filed[i]->prop[j].ENname, prop_name) == 0))
                {
                    return rdb_prop_table.filed[i]->prop[j].id;
                }
            }
        }
    }

    return 0;
}

/*******************************************************************************
* Description:查找属性域id
* RETURNS:
*/
static u_int search_filed_id(char* filed_name)
{
    int i;

    for (i = 0; i < rdb_prop_table.num; i++)
    {
        if ((strcmp(rdb_prop_table.filed[i]->name, filed_name) == 0) || (strcmp(rdb_prop_table.filed[i]->ENname, filed_name) == 0))
        {
            return rdb_prop_table.filed[i]->id;
        }
    }
    return 0;
}

/*******************************************************************************
* Description:查找数据类型
* RETURNS:
*/
//static int search_type_by_name(char * type_name,u_char * gdd0,u_char * gdd1,u_char * gdd2)
//{
//    int i,j;
//    
//    *gdd0=0;
//    for(i=0;i<rdb_prop_table.rdb_type_table->num;i++)
//    {
//        if(strcmp(rdb_prop_table.rdb_type_table->type[i].name,type_name)==0)
//        {
//            *gdd0=rdb_prop_table.rdb_type_table->type[i].gdd0;
//            *gdd1=rdb_prop_table.rdb_type_table->type[i].gdd1;
//            *gdd2=rdb_prop_table.rdb_type_table->type[i].gdd2;
//            return 0;
//        }
//    }
//    return -1;
//}

/*******************************************************************************
* Description:获取装置类型数据指针
* RETURNS:
*/
static struct  EQUIPMENT* get_equip(struct  EQUIPMENT_TAB* equip_tab, char* name)
{
    int     i;
    u_int   id;
    struct  EQUIPMENT* equip_p;

    for (i = 0; i < equip_tab->num; i++)
    {
        if (strcmp((equip_tab->equip[i]->type_name), name) == 0)
        {
            return equip_tab->equip[i];
        }
    }

    id = 0;
    for (i = 0; i < rdb_prop_table.num; i++)
    {
        if ((strcmp((rdb_prop_table.filed[i]->name), name) == 0) || (strcmp((rdb_prop_table.filed[i]->ENname), name) == 0))
        {
            id = rdb_prop_table.filed[i]->id;
            break;
        }
    }
    if (id == 0)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("can't find device type[%s]!", name);
#endif    
        return NULL;
    }

    equip_p = (struct EQUIPMENT*)malloc(sizeof(struct EQUIPMENT) + sizeof(struct  EQUIPMENT_DATA*) * 999);
    if (equip_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[get_equip]: malloc fail !");
#endif
        return NULL;
    }

    equip_p->id = id;
    strcpy(equip_p->type_name, name);
    equip_p->num = 0;

    equip_tab->equip[equip_tab->num++] = equip_p;

    return equip_p;
}

/*******************************************************************************
* Description: 创建数据库
* RETURNS:
*/
static struct  DATABASE* createRDB(struct SYS_STRSTREAM* strp)
{
    struct  DATABASE* dp;
    struct  DEV_DATA* dev_p;
    int     dev_num;
    int     i;
    char  	des_tmp[64];

    //taskLock();
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[IED Info List]");
    else strcpy(des_tmp, "[装置信息]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &dev_num);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &dev_num);
    dp = (struct DATABASE*)malloc(sizeof(struct DATABASE));
    if (dp == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[createRDB]: malloc fail !");
#endif
        sys_exitpro();
    }
    dp->dev_data = (struct DEV_DATA**)malloc((dev_num) * sizeof(struct DEV_DATA*));
    if (dp->dev_data == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[createRDB]: malloc fail !");
#endif
        sys_exitpro();
    }

    dp->dev_num = 0;
    dp->total_num = dev_num;
    rdbPtr = dp;
    for (i = 0; i < dp->total_num; i++)
    {
        dp->dev_data[i] = NULL;
    }

    for (i = 0; i < dev_num; i++)
    {
        dev_p = createDevDB(strp);
        if (dev_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[createRDB]: fail to creat RDB !");
#endif
            sys_exitpro();
        }
        else
        {
            insertDev(dev_p);
        }
    }

    sys_checkRBrkt(strp);
    //taskUnlock();
    return dp;
}

/*******************************************************************************
* Description: 创建装置数据库
* RETURNS:
*/
static struct  DEV_DATA* createDevDB(struct SYS_STRSTREAM* strp)
{
    struct  DEV_DATA* dev_p;
    struct  GROUP_DATA* group_p;
    struct  ELEMENT* entry_p;
    int     temp[10];
    char    des[60];
    char    name[60], des_tmp[64];
    int     i, j, ret;
    u_char  group_type;
    struct  SYS_TIME t;
    u_int   time;
    int     buf_num;
    int     entry_num;

    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[IED");
    else strcpy(des_tmp, "[装置");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "[IED%d", &temp[9]);
    else sscanf(&(strp->buf[strp->pos]), "[装置%d", &temp[9]);
    sys_checkLBrkt(strp);                   /*[装置x]*/

    sys_strseeknext(strp);
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[Fixed Info]");
    else strcpy(des_tmp, "[相关信息]");
    if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
    {
        sys_checkLBrkt(strp);                   /*[相关信息]*/
        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
        for (i = 0; i < temp[0]; i++)
        {
            sys_strseeknext(strp);
        }
        sys_checkRBrkt(strp);                   /*end of [相关信息]*/
    }

    sys_strseeknext(strp);
    memset(des_tmp, 0, 64);
    if (sys_language_flag == 1)strcpy(des_tmp, "[Configurable Info]");
    else strcpy(des_tmp, "[可变信息]");
    if (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_OK)
    {
        sys_checkLBrkt(strp);                   /*[可变信息]*/
        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
        for (i = 0; i < temp[0]; i++)
        {
            sys_strseeknext(strp);
            if (sys_language_flag == 1)ret = sys_strfind(strp, &strp->buf[strp->pos], "[Configurable Info");
            else ret = sys_strfind(strp, &strp->buf[strp->pos], "[可变信息");
            if (ret == CM_ERROR)
            {
                sys_strclose(strp);
                sys_exitpro();
            }
            sys_checkLBrkt(strp);
            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[1]);
            else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[1]);
            for (j = 0; j < temp[1]; j++) sys_strseeknext(strp);
            sys_checkRBrkt(strp);
        }
        sys_checkRBrkt(strp);                   /*end of [可变信息]*/
    }

    sys_strseeknext(strp);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &i);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &i);
    dev_p = (struct DEV_DATA*)malloc(sizeof(struct DEV_DATA));
    if (dev_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[createDevDB]: malloc fail !");
#endif
        sys_exitpro();
    }
    dev_p->group_data = (struct GROUP_DATA**)malloc((i + 40) * sizeof(struct GROUP_DATA*));
    if (dev_p->group_data == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[createDevDB]: malloc fail !");
#endif
        sys_exitpro();
    }

    dev_p->dev_addr = temp[9];
    dev_p->done_flag = CM_NO;
    if (dev_p->dev_addr >= 65530)
    {
        dev_p->done_flag = CM_YES;
    }
    dev_p->total_num = i + 40;
    dev_p->group_num = 0;
    dev_p->bit_desc_head = NULL;
    dev_p->description[0] = '\0';;
    dev_p->cpu_num = 1;
    dev_p->setting_num = 0;
    dev_p->setting_no = 0;
    dev_p->setting_run = 0;
    for (i = 0; i < RDB_MAX_CPU_NUM; i++)
    {
        dev_p->cpu_flag[i] = CM_NO;
    }
    dev_p->cpu_flag[0] = CM_YES;

    for (i = 0; i < dev_p->total_num; i++)
    {
        dev_p->group_data[i] = NULL;
    }

    while (1)
    {
        sys_strseeknext(strp);
        if (sys_strfind(strp, &strp->buf[strp->pos], "}") == CM_OK)       /*组配置结束*/
        {
            break;
        }
        if (sys_strcpy(strp, &strp->buf[strp->pos], name) == CM_ERROR)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[createDevDB]: config file err! line=%d", strp->line);
#endif
            sys_exitpro();
        }
        sys_checkLBrkt(strp);

        sys_strseeknext(strp);
        if (sys_language_flag == 1) sscanf(&(strp->buf[strp->pos]), "Type=%s", des);
        else sscanf(&(strp->buf[strp->pos]), "类型=%s", des);
        if (strcmp(des, "YC") == 0)
        {
            group_type = YC;
        }
        else if (strcmp(des, "YX") == 0)
        {
            group_type = YX;
        }
        else if (strcmp(des, "YM") == 0)
        {
            group_type = YM;
        }
        else if (strcmp(des, "YK") == 0)
        {
            group_type = YK;
        }
        else if (strcmp(des, "YT") == 0)
        {
            group_type = YT;
        }
        else if (strcmp(des, "YP") == 0)
        {
            group_type = YP;
        }
        else if (strcmp(des, "YKYX") == 0)
        {
            group_type = YXYK;
        }
        else if (strcmp(des, "OTHER") == 0)
        {
            group_type = OTHER;
        }
        else
        {
            group_type = OTHER;
        }

        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &temp[0]);
        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &temp[0]);
        entry_num = temp[0];
        if (temp[0] == 0)
        {
            sys_checkRBrkt(strp);
            continue;
        }

        group_p = (struct GROUP_DATA*)malloc(sizeof(struct GROUP_DATA));
        if (group_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[createDevDB]: malloc fail !");
#endif
            sys_exitpro();
        }

        if (((strstr(name, "Setting") != NULL) && (strcmp(name, "Setting Group") != 0))
            || ((strstr(name, "定值") != NULL) && (strcmp(name, "定值区号") != 0)))
        {
            buf_num = 256;
        }
        else
        {
            buf_num = entry_num;
        }
        group_p->element = (struct ELEMENT**)malloc(buf_num * sizeof(struct ELEMENT*));
        if (group_p->element == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[createDevDB]: malloc err ");
#endif
            sys_exitpro();
        }

        group_p->cpu_no = 0;
        group_p->type = group_type;
        group_p->total_num = buf_num;
        group_p->element_num = 0;
        group_p->description[0] = '\0';
        if (sys_language_flag == 1)
        {
            if (strcmp(name, "Setting") == 0)
            {
                strcpy(&group_p->description[0], "定值");
            }
            else if (strcmp(name, "Setting Group") == 0)
            {
                strcpy(&group_p->description[0], "定值区号");
            }
            else if (strcmp(name, "Alarm") == 0)
            {
                strcpy(&group_p->description[0], "运行告警");
            }
            else if (strcmp(name, "Self Check") == 0)
            {
                strcpy(&group_p->description[0], "装置自检");
            }
            else if (strcmp(name, "Enabling BI") == 0)
            {
                strcpy(&group_p->description[0], "硬压板");
            }
            else if (strcmp(name, "Virtual Enabling BI") == 0)
            {
                strcpy(&group_p->description[0], "软压板");
            }
            else if (strcmp(name, "Measurement") == 0)
            {
                strcpy(&group_p->description[0], "保护测量");
            }
            else if (strcmp(name, "Metering") == 0)
            {
                strcpy(&group_p->description[0], "遥测");
            }
            else if (strcmp(name, "Binary Input") == 0)
            {
                strcpy(&group_p->description[0], "遥信");
            }
            else if (strcmp(name, "Operation Element") == 0)
            {
                strcpy(&group_p->description[0], "动作元件");
            }
            else if (strcmp(name, "Fault Data") == 0)
            {
                strcpy(&group_p->description[0], "故障信息");
            }
            else if (strcmp(name, "Accumulator") == 0)
            {
                strcpy(&group_p->description[0], "遥脉");
            }
            else if (strcmp(name, "Tap Position") == 0)
            {
                strcpy(&group_p->description[0], "档位");
            }
            else if (strcmp(name, "Control") == 0)
            {
                strcpy(&group_p->description[0], "遥控");
            }
            else if (strcmp(name, "Regulation") == 0)
            {
                strcpy(&group_p->description[0], "遥调");
            }
            else if (strcmp(name, "Description") == 0)
            {
                strcpy(&group_p->description[0], "装置描述");
            }
            else if (strcmp(name, "Parameter") == 0)
            {
                strcpy(&group_p->description[0], "装置参数");
            }
            else if (strcmp(name, "Communtication Status") == 0)
            {
                strcpy(&group_p->description[0], "特殊遥信");
            }
            else if (strcmp(name, "Disturbance Info List") == 0)
            {
                strcpy(&group_p->description[0], "扰动数据说明");
            }
            else if (strcmp(name, "Control Record") == 0)
            {
                strcpy(&group_p->description[0], "操作信息");
            }
            else if (strcmp(name, "Manufacture Info") == 0)
            {
                strcpy(&group_p->description[0], "制造商专用信息");
            }
            else if (strcmp(name, "EF Prot Measurement") == 0)
            {
                strcpy(&group_p->description[0], "接地选线数据");
            }
            else if (strcmp(name, "EF Identifying Trip") == 0)
            {
                strcpy(&group_p->description[0], "接地试跳");
            }
            else if (strcmp(name, "Communication Status") == 0)
            {
                strcpy(&group_p->description[0], "特殊遥信");
            }
            else
            {
                Init_printf("unkown addr=%d group=%s Unidentical Title, please check config file ", temp[9], name);
                strcpy(&group_p->description[0], "Unidentical Title");
            }
        }
        else
        {
            strcpy(&group_p->description[0], name);
        }
        group_p->trans_flag = CM_NO;
        group_p->done_flag = CM_YES;

        for (i = 0; i < entry_num; i++)
        {
            sys_strseeknext(strp);
            entry_p = (struct ELEMENT*)malloc(sizeof(struct ELEMENT));
            if (entry_p == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[createDevDB]: malloc fail !");
#endif
                sys_exitpro();
            }
            entry_p->index = dev_p->dev_addr * 0x10000;
            entry_p->group_p = NULL;
            entry_p->type = 0;
            entry_p->cpu_no = 0;
            entry_p->group_old = 0;
            entry_p->entry_old = 0;
            entry_p->fun = 0;
            entry_p->inf = 0;
            entry_p->device_no = 0;
            entry_p->relate = 0;
            entry_p->off_rule = NULL;
            entry_p->on_rule = NULL;
            entry_p->manual_flag = CM_NO;
            entry_p->gdd_data_head = NULL;
            entry_p->first = NULL;
            entry_p->done_flag = CM_YES;
            entry_p->actual_value.flag = CM_NO;
            entry_p->actual_value.kod = 1;
            entry_p->actual_value.gdd[0] = 0;
            entry_p->actual_value.gdd[1] = 0;
            entry_p->actual_value.gdd[2] = 0;
            entry_p->actual_value.gid = NULL;
            entry_p->QDS = 0 | IV;
            entry_p->iFFNo = 0;

            if ((strcmp(group_p->description, "遥信") == 0) || (strcmp(group_p->description, "硬压板") == 0)
                || (strcmp(group_p->description, "运行告警") == 0) || (strcmp(group_p->description, "装置自检") == 0))
            {
                entry_p->actual_value.gid = (u_char*)malloc(6);
                if (entry_p->actual_value.gid != NULL)
                {
                    entry_p->actual_value.gdd[0] = 18;
                    entry_p->actual_value.gdd[1] = 6;
                    entry_p->actual_value.gdd[2] = 1;
                    entry_p->actual_value.gid[0] = 0x81;

                    sys_get_time(&t);
                    time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
                    entry_p->actual_value.gid[1] = LSB(LSW(time));
                    entry_p->actual_value.gid[2] = MSB(LSW(time));
                    entry_p->actual_value.gid[3] = LSB(MSW(time));
                    entry_p->actual_value.gid[4] = MSB(MSW(time));
                    entry_p->actual_value.gid[5] = 0;
                    entry_p->actual_value.flag = CM_YES;
                }
            }
            else if (strcmp(group_p->description, "特殊遥信") == 0)
            {
                entry_p->actual_value.gid = (u_char*)malloc(6);
                if (entry_p->actual_value.gid != NULL)
                {
                    entry_p->actual_value.gdd[0] = 18;
                    entry_p->actual_value.gdd[1] = 6;
                    entry_p->actual_value.gdd[2] = 1;
                    entry_p->actual_value.gid[0] = 0x01;

                    sys_get_time(&t);
                    time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
                    entry_p->actual_value.gid[1] = LSB(LSW(time));
                    entry_p->actual_value.gid[2] = MSB(LSW(time));
                    entry_p->actual_value.gid[3] = LSB(MSW(time));
                    entry_p->actual_value.gid[4] = MSB(MSW(time));
                    entry_p->actual_value.gid[5] = 0;
                    entry_p->actual_value.flag = CM_YES;
                }
            }
            else if (strcmp(group_p->description, "动作元件") == 0)
            {
                entry_p->actual_value.gid = (u_char*)malloc(10);
                if (entry_p->actual_value.gid != NULL)
                {
                    entry_p->actual_value.gdd[0] = 19;
                    entry_p->actual_value.gdd[1] = 10;
                    entry_p->actual_value.gdd[2] = 1;
                    entry_p->actual_value.gid[0] = 0x81;
                    sys_get_time(&t);
                    time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
                    entry_p->actual_value.gid[1] = 00;
                    entry_p->actual_value.gid[2] = 00;
                    entry_p->actual_value.gid[3] = 00;
                    entry_p->actual_value.gid[4] = 00;
                    entry_p->actual_value.gid[5] = LSB(LSW(time));
                    entry_p->actual_value.gid[6] = MSB(LSW(time));
                    entry_p->actual_value.gid[7] = LSB(MSW(time));
                    entry_p->actual_value.gid[8] = MSB(MSW(time));
                    entry_p->actual_value.gid[9] = 0;

                    entry_p->actual_value.flag = CM_YES;
                }
            }
            else if (strcmp(group_p->description, "遥脉") == 0)
            {
                entry_p->actual_value.gid = (u_char*)malloc(5);
                if (entry_p->actual_value.gid != NULL)
                {
                    entry_p->actual_value.gdd[0] = 201;
                    entry_p->actual_value.gdd[1] = 5;
                    entry_p->actual_value.gdd[2] = 1;
                    entry_p->actual_value.gid[0] = 00;
                    entry_p->actual_value.gid[1] = 00;
                    entry_p->actual_value.gid[2] = 00;
                    entry_p->actual_value.gid[3] = 00;
                    entry_p->actual_value.gid[4] = 0x80;

                    entry_p->actual_value.flag = CM_YES;
                }
            }
            else if (strcmp(group_p->description, "遥测") == 0)
            {
                if (dev_p->dev_addr == 65531)
                {
                    entry_p->actual_value.gid = (u_char*)malloc(4);
                    if (entry_p->actual_value.gid != NULL)
                    {
                        entry_p->actual_value.gdd[0] = 7;
                        entry_p->actual_value.gdd[1] = 4;
                        entry_p->actual_value.gdd[2] = 1;
                        entry_p->actual_value.gid[0] = 0x00;
                        entry_p->actual_value.gid[1] = 0x00;
                        entry_p->actual_value.gid[2] = 0x00;
                        entry_p->actual_value.gid[3] = 0x00;
                        entry_p->actual_value.flag = CM_YES;
                    }
                }
            }
            else if (strcmp(group_p->description, "保护测量") == 0)
            {
                if (dev_p->dev_addr == 65531)
                {
                    entry_p->actual_value.gid = (u_char*)malloc(4);
                    if (entry_p->actual_value.gid != NULL)
                    {
                        entry_p->actual_value.gdd[0] = 7;
                        entry_p->actual_value.gdd[1] = 4;
                        entry_p->actual_value.gdd[2] = 1;
                        entry_p->actual_value.gid[0] = 0x00;
                        entry_p->actual_value.gid[1] = 0x00;
                        entry_p->actual_value.gid[2] = 0x00;
                        entry_p->actual_value.gid[3] = 0x00;
                        entry_p->actual_value.flag = CM_YES;
                    }
                }
            }
            else if (strcmp(group_p->description, "档位") == 0)
            {
                if (dev_p->dev_addr == 65531)
                {
                    entry_p->actual_value.gid = (u_char*)malloc(11);
                    if (entry_p->actual_value.gid != NULL)
                    {
                        entry_p->actual_value.gdd[0] = 207;
                        entry_p->actual_value.gdd[1] = 11;
                        entry_p->actual_value.gdd[2] = 1;
                        entry_p->actual_value.gid[0] = 0x00;
                        entry_p->actual_value.gid[1] = 0x00;
                        entry_p->actual_value.gid[2] = 0x00;
                        entry_p->actual_value.gid[3] = 0x80;

                        sys_get_time(&t);
                        time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
                        entry_p->actual_value.gid[4] = LSB(LSW(time));
                        entry_p->actual_value.gid[5] = MSB(LSW(time));
                        entry_p->actual_value.gid[6] = LSB(MSW(time));
                        entry_p->actual_value.gid[7] = MSB(MSW(time));
                        entry_p->actual_value.gid[8] = t.day;
                        entry_p->actual_value.gid[9] = t.month;
                        entry_p->actual_value.gid[10] = t.year;
                        entry_p->actual_value.flag = CM_YES;
                    }
                }
            }

            rdb_entry_scanf(strp, dev_p, entry_p);
            if (entry_p->actual_value.gdd[0] == 0)
            {
                entry_p->done_flag = CM_NO;
            }
            insertEntry(group_p, entry_p);
            group_p->group_no = MSB(LSW(entry_p->index));
            if (i == 0)
            {
                group_p->group_no_old = group_p->group_no;
            }
            if (entry_p->group_old != MSB(LSW(entry_p->index)))
            {
                group_p->group_no_old = entry_p->group_old;
            }

            if (entry_p->cpu_no != 0)
            {
                group_p->cpu_no = entry_p->cpu_no;
                if (dev_p->cpu_flag[entry_p->cpu_no] == CM_NO)
                {
                    dev_p->cpu_flag[entry_p->cpu_no] = CM_YES;
                    dev_p->cpu_num++;
                }
            }
        }

        sys_checkRBrkt(strp);
        insertGroup(dev_p, group_p);
    }
    return dev_p;
}

/*******************************************************************************
* Description: 建条目信息
* RETURNS:
*/
static  void  rdb_entry_scanf(struct SYS_STRSTREAM* strp, struct  DEV_DATA* dev_p, struct ELEMENT* entry_p)
{
    struct  GDD_DATA* p;
    int     i, j, k, type, data[10], group, entry, temp, num;
    char  	des[100];
    u_char	datap[10];
    char* char_ptr;
    int     kod;
    int     flag;
    struct  BIT* bit_p;
    u_char  type_flag;
    //u_char  chars;

    kod = 0;

    /* 序号,group,entry,description,量纲,告警等级,分描述,合描述[,fun= ;inf= ;设备= ;量程= ;....] */
    sscanf(&strp->buf[strp->pos], "%d,", &temp);            /*序号*/
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        if (strp->buf[strp->pos++] == ',')
            break;
    }

    sscanf(&strp->buf[strp->pos], "%d,", &group);           /*group*/
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        if (strp->buf[strp->pos++] == ',')
            break;
    }

    sscanf(&strp->buf[strp->pos], "%d,", &entry);           /*entry*/
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        if (strp->buf[strp->pos++] == ',')
            break;
    }
    entry_p->index += group * 0x100 + entry;
    entry_p->group_old = group;						/*初始化原始组号＝映射组号*/
    entry_p->entry_old = entry;						/*初始化原始条目号＝映射条目号*/

    des[0] = '\0';                                          /*description*/
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        temp = strp->buf[strp->pos++];
        des[i] = temp;
        if (temp == ',' || i >= (SYS_MAX_CHAR_LENGTH - 1))
        {
            des[i] = '\0';
            break;
        }
    }
    entry_p->description.next = NULL;
    entry_p->description.kod = 10;
    entry_p->description.gdd[0] = 1;
    entry_p->description.gdd[1] = strlen(des);
    entry_p->description.gdd[2] = 1;
    if (entry_p->description.gdd[1] != 0)
    {
        entry_p->description.gid = (u_char*)malloc(entry_p->description.gdd[1]);
        if (entry_p->description.gid == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[rdb_entry_scanf]: malloc fail");
#endif
            sys_exitpro();
        }
        memcpy(&(entry_p->description.gid[0]), &des[0], entry_p->description.gdd[1]);
    }
    entry_p->description.flag = CM_YES;                     /*有效标志*/

    des[0] = '\0';                                        /*量纲*/
    for (i = 0; i < SYS_MAX_PER_LIN; i++)
    {
        temp = strp->buf[strp->pos++];
        des[i] = temp;
        if (temp == ',' || i >= (SYS_MAX_CHAR_LENGTH - 1))
        {
            des[i] = '\0';
            break;
        }
    }

    if (strlen(des) > 0)
    {
        p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
        if (p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[rdb_entry_scanf]: malloc fail!");
#endif
            sys_exitpro();
        }
        p->next = NULL;
        p->kod = 9;
        p->gdd[0] = 1;
        p->gdd[1] = strlen(des);
        p->gdd[2] = 1;
        p->gid = (u_char*)malloc(p->gdd[1]);
        if (p->gid == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[rdb_entry_scanf]: malloc fail!");
#endif
            sys_exitpro();
        }
        memcpy(&(p->gid[0]), &des[0], p->gdd[1]);
        p->flag = CM_YES;                                        /*有效标志*/
        insertOneKod(entry_p, p);
    }

    for (i = 0; i < SYS_MAX_PER_LIN; i++)                                    /*告警等级*/
    {
        if (strp->buf[strp->pos++] == ',')
        {
            break;
        }
    }

    for (i = 0; i < SYS_MAX_PER_LIN; i++)                                    /*合描述*/
    {
        if (strp->buf[strp->pos++] == ',')
        {
            break;
        }
    }

    for (i = 0; i < SYS_MAX_PER_LIN; i++)                                    /*分描述*/
    {
        if ((strp->buf[strp->pos] == ',') || (strp->buf[strp->pos] == ';'))
        {
            strp->pos++;
            break;
        }
        else if (strp->buf[strp->pos] == '\0')
        {
            return;
        }
        strp->pos++;
    }
    char_ptr = strtok(&strp->buf[strp->pos], "=");
    if (char_ptr == NULL)
    {
        return;
    }

    do
    {
        des[0] = '\0';

        strcpy(des, char_ptr);
        sys_str_trim(des);
        if (strcmp(des, "FUN") == 0)
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            sscanf(char_ptr, "%d", &temp);
            entry_p->fun = temp;
        }
        else if (strcmp(des, "INF") == 0)
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
                return;
            sscanf(char_ptr, "%d", &temp);
            entry_p->inf = temp;
        }
        else if (strcmp(des, "FCDA") == 0)
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
                return;
            //sscanf(char_ptr, "%d", &temp);
            sprintf(entry_p->goose_inf, char_ptr);
            for (j = 0; j < strlen(entry_p->goose_inf); j++)
            {
                if (entry_p->goose_inf[j] == ';' || entry_p->goose_inf[j] == '\n' || entry_p->goose_inf[j] == '\r')
                {
                    entry_p->goose_inf[j] = '\0';
                    break;
                }
            }
            
            //entry_p->iFFNo = temp;           //快频点号
        }
        else if ((strcmp(des, "CPU号") == 0) || (strcmp(des, "CPU_NO") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            sscanf(char_ptr, "%d", &temp);
            if ((temp > RDB_MAX_CPU_NUM) || (temp < 1))
            {
                Init_printf("No of CPU=%d, out of rang ,line=%d", temp, strp->line);
                sys_exitpro();
            }
            entry_p->cpu_no = LSB(LSW(temp - 1))/* LSB(LSW(temp))*/;
        }
        else if ((strcmp(des, "原始组号") == 0) || (strcmp(des, "PrimeGroup") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            sscanf(char_ptr, "%d", &temp);
            entry_p->group_old = LSB(LSW(temp));
        }
        else if ((strcmp(des, "原始条目号") == 0) || (strcmp(des, "PrimeEntry") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            sscanf(char_ptr, "%d", &temp);
            entry_p->entry_old = temp;
        }
        else if ((strcmp(des, "设备") == 0) || (strcmp(des, "Appratus") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            sscanf(char_ptr, "%d,%d,%d,%d,%d", &data[0], &data[1], &data[2], &data[3], &data[4]);
            entry_p->device_no = data[0] * 100000000 + data[1] * 10000 + data[2];
        }
        else if ((strcmp(des, "关联遥信") == 0) || (strcmp(des, "RelatedSignal") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            sscanf(char_ptr, "%d,%d,%d", &data[0], &data[1], &data[2]);
            entry_p->relate = data[0] * 0x10000 + data[1] * 0x100 + data[2];
        }
        else if ((strcmp(des, "遥控合规则") == 0) || (strcmp(des, "ContirlONCondition") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            strcpy(des, char_ptr);
        }
        else if ((strcmp(des, "遥控分规则") == 0) || (strcmp(des, "ContirlOFFCondition") == 0))
        {
            char_ptr = strtok(NULL, ";");
            if (char_ptr == NULL)
            {
                return;
            }
            strcpy(des, char_ptr);
        }
        else
        {
            if ((strcmp(des, "量程") == 0) || (strcmp(des, "Range") == 0))
            {
                kod = 3;
                p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
                if (p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->next = NULL;
                p->kod = kod;
                p->flag = CM_YES;

                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: rang of gin err !line=%d", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;

                type_flag = 0;
                for (i = 0; i < 20; i++)
                {
                    if (strp->buf[strp->pos + i] == '.')
                    {
                        type_flag = 1;
                        break;
                    }
                    if (strp->buf[strp->pos + i] == ',')
                    {
                        break;
                    }
                }

                if (type_flag == 0)				/*整数*/
                {
                    p->gdd[0] = 3;
                    p->gdd[1] = 2;
                    p->gdd[2] = 3;

                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);
                    if ((data[0] < 0) || (data[1] < 0))
                    {
                        if ((abs(data[0]) <= 0x7f) && (abs(data[1]) <= 0x7f))
                        {
                            p->gdd[1] = 1;
                        }
                        else if ((abs(data[0]) <= 0x7fff) && (abs(data[1]) <= 0x7fff))
                        {
                            p->gdd[1] = 2;
                        }
                        else
                        {
                            p->gdd[1] = 4;
                        }
                    }
                    else
                    {
                        if ((abs(data[0]) <= 0xff) && (abs(data[1]) <= 0xff))
                        {
                            p->gdd[1] = 1;
                        }
                        else if ((abs(data[0]) <= 0xffff) && (abs(data[1]) <= 0xffff))
                        {
                            p->gdd[1] = 2;
                        }
                        else
                        {
                            p->gdd[1] = 4;
                        }
                    }
                    p->gid = (u_char*)malloc(p->gdd[1] * 3);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }

                    switch (p->gdd[1])
                    {
                    case 1:
                        p->gid[0] = LSB(LSW(data[1]));
                        p->gid[1] = LSB(LSW(data[0]));
                        p->gid[2] = LSB(LSW(data[2]));
                        break;
                    case 2:
                        p->gid[0] = LSB(LSW(data[1]));
                        p->gid[1] = MSB(LSW(data[1]));
                        p->gid[2] = LSB(LSW(data[0]));
                        p->gid[3] = MSB(LSW(data[0]));
                        p->gid[4] = LSB(LSW(data[2]));
                        p->gid[5] = MSB(LSW(data[2]));
                        break;
                    case 4:
                        p->gid[0] = LSB(LSW(data[1]));
                        p->gid[1] = MSB(LSW(data[1]));
                        p->gid[2] = LSB(MSW(data[1]));
                        p->gid[3] = MSB(MSW(data[1]));
                        p->gid[4] = LSB(LSW(data[0]));
                        p->gid[5] = MSB(LSW(data[0]));
                        p->gid[6] = LSB(MSW(data[0]));
                        p->gid[7] = MSB(MSW(data[0]));
                        p->gid[8] = LSB(LSW(data[2]));
                        p->gid[9] = MSB(LSW(data[2]));
                        p->gid[10] = LSB(MSW(data[2]));
                        p->gid[11] = MSB(MSW(data[2]));
                        break;
                    }
                }
                else
                {
                    p->gdd[0] = 7;
                    p->gdd[1] = 4;
                    p->gdd[2] = 3;

                    p->gid = (u_char*)malloc(12);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }

                    for (i = 0; i < 3; i++)
                    {
                        for (j = 0; j < SYS_MAX_PER_LIN; j++)
                        {
                            temp = strp->buf[strp->pos++];
                            des[j] = temp;
                            if ((temp == '\0') || (temp == ',') || (temp == ';') || (temp == 0x0d) || (j >= (SYS_MAX_CHAR_LENGTH - 1)))
                            {
                                if ((temp == '\0') || (temp == ';'))
                                {
                                    strp->pos--;
                                }
                                des[j] = '\0';
                                if (j > 0) p->flag = CM_YES;
                                if (myf(des, datap) == CM_OK)
                                {
                                    if (i == 0)
                                    {
                                        p->gid[0 + 1 * 4] = datap[0];
                                        p->gid[1 + 1 * 4] = datap[1];
                                        p->gid[2 + 1 * 4] = datap[2];
                                        p->gid[3 + 1 * 4] = datap[3];
                                    }
                                    else if (i == 1)
                                    {
                                        p->gid[0 + 0 * 4] = datap[0];
                                        p->gid[1 + 0 * 4] = datap[1];
                                        p->gid[2 + 0 * 4] = datap[2];
                                        p->gid[3 + 0 * 4] = datap[3];
                                    }
                                    else
                                    {
                                        p->gid[0 + i * 4] = datap[0];
                                        p->gid[1 + i * 4] = datap[1];
                                        p->gid[2 + i * 4] = datap[2];
                                        p->gid[3 + i * 4] = datap[3];
                                    }
                                }

                                des[0] = '\0';
                                break;
                            }
                        }
                    }
                }
                insertOneKod(entry_p, p);
            }
            else if ((strcmp(des, "精度") == 0) || (strcmp(des, "Precision") == 0))
            {
                kod = 5;
                p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
                if (p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->next = NULL;
                p->kod = kod;
                p->flag = CM_YES;

                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: precision of gin err: line=%d!", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;
                sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                sscanf(&strp->buf[strp->pos], "%d,", &data[1]);

                p->gdd[0] = 3;
                p->gdd[1] = 1;
                p->gdd[2] = 2;

                p->gid = (u_char*)malloc(2);
                if (p->gid == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->gid[0] = data[0];
                p->gid[1] = data[1];
                insertOneKod(entry_p, p);
            }
            else if ((strcmp(des, "因子") == 0) || (strcmp(des, "Rating") == 0))
            {
                kod = 6;
                p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
                if (p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->next = NULL;
                p->kod = kod;

                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: rate of gin err: line=%d", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;

                p->gdd[0] = 7;
                p->gdd[1] = 4;
                p->gdd[2] = 1;

                p->gid = (u_char*)malloc(4);
                if (p->gid == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                for (j = 0; j < SYS_MAX_PER_LIN; j++)
                {
                    temp = strp->buf[strp->pos++];
                    des[j] = temp;
                    if ((temp == '\0') || (temp == ',') || (temp == ';') || (temp == 0x0d) || (j >= (SYS_MAX_CHAR_LENGTH - 1)))
                    {
                        if ((temp == '\0') || (temp == ';'))
                        {
                            strp->pos--;
                        }
                        des[j] = '\0';
                        if (j > 0) p->flag = CM_YES;
                        if (myf(des, datap) == CM_OK)
                        {
                            p->gid[0] = datap[0];
                            p->gid[1] = datap[1];
                            p->gid[2] = datap[2];
                            p->gid[3] = datap[3];
                        }
                        des[0] = '\0';
                        break;
                    }
                }
                insertOneKod(entry_p, p);
            }
            else if ((strcmp(des, "相别") == 0) || (strcmp(des, "Phase") == 0))
            {
                kod = 6;
                p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
                if (p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->next = NULL;
                p->kod = kod;

                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: rate of gin err: line=%d", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;

                p->gdd[0] = 1;
                p->gdd[1] = 0;
                p->gdd[2] = 1;
                /********************查找字符串****************************/
                des[0] = '\0';
                for (i = 0; i < SYS_MAX_PER_LIN; i++)
                {
                    temp = strp->buf[strp->pos++];
                    des[i] = temp;
                    if ((temp == ',') || (temp == ';') || (temp == 0x0d) || (temp == '\t') || (i >= 60))
                    {
                        des[i] = '\0';
                        p->gdd[1] = strlen(des);
                        p->gid = (u_char*)malloc(p->gdd[1]);
                        if (p->gid == NULL)
                        {
#ifdef _MDL_RDB_DEBUG_
                            Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                            sys_exitpro();
                        }
                        memcpy(p->gid, des, p->gdd[1]);
                        if (p->gdd[1] != 0)
                        {
                            p->flag = CM_YES;
                        }
                        break;
                    }
                }
                insertOneKod(entry_p, p);
            }
            else if (strcmp(des, "CG_STATE") == 0)
            {
                kod = 24;
                p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
                if (p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->next = NULL;
                p->kod = kod;

                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: rate of gin err: line=%d", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;

                p->gdd[0] = 3;
                p->gdd[1] = 1;
                p->gdd[2] = 1;
                /********************查找字符串****************************/
                des[0] = '\0';
                for (i = 0; i < SYS_MAX_PER_LIN; i++)
                {
                    temp = strp->buf[strp->pos++];
                    des[i] = temp;
                    if ((temp == ',') || (temp == ';') || (temp == 0x0d) || (temp == '\t') || (i >= 60))
                    {
                        des[i] = '\0';
                        p->gid = (u_char*)malloc(4);
                        if (p->gid == NULL)
                        {
#ifdef _MDL_RDB_DEBUG_
                            Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                            sys_exitpro();
                        }
                        memset(p->gid, 0, 4);
                        if (strcmp(des, "C") == 0)
                        {
                            p->gid[0] = 1;
                        }
                        else
                        {
                            p->gid[1] = 0;
                        }
                        p->flag = CM_YES;
                        break;
                    }
                }
                insertOneKod(entry_p, p);
            }
            else if ((strcmp(des, "实际值") == 0) || (strcmp(des, "Value") == 0))
            {
                kod = 1;
                p = &(entry_p->actual_value);
                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: value of gin err: line=%d", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;
                sscanf(&strp->buf[strp->pos], "%d,", &type);
                switch (type)
                {
                case 1:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;
                    for (i = 0; i < SYS_MAX_PER_LIN; i++)
                    {
                        temp = strp->buf[strp->pos++];
                        des[i] = temp;
                        if ((temp == ',') || (temp == ';') || (temp == 0x0d) || (temp == '\t') || (i >= (SYS_MAX_CHAR_LENGTH - 1)))
                        {
                            des[i] = '\0';
                            p->gdd[1] = strlen(des);
                            p->gid = (u_char*)malloc(p->gdd[1]);
                            if (p->gid == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                            memcpy(p->gid, des, p->gdd[1]);
                            if (p->gdd[1] != 0)
                            {
                                p->flag = CM_YES;
                            }
                            break;
                        }
                    }
                    break;
                case 2:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;

                    temp = data[1];
                    temp = data[1] / 8;
                    if ((data[1] % 8) != 0)
                    {
                        temp++;
                    }
                    p->gid = (u_char*)malloc(temp);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }

                    bit_p = (struct BIT*)malloc(sizeof(struct BIT) + sizeof(char*) * (p->gdd[1] - 1));
                    if (bit_p == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    bit_p->next = NULL;
                    bit_p->index = entry_p->index;
                    bit_p->bit_num = p->gdd[1];

                    num = 0;
                    flag = 0;
                    k = 0;
                    for (i = 0; i < SYS_MAX_PER_LIN; i++)
                    {
                        if ((strp->buf[strp->pos] == ',') || (strp->buf[strp->pos] == ';'))
                        {
                            if ((num == 0) && (bit_p != NULL))
                            {
                                if (bit_p != NULL)
                                {
                                    free(bit_p);
                                    bit_p = NULL;
                                }
                            }
                            strp->pos++;
                            break;
                        }
                        else if (strp->buf[strp->pos] == '<')
                        {
                            des[0] = '\0';
                            flag = 1;
                        }
                        else if (strp->buf[strp->pos] == '/')
                        {
                            des[k] = '\0';
                            temp = strlen(des) + 1;
                            bit_p->bitDes[num] = (char*)malloc(temp);
                            if (p->gid == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                            strcpy(bit_p->bitDes[num], des);
                            num++;
                            k = 0;
                            des[0] = '\0';
                        }
                        else if (strp->buf[strp->pos] == '>')
                        {
                            des[k] = '\0';
                            temp = strlen(des) + 1;
                            bit_p->bitDes[num] = (char*)malloc(temp);
                            if (p->gid == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                            strcpy(bit_p->bitDes[num], des);
                            num++;
                            k = 0;
                            des[0] = '\0';

                            if (num == bit_p->bit_num)
                            {
                                insert_bit_decs(dev_p, bit_p);
                            }
                            else
                            {
                                insert_bit_decs(dev_p, bit_p);
                            }
                            strp->pos++;
                            break;
                        }
                        else
                        {
                            if (flag == 1)
                            {
                                temp = strp->buf[strp->pos];
                                des[k++] = temp;
                            }
                        }
                        strp->pos++;
                    }
                    break;
                case 3:
                case 4:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;

                    p->gid = (u_char*)malloc(p->gdd[2]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }

                    for (j = 0; j < p->gdd[1]; j++)
                    {
                        num = sscanf(&strp->buf[strp->pos], "%d", &data[j]);
                        if (num != 0)
                        {
                            p->flag = CM_YES;
                        }
                        else
                        {
                            data[j] = 0;
                        }

                        for (i = 0; i < SYS_MAX_PER_LIN; i++)
                        {
                            if (strp->buf[strp->pos] == ',')
                            {
                                strp->pos++;
                                break;
                            }
                            else if (strp->buf[strp->pos] == '\0')
                            {
                                break;
                            }
                        }

                        switch (p->gdd[1])
                        {
                        case  1:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            break;
                        case  2:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            p->gid[1 + j * p->gdd[1]] = MSB(LSW(data[j]));
                            break;
                        case  3:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            p->gid[1 + j * p->gdd[1]] = MSB(LSW(data[j]));
                            p->gid[2 + j * p->gdd[1]] = LSB(MSW(data[j]));
                            break;
                        case  4:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            p->gid[1 + j * p->gdd[1]] = MSB(LSW(data[j]));
                            p->gid[2 + j * p->gdd[1]] = LSB(MSW(data[j]));
                            p->gid[3 + j * p->gdd[1]] = MSB(MSW(data[j]));
                            break;
                        default:
                            break;
                        }
                    }
                    break;
                case 17:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;
                    if (p->gdd[1] != 2)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: dimension err: type=%d width=%d! line=%d\n", p->gdd[0], p->gdd[1], strp->line);
#endif
                        sys_exitpro();
                    }
                    p->gid = (u_char*)malloc(2);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }


                    num = sscanf(&strp->buf[strp->pos], "%d", &data[0]);
                    if (num != 0)
                    {
                        p->flag = CM_YES;
                    }
                    else
                    {
                        data[0] = 0;
                    }
                    p->gid[0] = MSB(LSW(data[0]));
                    p->gid[1] = LSB(LSW(data[0]));

                    break;
                case 7:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;
                    if (p->gdd[1] != 4)
                    {
                        break;
                    }

                    p->gid = (u_char*)malloc(p->gdd[2] * p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    for (i = 0; i < p->gdd[2]; i++)
                    {
                        for (j = 0; j < SYS_MAX_PER_LIN; j++)
                        {
                            temp = strp->buf[strp->pos++];
                            des[j] = temp;
                            if ((temp == '\0') || (temp == ',') || (temp == ';') || (temp == 0x0d) || (j >= (SYS_MAX_CHAR_LENGTH - 1)))
                            {
                                if ((temp == '\0') || (temp == ';'))
                                {
                                    strp->pos--;
                                }
                                des[j] = '\0';
                                if (j > 0) p->flag = CM_YES;
                                if (myf(des, datap) == CM_OK)
                                {
                                    p->gid[0 + i * p->gdd[1]] = datap[0];
                                    p->gid[1 + i * p->gdd[1]] = datap[1];
                                    p->gid[2 + i * p->gdd[1]] = datap[2];
                                    p->gid[3 + i * p->gdd[1]] = datap[3];
                                }
                                des[0] = '\0';
                                break;
                            }
                        }
                    }
                    break;
                case 23:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;
                    p->gid = (u_char*)malloc(p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    break;
                case 5:
                case 6:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 18:
                case 19:
                case 20:
                case 21:
                case 22:
                case 24:
                case 201:
                case 202:
                case 203:
                case 204:
                case 205:
                case 207:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = 1;
                    p->gid = (u_char*)malloc(p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    break;
                case 0:
                    break;
                default:
#ifdef _MDL_RDB_DEBUG_                              
                    Init_printf("[rdb_entry_scanf]: Unidentical data type ! line=%d pos=%d\n", strp->line, (strp->pos + 1));
#endif
                    break;
                }
            }
            else
            {
                kod = atoi(des);
                if (kod == 0)
                {
                    char_ptr = strtok(NULL, ";");
                    break;
                }
            }

            if ((kod != 1) && (kod != 3) && (kod != 5) && (kod != 6) && (kod != 9) && (kod != 10) && (kod != 24))
            {
                p = (struct GDD_DATA*)malloc(sizeof(struct GDD_DATA));
                if (p == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                    sys_exitpro();
                }
                p->next = NULL;
                p->kod = kod;
                insertOneKod(entry_p, p);

                char_ptr = strtok(NULL, ";");
                if (char_ptr == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[rdb_entry_scanf]: config err: [other kod]! line=%d", strp->line);
#endif
                    sys_exitpro();
                }

                strp->pos = char_ptr - strp->buf;
                sscanf(&strp->buf[strp->pos], "%d,", &type);
                switch (type)
                {
                case 1:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = data[2];
                    for (i = 0; i < SYS_MAX_PER_LIN; i++)
                    {
                        temp = strp->buf[strp->pos++];
                        des[i] = temp;
                        if ((temp == ',') || (temp == ';') || (temp == 0x0d) || (temp == '\t') || i >= (SYS_MAX_CHAR_LENGTH - 1))
                        {
                            des[i] = '\0';
                            p->gdd[1] = strlen(des);
                            p->gid = (u_char*)malloc(p->gdd[1]);
                            if (p->gid == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                            memcpy(p->gid, des, p->gdd[1]);
                            if (p->gdd[1] != 0)
                            {
                                p->flag = CM_YES;
                            }
                            break;
                        }
                    }
                    break;
                case 2:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = data[2];

                    temp = data[1];
                    temp = data[1] / 8;
                    if ((data[1] % 8) != 0)
                    {
                        temp++;
                    }
                    p->gid = (u_char*)malloc(temp);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }

                    bit_p = (struct BIT*)malloc(sizeof(struct BIT) + sizeof(char*) * (p->gdd[1] - 1));
                    if (bit_p == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    bit_p->next = NULL;
                    bit_p->index = entry_p->index;
                    bit_p->bit_num = p->gdd[1];

                    num = 0;
                    flag = 0;
                    k = 0;
                    for (i = 0; i < SYS_MAX_PER_LIN; i++)
                    {
                        if (strp->buf[strp->pos] == ',')
                        {
                            if ((num == 0) && (bit_p != NULL))
                            {
                                if (bit_p != NULL)
                                {
                                    free(bit_p);
                                    bit_p = NULL;
                                }
                            }
                            strp->pos++;
                            break;
                        }
                        else if (strp->buf[strp->pos] == '<')
                        {
                            des[0] = '\0';
                            flag = 1;
                        }
                        else if (strp->buf[strp->pos] == '/')
                        {
                            des[k] = '\0';
                            temp = strlen(des) + 1;
                            bit_p->bitDes[num] = (char*)malloc(temp);
                            if (p->gid == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                            strcpy(bit_p->bitDes[num], des);
                            num++;
                            k = 0;
                            des[0] = '\0';
                        }
                        else if (strp->buf[strp->pos] == '>')
                        {
                            des[k] = '\0';
                            temp = strlen(des) + 1;
                            bit_p->bitDes[num] = (char*)malloc(temp);
                            if (p->gid == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                            strcpy(bit_p->bitDes[num], des);
                            num++;
                            k = 0;
                            des[0] = '\0';

                            if (num == bit_p->bit_num)
                            {
                                insert_bit_decs(dev_p, bit_p);
                            }
                            else
                            {
                                if (bit_p != NULL)
                                {
                                    free(bit_p);
                                    bit_p = NULL;
                                }
                            }
                            strp->pos++;
                            break;
                        }
                        else
                        {
                            if (flag == 1)
                            {
                                temp = strp->buf[strp->pos];
                                des[k++] = temp;
                            }
                        }
                        strp->pos++;
                    }
                    break;
                case 3:
                case 4:
                case 17:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = data[2];
                    if (p->gdd[2] > 10)
                    {
#ifdef _MDL_RDB_DEBUG_        
                        Init_printf("[rdb_entry_scanf]: data config err :(>10)  line=%d!", strp->line);
#endif
                        sys_exitpro();
                    }
                    p->gid = (u_char*)malloc(p->gdd[2] * p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }

                    for (j = 0; j < p->gdd[2]; j++)
                    {
                        num = sscanf(&strp->buf[strp->pos], "%d", &data[j]);
                        if (num != 0)
                        {
                            p->flag = CM_YES;
                        }
                        else
                        {
                            data[j] = 0;
                        }
                        for (i = 0; i < SYS_MAX_PER_LIN; i++)
                        {
                            if (strp->buf[strp->pos] == ',')
                            {
                                strp->pos++;
                                break;
                            }
                            else if (strp->buf[strp->pos] == '\0')
                            {
                                break;
                            }
                        }


                        switch (p->gdd[1])
                        {
                        case  1:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            break;
                        case  2:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            p->gid[1 + j * p->gdd[1]] = MSB(LSW(data[j]));
                            break;
                        case  3:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            p->gid[1 + j * p->gdd[1]] = MSB(LSW(data[j]));
                            p->gid[2 + j * p->gdd[1]] = LSB(MSW(data[j]));
                            break;
                        case  4:
                            p->gid[0 + j * p->gdd[1]] = LSB(LSW(data[j]));
                            p->gid[1 + j * p->gdd[1]] = MSB(LSW(data[j]));
                            p->gid[2 + j * p->gdd[1]] = LSB(MSW(data[j]));
                            p->gid[3 + j * p->gdd[1]] = MSB(MSW(data[j]));
                            break;
                        default:
                            break;
                        }
                    }
                    break;
                case 7:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = data[2];
                    if (p->gdd[1] != 4)
                    {
                        break;
                    }
                    if (p->gdd[2] > 10)
                    {
#ifdef _MDL_RDB_DEBUG_       
                        Init_printf("[rdb_entry_scanf]: data config err:(>10)! line=%d!", strp->line);
#endif
                        sys_exitpro();
                    }
                    p->gid = (u_char*)malloc(p->gdd[2] * p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    for (i = 0; i < p->gdd[2]; i++)
                    {
                        for (j = 0; j < SYS_MAX_PER_LIN; j++)
                        {
                            temp = strp->buf[strp->pos++];
                            des[j] = temp;
                            if ((temp == '\0') || (temp == ',') || (temp == ';') || (temp == 0x0d) || (j >= (SYS_MAX_CHAR_LENGTH - 1)))
                            {
                                if ((temp == '\0') || (temp == ';'))
                                {
                                    strp->pos--;
                                }
                                des[j] = '\0';
                                if (j > 0) p->flag = CM_YES;
                                if (myf(des, datap) == CM_OK)
                                {
                                    p->gid[0 + i * p->gdd[1]] = datap[0];
                                    p->gid[1 + i * p->gdd[1]] = datap[1];
                                    p->gid[2 + i * p->gdd[1]] = datap[2];
                                    p->gid[3 + i * p->gdd[1]] = datap[3];
                                }
                                des[0] = '\0';
                                break;
                            }
                        }
                    }
                    break;
                case 23:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = data[2];
                    p->gid = (u_char*)malloc(p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    break;
                case 5:
                case 6:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 18:
                case 19:
                case 20:
                case 21:
                case 22:
                case 24:
                case 201:
                case 202:
                case 203:
                case 204:
                case 205:
                case 207:
                    sscanf(&strp->buf[strp->pos], "%d,", &data[0]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[1]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;
                    sscanf(&strp->buf[strp->pos], "%d,", &data[2]);
                    for (i = 0; i < SYS_MAX_PER_LIN; i++) if (strp->buf[strp->pos++] == ',') break;

                    p->gdd[0] = data[0];
                    p->gdd[1] = data[1];
                    p->gdd[2] = data[2];
                    p->gid = (u_char*)malloc(p->gdd[1]);
                    if (p->gid == NULL)
                    {
#ifdef _MDL_RDB_DEBUG_
                        Init_printf("[rdb_entry_scanf]: malloc fail !");
#endif
                        sys_exitpro();
                    }
                    break;
                case 0:
                    break;
                default:
#ifdef _MDL_RDB_DEBUG_                              
                    Init_printf("[rdb_entry_scanf]: Unidentical data type ! line=%d pos=%d", strp->line, (strp->pos + 1));
#endif
                    break;
                }
            }
        }
    }while ((char_ptr = strtok(NULL, "=")) != NULL);
}

static struct  INDEX_LIST* create_index_list(struct SYS_STRSTREAM* strp)
{
    struct  INDEX_LIST* head_p;
    struct  INDEX_LIST* dp;
    struct  LIST* list_p;
    struct  ELEMENT* entry_p;
    int     i, j, k, m, board_num, con_num, com_num, list_num, list_type, list_no, element_num, my_flag;
    int     board_addr, con_no, com_no;
    char  	decs[50], des_tmp[64];
    int     temp[10];
    float   ftemp[10];
    u_int   index;

    dp = NULL;
    head_p = NULL;
    //taskLock();
    if (sys_language_flag == 1)strcpy(des_tmp, "[Board Configuration]");
    else strcpy(des_tmp, "[板卡配置]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            sys_exitpro();
        }
    } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &board_num);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &board_num);
    if (board_num > SYS_BOARD_NUM) return NULL;
    rdb_config_data.board_num = board_num;

    for (i = 0; i < board_num; i++)
    {
        if (sys_language_flag == 1)strcpy(des_tmp, "[Board");
        else strcpy(des_tmp, "[板卡");
        do
        {
            if (sys_strseeknext(strp) == CM_ERROR)
            {
                //taskUnlock();
                sys_exitpro();
            }
        } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);
        sys_checkLBrkt(strp);
        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Address=%d", &board_addr);
        else sscanf(&(strp->buf[strp->pos]), "地址=%d", &board_addr);
        board_addr++;
        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Type=%s", decs);
        else sscanf(&(strp->buf[strp->pos]), "类型=%s", decs);
        if (sys_language_flag == 1)strcpy(des_tmp, "[COM Configuration]");
        else strcpy(des_tmp, "[串口配置]");
        do
        {
            if (sys_strseeknext(strp) == CM_ERROR)
            {
                //taskUnlock();
                sys_exitpro();
            }
        } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

        sys_checkLBrkt(strp);
        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &com_num);
        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &com_num);
        rdb_config_data.board_data[i].com_num = com_num;

        for (j = 0; j < com_num; j++)
        {
            if (sys_language_flag == 1)strcpy(des_tmp, "[COM");
            else strcpy(des_tmp, "[串口");
            do
            {
                if (sys_strseeknext(strp) == CM_ERROR)
                {
                    //taskUnlock();
                    sys_exitpro();
                }
            } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

            sys_checkLBrkt(strp);
            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Description=%s", decs);
            else sscanf(&(strp->buf[strp->pos]), "描述=%s", decs);
            sys_strseeknext(strp);
            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Address=%d", &com_no);
            else sscanf(&(strp->buf[strp->pos]), "地址=%d", &com_no);
            if (sys_language_flag == 1)strcpy(des_tmp, "Protocol=");
            else strcpy(des_tmp, "规约=");
            do
            {
                if (sys_strseeknext(strp) == CM_ERROR)
                {
                    //taskUnlock();
                    sys_exitpro();
                }
            } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Protocol=%d", &temp[0]);
            else sscanf(&(strp->buf[strp->pos]), "规约=%d", &temp[0]);
            rdb_config_data.board_data[board_addr - 1].com_use_flag[com_no] = temp[0];
            if (sys_language_flag == 1)strcpy(des_tmp, "Number of Info Subset=");
            else strcpy(des_tmp, "引用表数目=");
            do
            {
                if (sys_strseeknext(strp) == CM_ERROR)
                {
                    //taskUnlock();
                    sys_exitpro();
                }
            } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number of Info Subset=%d", &list_num);
            else sscanf(&(strp->buf[strp->pos]), "引用表数目=%d", &list_num);
            if (list_num != 0)
            {
                dp = (struct INDEX_LIST*)malloc(sizeof(struct INDEX_LIST));
                if (dp == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[create_index_list]: malloc fail !");
#endif
                    //taskUnlock();
                    sys_exitpro();
                }
                dp->app_id = sys_appid_segment + board_addr * 256 + 0 * 64 + com_no + 1;
                dp->next = NULL;
                dp->lists = NULL;

                for (k = 0; k < list_num; k++)
                {
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)
                    {
                        sscanf(&(strp->buf[strp->pos]), "ID of Info Subset=%d", &list_no);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "Type of Info Subset=%d", &list_type);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "Name of Info Subset=%s", decs);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "Number of Info Entry=%d", &element_num);
                    }
                    else
                    {
                        sscanf(&(strp->buf[strp->pos]), "引用表库号=%d", &list_no);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &list_type);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", decs);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &element_num);
                    }
                    if (list_type >= 8)
                    {
                        for (m = 0; m < element_num; m++)
                        {
                            sys_strseeknext(strp);
                        }
                    }
                    else
                    {
                        if (element_num == 0)
                        {
                            list_p = (struct LIST*)malloc(sizeof(struct LIST));
                            if (list_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[create_index_list]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                        }
                        else
                        {
                            list_p = (struct LIST*)malloc(sizeof(struct LIST) + (element_num - 1) * sizeof(struct ELEMENT*));
                            if (list_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[create_index_list]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                        }
                        list_p->next = NULL;
                        list_p->list_no = list_no;
                        strcpy(&(list_p->name[0]), decs);
                        list_p->entry_num = element_num;
                        list_p->list_type = list_type;

                        list_p->k_flag = 0;
                        list_p->k_p = NULL;

                        if (list_p->list_type == YC)
                        {
                            list_p->k_p = (struct  YC_K*)malloc(sizeof(struct  YC_K) * element_num);
                            if (list_p->k_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                printf("\n2[RDB]:\t[create_index_list]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                        }

                        for (m = 0; m < element_num; m++)
                        {
                            sys_strseeknext(strp);

                            if (list_p->list_type == YC)
                            {
                                if (sys_language_flag == 1) {
                                    if (sscanf(&(strp->buf[strp->pos]), "Entry=%d,%d,%d,%d,%d,%f,%f", &temp[0], &temp[1], &temp[2], &temp[3], &temp[4], &ftemp[0], &ftemp[1]) == 7)
                                    {
                                        list_p->k_flag = 1;
                                        list_p->k_p[m].b = ftemp[0];
                                        list_p->k_p[m].k = ftemp[1];
                                        /*
                                        printf("\n2\b[实时库]:\t引用表[%d]条目[%d,%d]系数:b=%f,k=%f",list_p->list_no,temp[1],temp[2],ftemp[0],ftemp[1]);
                                        */
                                    }
                                    else
                                    {
                                        list_p->k_p[m].b = 0.0;
                                        list_p->k_p[m].k = 1.0;
                                    }
                                }
                                else {
                                    if (sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%f,%f", &temp[0], &temp[1], &temp[2], &temp[3], &temp[4], &ftemp[0], &ftemp[1]) == 7)
                                    {
                                        list_p->k_flag = 1;
                                        list_p->k_p[m].b = ftemp[0];
                                        list_p->k_p[m].k = ftemp[1];
                                        /*
                                        printf("\n2\b[实时库]:\t引用表[%d]条目[%d,%d]系数:b=%f,k=%f",list_p->list_no,temp[1],temp[2],ftemp[0],ftemp[1]);
                                        */
                                    }
                                    else
                                    {
                                        list_p->k_p[m].b = 0.0;
                                        list_p->k_p[m].k = 1.0;
                                    }
                                }
                            }
                            else
                            {
                                if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Entry=%d,%d,%d,", &temp[0], &temp[1], &temp[2]);
                                else sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,", &temp[0], &temp[1], &temp[2]);
                            }

                            index = temp[0] * 0x10000 + temp[1] * 0x100 + temp[2];
                            entry_p = searchEntry(index);
                            if (entry_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[create_index_list]: index list err: line=%d index=0x%x!", strp->line, index);
#endif
                                list_p->entry[m] = NULL;
                            }
                            else
                            {
                                list_p->entry[m] = entry_p;
                            }
                        }
                        insert_list(&(dp->lists), list_p);
                    }
                }
                insert_lists(&head_p, dp);
            }
        }
        if (sys_language_flag == 1)strcpy(des_tmp, "[NET Link Configuration]");
        else strcpy(des_tmp, "[网络配置]");
        do
        {
            if (sys_strseeknext(strp) == CM_ERROR)
            {
                //taskUnlock();
                sys_exitpro();
            }
        } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

        sys_checkLBrkt(strp);
        sys_strseeknext(strp);
        if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &con_num);
        else sscanf(&(strp->buf[strp->pos]), "数目=%d", &con_num);
        rdb_config_data.board_data[i].con_num = con_num;

        for (j = 0; j < con_num; j++)
        {
            if (sys_language_flag == 1)strcpy(des_tmp, "[Link");
            else strcpy(des_tmp, "[网络");
            do
            {
                if (sys_strseeknext(strp) == CM_ERROR)
                {
                    //taskUnlock();
                    sys_exitpro();
                }
            } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

            sys_checkLBrkt(strp);
            sys_strseeknext(strp);
            if (sys_language_flag == 1)
            {
                sscanf(&(strp->buf[strp->pos]), "Description=%s", decs);
                sys_strseeknext(strp);
                sscanf(&(strp->buf[strp->pos]), "Address=%d", &con_no);
            }
            else
            {
                sscanf(&(strp->buf[strp->pos]), "描述=%s", decs);
                sys_strseeknext(strp);
                sscanf(&(strp->buf[strp->pos]), "地址=%d", &con_no);
            }
            if (sys_language_flag == 1)strcpy(des_tmp, "Protocol=");
            else strcpy(des_tmp, "规约=");
            do
            {
                if (sys_strseeknext(strp) == CM_ERROR)
                {
                    //taskUnlock();
                    sys_exitpro();
                }
            } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Protocol=%d", &temp[0]);
            else sscanf(&(strp->buf[strp->pos]), "规约=%d", &temp[0]);
            rdb_config_data.board_data[board_addr - 1].con_use_flag[con_no] = temp[0];
            if (sys_language_flag == 1)strcpy(des_tmp, "Number of Info Subset=");
            else strcpy(des_tmp, "引用表数目=");
            do
            {
                if (sys_strseeknext(strp) == CM_ERROR)
                {
                    //taskUnlock();
                    sys_exitpro();
                }
            } while (sys_strfind(strp, &strp->buf[strp->pos], des_tmp) == CM_ERROR);

            if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number of Info Subset=%d", &list_num);
            else sscanf(&(strp->buf[strp->pos]), "引用表数目=%d", &list_num);
            if (list_num != 0)
            {
                dp = (struct INDEX_LIST*)malloc(sizeof(struct INDEX_LIST));
                if (dp == NULL)
                {
#ifdef _MDL_RDB_DEBUG_
                    Init_printf("[create_index_list]: malloc fail !");
#endif
                    //taskUnlock();
                    sys_exitpro();
                }
                dp->app_id = sys_appid_segment + board_addr * 256 + 1 * 64 + con_no + 1;
                dp->next = NULL;
                dp->lists = NULL;

                for (k = 0; k < list_num; k++)
                {
                    sys_strseeknext(strp);
                    if (sys_language_flag == 1)
                    {
                        sscanf(&(strp->buf[strp->pos]), "ID of Info Subset=%d", &list_no);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "Type of Info Subset=%d", &list_type);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "Name of Info Subset=%s", decs);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "Number of Info Entry=%d", &element_num);
                    }
                    else
                    {
                        sscanf(&(strp->buf[strp->pos]), "引用表库号=%d", &list_no);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "引用表类型=%d", &list_type);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "引用表描述=%s", decs);
                        sys_strseeknext(strp);
                        sscanf(&(strp->buf[strp->pos]), "表元素数目=%d", &element_num);
                    }
                    if (list_type >= 8)
                    {
                        for (m = 0; m < element_num; m++)
                        {
                            sys_strseeknext(strp);
                        }
                    }
                    else
                    {
                        if (element_num == 0)
                        {
                            list_p = (struct LIST*)malloc(sizeof(struct LIST));
                            if (list_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[create_index_list]: malloc fail !");
#endif
                                //taskUnlock();
                                sys_exitpro();
                            }
                        }
                        else
                        {
                            list_p = (struct LIST*)malloc(sizeof(struct LIST) + (element_num - 1) * sizeof(struct ELEMENT*));
                            if (list_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[create_index_list]: malloc fail !");
#endif
                                //taskUnlock();
                                sys_exitpro();
                            }
                        }
                        list_p->next = NULL;
                        list_p->list_no = list_no;
                        strcpy(&(list_p->name[0]), decs);
                        list_p->entry_num = element_num;
                        list_p->list_type = list_type;
                        list_p->k_flag = 0;
                        list_p->k_p = NULL;

                        if (list_p->list_type == YC)
                        {
                            list_p->k_p = (struct  YC_K*)malloc(sizeof(struct  YC_K) * element_num);
                            if (list_p->k_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                printf("\n2[RDB]:\t[create_index_list]: malloc fail !");
#endif
                                sys_exitpro();
                            }
                        }

                        for (m = 0; m < element_num; m++)
                        {
                            sys_strseeknext(strp);

                            if (list_p->list_type == YC)
                            {
                                my_flag = 0;
                                if (sys_language_flag == 1) {
                                    my_flag = sscanf(&(strp->buf[strp->pos]), "Entry=%d,%d,%d,%d,%d,%f,%f", &temp[0], &temp[1], &temp[2], &temp[3], &temp[4], &ftemp[0], &ftemp[1]);
                                }
                                else {
                                    my_flag = sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d,%d,%d,%f,%f", &temp[0], &temp[1], &temp[2], &temp[3], &temp[4], &ftemp[0], &ftemp[1]);
                                }
                                if (my_flag == 7)
                                {
                                    list_p->k_flag = 1;
                                    list_p->k_p[m].b = ftemp[0];
                                    list_p->k_p[m].k = ftemp[1];
                                }
                                else
                                {
                                    list_p->k_p[m].b = 0.0;
                                    list_p->k_p[m].k = 1.0;
                                }
                                }
                            else
                            {
                                if (sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Entry=%d,%d,%d", &temp[0], &temp[1], &temp[2]);
                                else sscanf(&(strp->buf[strp->pos]), "引用=%d,%d,%d", &temp[0], &temp[1], &temp[2]);
                            }

                            index = temp[0] * 0x10000 + temp[1] * 0x100 + temp[2];
                            entry_p = searchEntry(index);
                            if (entry_p == NULL)
                            {
#ifdef _MDL_RDB_DEBUG_
                                Init_printf("[create_index_list]: index list err: line=%d", strp->line);
#endif
                                list_p->entry[m] = NULL;
                            }
                            else
                            {
                                list_p->entry[m] = entry_p;
                            }
                        }
                        insert_list(&(dp->lists), list_p);
                    }
                }
                insert_lists(&(head_p), dp);
            }
        }

    }

    //taskUnlock();
    return head_p;
}
/*-------------------------end 解析组态文本 -----------------------------*/


/*******************************************************************************
* Description: 查找对时源
* RETURNS:
*/
extern  struct TIME_SOURCE* search_timesource(u_int app_id)
{
    int i;
    for (i = 0; i < time_ptr->num; i++)
    {
        if (time_ptr->sources[i].app_id == app_id)
        {
            return &(time_ptr->sources[i]);
        }
    }
    return NULL;
}

/*******************************************************************************
* Description: 检查对时源
* RETURNS:
*/
extern  void  check_timesource(void)
{
    int i;

    for (i = 0; i < time_ptr->num; i++)
    {
        time_ptr->sources[i].time_remain--;
        if (time_ptr->sources[i].time_remain < 0)
        {
            time_ptr->sources[i].active = CM_NO;
        }
    }
}

/*******************************************************************************
* Description: 激活对时源
* RETURNS:
*/
extern  void  active_timesource(u_int app_id, int period)
{
    int i;

    for (i = 0; i < time_ptr->num; i++)
    {
        if (time_ptr->sources[i].app_id == app_id)
        {
            time_ptr->sources[i].active = CM_YES;
            time_ptr->sources[i].time_out = period;
            time_ptr->sources[i].time_remain = time_ptr->sources[i].time_out;
            return;
        }
    }
}

/*******************************************************************************
* Description: 查找对时源的有效性(优先级最高,有效,并且处于活动状态)
* RETURNS:
*/
extern  u_char  check_valid_timesource(u_int app_id)
{
    int     i;
    u_char  flag;
    u_char  priority, priority_temp;

    flag = CM_NO;
    priority = 0;
    priority_temp = 255;
    for (i = 0; i < time_ptr->num; i++)
    {
        if (priority_temp < priority)
        {
            return CM_NO;
        }
        if (priority_temp > time_ptr->sources[i].priority)
        {
            if ((time_ptr->sources[i].flag == CM_YES) && (time_ptr->sources[i].active == CM_YES))
            {
                priority_temp = time_ptr->sources[i].priority;
            }
        }

        if (time_ptr->sources[i].app_id == app_id)
        {
            flag = CM_YES;
            if (time_ptr->sources[i].flag == CM_NO)
            {
                return CM_NO;
            }
            priority = time_ptr->sources[i].priority;
            break;
        }
    }
    return flag;
}

/*******************************************************************************
* Description: 在装置总表中查找装置序号
* RETURNS:
*/
extern  int search_no_in_dev_tab(u_int addr)
{
    u_int   num0, num1, num2, addr_num1;
    struct  DEV_TAB* dp;

    dp = dev_tab_ptr;
    num0 = 0;
    num2 = dp->dev_num - 1;
    num1 = num2 / 2;
    if (addr == dp->dev[num0].addr)   return num0;
    if (addr == dp->dev[num2].addr)   return num2;
    while (1)
    {
        addr_num1 = dp->dev[num1].addr;
        if (addr == addr_num1)  return num1;
        if (addr < addr_num1)
        {
            num2 = num1;
            num1 = (num0 + num2) / 2;
            if (num1 <= num0)  return  -1;
        }
        else
        {
            num0 = num1;
            num1 = (num0 + num2) / 2;
            if (num1 <= num0)  return  -1;
        }
    }
}


/*******************************************************************************
* Description: 插入装置
* RETURNS:
*/
extern int insertDev(struct  DEV_DATA* dev)
{
    int     m, i, j;
    int     low, high;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    if (dev == NULL)
    {
        return -1;
    }
    if (rdbPtr->dev_num >= rdbPtr->total_num)          /*装置数目已经大于装置总数*/
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf(" too many devices %d !!", rdbPtr->total_num);
#endif
        return -1;
    }

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif    
    if (rdbPtr->dev_num == 0)
    {
        rdbPtr->dev_num++;
        rdbPtr->dev_data[0] = dev;
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif    
        return 0;
    }
    if (rdbPtr->dev_num == 1)
    {
        if (dev->dev_addr < rdbPtr->dev_data[0]->dev_addr)
        {
            rdbPtr->dev_data[1] = rdbPtr->dev_data[0];
            rdbPtr->dev_data[0] = dev;
            rdbPtr->dev_num++;
        }
        else if (dev->dev_addr == rdbPtr->dev_data[0]->dev_addr)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif      
            return 0;
        }
        else
        {
            rdbPtr->dev_data[1] = dev;
            rdbPtr->dev_num++;
        }
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif    
        return 0;
    }

    low = 0;
    high = rdbPtr->dev_num - 1;
    while (low <= high)
    {
        m = (low + high) / 2;
        if (dev->dev_addr == rdbPtr->dev_data[m]->dev_addr)        /*已经存在*/
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif      
            return 0;
        }
        if (dev->dev_addr < rdbPtr->dev_data[m]->dev_addr)
        {
            high = m - 1;
        }
        else
        {
            low = m + 1;
        }
    }

    if (low > high)
    {
        j = low;
    }
    else
    {
        j = high;
    }

    for (i = rdbPtr->dev_num; i > j; i--)
    {
        rdbPtr->dev_data[i] = rdbPtr->dev_data[i - 1];
    }
    rdbPtr->dev_num++;
    rdbPtr->dev_data[j] = dev;

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif  
    return 0;
}

/*******************************************************************************
* Description: 查找装置
* RETURNS:
*/
extern struct  DEV_DATA* searchDev(u_int index)
{
    u_short dev_addr;
    int     low;
    int     high;
    int     m;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    dev_addr = MSW(index);

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif  
    if (rdbPtr->dev_num == 0)
    {
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif      
        return NULL;
    }

    if (rdbPtr->dev_num == 1)
    {
        if (dev_addr == rdbPtr->dev_data[0]->dev_addr)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif        
            return rdbPtr->dev_data[0];
        }
        else
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif        
            return NULL;
        }
    }

    low = 0;
    high = rdbPtr->dev_num - 1;

    while (low <= high)
    {
        m = (low + high) / 2;
        if (rdbPtr->dev_data[m]->dev_addr == dev_addr)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif        
            return rdbPtr->dev_data[m];
        }
        else if (dev_addr < rdbPtr->dev_data[m]->dev_addr)
        {
            high = m - 1;
        }
        else
        {
            low = m + 1;
        }
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif     
    return NULL;
}
//通过顺序号获得设备地址
u_short DevAddrFromSqno(u_int Sqno)
{
    if (rdbPtr->dev_num > Sqno)
    {
        return rdbPtr->dev_data[Sqno]->dev_addr;
    }
    return 0;
}

/*******************************************************************************
* Description: 插入位串描述
* RETURNS:
*/
extern int insert_bit_decs(struct  DEV_DATA* dev_p, struct  BIT* bit_decs_p)
{
    struct  BIT* last_p;

    if ((dev_p == NULL) || (bit_decs_p == NULL))
    {
        return -1;
    }

    if (dev_p->bit_desc_head == NULL)
    {
        dev_p->bit_desc_head = bit_decs_p;
    }
    else
    {
        last_p = dev_p->bit_desc_head;
        while (last_p->next != NULL)last_p = last_p->next;
        last_p->next = bit_decs_p;
    }
    return 0;
}

/*******************************************************************************
* Description: 查找位串描述
* RETURNS:
*/
extern struct  BIT* search_bit_decs(u_int index)
{
    struct  DEV_DATA* dev_p;
    struct  BIT* bit_p;

    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[search_bit_decs]: can't find device [%d]", MSW(index));
#endif
        return NULL;
    }

    bit_p = dev_p->bit_desc_head;
    while (bit_p != NULL)
    {
        if (bit_p->index == index)
        {
            return bit_p;
        }
        bit_p = bit_p->next;
    }
    return NULL;
}


/*******************************************************************************
* Description: 插入组
* RETURNS:
*/
extern int insertGroup(struct  DEV_DATA* dev_p, struct  GROUP_DATA* group_p)
{
    int     m, i, j;
    int     low, high;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    if ((dev_p == NULL) || (group_p == NULL))
    {
        Init_printf("[insertGroup]:dev_p==NULL)||(group_p==NULL");
        return -1;
    }
    group_p->devp = dev_p;
    if (dev_p->group_num >= dev_p->total_num)          /*组数目已经大于现有组指针数组总数*/
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[insertGroup]: too many group !! ");
#endif
        return -1;
    }

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif  
    if (dev_p->group_num == 0)
    {
        dev_p->group_num++;
        dev_p->group_data[0] = group_p;
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif    
        return 0;
    }

    if (dev_p->group_num == 1)
    {
        if (group_p->group_no < dev_p->group_data[0]->group_no)
        {
            dev_p->group_data[1] = dev_p->group_data[0];
            dev_p->group_data[0] = group_p;
            dev_p->group_num++;
        }
        else if (group_p->group_no == dev_p->group_data[0]->group_no)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif      
            return 0;
        }
        else
        {
            dev_p->group_data[1] = group_p;
            dev_p->group_num++;
        }

#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif    
        return 0;
    }

    low = 0;
    high = dev_p->group_num - 1;
    while (low <= high)
    {
        m = (low + high) / 2;
        if (group_p->group_no == dev_p->group_data[m]->group_no)        /*已经存在*/
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif      
            return 0;
        }
        if (group_p->group_no < dev_p->group_data[m]->group_no)
        {
            high = m - 1;
        }
        else
        {
            low = m + 1;
        }
    }

    if (low > high)
    {
        j = low;
    }
    else
    {
        j = high;
    }

    for (i = dev_p->group_num; i > j; i--)
    {
        dev_p->group_data[i] = dev_p->group_data[i - 1];
    }
    dev_p->group_num++;
    dev_p->group_data[j] = group_p;

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif  
    return 0;
}

/*******************************************************************************
* Description: 查找组
* RETURNS:
*/
extern struct  GROUP_DATA* searchGroup(u_int index)
{
    struct  DEV_DATA* devp;
    u_short group_no;
    int     low;
    int     high;
    int     m;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    devp = searchDev(index);
    if (devp == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[searchGroup]: can't find device[%d]", MSW(index));
#endif
        return NULL;
    }
    group_no = MSB(LSW(index));

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif    
    if (devp->group_num == 0)
    {
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif      
        return NULL;
    }

    if (devp->group_num == 1)
    {
        if (group_no == devp->group_data[0]->group_no)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif        
            return devp->group_data[0];
        }
        else
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif        
            return NULL;
        }
    }

    low = 0;
    high = devp->group_num - 1;

    while (low <= high)
    {
        m = (low + high) / 2;
        if (group_no == devp->group_data[m]->group_no)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif  
            return devp->group_data[m];
        }
        else if (group_no < devp->group_data[m]->group_no)
        {
            high = m - 1;
        }
        else
        {
            low = m + 1;
        }
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif     
    return NULL;
}


/*******************************************************************************
* Description: 插入条目
* RETURNS:
*/
extern int insertEntry(struct  GROUP_DATA* group_p, struct ELEMENT* entry_p)
{
    int     m, i, j;
    int     low, high;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    if ((group_p == NULL) || (entry_p == NULL))
    {
        return -1;
    }
    entry_p->group_p = group_p;
    if (group_p->element_num >= group_p->total_num)          /*条目数目已经大于现有条目指针数组总数*/
    {
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[insertEntry]: too many element!!! num=%d,total_num=%d", group_p->element_num, group_p->total_num);
#endif
        return -1;
    }

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif  

    if (group_p->element_num == 0)
    {
        group_p->element_num++;
        group_p->element[0] = entry_p;
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif
        return 0;
    }
    if (group_p->element_num == 1)
    {
        if (entry_p->index < group_p->element[0]->index)
        {
            group_p->element[1] = group_p->element[0];
            group_p->element[0] = entry_p;
            group_p->element_num++;
        }
        else if (entry_p->index == group_p->element[0]->index)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif
            return 0;
        }
        else
        {
            group_p->element[1] = entry_p;
            group_p->element_num++;
        }

#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif    
        return 0;
    }

    low = 0;
    high = group_p->element_num - 1;
    while (low <= high)
    {
        m = (low + high) / 2;
        if (entry_p->index == group_p->element[m]->index)        /*已经存在*/
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif      
            return 0;
        }
        if (entry_p->index < group_p->element[m]->index)
        {
            high = m - 1;
        }
        else
        {
            low = m + 1;
        }
    }

    if (low > high)
    {
        j = low;
    }
    else
    {
        j = high;
    }

    for (i = group_p->element_num; i > j; i--)
    {
        group_p->element[i] = group_p->element[i - 1];
    }
    group_p->element_num++;
    group_p->element[j] = entry_p;

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif
    return 0;
}

/*******************************************************************************
* Description: 查找条目
* RETURNS:
*/
extern struct  ELEMENT* searchEntry(u_int index)
{
    struct  GROUP_DATA* group_p;
    int     low;
    int     high;
    int     m;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        return NULL;
    }

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif    
    if (group_p->element_num == 0)
    {
#ifdef _DATABASE_SEM_
        if (flag == CM_YES) give_database_sem();
#endif    
        return NULL;
    }

    if (group_p->element_num == 1)
    {
        if (index == group_p->element[0]->index)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif      
            return group_p->element[0];
        }
        else
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif   
            return NULL;
        }
    }

    low = 0;
    high = group_p->element_num - 1;

    while (low <= high)
    {
        m = (low + high) / 2;
        if (index == group_p->element[m]->index)
        {
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif   
            return group_p->element[m];
        }
        else if (index < group_p->element[m]->index)
        {
            high = m - 1;
        }
        else
        {
            low = m + 1;
        }
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif     
    return NULL;
}

/*******************************************************************************
* Description: 用FUN INF 查找条目     (循环查找方式实现,再考虑用其他方法实现)
* RETURNS:
*/
extern struct  ELEMENT* search_FunInf(u_short dev_addr, u_char  cpu_no, u_char fun, u_char inf)
{
    u_int   index;
    struct  DEV_DATA* dev_p;
    //struct  GROUP_DATA* group_p;
    int     i, j;
    struct  ELEMENT* entry_p;

    entry_p = NULL;
    index = dev_addr * 0x10000;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        Rdb_printf("[search_FunInf]: can't find device[%d]", dev_addr);
        return NULL;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        for (j = 0; j < dev_p->group_data[i]->element_num; j++)
        {
            if ((dev_p->group_data[i]->element[j]->fun == fun) && (dev_p->group_data[i]->element[j]->inf == inf))
            {
                if (strcmp(dev_p->group_data[i]->description, "扰动数据说明") == 0)
                    entry_p = dev_p->group_data[i]->element[j];         /*如果第一次找到的为扰动数据组，继续查找*/
                else
                    return dev_p->group_data[i]->element[j];
            }
        }
    }

    return entry_p;
}

extern struct ELEMENT* search_FunInf_cpu_no_YK(u_short dev_addr, u_char  cpu_no, u_char fun, u_char inf)
{
    u_int   index;
    struct  DEV_DATA* dev_p;
    //struct  GROUP_DATA* group_p;
    int     i, j;

    index = dev_addr * 0x10000;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        Rdb_printf("[search_FunInf]: 找不到装置[%d]", dev_addr);
        return NULL;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if ((dev_p->group_data[i]->cpu_no == cpu_no) && ((dev_p->group_data[i]->type == YK) || (dev_p->group_data[i]->type == YXYK)))
        {
            for (j = 0; j < dev_p->group_data[i]->element_num; j++)
            {
                if ((dev_p->group_data[i]->element[j]->fun == fun) && (dev_p->group_data[i]->element[j]->inf == inf))
                {
                    return dev_p->group_data[i]->element[j];
                }
            }
        }
    }

    Rdb_printf("[search_FunInf]: 找不到条目dev[%d] fun=%d  inf=%d,cpu_no=%d", dev_addr, fun, inf, cpu_no);
    return NULL;
}

extern struct  ELEMENT* search_FunInf_cpu_no(u_short dev_addr, u_char  cpu_no, u_char fun, u_char inf)
{
    u_int   index;
    struct  DEV_DATA* dev_p;
    //struct  GROUP_DATA* group_p;
    int     i, j;

    index = dev_addr * 0x10000;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        Rdb_printf("[search_FunInf]: 找不到装置[%d]", dev_addr);
        return NULL;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if (dev_p->group_data[i]->cpu_no == cpu_no)
        {
            for (j = 0; j < dev_p->group_data[i]->element_num; j++)
            {
                if ((dev_p->group_data[i]->element[j]->fun == fun) && (dev_p->group_data[i]->element[j]->inf == inf))
                {
                    return dev_p->group_data[i]->element[j];
                }
            }
        }
    }

    Rdb_printf("[search_FunInf]: 找不到条目dev[%d] fun=%d  inf=%d,cpu_no=%d", dev_addr, fun, inf, cpu_no);
    return NULL;
}


/*******************************************************************************
* Description: 插入一个属性
* RETURNS:
*/
extern int insertOneKod(struct ELEMENT* entry_p, struct GDD_DATA* gdd_data)
{
    struct  GDD_DATA* last_p;
    u_int   width, mytemp;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

    if ((entry_p == NULL) || (gdd_data == NULL))
    {
        return -1;
    }

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif
    if (gdd_data->kod == 1)
    {
        if (entry_p->actual_value.gid != NULL)
        {
            free(entry_p->actual_value.gid);
            entry_p->actual_value.gid = NULL;
        }

        entry_p->actual_value.flag = CM_YES;
        entry_p->actual_value.kod = 1;
        entry_p->actual_value.gdd[0] = gdd_data->gdd[0];
        entry_p->actual_value.gdd[1] = gdd_data->gdd[1];
        entry_p->actual_value.gdd[2] = gdd_data->gdd[2];
        if (entry_p->actual_value.gdd[0] != 2)
        {
            entry_p->actual_value.gid = (u_char*)malloc(gdd_data->gdd[1] * gdd_data->gdd[2]);
            if (entry_p->actual_value.gid == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[insertOneKod]: malloc fail !");
#endif
#ifdef _DATABASE_SEM_
                if (flag == CM_YES) give_database_sem();
#endif
                return -1;
            }
            memcpy(entry_p->actual_value.gid, gdd_data->gid, gdd_data->gdd[1] * gdd_data->gdd[2]);
        }
        else
        {
            mytemp = gdd_data->gdd[1];
            width = mytemp / 8;
            if ((mytemp % 8) != 0) width++;
            entry_p->actual_value.gid = (u_char*)malloc(width);
            if (entry_p->actual_value.gid == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[insertOneKod]: malloc fail !");
#endif
#ifdef _DATABASE_SEM_
                if (flag == CM_YES) give_database_sem();
#endif
                return -1;
            }
            memcpy(entry_p->actual_value.gid, gdd_data->gid, width);
        }
        if (gdd_data != NULL)
        {
            if (gdd_data->gid != NULL)
            {
                free(gdd_data->gid);
                gdd_data->gid = NULL;
            }
            free(gdd_data);
            gdd_data = NULL;
        }
    }
    else if (gdd_data->kod == 10)
    {
        if (entry_p->description.gid != NULL)
        {
            free(entry_p->description.gid);
            entry_p->description.gid = NULL;
        }

        entry_p->description.flag = CM_YES;
        entry_p->description.kod = 10;
        entry_p->description.gdd[0] = gdd_data->gdd[0];
        entry_p->description.gdd[1] = gdd_data->gdd[1];
        entry_p->description.gdd[2] = gdd_data->gdd[2];

        entry_p->description.gid = (u_char*)malloc(gdd_data->gdd[1] * gdd_data->gdd[2]);
        if (entry_p->description.gid == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[insertOneKod]: malloc fail !");
#endif
#ifdef _DATABASE_SEM_
            if (flag == CM_YES) give_database_sem();
#endif
            return -1;
        }
        memcpy(entry_p->description.gid, gdd_data->gid, gdd_data->gdd[1] * gdd_data->gdd[2]);
        if (gdd_data != NULL)
        {
            if (gdd_data->gid != NULL)
            {
                free(gdd_data->gid);
                gdd_data->gid = NULL;
            }
            free(gdd_data);
            gdd_data = NULL;
        }
    }
    else
    {
        if (entry_p->gdd_data_head == NULL)
        {
            entry_p->gdd_data_head = gdd_data;
        }
        else
        {
            last_p = entry_p->gdd_data_head;
            while (last_p != NULL)
            {
                if (last_p->kod == gdd_data->kod)
                {
#ifdef _DATABASE_SEM_
                    if (flag == CM_YES) give_database_sem();
#endif

                    if (gdd_data != NULL)
                    {
                        if (gdd_data->gid != NULL)
                        {
                            free(gdd_data->gid);
                            gdd_data->gid = NULL;
                        }
                        free(gdd_data);
                        gdd_data = NULL;
                    }
                    return 0;
                }
                if (last_p->next != NULL)
                {
                    last_p = last_p->next;
                }
                else
                {
                    last_p->next = gdd_data;
#ifdef _DATABASE_SEM_
                    if (flag == CM_YES) give_database_sem();
#endif
                    return 0;
                }
            }
        }
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif

    return 0;
}
/*******************************************************************************
* Description: 查找条目的属性
* RETURNS:
*/
extern struct  GDD_DATA* searchKod(struct ELEMENT* entry_p, u_char kod)
{
    //int     i;
    struct  GDD_DATA* gdd_p;

    if (kod == 1)
    {
        return &(entry_p->actual_value);
    }
    else if (kod == 10)
    {
        return &(entry_p->actual_value);
    }
    else
    {
        gdd_p = entry_p->gdd_data_head;
        while (gdd_p != NULL)
        {
            if (gdd_p->kod == kod)
            {
                return gdd_p;
            }
            gdd_p = gdd_p->next;
        }
    }

    return NULL;
}

/*******************************************************************************
* Description: 插入引用表
* RETURNS:
*/
extern int insert_list(struct LIST** list_head, struct LIST* list_p)
{
    struct  LIST* list_last;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif

    if (*list_head == NULL)
    {
        *list_head = list_p;
    }
    else
    {
        list_last = *list_head;
        while (list_last->next != NULL)list_last = list_last->next;
        list_last->next = list_p;
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif

    return 0;
}

/*******************************************************************************
* Description: 插入引用表
* RETURNS:
*/
extern int insert_lists(struct INDEX_LIST** list_head, struct INDEX_LIST* list_p)
{
    struct  INDEX_LIST* list_last;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif

    if (*list_head == NULL)
    {
        *list_head = list_p;
    }
    else
    {
        list_last = *list_head;
        while (list_last->next != NULL)list_last = list_last->next;
        list_last->next = list_p;
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif

    return 0;
}


/*******************************************************************************
* Description: 查找引用表的引用者
* RETURNS:
*/
extern struct  LIST_OWNER* search_list_owner(u_int list_app_id, u_int list_no)
{
    //struct  LIST_OWNER * owner_p;
    struct  LIST_OWNER_LIST* owner_list_p;

    owner_list_p = list_owner_head;
    while (owner_list_p != NULL)
    {
        if ((owner_list_p->list_app_id == list_app_id) && (owner_list_p->list_no == list_no))
        {
            return owner_list_p->owner_head;
            break;
        }
        owner_list_p = owner_list_p->next;
    }

    return NULL;
}

static void set_group_DataValidFlag(u_short dev_addr, u_char group)
{
    int     i;
    u_int   index;
    struct  GROUP_DATA* group_p;

    index = dev_addr * 0x10000 + group * 0x100;
    group_p = searchGroup(index);
    if (group_p != NULL)
    {
        for (i = 0; i < group_p->element_num; i++)
        {
            if (group_p->element[i]->actual_value.flag == CM_YES)
            {
                switch (group_p->element[i]->actual_value.gdd[0])
                {
                case 18:
                case 19:
                case 203:
                case 204:
                    group_p->element[i]->actual_value.gid[0] &= 0x7f;
                    break;
                case 12:
                case 205:
                    group_p->element[i]->actual_value.gid[0] &= 0xf8;
                    break;
                case 201:
                    group_p->element[i]->actual_value.gid[4] &= 0x7f;
                    break;
                case 202:
                case 207:
                    group_p->element[i]->actual_value.gid[3] &= 0x7f;
                    break;
                default:
                    break;
                }
            }
            group_p->element[i]->QDS &= (~IV);
        }
    }

    return;
}

static void clear_group_DataValidFlag(u_short dev_addr, u_char group)
{
    int     i;
    u_int   index;
    struct  GROUP_DATA* group_p;

    index = dev_addr * 0x10000 + group * 0x100;
    group_p = searchGroup(index);
    if (group_p != NULL)
    {
        for (i = 0; i < group_p->element_num; i++)
        {
            if (group_p->element[i]->actual_value.flag == CM_YES)
            {
                switch (group_p->element[i]->actual_value.gdd[0])
                {
                case 18:
                case 19:
                case 203:
                case 204:
                    group_p->element[i]->actual_value.gid[0] |= 0x80;
                    break;
                case 12:
                case 205:
                    group_p->element[i]->actual_value.gid[0] |= 0x02;
                    break;
                case 201:
                    group_p->element[i]->actual_value.gid[4] |= 0x80;
                    break;
                case 202:
                case 207:
                    group_p->element[i]->actual_value.gid[3] |= 0x80;
                    break;
                default:
                    break;
                }
            }
            group_p->element[i]->QDS = 0x00 | IV;
        }
    }
    return;
}

extern void set_dev_DataValidFlag(u_short dev_addr)
{
    int     i;
    struct  DEV_DATA* dev_p;

    dev_p = searchDev(dev_addr * 0x10000);
    if (dev_p != NULL)
    {
        for (i = 0; i < dev_p->group_num; i++)
        {
            /*	if(strcmp(dev_p->group_data[i]->description,"动作元件")==0)*/
            {
                set_group_DataValidFlag(dev_addr, dev_p->group_data[i]->group_no);
            }
        }
    }
    return;
}

extern void clear_dev_DataValidFlag(u_short dev_addr)
{
    int     i;
    struct  DEV_DATA* dev_p;

    dev_p = searchDev(dev_addr * 0x10000);
    if (dev_p != NULL)
    {
        for (i = 0; i < dev_p->group_num; i++)
        {
            clear_group_DataValidFlag(dev_addr, dev_p->group_data[i]->group_no);
        }
    }

    return;
}

extern  void send_dev_stat_msg(u_short dev_addr, u_char stat)
{
    struct  RDB_REG_STRUCT* rhp;
    u_char  send_buf[200];
    struct  RDB_RESP_DATA* resp_data;
    struct  SOFT_BUS_HEAD* send_data;
    u_int   app_id, task_id, return_id;
    int     no;
    u_char  state;
    int     errorno;

    resp_data = ((struct RDB_RESP_DATA*)&send_buf[SOFT_BUS_HEAD_LEN]);

    rhp = reg_dev_sta_head;
    while (rhp != NULL)
    {
        app_id = rhp->app_id;
        task_id = rhp->task_id;
        return_id = rhp->return_id;
        resp_data->result = HTONL(0);
        resp_data->interface_id = HTONL(RDB_PROC_DEV_STA_MSG);
        resp_data->resp.dev_sta_msg.return_id = HTONL(return_id);
        resp_data->resp.dev_sta_msg.devs_sta.num = HTONL(1);
        resp_data->resp.dev_sta_msg.devs_sta.dev_sta[0].dev_addr = HTONS(dev_addr);

        no = search_no_in_dev_tab(dev_addr);
        if (no < 0)
        {
#ifdef _MDL_RDB_DEBUG_
            Rdb_printf("[send_dev_stat_msg]: can't find device[%d]", dev_addr);
#endif
            return;
        }
        resp_data->resp.dev_sta_msg.devs_sta.dev_sta[0].dev_no = HTONS(no);

        if (no < SYS_DEV_NUM)
        {
            if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
            {
                state = Rdb_database_p->dev_sta_b[no];
            }
            else
            {
                state = Rdb_database_p->dev_sta[no];
            }
        }
        else
        {
            return;
        }
        resp_data->resp.dev_sta_msg.devs_sta.dev_sta[0].state = state;

        send_data = (struct SOFT_BUS_HEAD*)send_buf;
        send_data->first_tag = 0x68686868;
        send_data->length = SOFT_BUS_HEAD_LEN - SOFT_BUS_TAG_LEN + sizeof(struct DEV_STA_MSG_RESP) + RESP_HEAD_LEN;                            /*数据长度，下面数据的长度*/
        send_data->second_tag = 0x68686868;
        send_data->service_type = 1;

        send_data->source_app_id = RDB_APP_ID;                /*源组件的ID*/
        send_data->source_task_id = 0;                        /*数据源任务ID*/
        send_data->invoke_id = 0;                             /*无效*/
        send_data->destination.app_id = app_id;
        send_data->destination_task_id = task_id;             /*目的任务ID*/
        send_data->event_id = 0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
        send_data->user_id = 0;                               /*用户自用，会在返回报文中原样返回*/
        send_data->reserval = 0;                              /*保留,将来使用*/

        if (SBA_send((struct  SOFT_BUS_HEAD*)send_buf, &errorno) < 0)
        {
            Rdb_printf("RDB send err");
        }

        rhp = rhp->next;
    }
    return;
}

void save_dev_run_sta(void)
{
    FILE* fp;
    int     n;
    char    filename[64];

    if (dev_tab_ptr == NULL)
    {
        return;
    }

    sprintf(filename, "%s/%s", SYS_CCU_PATH, SYS_DEVSTAT_FILE_NAME);
    fp = fopen(filename, "w");
    if (fp != NULL)
    {
        fprintf(fp, "装置数目＝%d\n", dev_tab_ptr->dev_num);

        for (n = 0; n < dev_tab_ptr->dev_num; n++)
        {
            fprintf(fp, "dev%d=%d\n", dev_tab_ptr->dev[n].addr, Rdb_database_p->dev_sta[n] & 0x0f);
        }
        fclose(fp);
    }
    else
    {
        fclose(fp);
        Rdb_printf("write file %s fail!", filename);
    }
}

static  void init_dev_run_sta(void)
{
    int     n;
    int     num;
    struct  SYS_STRSTREAM* strp;
    int     temp[4];
    u_short addr;
    u_char  state;
    char    filename[64];

    if (dev_tab_ptr == NULL)
    {
        return;
    }

    sprintf(filename, "%s/%s", SYS_CCU_PATH, SYS_DEVSTAT_FILE_NAME);
    strp = sys_openstream(filename, "r+");
    if (strp != NULL)
    {
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]), "装置数目＝%d", &num);
        if (num != dev_tab_ptr->dev_num)
        {
            save_dev_run_sta();
            return;
        }
        for (n = 0; n < num; n++)
        {
            sys_strseeknext(strp);
            sscanf(&(strp->buf[strp->pos]), "dev%d=%d", &(temp[0]), &(temp[1]));
            addr = (u_short)(temp[0]);
            state = (u_char)(temp[1]);
            if (addr != dev_tab_ptr->dev[n].addr)
            {
                save_dev_run_sta();
                return;
            }
            if (state > 3)
            {
                save_dev_run_sta();
                return;
            }

            Rdb_database_p->dev_sta[n] = Rdb_database_p->dev_sta[n] & 0xf0;
            Rdb_database_p->dev_sta[n] = Rdb_database_p->dev_sta[n] | state;
            Rdb_database_p->dev_sta_b[n] = Rdb_database_p->dev_sta[n];
        }
        sys_strclose(strp);
    }
    else
    {
        save_dev_run_sta();
    }
}


/*******************************************************************************
* Description: 获取条目属性描述
* RETURNS:
*/
extern int mdl_rdb_get_item_prop(u_short addr, u_char group_no, u_char entry_no, char* back_msg)
{
    int     i, j;
    u_int   index;
    struct  DEV_DATA* dev_p;
    struct  GROUP_DATA* group_p;
    struct  ELEMENT* entry_p;
    char  	string[200];
    struct  GDD_DATA* gdd_p;

    index = ((u_int)(addr) * 0x10000) + (u_int)(group_no) * 0x100 + entry_no;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        sprintf(back_msg, "找不到装置:[%d]\n", addr);
        return -1;
    }

    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        sprintf(back_msg, "找不到对应组：装置地址[%d] 组[%d]\n", addr, group_no);
        return -1;
    }

    if (entry_no == 0)				/*请求组得属性*/
    {
        j = 0;
        j += sprintf(&(back_msg[j]), "---------------[%d,%d,%d]-----------------\n", addr, group_no, entry_no);
        j += sprintf(&(back_msg[j]), "描述  :%s\n", group_p->description);
        j += sprintf(&(back_msg[j]), "条目数:%d\n", group_p->element_num);
        j += sprintf(&(back_msg[j]), "组类型:%s\n", group_type_decs[group_p->type]);
        j += sprintf(&(back_msg[j]), "CPU号 :%d\n", group_p->cpu_no + 1);
        j += sprintf(&(back_msg[j]), "原组号:%d\n", group_p->group_no_old);
        if (group_p->trans_flag == CM_YES)
        {
            j += sprintf(&(back_msg[j]), "转发  :是\n");
        }
        else
        {
            j += sprintf(&(back_msg[j]), "转发  :否\n");
        }
        j += sprintf(&(back_msg[j]), "------------------------------------------\n");
        return 0;
    }
    else
    {
        entry_p = searchEntry(index);
        if (entry_p == NULL)
        {
            sprintf(back_msg, "找不到对应条目：装置地址[%d] 组号[%d] 条目号[%d]\n", addr, group_no, entry_no);
            return -1;
        }

        j = 0;
        j += sprintf(&(back_msg[j]), "---------------[%d,%d,%d]-----------------\n", addr, group_no, entry_no);
        j += sprintf(&(back_msg[j]), "FUN   :%d\n", entry_p->fun);
        j += sprintf(&(back_msg[j]), "INF   :%d\n", entry_p->inf);
        j += sprintf(&(back_msg[j]), "CPU号 :%d\n", entry_p->cpu_no);
        memcpy(string, &(entry_p->description.gid[0]), entry_p->description.gdd[1]);
        string[entry_p->description.gdd[1]] = '\0';
        j += sprintf(&(back_msg[j]), "描述  :%s\n", string);
        j += sprintf(&(back_msg[j]), "实际值:GDD[%d,%d,%d],", entry_p->actual_value.gdd[0], entry_p->actual_value.gdd[1], entry_p->actual_value.gdd[2]);
        j += sprintf(&(back_msg[j]), "GID[");
        for (i = 0; i < entry_p->actual_value.gdd[1] * entry_p->actual_value.gdd[2]; i++)
        {
            j += sprintf(&(back_msg[j]), "%d,", entry_p->actual_value.gid[i]);
        }
        j--;
        j += sprintf(&(back_msg[j]), "]\n");
        j += sprintf(&(back_msg[j]), "品质  :0x%x\n", entry_p->QDS);

        gdd_p = entry_p->gdd_data_head;
        while (gdd_p != NULL)
        {
            switch (gdd_p->kod)
            {
            case 2:
                sprintf(string, "缺省值");
                break;
            case 3:
                sprintf(string, "量程  ");
                break;
            case 5:
                sprintf(string, "精度  ");
                break;
            case 6:
                sprintf(string, "因子  ");
                break;
            case 7:
                sprintf(string, "参比 ");
                break;
            case 9:
                sprintf(string, "量纲  ");
                break;
            default:
                sprintf(string, "其他%2d", gdd_p->kod);
                break;
            }
            j += sprintf(&(back_msg[j]), "%s:", string);
            j += sprintf(&(back_msg[j]), "GDD[%d,%d,%d],", gdd_p->gdd[0], gdd_p->gdd[1], gdd_p->gdd[2]);
            if (gdd_p->gdd[0] != 0)
            {
                j += sprintf(&(back_msg[j]), "GID[");
                if (gdd_p->gdd[0] == 2)
                {
                    for (i = 0; i < gdd_p->gdd[1] / 8; i++)
                    {
                        j += sprintf(&(back_msg[j]), "%d,", gdd_p->gid[i]);
                    }
                }
                else
                {
                    for (i = 0; i < gdd_p->gdd[1] * gdd_p->gdd[2]; i++)
                    {
                        j += sprintf(&(back_msg[j]), "%d,", gdd_p->gid[i]);
                    }
                }
                if (gdd_p->gdd[1] > 0)
                {
                    j--;
                }
                j += sprintf(&(back_msg[j]), "]");
                j += sprintf(&(back_msg[j]), "\n");
            }
            gdd_p = gdd_p->next;
        }

        if (entry_p->manual_flag == CM_YES)
        {
            j += sprintf(&(back_msg[j]), "人工置数:是\n");
        }
        else
        {
            j += sprintf(&(back_msg[j]), "人工置数:否\n");
        }
        j += sprintf(&(back_msg[j]), "------------------------------------------\n");
        return 0;
    }

    return 0;
}
/*******************************************************************************
* Description: 获取条目描述
* RETURNS:
*/
extern int mdl_rdb_get_item_desc(u_short addr, u_char group_no, u_char entry_no, u_char max_len, char* back_msg)
{
    //int     i,j;
    u_int   index;
    struct  DEV_DATA* dev_p;
    struct  GROUP_DATA* group_p;
    struct  ELEMENT* entry_p;
    char  string[200];

    index = ((u_int)(addr) * 0x10000) + (u_int)(group_no) * 0x100 + entry_no;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        sprintf(back_msg, "can't find device:装置地址[%d]\n", addr);
        return -1;
    }

    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        sprintf(back_msg, "找不到对应组：装置地址[%d] 组[%d]\n", addr, group_no);
        return -1;
    }

    if (entry_no == 0)				/*请求组得属性*/
    {
        if (strlen(group_p->description) >= max_len)
        {
            memcpy(back_msg, group_p->description, max_len - 1);
            back_msg[max_len - 1] = '\0';
        }
        else
        {
            strcpy(back_msg, group_p->description);
        }
        return 0;
    }
    else
    {
        entry_p = searchEntry(index);
        if (entry_p == NULL)
        {
            sprintf(back_msg, "找不到对应条目：装置地址[%d] 组号[%d] 条目号[%d]\n", addr, group_no, entry_no);
            return -1;
        }
        memcpy(string, &(entry_p->description.gid[0]), entry_p->description.gdd[1]);
        string[entry_p->description.gdd[1]] = '\0';
        if (strlen(string) >= max_len)
        {
            memcpy(back_msg, string, max_len - 1);
            back_msg[max_len - 1] = '\0';
        }
        else
        {
            strcpy(back_msg, string);
        }
        return 0;
    }
    return 0;
}

extern int mdl_rdb_find_orgin_group(u_short dev_addr, u_char map_group, u_char* cpu_no, u_char* orgin_group)
{
    struct  GROUP_DATA* group_p;
    u_int   index;

    index = ((u_int)(dev_addr) * 0x10000) + (u_int)(map_group) * 0x100;
    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        return -1;
    }
    *cpu_no = group_p->cpu_no;
    *orgin_group = group_p->group_no_old;
    return 0;
}

extern int mdl_rdb_find_map_group(u_short dev_addr, u_char cpu_no, u_char orgin_group, u_char* map_group)
{
    int     i;
    u_int   index;
    struct  DEV_DATA* dev_p;

    index = ((u_int)(dev_addr) * 0x10000);
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        Rdb_printf("can't find device[%d]", dev_addr);
        return -1;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if ((dev_p->group_data[i]->cpu_no == cpu_no) && (dev_p->group_data[i]->group_no_old == orgin_group))
        {
            *map_group = dev_p->group_data[i]->group_no;
            return 0;
        }
    }

    return -1;
}

/*---------规约模块读取遥测,遥信组号,个数等信息 ------------*/
int rdb_proc_get_protocol_infor(
    u_short dev_addr, 		/*装置地址*/
    const char* key_name, 	/*关键字: 遥测，遥信等*/
    u_char* p_ret_num, 		/*读取的组个数*/
    u_char* p_ret_group,		/*具体每组的组号*/
    u_char* p_ret_entry,		/*具体每组条目的个数*/
    u_char default_group,	/*若读取不成功, 默认组号*/
    u_int max_ret_num		/*最大返回长度，防止越限*/
)
{
    u_char  ret = 0;
    u_int   i, index;
    struct  DEV_DATA* dev_p;

    index = dev_addr << 16;
    dev_p = searchDev(index);
    if (NULL == dev_p)
    {
        *p_ret_num = 1;
        *p_ret_group = default_group;
        *p_ret_entry = 1;
        return CM_ERROR;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if (0 == strcmp(dev_p->group_data[i]->description, key_name))
        {
            if (ret >= max_ret_num)
            {
                *p_ret_num = ret;
                return CM_OK;
            }
            p_ret_group[ret] = dev_p->group_data[i]->group_no;
            p_ret_entry[ret++] = dev_p->group_data[i]->element_num;
        }
    }

    *p_ret_num = ret;
    if (0 == ret)
    {
        *p_ret_num = 1;
        *p_ret_group = default_group;
        *p_ret_entry = 1;
        return CM_ERROR;
    }

    return CM_OK;
}

int rdb_get_dev_group(u_short dev_addr, 		/*装置地址*/
    const char* key_name, 	/*关键字: 遥测，遥信等*/
    struct  GROUP_DATA** pRetgroup,		/*具体每组的组号*/
    u_int max_ret_num		/*最大返回长度，防止越限*/
)
{
    u_char  ret = 0;
    u_int   i, index;
    struct  DEV_DATA* dev_p;

    index = dev_addr << 16;
    dev_p = searchDev(index);
    if (NULL == dev_p)
    {
        return ret;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if (0 == strcmp(dev_p->group_data[i]->description, key_name))
        {
            if (ret >= max_ret_num)
            {
                return ret;
            }
            pRetgroup[ret++] = dev_p->group_data[i];
        }
    }
    return ret;
}
/*------------------------------------------------------------------------------------*/

static  void  register_cmd_id(u_int app_id, u_int task_id, u_int cmd_id)
{
    struct  CMD_ID_CHAIN* rhp, * rhp_last;

    //taskLock();
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);
    rhp = Rdb_database_p->cmd_id_head;
    while (rhp != NULL)
    {
        if (rhp->cmd_id == cmd_id)
        {
            rhp->app_id = app_id;
            rhp->task_id = task_id;
            //taskUnlock();
            sys_sem_give(&(Rdb_database_p->database_sem));
            return;
        }
        rhp = rhp->next;
    }

    rhp = (struct CMD_ID_CHAIN*)malloc(sizeof(struct CMD_ID_CHAIN));
    if (rhp == NULL)
    {
        Rdb_printf("[register_cmd_id]: malloc fail !");
        //taskUnlock();
        sys_sem_give(&(Rdb_database_p->database_sem));
        return;
    }
    rhp->next = NULL;
    rhp->app_id = app_id;
    rhp->task_id = task_id;
    rhp->cmd_id = cmd_id;
    if (Rdb_database_p->cmd_id_head == NULL)
    {
        Rdb_database_p->cmd_id_head = rhp;
    }
    else
    {
        rhp_last = Rdb_database_p->cmd_id_head;
        while (rhp_last->next != NULL)
        {
            rhp_last = rhp_last->next;
        }
        rhp_last->next = rhp;
    }

    //taskUnlock();
    sys_sem_give(&(Rdb_database_p->database_sem));
}

static  struct  CMD_ID_CHAIN* search_cmd_id(u_int cmd_id)
{
    struct  CMD_ID_CHAIN* rhp;

    rhp = Rdb_database_p->cmd_id_head;
    while (rhp != NULL)
    {
        if (rhp->cmd_id == cmd_id) return rhp;
        rhp = rhp->next;
    }

    return NULL;
}

extern  int send_msg_to_caller(u_int  cmd_id, u_char* buf, u_int  length)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN + 150];
    struct  SOFT_BUS_HEAD* send_data;
    struct  CMD_ID_CHAIN* rhp;
    int     errorno;

    if ((length) > RDB_NET_MAX_MSG_LEN) return -1;

    send_data = (struct SOFT_BUS_HEAD*)send_buf;
    send_data->first_tag = 0x68686868;
    send_data->length = SOFT_BUS_HEAD_LEN - SOFT_BUS_TAG_LEN + length;                            /*数据长度，下面数据的长度*/
    send_data->second_tag = 0x68686868;
    send_data->service_type = 1;

    send_data->source_app_id = RDB_APP_ID;                /*源组件的ID*/
    send_data->source_task_id = 0;                        /*数据源任务ID*/
    send_data->invoke_id = 0;                             /*无效*/
    send_data->event_id = 0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
    send_data->user_id = 0;                               /*用户自用，会在返回报文中原样返回*/
    send_data->reserval = 0;                              /*保留,将来使用*/

    memcpy(send_buf + SOFT_BUS_HEAD_LEN, buf, length);

    rhp = search_cmd_id(cmd_id);
    if (rhp != NULL)
    {
        send_data->destination.app_id = rhp->app_id;
        send_data->destination_task_id = rhp->task_id;             /*目的任务ID*/

        if (SBA_send((struct  SOFT_BUS_HEAD*)send_buf, &errorno) < 0)
        {
            Rdb_printf("RDB-send_msg_to_dev");
            return -1;
        }
        return 0;
    }
    else
    {
        Rdb_printf("send_msg_to_caller no cmd_id:0x%x", cmd_id);
        return -1;
    }

    return 0;
}

extern int rdb_check_ykbs
(
    /*in*/u_int     appid,               			/*遥控源的appid*/
    /*in*/u_int     yk_index,
    /*in*/u_char    type											/*0:分  1：合*/
)
{
    struct  ELEMENT* entry_p;
    struct  YK_RULE* rule_p;
    u_int   yx_index;

    entry_p = searchEntry(yk_index);
    if (entry_p == NULL)
    {
        Rdb_printf("[rdb_check_ykbs]:can't find remote control object !");
        return -1;
    }

    if (type == 0)
    {
        rule_p = entry_p->off_rule;
    }
    else
    {
        rule_p = entry_p->on_rule;
    }

    while (rule_p != NULL)
    {
        if (rule_p->app_id == appid)
        {
            yx_index = rule_p->index;
            entry_p = searchEntry(yx_index);
            if (entry_p == NULL)
            {
                if (rule_p->condition & 0x80)			/*无效不闭锁*/
                {
                    return 0;
                }
                else
                {
                    return -1;
                }
            }
            else
            {
                if (entry_p->done_flag == CM_NO)
                {
                    if (rule_p->condition & 0x80)			/*无效不闭锁*/
                    {
                        return 0;
                    }
                    else
                    {
                        return -1;
                    }
                }
                else
                {
                    if ((entry_p->actual_value.gdd[0] != 18) && (entry_p->actual_value.gdd[0] != 19))
                    {
                        if (rule_p->condition & 0x80)			/*无效不闭锁*/
                        {
                            return 0;
                        }
                        else
                        {
                            return -1;
                        }
                    }
                    else
                    {
                        if (entry_p->actual_value.gid == NULL)
                        {
                            if (rule_p->condition & 0x80)			/*无效不闭锁*/
                            {
                                return 0;
                            }
                            else
                            {
                                return -1;
                            }
                        }
                        else
                        {
                            if (entry_p->actual_value.gid[0] & 0x80)
                            {
                                if (rule_p->condition & 0x80)			/*无效不闭锁*/
                                {
                                    return 0;
                                }
                                else
                                {
                                    return -1;
                                }
                            }
                            else
                            {
                                if (rule_p->condition & 0x01)			/*遥信合闭锁*/
                                {
                                    if ((entry_p->actual_value.gid[0] & 0x03) == 0x02)
                                    {
                                        return -1;
                                    }
                                    else if ((entry_p->actual_value.gid[0] & 0x03) == 0x01)
                                    {
                                        return 0;
                                    }
                                    else
                                    {
                                        if (rule_p->condition & 0x80)			/*无效不闭锁*/
                                        {
                                            return 0;
                                        }
                                        else
                                        {
                                            return -1;
                                        }
                                    }
                                }
                                else														/*遥信分闭锁*/
                                {
                                    if ((entry_p->actual_value.gid[0] & 0x03) == 0x01)
                                    {
                                        return -1;
                                    }
                                    else if ((entry_p->actual_value.gid[0] & 0x03) == 0x02)
                                    {
                                        return 0;
                                    }
                                    else
                                    {
                                        if (rule_p->condition & 0x80)			/*无效不闭锁*/
                                        {
                                            return 0;
                                        }
                                        else
                                        {
                                            return -1;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        rule_p = rule_p->next;
    }

    return 0;
}



/*****************************本地接口函数*************************************/

/*******************************************************************************
* Description: 读遥信
* RETURNS:
*/
extern int rdb_proc_readYX2
(
    /*in*/u_int   appid,                      /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*out*/u_int* back_num,                  /*返回条目数目*/
    /*out*/u_char* data
)
{
    struct  LIST* list_p;
    int     i;
    int     n;

    *back_num = 0;
    list_p = rdb_proc_search_list(appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }
    else
    {
        if (begin_no >= list_p->entry_num)
        {
            Rdb_printf("ERR:param of API (rdb_proc_readYX) ! begin_no=%d,entry_num=%d  ", begin_no, list_p->entry_num);
            return -1;
        }
        if ((begin_no + num) > list_p->entry_num)
        {
            n = list_p->entry_num;
        }
        else
        {
            n = begin_no + num;
        }

        for (i = begin_no; i < n; i++)
        {
            if (list_p->entry[i] == NULL)        /*无引用*/
            {
                data[i - begin_no] = 0;
            }
            else
            {
                if (list_p->entry[i]->done_flag == CM_NO)
                {
                    data[i - begin_no] = 0x81;
                }
                else
                {
                    data[i - begin_no] = list_p->entry[i]->actual_value.gid[0];
                }
            }
        }
        *back_num = n - begin_no;
    }
    return 0;
}

/*******************************************************************************
* Description: 读遥测
* RETURNS:
*/
extern int rdb_proc_readYC2
(
    /*in*/u_int   appid,                      /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*out*/u_int* back_num,                  /*返回条目数目*/
    /*out*/u_short* data
)
{
    struct  LIST* list_p;
    int     i;
    int     n;

    *back_num = 0;
    list_p = rdb_proc_search_list(appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }
    else
    {
        if (begin_no >= list_p->entry_num)
        {
            Rdb_printf("ERR:param of API (rdb_proc_readYC)! begin_no=%d,entry_num=%d", begin_no, list_p->entry_num);
            return -1;
        }
        if ((begin_no + num) > list_p->entry_num)
        {
            n = list_p->entry_num;
        }
        else
        {
            n = begin_no + num;
        }
        for (i = begin_no; i < n; i++)
        {
            if (list_p->entry[i] == NULL)        /*无引用*/
            {
                data[i - begin_no] = 0;
            }
            else
            {
                if (list_p->entry[i]->done_flag == CM_NO)
                {
                    data[i - begin_no] = 0x0002;
                }
                else
                {
                    if (list_p->entry[i]->actual_value.gdd[0] == 7)
                    {
                        data[i - begin_no] = 0x0002;
                    }
                    else if (list_p->entry[i]->actual_value.gdd[0] == 12)
                    {
                        data[i - begin_no] = (u_short)(list_p->entry[i]->actual_value.gid[0]) + (u_short)(list_p->entry[i]->actual_value.gid[1]) * 256;
                    }
                    else
                    {
                        data[i - begin_no] = 0x0002;
                    }
                }
            }
        }
        *back_num = n - begin_no;
    }
    return 0;
}


/*******************************************************************************
* Description: 读遥脉
* RETURNS:
*/
extern int rdb_proc_readYM2
(
    /*in*/u_int   appid,                      /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*out*/u_int* back_num,                  /*返回条目数目*/
    /*out*/u_char* data
)
{
    struct  LIST* list_p;
    int     i;
    int     n;

    *back_num = 0;
    list_p = rdb_proc_search_list(appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }
    else
    {
        if (begin_no >= list_p->entry_num)
        {
            Rdb_printf("begin is over range   begin_no=%d,entry_num=%d", begin_no, list_p->entry_num);
            return -1;
        }
        if ((begin_no + num) > list_p->entry_num)
        {
            n = list_p->entry_num;
        }
        else
        {
            n = begin_no + num;
        }

        for (i = begin_no; i < n; i++)
        {
            int iMp = (i - begin_no) * 5;
            if (list_p->entry[i] == NULL)        /*无引用*/
            {
                data[iMp] = 0;
                data[iMp + 1] = 0;
                data[iMp + 2] = 0;
                data[iMp + 3] = 0;
                data[iMp + 4] = 0x80;
            }
            else
            {
                if (list_p->entry[i]->done_flag == CM_NO)
                {
                    data[iMp] = 0;
                    data[iMp + 1] = 0;
                    data[iMp + 2] = 0;
                    data[iMp + 3] = 0;
                    data[iMp + 4] = 0x80;
                }
                else
                {
                    if (list_p->entry[i]->actual_value.gdd[0] != 201)
                    {
                        data[iMp] = 0;
                        data[iMp + 1] = 0;
                        data[iMp + 2] = 0;
                        data[iMp + 3] = 0;
                        data[iMp + 4] = 0x80;
                    }
                    else
                    {
                        //data[iMp]=list_p->entry[i]->actual_value.gid[0];
                        //data[iMp+1]=list_p->entry[i]->actual_value.gid[1];
                        //data[iMp+2]=list_p->entry[i]->actual_value.gid[2];
                        //data[iMp+3]=list_p->entry[i]->actual_value.gid[3];
                        //data[iMp+4]=list_p->entry[i]->actual_value.gid[4];
                        memcpy(data + iMp, list_p->entry[i]->actual_value.gid, 5);
                    }
                }
            }
        }
        *back_num = n - begin_no;
    }

    return 0;
}

/*******************************************************************************
* Description: 读遥步
* RETURNS:
*/
extern int rdb_proc_readYP2
(
    /*in*/u_int   appid,                      /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*out*/u_int* back_num,                  /*返回条目数目*/
    /*out*/u_char* data
)
{
    struct  LIST* list_p;
    int     i;
    int     n;

    *back_num = 0;
    list_p = rdb_proc_search_list(appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }
    else
    {
        if (begin_no >= list_p->entry_num)
        {
            Rdb_printf("ERR:param of API (rdb_proc_readYP)! begin_no=%d,entry_num=%d  ", begin_no, list_p->entry_num);
            return -1;
        }
        if ((begin_no + num) > list_p->entry_num)
        {
            n = list_p->entry_num;
        }
        else
        {
            n = begin_no + num;
        }

        for (i = begin_no; i < n; i++)
        {
            if (list_p->entry[i] == NULL)        /*无引用*/
            {
                data[i - begin_no] = 0;
            }
            else
            {
                if (list_p->entry[i]->done_flag == CM_NO)
                {
                    data[i - begin_no] = 0x80;
                }
                else
                {
                    data[i - begin_no] = (list_p->entry[i]->actual_value.gid[1] & 0x0f) + (((list_p->entry[i]->actual_value.gid[1] / 16))) * 10;
                }
            }
        }
        *back_num = n - begin_no;
    }
    return 0;
}

/*******************************************************************************
* Description: 读遥测(按浮点)
* RETURNS:
*/
extern int rdb_proc_readYC_float2
(
    /*in*/u_int   appid,                      /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*out*/u_int* back_num,                  /*返回条目数目*/
    /*out*/float* data,
    /*out*/u_char* quality										/*品质描述*/
)
{
    struct  LIST* list_p;
    int     i;
    int     n;
    short   short_temp;
    float   float_temp;
    u_char  qa;

    *back_num = 0;
    list_p = rdb_proc_search_list(appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }
    else
    {
        if (begin_no >= list_p->entry_num)
        {
            Rdb_printf("ERR:param of API (rdb_proc_readYC_float)! begin_no=%d,entry_num=%d", begin_no, list_p->entry_num);
            return -1;
        }
        if ((begin_no + num) > list_p->entry_num)
        {
            n = list_p->entry_num;
        }
        else
        {
            n = begin_no + num;
        }

        for (i = begin_no; i < n; i++)
        {
            if (list_p->entry[i] == NULL)        /*无引用*/
            {
                data[i - begin_no] = 0.0;
                quality[i - begin_no] = 0 | IV;		/*无效*/
            }
            else
            {
                if (list_p->entry[i]->done_flag == CM_NO)
                {
                    data[i - begin_no] = 0.0;
                    quality[i - begin_no] = 0 | IV;		/*无效*/
                }
                else
                {
                    if (list_p->entry[i]->actual_value.gdd[0] == 12)
                    {
                        short_temp = list_p->entry[i]->actual_value.gid[1];
                        short_temp = (short_temp << 8) + list_p->entry[i]->actual_value.gid[0];
                        qa = (LSB(short_temp)) & 0X07;
                        quality[i - begin_no] = 0;
                        if (qa & 0x01)			/*溢出*/
                        {
                            quality[i - begin_no] |= OV;
                        }
                        if (qa & 0x02)			/*无效*/
                        {
                            quality[i - begin_no] |= IV;
                        }
                        short_temp = short_temp >> 3;
                        float_temp = (float)(short_temp);

                        if (list_p->k_flag != 0)
                        {
                            //系数的处理放到协议里
                            //list_p->k_p[i].b = 0.0;
                            //list_p->k_p[i].k = 1.0;
                            data[i - begin_no] = list_p->k_p[i].b + float_temp * list_p->k_p[i].k;
                        }
                        else
                        {
                            data[i - begin_no] = float_temp;
                        }
                    }
                    else if (list_p->entry[i]->actual_value.gdd[0] == 7)
                    {
                        memcpy(&float_temp, list_p->entry[i]->actual_value.gid, 4);
                        if (list_p->k_flag != 0)
                        {
                            //系数的处理放到协议里
                            //list_p->k_p[i].b = 0.0;
                            //list_p->k_p[i].k = 1.0;
                            data[i - begin_no] = list_p->k_p[i].b + float_temp * list_p->k_p[i].k;
                        }
                        else
                        {
                            data[i - begin_no] = float_temp;
                        }

                        quality[i - begin_no] = list_p->entry[i]->QDS;
                    }
                    else
                    {
                        data[i - begin_no] = 0.0;
                        quality[i - begin_no] = 0 | IV;		/*无效*/
                    }
                }
            }
        }
        *back_num = n - begin_no;
    }
    return 0;
}


/*******************************************************************************
* Description: 读遥测(按浮点)
* RETURNS:
*/
extern int rdb_proc_readYC_float3
(
    /*in*/u_int   appid,                      /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*out*/u_int* back_num,                  /*返回条目数目*/
    /*out*/u_char* data
)
{
    struct  LIST* list_p;
    int     i;
    int     n;
    short   short_temp;
    float   float_temp, * data_p;
    union   UINT_FLOAT uint_float;
    u_char* quality;
    u_char  qa;

    *back_num = 0;
    list_p = rdb_proc_search_list(appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }
    else
    {
        if (begin_no >= list_p->entry_num)
        {
            Rdb_printf("ERR:param of API (rdb_proc_readYC_float)! begin_no=%d,entry_num=%d", begin_no, list_p->entry_num);
            return -1;
        }
        if ((begin_no + num) > list_p->entry_num)
        {
            n = list_p->entry_num;
        }
        else
        {
            n = begin_no + num;
        }

        *back_num = n - begin_no;

        quality = data + (*back_num) * 4;
        data_p = (float*)data;
        for (i = begin_no; i < n; i++)
        {
            if (list_p->entry[i] == NULL)        /*无引用*/
            {
                data_p[i - begin_no] = 0.0;
                quality[i - begin_no] = 0 | IV;		/*无效*/
            }
            else
            {
                if (list_p->entry[i]->done_flag == CM_NO)
                {
                    data_p[i - begin_no] = 0.0;
                    quality[i - begin_no] = 0 | IV;		/*无效*/
                }
                else
                {
                    if (list_p->entry[i]->actual_value.gdd[0] == 12)
                    {
                        short_temp = (short)(list_p->entry[i]->actual_value.gid[0]) + (u_short)(list_p->entry[i]->actual_value.gid[1]) * 256;
                        qa = (LSB(short_temp)) & 0X07;
                        quality[i - begin_no] = 0;
                        if (qa & 0x01)			/*溢出*/
                        {
                            quality[i - begin_no] |= OV;
                        }
                        if (qa & 0x02)			/*无效*/
                        {
                            quality[i - begin_no] |= IV;
                        }
                        short_temp = short_temp >> 3;
                        float_temp = (float)short_temp;

                        data_p[i - begin_no] = float_temp;

                    }
                    else if (list_p->entry[i]->actual_value.gdd[0] == 7)
                    {
                        uint_float.uint_val = (u_int)(list_p->entry[i]->actual_value.gid[0]) + (u_int)(list_p->entry[i]->actual_value.gid[1]) * 256 + (u_int)(list_p->entry[i]->actual_value.gid[2]) * 256 * 256 + (u_int)(list_p->entry[i]->actual_value.gid[3]) * 256 * 256 * 256;
                        float_temp = uint_float.float_val;
                        data_p[i - begin_no] = float_temp;

                        quality[i - begin_no] = list_p->entry[i]->QDS;
                    }
                    else
                    {
                        data_p[i - begin_no] = 0.0;
                        quality[i - begin_no] = 0 | IV;		/*无效*/
                    }
                }
            }
        }
    }

    return 0;
}

/*******************************************************************************
* Description: 读取引用表的引用条目数目
* RETURNS:
*/
extern int rdb_proc_get_list_num2
(
    /*in*/u_int   app_id,                     /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*out*/u_short* num                     /*引用表条目数*/
)
{
    struct  LIST* list_p;

    list_p = rdb_proc_search_list(app_id, list_no);
    if (list_p == NULL)
    {
        *num = 0;
        return -1;
    }
    *num = list_p->entry_num;
    return 0;
}

/*******************************************************************************
* Description: 按引用表读
* RETURNS:
*/
extern int rdb_proc_read_list2
(
    /*in*/u_int   app_id,                     /*规约的APP_ID*/
    /*in*/u_int   list_no,                    /*引用表号*/
    /*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
    /*in*/u_int   num,                        /*读取数目*/
    /*in*/u_char  kod,
    /*in*/u_short len,
    /*out*/u_char* data
)
{
    struct  LIST* list_p;
    struct  INDEX_GDD_DATA* data_p;
    struct  GDD_DATA* gdd_data_p;
    int     i;
    u_char* deptr;
    int     x;
    u_int   width, mytemp;
    u_int   number;
    u_char  flag;

    if (SOFT_BUS_HEAD_LEN + sizeof(struct READ_LIST_RESP) + RESP_HEAD_LEN > len)
    {
        return -1;
    }

    data_p = (struct INDEX_GDD_DATA*)(data);
    list_p = rdb_proc_search_list(app_id, list_no);
    if (list_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[rdb_proc_read_list2]:can't find index list [app_id=%d,list_no=%d]!", app_id, list_no);
#endif
        return -1;
    }

    if (begin_no > list_p->entry_num - 1)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[rdb_proc_read_list2]:begin_no over flow! begin_no=%d,entry_num=%d", begin_no, list_p->entry_num);
#endif
        return -1;
    }

    data_p->len = 0;
    data_p->app_id = app_id;
    data_p->list_no = list_no;
    data_p->begin_no = begin_no;
    data_p->num = 0;

    x = 0;
    deptr = &(data_p->addr[0]);

    if (begin_no + num > list_p->entry_num)
    {
        number = list_p->entry_num;
    }
    else
    {
        number = begin_no + num;
    }

    for (i = begin_no; i < number; i++)
    {
        if (x + 20 + SOFT_BUS_HEAD_LEN + sizeof(struct READ_LIST_RESP) + RESP_HEAD_LEN > len)
        {
            break;
        }

        if (kod == 1)
        {
            gdd_data_p = &(list_p->entry[i]->actual_value);
        }
        else if (kod == 10)
        {
            gdd_data_p = &(list_p->entry[i]->description);
        }
        else
        {
            gdd_data_p = searchKod(list_p->entry[i], kod);
        }

        flag = CM_NO;
        if (gdd_data_p == NULL)
        {
            flag = CM_YES;
        }
        if (gdd_data_p->flag == CM_NO)
        {
            flag = CM_YES;
        }
        if (flag == CM_YES)
        {
            deptr[x++] = MSB(MSW(list_p->entry[i]->index));
            deptr[x++] = LSB(MSW(list_p->entry[i]->index));
            deptr[x++] = MSB(LSW(list_p->entry[i]->index));
            deptr[x++] = LSB(LSW(list_p->entry[i]->index));
            deptr[x++] = kod;
            deptr[x++] = 0;
            deptr[x++] = 0;
            deptr[x++] = 0;
        }
        else
        {
            deptr[x++] = MSB(MSW(list_p->entry[i]->index));
            deptr[x++] = LSB(MSW(list_p->entry[i]->index));
            deptr[x++] = MSB(LSW(list_p->entry[i]->index));
            deptr[x++] = LSB(LSW(list_p->entry[i]->index));
            deptr[x++] = kod;
            deptr[x++] = gdd_data_p->gdd[0];
            deptr[x++] = gdd_data_p->gdd[1];
            deptr[x++] = gdd_data_p->gdd[2];
            if (gdd_data_p->gdd[0] == 2)
            {
                mytemp = gdd_data_p->gdd[1];
                width = mytemp / 8;
                if ((mytemp % 8) != 0) width++;
                memcpy(deptr + x, gdd_data_p->gid, width);
            }
            else
            {
                width = gdd_data_p->gdd[1] * gdd_data_p->gdd[2];
                memcpy(deptr + x, gdd_data_p->gid, width);
            }
            x = x + width;
        }
        data_p->num++;
    }
    data_p->len = x;
    if (i < number)
    {
        data_p->num = data_p->num | 0x80;
    }

    return 0;
}


/*******************************************************************************
* Description: 下发报文
* RETURNS:
*/
extern int rdb_proc_dispatch_top2
(
    /*in*/u_int   app_id,
    /*in*/u_int   task_id,
    /*in*/u_int   object_id,
    /*in*/u_short len,
    /*in*/u_char* buf

)
{
    int		ret;
    u_char  send_buf[RDB_NET_MAX_MSG_LEN + 16];

    if ((len + 16) > RDB_NET_MAX_MSG_LEN)
    {
        return -1;
    }
    if (len <= EXT_HEAD_LEN)
    {
        return -1;
    }

    send_buf[0] = MSB(MSW(RDB_DISPATCH_TOP_MSG));
    send_buf[1] = LSB(MSW(RDB_DISPATCH_TOP_MSG));
    send_buf[2] = MSB(LSW(RDB_DISPATCH_TOP_MSG));
    send_buf[3] = LSB(LSW(RDB_DISPATCH_TOP_MSG));
    send_buf[4] = MSB(MSW(app_id));
    send_buf[5] = LSB(MSW(app_id));
    send_buf[6] = MSB(LSW(app_id));
    send_buf[7] = LSB(LSW(app_id));
    send_buf[8] = MSB(MSW(task_id));
    send_buf[9] = LSB(MSW(task_id));
    send_buf[10] = MSB(LSW(task_id));
    send_buf[11] = LSB(LSW(task_id));
    send_buf[12] = MSB(MSW(object_id));
    send_buf[13] = LSB(MSW(object_id));
    send_buf[14] = MSB(LSW(object_id));
    send_buf[15] = LSB(LSW(object_id));
    memcpy(&send_buf[16], buf, len);

    pthread_mutex_take(&Rdb_dispatch_p->mx_top);
    ret = FBAppendElement(&Rdb_dispatch_p->dispatch_top_cc, (char*)send_buf, len + 16);
    pthread_mutex_give(&Rdb_dispatch_p->mx_top);
    if (ret < 0)
    {
        Rdb_printf("send msg to dispatch_top_id failed.");
        return (-1);
    }
    return 0;
}

/*******************************************************************************
* Description: 上发报文
* RETURNS:
*/
extern int rdb_proc_dispatch_bottom2
(
    /*in*/u_short len,
    /*in*/u_char* buf
)
{
    int		ret;
    u_char  send_buf[RDB_NET_MAX_MSG_LEN + 4];

    if ((len + 4) > RDB_NET_MAX_MSG_LEN)
    {
        return -1;
    }
    if (len <= EXT_HEAD_LEN)
    {
        return -1;
    }

    send_buf[0] = MSB(MSW(RDB_DISPATCH_BOTTOM_MSG));
    send_buf[1] = LSB(MSW(RDB_DISPATCH_BOTTOM_MSG));
    send_buf[2] = MSB(LSW(RDB_DISPATCH_BOTTOM_MSG));
    send_buf[3] = LSB(LSW(RDB_DISPATCH_BOTTOM_MSG));
    memcpy(&send_buf[4], buf, len);

    pthread_mutex_take(&Rdb_dispatch_p->mx_btm);
    ret = FBAppendElement(&Rdb_dispatch_p->dispatch_btm_cc, (char*)send_buf, len + 4);
    pthread_mutex_give(&Rdb_dispatch_p->mx_btm);
    if (ret < 0)
    {
        Rdb_printf("send msg to dispatch_bottom_id failed.");
        return (-1);
    }
    return 0;
}


/*******************************************************************************
* Description: 注册引用表
* RETURNS:
*/
extern int rdb_proc_add_list_owner2
(
    /*in*/u_int source_appid,
    /*in*/u_int source_taskid,
    /*in*/u_int return_id,
    /*in*/u_int appid,                        /*引用表的APP_ID*/
    /*in*/u_short list_no                     /*引用表号*/
)
{
    struct  LIST_OWNER_LIST* owner_list_p;
    struct  LIST_OWNER* owner_p;

    owner_list_p = list_owner_head;

    while (owner_list_p != NULL)
    {
        if ((owner_list_p->list_app_id == appid) && (owner_list_p->list_no == list_no))
        {
            break;
        }
        owner_list_p = owner_list_p->next;
    }

    if (owner_list_p != NULL)
    {
        if (owner_list_p->owner_head == NULL)
        {
            owner_p = (struct  LIST_OWNER*)malloc(sizeof(struct  LIST_OWNER));
            if (owner_p == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Rdb_printf("[rdb_proc_add_list_owner2]:malloc err! ");
#endif
                return -1;
            }
            owner_p->app_id = source_appid;
            owner_p->task_id = source_taskid;
            owner_p->return_id = return_id;
            owner_p->next = NULL;
            owner_list_p->owner_head = owner_p;
            return 0;
        }

        owner_p = owner_list_p->owner_head;
        while (owner_p != NULL)
        {
            if ((owner_p->app_id == source_appid) && (owner_p->task_id == source_taskid) && (owner_p->return_id == return_id))
            {
                return 0;
            }
            owner_p = owner_p->next;
        }

        if (owner_p == NULL)
        {
            owner_p = (struct  LIST_OWNER*)malloc(sizeof(struct  LIST_OWNER));
            if (owner_p == NULL)
            {
#ifdef _MDL_RDB_DEBUG_
                Rdb_printf("[rdb_proc_add_list_owner2]:malloc err! ");
#endif
                return -1;
            }
            owner_p->app_id = source_appid;
            owner_p->task_id = source_taskid;
            owner_p->return_id = return_id;
            owner_p->next = owner_list_p->owner_head;
            owner_list_p->owner_head = owner_p;
            return 0;
        }
    }
    else
    {
        owner_list_p = (struct  LIST_OWNER_LIST*)malloc(sizeof(struct  LIST_OWNER_LIST));
        if (owner_list_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Rdb_printf("[rdb_proc_add_list_owner2]:malloc err! ");
#endif
            return -1;
        }

        owner_list_p->next = NULL;
        owner_list_p->list_app_id = appid;
        owner_list_p->list_no = list_no;
        owner_list_p->owner_head = NULL;

        owner_p = (struct  LIST_OWNER*)malloc(sizeof(struct  LIST_OWNER));
        if (owner_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Rdb_printf("[rdb_proc_add_list_owner2]:malloc err! ");
#endif
            return -1;
        }
        owner_p->app_id = source_appid;
        owner_p->task_id = source_taskid;
        owner_p->return_id = return_id;
        owner_p->next = NULL;
        owner_list_p->owner_head = owner_p;

        if (list_owner_head == NULL)
        {
            list_owner_head = owner_list_p;
        }
        else
        {
            owner_list_p->next = list_owner_head->next;
            list_owner_head = owner_list_p;
        }
        return 0;
    }
    return 0;
}


/*******************************************************************************
* Description: 删除引用表的引用对象
* RETURNS:
*/
extern int rdb_proc_delete_list_owner2
(
    /*in*/u_int source_appid,
    /*in*/u_int source_taskid,
    /*in*/u_int return_id,
    /*in*/u_int appid,                        /*引用表的APP_ID*/
    /*in*/u_short list_no                     /*引用表号*/
)
{
    struct  LIST_OWNER_LIST* owner_list_p;
    struct  LIST_OWNER* owner_p, * owner_last_p;

    owner_list_p = list_owner_head;

    while (owner_list_p != NULL)
    {
        if ((owner_list_p->list_app_id == appid) && (owner_list_p->list_no == list_no))
        {
            break;
        }
        owner_list_p = owner_list_p->next;
    }

    if (owner_list_p != NULL)
    {
        if (owner_list_p->owner_head == NULL)
        {
            return 0;
        }
        if ((owner_list_p->owner_head->app_id == source_appid) && (owner_list_p->owner_head->task_id == source_taskid))
        {
            if (owner_list_p->owner_head != NULL)
            {
                free(owner_list_p->owner_head);
                owner_list_p->owner_head = NULL;
            }
            return 0;
        }
        owner_last_p = owner_list_p->owner_head;
        owner_p = owner_last_p->next;
        while (owner_p != NULL)
        {
            if ((owner_p->app_id == source_appid) && (owner_p->task_id == source_taskid))
            {
                owner_last_p->next = owner_p->next;

                if (owner_p != NULL)
                {
                    free(owner_p);
                    owner_p = NULL;
                }
                return 0;
            }
            owner_last_p = owner_p;
            owner_p = owner_p->next;
        }
    }
    return 0;
}

/*******************************************************************************
* Description: 查找引用表
* RETURNS:
*/
static struct  LIST* rdb_proc_search_list
(
    /*in*/u_int appid,                        /*规约的APP_ID*/
    /*in*/u_int list_no                       /*引用表号*/
)
{
    struct  INDEX_LIST* list_p;
    struct  LIST* table_p;

    list_p = index_head;
    while (list_p != NULL)
    {
        if (list_p->app_id == appid)
        {
            break;
        }
        list_p = list_p->next;
    }

    if (list_p != NULL)
    {
        table_p = list_p->lists;
        while (table_p != NULL)
        {
            if (table_p->list_no == list_no)
            {
                return table_p;
            }
            table_p = table_p->next;
        }
    }
    return NULL;
}


/*******************************************************************************
* Description: 读单个装置通讯状态
* RETURNS:
*/
extern int rdb_proc_get_dev_sta2
(
    /*in*/u_short addr,
    /*out*/u_char* state
)
{
    int     no;

    no = search_no_in_dev_tab(addr);
    if (no < 0)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[rdb_proc_get_dev_sta2]:can't find device [%d]", addr);
#endif
        return -1;
    }

    if (no < SYS_DEV_NUM)
    {
        if (sys_dccu_precept == 2)
        {
            if (sys_ccu_running == SYS_ACTIVE)
            {
                *state = Rdb_database_p->dev_sta[no];
            }
            else
            {
                *state = Rdb_database_p->dev_sta_b[no];
            }
        }
        else
        {
            *state = Rdb_database_p->dev_sta[no];
        }
        return 0;
    }
    return -1;
}


extern int rdb_proc_get_all_dev_sta2(u_int app_id, u_int task_id, u_int period)
{
    //struct  SYS_TIME t;
    struct  SOURCE_ID* source_p;
    //u_int   temp;

    source_p = Rdb_database_p->rdb_dev_sta_source_p;
    while (source_p != NULL)
    {
        if ((source_p->app_id == app_id) && (source_p->task_id == task_id))
        {
            source_p->period = period;
            source_p->count = 0;
            break;
        }
        source_p = source_p->next;
    }

    if (source_p == NULL)
    {
        source_p = (struct SOURCE_ID*)malloc(sizeof(struct SOURCE_ID));
        if (source_p == NULL)
        {
            Rdb_printf("[rdb_proc_get_all_dev_sta2]:malloc err! ");
            return -1;
        }
        source_p->app_id = app_id;
        source_p->task_id = task_id;
        source_p->period = period;
        source_p->busy_flag = CM_NO;
        source_p->count = 0;

        source_p->next = Rdb_database_p->rdb_dev_sta_source_p;
        Rdb_database_p->rdb_dev_sta_source_p = source_p;
    }

    return 0;
}

extern int rdb_proc_get_all_conn_sta2(u_int app_id, u_int task_id, u_int period)
{
    //struct  SYS_TIME t;
    struct  SOURCE_ID* source_p;
    //u_int   temp;

    source_p = Rdb_database_p->rdb_conn_sta_source_p;
    while (source_p != NULL)
    {
        if ((source_p->app_id == app_id) && (source_p->task_id == task_id))
        {
            source_p->period = period;
            source_p->count = 0;
            break;
        }
        source_p = source_p->next;
    }

    if (source_p == NULL)
    {
        source_p = (struct SOURCE_ID*)malloc(sizeof(struct SOURCE_ID));
        if (source_p == NULL)
        {
            Rdb_printf("[rdb_proc_get_all_dev_sta2]:malloc err! ");
            return -1;
        }
        source_p->app_id = app_id;
        source_p->task_id = task_id;
        source_p->period = period;
        source_p->busy_flag = CM_NO;
        source_p->count = 0;
        source_p->next = Rdb_database_p->rdb_conn_sta_source_p;
        Rdb_database_p->rdb_conn_sta_source_p = source_p;
    }

    return 0;
}

/*******************************************************************************
* Description: 写单个装置通讯状态
* RETURNS:
*/
extern int rdb_proc_set_dev_net_sta2
(
    /*in*/u_short addr,
    /*in*/u_char no,                        /*0x01:A网  0x02:B网   0x03: 双网(装置状态) */
    /*in*/u_char state
)
{
    u_char  dpi;
    struct  SYS_TIME t;
    int     time;
    int     dev_no;
    u_char  sta;
    u_char  sta_old;

    if (state > 4)
    {
        return -1;
    }
    dev_no = search_no_in_dev_tab(addr);
    if (dev_no < 0) return -1;

    sys_get_time(&t);
    time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
    if (state == RDB_RET_NORMAL)
    {
        Rdb_database_p->dev_count[dev_no] = 0;
        dpi = 0x02;
    }
    else
    {
        dpi = 0x01;
    }

    sta = Rdb_database_p->dev_sta[dev_no];
    sta_old = sta;
    switch (no)
    {
    case 1:                           /*A网*/
        sta = (sta & (~DEV_NET_A_MASK));
        if (dpi == 2)
        {
            sta |= 0x20;
        }
        else
        {
            sta |= 0x10;
        }
        break;
    case 2:                           /*B网*/
        sta = (sta & (~DEV_NET_B_MASK));
        if (dpi == 2)
        {
            sta |= 0x80;
        }
        else
        {
            sta |= 0x40;
        }
        break;
    case 3:                           /*双网/装置*/
        sta = (sta & 0x0f);
        if (dpi == 2)
        {
            sta |= 0xA0;
        }
        else
        {
            sta |= 0x50;
        }
        break;
    default:
        return -1;
        break;
    }

    if (sta != Rdb_database_p->dev_sta[dev_no])
    {
        Rdb_database_p->dev_sta[dev_no] = sta;
        if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
        {
            return 0;
        }

        if (configed == CM_YES)
        {
            if (no == 1)
            {
                yx_soe(addr, 255, 1, dpi, time);
            }
            else if (no == 2)
            {
                yx_soe(addr, 255, 2, dpi, time);
            }
            else if (no == 3)
            {
                yx_soe(addr, 255, 1, dpi, time);
                yx_soe(addr, 255, 2, dpi, time);
            }

            if ((sta & 0xf0) == 0x50)
            {
                yx_soe(addr, 255, 3, 1, time);
            }
            else
            {
                yx_soe(addr, 255, 3, 2, time);
            }


#ifdef _MDL_RDB_DEBUG_ //tql_debug
            Rdb_printf("device[%d][%d] %s  sta=%x ;TIME: %d-%d-%d %d:%d", addr, no, state_str[state], sta, t.year, t.month, t.day, t.hour, t.minute);
#endif
            if ((sta & 0xf0) == 0x50)
            {
                clear_dev_DataValidFlag(addr);
            }
            else
            {
                if ((sta_old & 0xf0) == 0x50)
                {
                    set_dev_DataValidFlag(addr);
                }
            }
            send_dev_stat_msg(addr, state);
        }
    }

    return 0;
}


extern int rdb_proc_set_devs_net_sta2(struct  DEVS_NET_STA* devs_sta)
{
    u_char  dpi;
    struct  SYS_TIME t;
    int     i, time;
    int     dev_no;
    u_char  sta;
    u_char  state;
    u_char  no;
    u_short addr;

    for (i = 0; i < devs_sta->num; i++)
    {
        addr = devs_sta->dev_net_sta[i].addr;
        no = devs_sta->dev_net_sta[i].no;
        state = devs_sta->dev_net_sta[i].state;
        if (state > 4)
        {
            continue;
        }
        dev_no = search_no_in_dev_tab(addr);
        if (dev_no < 0) continue;

        sys_get_time(&t);
        time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
        if (state == RDB_RET_NORMAL)
        {
            Rdb_database_p->dev_count[dev_no] = 0;
            dpi = 0x02;
        }
        else
        {
            dpi = 0x01;
        }
        sta = Rdb_database_p->dev_sta[dev_no];
        switch (no)
        {
        case 1:                           /*A网*/
            sta = (sta & (~DEV_NET_A_MASK));
            if (dpi == 2)
            {
                sta |= 0x20;
            }
            else
            {
                sta |= 0x10;
            }
            break;
        case 2:                           /*B网*/
            sta = (sta & (~DEV_NET_B_MASK));
            if (dpi == 2)
            {
                sta |= 0x80;
            }
            else
            {
                sta |= 0x40;
            }
            break;
        case 3:                           /*双网/装置*/
            sta = (sta & 0x0f);
            if (dpi == 2)
            {
                sta |= 0xA0;
            }
            else
            {
                sta |= 0x50;
            }
            break;
        default:
            return -1;
            break;
        }

        if (sta != Rdb_database_p->dev_sta[dev_no])
        {
            Rdb_database_p->dev_sta[dev_no] = sta;
            if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
            {
                continue;
            }

            if (configed == CM_YES)
            {
                if (no == 1)
                {
                    yx_soe(addr, 255, 1, dpi, time);
                }
                else if (no == 2)
                {
                    yx_soe(addr, 255, 2, dpi, time);
                }
                else if (no == 3)
                {
                    yx_soe(addr, 255, 1, dpi, time);
                    yx_soe(addr, 255, 2, dpi, time);
                }

                if ((sta & 0xf0) == 0x50)
                {
                    yx_soe(addr, 255, 3, 1, time);
                }
                else
                {
                    yx_soe(addr, 255, 3, 2, time);
                }

#ifdef _MDL_RDB_DEBUG_
                Rdb_printf("device[%d][%d] %s  sta=%x;TIME: %d-%d-%d %d:%d", addr, no, state_str[state], sta, t.year, t.month, t.day, t.hour, t.minute);
#endif
                if ((sta & 0xf0) == 0x50)
                {
                    clear_dev_DataValidFlag(addr);
                }
                send_dev_stat_msg(addr, state);
            }
        }
    }

    return 0;
}

/*******************************************************************************
* Description: 写单个串口通讯状态
* RETURNS:
*/
extern int rdb_proc_set_com_sta2
(
    /*in*/u_char board_no,
    /*in*/u_char com_no,
    /*in*/u_char state
)
{
    struct  SYS_TIME t;
    int     time;
    u_int   index;
    struct  ELEMENT* dp;
    u_char  dpi;

    if (board_no < 1)
    {
        return -1;
    }
    if ((board_no - 1 < SYS_BOARD_NUM) && (com_no < SYS_COM_NUM))
    {
        rdb_config_data.board_data[board_no - 1].com_sta[com_no] = state;
        rdb_config_data.board_data[board_no - 1].com_count[com_no] = 0;
    }

    if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
    {
        if (rdb_config_data.board_data[board_no - 1].com_use_flag[com_no] >= 512)
        {
            return 0;
        }
    }

    if (configed != CM_YES)
    {
        return -1;
    }
    if (state == RDB_RET_NORMAL)
    {
        dpi = 0x02;
    }
    else
    {
        dpi = 0x01;
    }
    index = (((u_int)DUMMY_DEV) * 0x10000) | (((u_int)board_no) * 0x100) | (u_int)(com_no + 1);
    dp = searchEntry(index);
    if (dp == NULL)
    {
        return -1;
    }
    if (dp->actual_value.gid[0] != dpi)
    {
        sys_get_time(&t);
        time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
        if (configed == CM_YES && com_no < SYS_COM_NUM)
        {
            yx_soe(DUMMY_DEV, board_no, com_no + 1, dpi, time);
        }
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("COM:[board No:%d,port No:%02d] %s", board_no, com_no, state_str[state]);
#endif
    }

    return 0;
}



/*******************************************************************************
* Description: 读单个网络口通讯状态
* RETURNS:
*/
extern int rdb_proc_get_con_sta2
(
    /*in*/u_char board_no,
    /*in*/u_char con_no,
    /*out*/u_char* state
)
{
    if (board_no < 1)
    {
        return -1;
    }
    if ((board_no - 1 < SYS_BOARD_NUM) && (con_no < SYS_CON_NUM))
    {
        if (sys_dccu_precept == 2)
        {
            if (rdb_config_data.board_data[board_no - 1].con_use_flag[con_no] >= 512)				/*对下规约连接*/
            {
                if (sys_ccu_running == SYS_ACTIVE)
                {
                    *state = rdb_config_data.board_data[board_no - 1].con_sta[con_no];
                }
                else
                {
                    *state = rdb_config_data.board_data[board_no - 1].con_sta_b[con_no];
                }
            }
            else
            {
                *state = rdb_config_data.board_data[board_no - 1].con_sta[con_no];
            }
        }
        else
        {
            *state = rdb_config_data.board_data[board_no - 1].con_sta[con_no];
        }

        return 0;
    }
    return -1;
}

/*******************************************************************************
* Description: 读单个网络口通讯状态
* RETURNS:
*/
extern int rdb_proc_get_self_con_sta2
(
    /*in*/u_char board_no,
    /*in*/u_char con_no,
    /*out*/u_char* state
)
{
    if (board_no < 1)
    {
        return -1;
    }
    if ((board_no - 1 < SYS_BOARD_NUM) && (con_no < SYS_CON_NUM))
    {
        *state = rdb_config_data.board_data[board_no - 1].con_sta[con_no];
        return 0;
    }
    return -1;
}

/*******************************************************************************
* Description: 写单个网络口通讯状态
* RETURNS:
*/
extern int rdb_proc_set_con_sta2
(
    /*in*/u_char board_no,
    /*in*/u_char con_no,
    /*in*/u_char state
)
{
    struct  SYS_TIME t;
    int time;
    u_int index;
    struct  ELEMENT* dp;
    u_char  dpi;

    if (board_no < 1)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[rdb_proc_set_con_sta2]:board_no=%d", board_no);
#endif
        return -1;
    }
    if ((board_no - 1 < SYS_BOARD_NUM) && (con_no < rdb_config_data.board_data[board_no - 1].con_num))
    {
        rdb_config_data.board_data[board_no - 1].con_sta[con_no] = state;
        rdb_config_data.board_data[board_no - 1].con_count[con_no] = 0;
    }

    if ((sys_dccu_precept == 2) && (sys_ccu_running == SYS_INACTIVE))
    {
        if (rdb_config_data.board_data[board_no - 1].con_use_flag[con_no] >= 512)
        {
            return 0;
        }
    }

    if (configed != CM_YES)
    {
        return -1;
    }
    if (state == RDB_RET_NORMAL)
    {
        dpi = 0x02;
    }
    else
    {
        dpi = 0x01;
    }
    index = (((u_int)DUMMY_DEV) * 0x10000) | (((u_int)board_no) * 0x100) | ((u_int)(rdb_config_data.board_data[board_no - 1].com_num + con_no + 1));
    dp = searchEntry(index);
    if (dp == NULL)
    {
        return -1;
    }
    if (dp->actual_value.flag != CM_YES)
    {
        dp->actual_value.gdd[0] = 18;
        dp->actual_value.gdd[0] = 6;
        dp->actual_value.gdd[0] = 1;
        dp->actual_value.gid = (u_char*)malloc(6);
        if (dp->actual_value.gid == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Rdb_printf("[rdb_proc_set_con_sta2]:malloc err! ");
#endif
            return -1;
        }
    }

    if (dp->actual_value.gid[0] != dpi)
    {
        sys_get_time(&t);
        time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
        if (configed == CM_YES && con_no < rdb_config_data.board_data[board_no - 1].con_num)
        {
            yx_soe(DUMMY_DEV, board_no, con_no + 1 + rdb_config_data.board_data[board_no - 1].com_num, dpi, time);
        }
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("NET: [board No:%d port No:%02d] %s", board_no, con_no, state_str[state]);
#endif
    }

    return 0;
}


/*******************************************************************************
* Description: 获取当前通讯装置的主备运行状态
* RETURNS:
*/
extern int rdb_proc_get_M_S_sta2
(
    /*out*/u_char* state
)
{
    *state = sys_ccu_running;
    return 0;
}

/*******************************************************************************
* Description: 获取当前时间
* RETURNS:
*/
extern int rdb_proc_get_time2
(
    /*out*/struct SYS_TIME* t
)
{
    struct  SYS_TIME time;

    sys_get_time(&time);
    t->msecond = time.msecond;
    t->second = time.second;
    t->minute = time.minute;
    t->hour = time.hour;
    t->day = time.day;
    t->month = time.month;
    t->year = time.year;

    return 0;
}

/*******************************************************************************
* Description: 设置当前时间
* RETURNS:
*/
extern int rdb_proc_set_time2
(
    /*in*/u_int   appid,                      /*时间源的appid*/
    /*in*/struct SYS_TIME* t,
    /*in*/int period
)
{
    struct  SYS_TIME time;

    time.msecond = t->msecond;
    time.second = t->second;
    time.minute = t->minute;
    time.hour = t->hour;
    time.day = t->day;
    time.month = t->month;
    time.year = t->year;

    if (check_valid_timesource(appid) == CM_YES)
    {
        sys_set_time(&time);
    }
    active_timesource(appid, period);

    return 0;
}


/*******************************************************************************
* Description: 查找扰动数据说明(状态量)
* RETURNS:
*/
extern int rdb_proc_search_distub2
(
    /*in*/u_short addr,
    /*in*/u_char  fun,
    /*in*/u_char  inf,
    /*out*/u_int* index,
    /*out*/u_char* description
)
{
    struct  DEV_DATA* dev_p;
    //struct  GROUP_DATA* group_p;
    int     len;
    u_int   index1;
    int     i, j;
    struct  ELEMENT* elem_p;

    description[0] = '\0';
    index1 = addr * 0x10000;
    dev_p = searchDev(index1);
    if (dev_p == NULL)
    {
        return -1;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if (strcmp(dev_p->group_data[i]->description, "扰动数据说明") == 0)
        {
            for (j = 0; j < dev_p->group_data[i]->element_num; j++)
            {

                if ((dev_p->group_data[i]->element[j]->actual_value.gdd[0] == 17)
                    && (dev_p->group_data[i]->element[j]->actual_value.gdd[1] == 2))
                {
                    if ((dev_p->group_data[i]->element[j]->actual_value.gid[0] == fun) && (dev_p->group_data[i]->element[j]->actual_value.gid[1] == inf))
                    {
                        *index = dev_p->group_data[i]->element[j]->index;
                        len = dev_p->group_data[i]->element[j]->description.gdd[1] * dev_p->group_data[i]->element[j]->description.gdd[2];
                        if (len > 50)
                        {
                            len = 50;
                        }
                        memcpy(description, dev_p->group_data[i]->element[j]->description.gid, len);
                        description[len] = '\0';

                        return 0;
                    }
                }
                else
                {
                    continue;
                }
            }
        }
    }

    elem_p = search_FunInf(addr, 0, fun, inf);
    if (elem_p != NULL)
    {
        *index = elem_p->index;
        len = elem_p->description.gdd[1] * elem_p->description.gdd[2];
        if (len > 50)
        {
            len = 50;
        }
        memcpy(description, elem_p->description.gid, len);
        description[len] = '\0';

        return 0;
    }

    return -1;
}

/*******************************************************************************
* Description: 查找扰动数据说明(模拟量)
* RETURNS:
*/
extern int rdb_proc_search_with_acc2
(
    /*in*/u_short addr,
    /*in*/u_char  acc,
    /*out*/u_int* index,
    /*out*/u_char* dimension,
    /*out*/u_char* description,
    /*out*/u_char* phase
)
{
    u_int   index1;
    struct  DEV_DATA* dev_p;
    //struct  GROUP_DATA* group_p;
    struct  GDD_DATA* gdd_p;
    int     len;
    int     i, j;

    index1 = addr * 0x10000;
    dev_p = searchDev(index1);
    if (dev_p == NULL)
    {
        return -1;
    }

    description[0] = '\0';
    dimension[0] = '\0';
    for (i = 0; i < dev_p->group_num; i++)
    {
        if (strcmp(dev_p->group_data[i]->description, "扰动数据说明") == 0)
        {
            for (j = 0; j < dev_p->group_data[i]->element_num; j++)
            {
                if (dev_p->group_data[i]->element[j]->actual_value.gdd[0] == 3)
                {
                    if (dev_p->group_data[i]->element[j]->actual_value.gid[0] == acc)
                    {
                        *index = dev_p->group_data[i]->element[j]->index;
                        len = dev_p->group_data[i]->element[j]->description.gdd[1] * dev_p->group_data[i]->element[j]->description.gdd[2];
                        if (len > 50)
                        {
                            len = 50;
                        }
                        memcpy(description, dev_p->group_data[i]->element[j]->description.gid, len);
                        description[len] = '\0';


                        gdd_p = dev_p->group_data[i]->element[j]->gdd_data_head;
                        while (gdd_p != NULL)
                        {
                            if (gdd_p->kod == 9)
                            {
                                len = gdd_p->gdd[1] * gdd_p->gdd[2];
                                if (len > 50)
                                {
                                    len = 50;
                                }
                                memcpy(dimension, gdd_p->gid, len);
                                dimension[len] = '\0';
                            }

                            if (gdd_p->kod == 6) {
                                len = gdd_p->gdd[1];
                                if (len > 60)len = 60;
                                memcpy(phase, gdd_p->gid, len);
                                phase[len] = '\0';
                            }
                            gdd_p = gdd_p->next;
                        }
                        return 0;
                    }
                }
                else
                {
                    continue;
                }
            }
        }
    }

    return -1;
}

/*******************************************************************************
* Description: 获取关联条目
* RETURNS:
*/
extern int rdb_proc_get_relate2
(
    /*in*/u_int   index,
    /*out*/u_int* relate
)
{
    struct  ELEMENT* entry;

    entry = searchEntry(index);
    if (entry == NULL)
    {
        return -1;
    }
    else
    {
        *relate = entry->relate;
    }

    return 0;
}

/*******************************************************************************
* Description: 获取FUN INF
* RETURNS:
*/
extern int rdb_proc_getFunInf2
(
    /*in*/u_int   index,
    /*out*/u_char* fun,
    /*out*/u_char* inf
)
{
    struct  ELEMENT* entry;

    entry = searchEntry(index);
    if (entry == NULL)
    {
        return -1;
    }
    else
    {
        *fun = entry->fun;
        *inf = entry->inf;
    }

    return 0;
}

/*******************************************************************************
* Description: 根据映射地址查找实际地址
* RETURNS:
*/
extern int rdb_proc_get_real_addr
(
    /*in*/u_short map_addr,
    /*out*/u_short* real_addr
)
{
    int i;

    if (dev_tab_ptr == NULL)
    {
        return -1;
    }

    for (i = 0; i < dev_tab_ptr->dev_num; i++)
    {
        if (dev_tab_ptr->dev[i].dummy_addr == map_addr)
        {
            *real_addr = dev_tab_ptr->dev[i].addr;
            return 0;
        }
    }

    return -1;
}


/*******************************************************************************
* Description: 根据实际地址查找映射地址
* RETURNS:
*/
extern int rdb_proc_get_map_addr
(
    /*in*/u_short real_addr,
    /*out*/u_short* map_addr
)
{
    int     i;

    if (dev_tab_ptr == NULL)
    {
        return -1;
    }

    for (i = 0; i < dev_tab_ptr->dev_num; i++)
    {
        if (dev_tab_ptr->dev[i].addr == real_addr)
        {
            *map_addr = dev_tab_ptr->dev[i].dummy_addr;
            return 0;
        }
    }
    return -1;
}

/*******************************************************************************
* Description: 注册一个引用表的所有条目的hook
* RETURNS:
*/
extern int rdb_proc_register_list_hook2
(
    /*in*/u_int app_id,                       /*注册者的app_id*/
    /*in*/u_int task_id,                      /*注册者的task_id*/
    /*in*/u_int return_id,                    /*注册者的return_id*/
    /*in*/u_int list_app_id,                  /*引用表的app_id*/
    /*in*/u_short list_no,                    /*引用表的编号*/
    /*in*/u_char type,                        /*事件类型*/  /* 0x01:变化 */
                                                            /* 0x02:定时  */
                                                            /* 0x04:问答  */
                                                            /* 0x08:有条件变化上送 */
    /*in*/u_short send_period,                /*周期上送时间*/
    /*in*/u_short len,                        /*条件上送表达式的长度*/
    /*in*/u_char* expression                  /*条件上送表达式*/
)
{
    int     i;
    struct  LIST* list_p;
    struct  HOOK* hp;

    if (configed == CM_NO)
    {
        return -1;
    }

    //taskLock(); 
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);
    list_p = rdb_proc_search_list(list_app_id, (u_int)list_no);
    if (list_p == NULL)
    {
        //taskUnlock(); 
        sys_sem_give(&(Rdb_database_p->database_sem));
        return -1;
    }

    for (i = 0; i < list_p->entry_num; i++)
    {
        if (list_p->entry[i] == NULL)
            continue;
        hp = search_hook_with_addr(list_p->entry[i], app_id, task_id, return_id);
        if (hp != NULL)
        {
            hp->type |= type;
            if ((type & PERIOD_TYPE) == PERIOD_TYPE)
            {
                hp->time = send_period;
                hp->time_save = send_period;
            }

            if ((type & FILTER_COS_TYPE) == FILTER_COS_TYPE)    /*条件上送*/
            {
                /*解析表达式*/
            }
        }
        else
        {
            hp = (struct HOOK*)malloc(sizeof(struct HOOK));
            if (hp == NULL)
            {
                //taskUnlock();
                sys_sem_give(&(Rdb_database_p->database_sem));
#ifdef _MDL_RDB_DEBUG_
                Init_printf("[rdb_proc_register_list_hook2]: malloc err! ");
#endif
                return -1;
            }
            hp->next = NULL;
            hp->list_no = list_no;
            hp->no = i;
            hp->app_id = app_id;
            hp->task_id = task_id;
            hp->return_id = return_id;
            hp->list_app_id = list_app_id;
            hp->type = type;
            hp->time = send_period;
            hp->time_save = send_period;
            hp->object = NULL;

            if ((type & FILTER_COS_TYPE) == FILTER_COS_TYPE)    /*条件上送*/
            {/*解析表达式*/
            }
            hp->next = list_p->entry[i]->first;
            list_p->entry[i]->first = hp;
        }
    }

    //taskUnlock(); 
    sys_sem_give(&(Rdb_database_p->database_sem));
    return 0;
}


/*******************************************************************************
* Description: 根据实际引用表条目查找组号条目号
* RETURNS:
*/
extern int rdb_proc_get_group_entry2
(
    /*in*/u_int app_id,                       /*引用表的app_id*/
    /*in*/u_short list_no,                    /*引用表号*/
    /*in*/u_short no,                         /*引用序号*/
    /*out*/u_int* index
)
{
    struct  LIST* list_p;

    list_p = rdb_proc_search_list(app_id, (u_int)list_no);
    if (list_p == NULL)
    {
#ifdef _MDL_RDB_DEBUG_
        Rdb_printf("[rdb_proc_get_group_entry2]: can't find index list!");
#endif
        return -1;
    }
    if (no >= list_p->entry_num)
    {
        return -1;
    }
    if (list_p->entry[no] == NULL)
    {
        return -1;
    }
    *index = list_p->entry[no]->index;

    return 0;
}

/*******************************************************************************
* Description: 注册条目事件
* RETURNS:
*/
extern int rdb_proc_register_hook2
(
    /*in*/u_int app_id,                 /*注册者的app_id*/
    /*in*/u_int task_id,                /*注册者的task_id*/
    /*in*/u_int return_id,              /*注册者的return_id*/
    /*in*/u_int list_app_id,            /*引用表的app_id*/
    /*in*/u_short list_no,              /*引用表的编号*/
    /*in*/u_short no,                   /*引用表中的条目编号,0开始*/
    /*in*/u_short send_period,          /*周期上送时间*/
    /*in*/u_char type,                  /*事件类型*/  /* 0x01:变化 */
                                                      /* 0x02:定时  */
                                                      /* 0x04:问答  */
                                                      /* 0x08:有条件变化上送 */
    /*in*/u_short len,                  /*条件上送表达式的长度*/
    /*in*/u_char* expression            /*条件上送表达式*/
)
{
    struct  LIST* list_p;
    struct  HOOK* hp;

    if (configed == CM_NO)
    {
        return -1;
    }

    //taskLock(); 
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);
    list_p = rdb_proc_search_list(list_app_id, (u_int)list_no);
    if (list_p == NULL)
    {
        //taskUnlock(); 
        sys_sem_give(&(Rdb_database_p->database_sem));
        return -1;
    }

    if (no >= list_p->entry_num)
    {
        //taskUnlock(); 
        sys_sem_give(&(Rdb_database_p->database_sem));
        return -1;
    }

    hp = search_hook_with_addr(list_p->entry[no], app_id, task_id, return_id);
    if (hp != NULL)
    {
        hp->type |= type;
        if ((type & PERIOD_TYPE) == PERIOD_TYPE)
        {
            hp->time = send_period;
            hp->time_save = send_period;
        }

        if ((type & FILTER_COS_TYPE) == FILTER_COS_TYPE)    /*条件上送*/
        {
            /*解析表达式*/
        }
    }
    else
    {
        hp = (struct HOOK*)malloc(sizeof(struct HOOK));
        if (hp == NULL)
        {
            //taskUnlock(); 
            sys_sem_give(&(Rdb_database_p->database_sem));
#ifdef _MDL_RDB_DEBUG_
            Init_printf("[rdb_proc_register_list_hook2]:malloc err! ");
#endif
            return -1;
        }
        hp->next = NULL;
        hp->list_no = list_no;
        hp->no = no;
        hp->app_id = app_id;
        hp->task_id = task_id;
        hp->return_id = return_id;
        hp->list_app_id = list_app_id;
        hp->type = type;
        hp->time = send_period;
        hp->time_save = send_period;
        hp->object = NULL;

        if ((type & FILTER_COS_TYPE) == FILTER_COS_TYPE)    /*条件上送*/
        {
            /*解析表达式*/
        }

        hp->next = list_p->entry[no]->first;
        list_p->entry[no]->first = hp;
    }
    //taskUnlock(); 
    sys_sem_give(&(Rdb_database_p->database_sem));
    return 0;
}

/*******************************************************************************
* Description: 注册所有条目的事件
* RETURNS:
*/
extern int rdb_proc_register_hookA2
(
    /*in*/u_int  app_id,
    /*in*/u_int  task_id,
    /*in*/u_int  return_id,
    /*in*/u_char list_type,
    /*in*/u_char hook_type,
    /*in*/u_short send_period,
    /*in*/u_short len,
    /*in*/u_char* expression            /*条件变化上送表达式*/
)
{

    struct  HOOK* hp;
    int     i, j, k;

    if (configed == CM_NO)
    {
        return -1;
    }

    if (hook_type == NONE_TYPE)
    {
        return 0;
    }
    //taskLock();
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);

    for (i = 0; i < rdbPtr->dev_num; i++)
    {
        for (j = 0; j < rdbPtr->dev_data[i]->group_num; j++)
        {
            if (rdbPtr->dev_data[i]->group_data[j]->type == list_type)
            {
                for (k = 0; k < rdbPtr->dev_data[i]->group_data[j]->element_num; k++)
                {
                    hp = search_hook_with_addr(rdbPtr->dev_data[i]->group_data[j]->element[k], app_id, task_id, return_id);
                    if (hp != NULL)
                    {
                        hp->type |= hook_type;
                        if ((hook_type & PERIOD_TYPE) == PERIOD_TYPE)
                        {
                            hp->time = send_period - (i * j) % send_period;
                            hp->time_save = send_period;
                        }

                        if ((hook_type & FILTER_COS_TYPE) == FILTER_COS_TYPE)    /*条件上送*/
                        {
                            /*解析表达式*/
                        }
                    }
                    else
                    {
                        hp = (struct HOOK*)malloc(sizeof(struct HOOK));
                        if (hp == NULL)
                        {
                            //taskUnlock(); 
                            sys_sem_give(&(Rdb_database_p->database_sem));
#ifdef _MDL_RDB_DEBUG_
                            Init_printf("[rdb_proc_register_list_hook2]:malloc err! ");
#endif
                            return -1;
                        }
                        hp->next = NULL;
                        hp->list_no = 0xffff;
                        hp->no = 0;
                        hp->app_id = app_id;
                        hp->task_id = task_id;
                        hp->return_id = return_id;
                        hp->list_app_id = app_id;

                        hp->type = hook_type;
                        if ((hook_type & PERIOD_TYPE) == PERIOD_TYPE)
                        {
                            hp->time = send_period - (i * j) % send_period;
                            hp->time_save = send_period;
                        }
                        else
                        {
                            hp->time = 0;
                            hp->time_save = 0;
                        }

                        hp->object = NULL;

                        if ((hook_type & FILTER_COS_TYPE) == FILTER_COS_TYPE)    /*条件上送*/
                        {
                            /*解析表达式*/
                        }

                        hp->next = rdbPtr->dev_data[i]->group_data[j]->element[k]->first;
                        rdbPtr->dev_data[i]->group_data[j]->element[k]->first = hp;
                    }
                }
            }
        }
    }

    //taskUnlock(); 
    sys_sem_give(&(Rdb_database_p->database_sem));

    return 0;
}


/*******************************************************************************
* Description: 获取装置的个数，包括虚装置
* RETURNS:
*/
extern int rdb_proc_get_dev_num2
(
    /*out*/u_short* num
)
{
    if (dev_tab_ptr == NULL)
    {
        return -1;
    }

    *num = dev_tab_ptr->dev_num;
    return 0;
}


/*******************************************************************************
* Description: 注册装置状态消息
* RETURNS:
*/
extern int rdb_proc_register_dev_stat2
(
    /*in*/u_int  app_id,
    /*in*/u_int  task_id,
    /*in*/u_int  return_id
)
{
    struct  RDB_REG_STRUCT* rhp, * rhp_last;

    //taskLock();
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);
    rhp = reg_dev_sta_head;
    while (rhp != NULL)
    {
        if (rhp->app_id == app_id && rhp->task_id == task_id && rhp->return_id == return_id)
        {
            //taskUnlock(); 
            sys_sem_give(&(Rdb_database_p->database_sem));
            return 0;
        }
        rhp = rhp->next;
    }

    rhp = (struct RDB_REG_STRUCT*)malloc(sizeof(struct RDB_REG_STRUCT));
    if (rhp == NULL)
    {
        //taskUnlock(); 
        sys_sem_give(&(Rdb_database_p->database_sem));
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[rdb_proc_register_dev_stat2]: malloc err! ");
#endif
        return -1;
    }

    rhp->next = NULL;
    rhp->app_id = app_id;
    rhp->task_id = task_id;
    rhp->return_id = return_id;
    if (reg_dev_sta_head == NULL)
    {
        reg_dev_sta_head = rhp;
    }
    else
    {
        rhp_last = reg_dev_sta_head;
        while (rhp_last->next != NULL)rhp_last = rhp_last->next;
        rhp_last->next = rhp;
    }

    //taskUnlock(); 
    sys_sem_give(&(Rdb_database_p->database_sem));
    return 0;
}

/*******************************************************************************
* Description: 注册故障信息报文
* RETURNS:
*/
extern int rdb_proc_register_mon_msg2
(
    /*in*/u_int  app_id,
    /*in*/u_int  task_id,
    /*in*/u_int  return_id
)
{
    struct  RDB_MON_STRUCT* rhp, * rhp_last;

    //taskLock();
    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);
    rhp = mon_msg_head;
    while (rhp != NULL)
    {
        if (rhp->app_id == app_id && rhp->task_id == task_id && rhp->return_id == return_id)
        {
            //taskUnlock(); 
            sys_sem_give(&(Rdb_database_p->database_sem));
            return 0;
        }
        rhp = rhp->next;
    }

    rhp = (struct RDB_MON_STRUCT*)malloc(sizeof(struct RDB_MON_STRUCT));
    if (rhp == NULL)
    {
        //taskUnlock(); 
        sys_sem_give(&(Rdb_database_p->database_sem));
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[rdb_proc_register_mon_msg2]: malloc err! ");
#endif
        return -1;
    }

    rhp->next = NULL;
    rhp->app_id = app_id;
    rhp->task_id = task_id;
    rhp->return_id = return_id;
    if (mon_msg_head == NULL)
    {
        mon_msg_head = rhp;
    }
    else
    {
        rhp_last = mon_msg_head;
        while (rhp_last->next != NULL)rhp_last = rhp_last->next;
        rhp_last->next = rhp;
    }
    //taskUnlock(); 
    sys_sem_give(&(Rdb_database_p->database_sem));
    return 0;
}


/*******************************************************************************
* Description: 同步报文查询
* RETURNS:
*/
extern int rdb_proc_get_data_synch2
(
    /*in*/u_int   app_id,
    /*in*/u_int   task_id,
    /*in*/u_int   object_id,
    /*in*/struct  EXT_ASDU21* asdu21_p,         /*装置真实地址*/
    /*in*/u_char  filter_flag,                /*过滤标记  =CM_YES:过滤方式*/
    /*in*/u_short max_len,                    /*运行返回报文最大长度*/
    /*out*/int* error_no,                  /* 0:未知
                                                 1:该装置不存在
                                                 2:该装置数据未建立完成
                                                 3:
                                                             */
    /*out*/u_short* len,                      /*asdu报文长度*/
    /*out*/u_char* buf                       /*asdu报文*/
)
{
    u_char* deptr;
    struct  EXT_ASDU10* asdu_p;
    struct  EXT_ASDU11* asdu11_p;
    struct  GDD_DATA* gp;
    struct  HOOK* rhp;
    struct  DEV_DATA* dev_p;
    struct  GROUP_DATA* group_p;
    struct  ELEMENT* entry_p;
    u_int   index;
    u_short dev_addr;
    u_char  group_no, entry_no;
    int     i, j, x, temp, width, my_num;
    u_short buf_len;
    struct  GDD_DATA* dp_last;

    *error_no = RDB_ERR_NONE;
    if (max_len > SEND_MSG_LEN - 200)
    {
        buf_len = SEND_MSG_LEN - 200;
    }
    else
    {
        buf_len = max_len - SOFT_BUS_HEAD_LEN - 50;
    }

    asdu_p = (struct EXT_ASDU10*)(buf);

    asdu_p->head.source_factory_addr[0] = asdu21_p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1] = asdu21_p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0] = asdu21_p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1] = asdu21_p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0] = asdu21_p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1] = asdu21_p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0] = asdu21_p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1] = asdu21_p->head.source_dev_addr[1];
    asdu_p->head.return_id[0] = asdu21_p->head.return_id[0];
    asdu_p->head.return_id[1] = asdu21_p->head.return_id[1];
    asdu_p->head.return_id[2] = asdu21_p->head.return_id[2];
    asdu_p->head.return_id[3] = asdu21_p->head.return_id[3];
    asdu_p->head.cpu_no = asdu21_p->head.cpu_no;
    asdu_p->head.sec_no = asdu21_p->head.sec_no;
    asdu_p->head.reserve[0] = 0;
    asdu_p->head.reserve[1] = 0;

    asdu_p->asdu_type = 10;
    asdu_p->vsq = 0x81;
    asdu_p->cot = 42;
    asdu_p->address = 0;
    asdu_p->fun = 254;
    asdu_p->inf = asdu21_p->inf;
    asdu_p->RII = 0;

    deptr = (u_char*)&asdu_p->GIN[0];
    asdu_p->NGD = 0;
    x = 0;

    switch (asdu21_p->inf)
    {
    case 240:
        dev_addr = sys_char_to_ushort(asdu21_p->head.destination_dev_addr);
        group_no = asdu21_p->GIN[0];
        index = ((u_int)(dev_addr)) * 0x10000;
        dev_p = searchDev(index);
        if (dev_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Rdb_printf("[rdb_proc_get_data_synch2]: can't find device [%d]!", dev_addr);
#endif
            * error_no = RDB_ERR_NO_DEV;
            return -1;
        }


        for (j = 0; j < dev_p->group_num; j++)
        {
            if (dev_p->group_data[j]->group_no < group_no)
            {
                continue;
            }
            if ((x + EXT_HEAD_LEN + 8 + 6 + strlen(dev_p->group_data[j]->description)) > buf_len)
            {
                asdu_p->NGD |= 0x80;
                *len = EXT_HEAD_LEN + x + 8;
                return 0;
            }
            if ((asdu_p->NGD & 0x3f) == 0x3f)
            {
                asdu_p->NGD |= 0x80;
                *len = EXT_HEAD_LEN + x + 8;
                return 0;
            }

            deptr[x] = dev_p->group_data[j]->group_no;
            deptr[x + 1] = 0;
            deptr[x + 2] = 10;
            deptr[x + 3] = 1;
            deptr[x + 4] = strlen(dev_p->group_data[j]->description);
            deptr[x + 5] = 1;
            memcpy(&deptr[x + 6], dev_p->group_data[j]->description, strlen(dev_p->group_data[j]->description));
            x = x + strlen(dev_p->group_data[j]->description) + 6;
            asdu_p->NGD++;
        }

        *len = EXT_HEAD_LEN + 8 + x;
        return 0;
        break;
    case 241:
        dev_addr = sys_char_to_ushort(asdu21_p->head.destination_dev_addr);
        group_no = asdu21_p->GIN[0];
        entry_no = asdu21_p->GIN[1];
        index = ((u_int)(dev_addr) * 0x10000) + (u_int)(group_no) * 0x100;
        group_p = searchGroup(index);
        if (group_p == NULL)
        {
            *error_no = RDB_ERR_NO_GROUP;
            return -1;
        }
        if (group_p->done_flag == CM_NO)
        {
            *error_no = RDB_ERR_GROUP_NOT_DONE;
            return -1;
        }

        if ((asdu21_p->GIN[1] == 0) && (asdu21_p->KOD == 1))
        {
            if (filter_flag == CM_YES)
            {
                my_num = search_OneGroupEntryNum(index, app_id, task_id, object_id, ASK_TYPE);
            }
            else
            {
                my_num = group_p->element_num;
            }
            if (my_num < 1)
            {
                *error_no = RDB_ERR_UNKNOW;
                return -1;
            }
            deptr[x++] = group_no;
            deptr[x++] = 0;
            deptr[x++] = 1;
            deptr[x++] = 3;
            deptr[x++] = 1;
            deptr[x++] = 1;
            deptr[x++] = my_num;
            asdu_p->NGD = 1;
        }
        else if ((asdu21_p->GIN[1] == 0) && (asdu21_p->KOD == 10))
        {
            deptr[x++] = group_no;
            deptr[x++] = 0;
            deptr[x++] = 10;
            deptr[x++] = 1;
            deptr[x++] = strlen(group_p->description);
            deptr[x++] = 1;
            memcpy(&deptr[x], group_p->description, strlen(group_p->description));
            x = x + strlen(group_p->description);
            asdu_p->NGD = 1;
        }

        for (i = 0; i < group_p->element_num; i++)
        {
            if ((group_p->type < OTHER) && (filter_flag == CM_YES))
            {
                rhp = search_hook_with_type(group_p->element[i], app_id, task_id, object_id, ASK_TYPE);
                if (rhp == NULL)
                {
                    continue;
                }
            }
            if (LSB(group_p->element[i]->index) < entry_no)
            {
                continue;
            }
            if ((x + EXT_HEAD_LEN + 8 + 6 + 30) > buf_len)
            {
                asdu_p->NGD |= 0x80;
                *len = EXT_HEAD_LEN + x + 8;
                return 0;
            }
            if ((asdu_p->NGD & 0x3f) == 0x3f)
            {
                asdu_p->NGD |= 0x80;
                *len = EXT_HEAD_LEN + x + 8;
                return 0;
            }

            deptr[x++] = MSB(LSW(group_p->element[i]->index));
            deptr[x++] = LSB(LSW(group_p->element[i]->index));
            switch (asdu21_p->KOD)
            {
            case  1:
                gp = &(group_p->element[i]->actual_value);
                break;
            case  10:
                gp = &(group_p->element[i]->description);
                break;
            default:
                gp = searchKod(group_p->element[i], asdu21_p->KOD);
                break;
            }
            deptr[x++] = asdu21_p->KOD;
            if (gp == NULL)
            {
                deptr[x++] = 0;
                deptr[x++] = 0;
                deptr[x++] = 0;
            }
            else
            {
                deptr[x++] = gp->gdd[0];
                if (gp->flag == CM_YES)
                {
                    deptr[x++] = gp->gdd[1];
                    deptr[x++] = gp->gdd[2];
                    if (gp->gdd[0] == 2)
                    {
                        temp = gp->gdd[1];
                        width = temp / 8;
                        if ((temp % 8) != 0) width++;
                        memcpy(&deptr[x], gp->gid, width);
                        x = x + width;
                    }
                    else
                    {
                        width = (u_int)(gp->gdd[1]) * (u_int)(gp->gdd[2]);
                        memcpy(&deptr[x], gp->gid, width);
                        x = x + width;
                    }
                }
                else
                {
                    deptr[x++] = 0;
                    deptr[x++] = 0;
                }
            }

            asdu_p->NGD++;
        }
        *len = EXT_HEAD_LEN + 8 + x;
        return 0;
        break;
    case 243:
        asdu11_p = (struct  EXT_ASDU11*)asdu_p;
        dev_addr = sys_char_to_ushort(asdu21_p->head.destination_dev_addr);
        group_no = asdu21_p->GIN[0];
        entry_no = asdu21_p->GIN[1];
        index = ((u_int)(dev_addr) * 0x10000) + (u_int)(group_no) * 0x100 + entry_no;
        asdu11_p->asdu_type = 11;
        group_p = searchGroup(index);
        if (group_p == NULL)
        {
            *error_no = RDB_ERR_NO_GROUP;
            return -1;
        }

        deptr = (u_char*)&asdu11_p->GIN[0];
        asdu11_p->NDE = 0;
        if (asdu21_p->GIN[1] == 0)
        {
            if (filter_flag == CM_YES)
            {
                my_num = search_OneGroupEntryNum(index, app_id, task_id, object_id, ASK_TYPE);
            }
            else
            {
                my_num = group_p->element_num;
            }
            if (my_num < 1)
            {
                *error_no = RDB_ERR_UNKNOW;
                return -1;
            }
            deptr[x++] = group_no;
            deptr[x++] = 0;
            x++;

            deptr[x++] = 10;
            deptr[x++] = 1;
            deptr[x++] = strlen(group_p->description);
            deptr[x++] = 1;
            strcpy((char*)&deptr[x], group_p->description);
            x = x + strlen(group_p->description);
            asdu11_p->NDE++;

            deptr[x++] = 1;
            deptr[x++] = 3;
            deptr[x++] = 1;
            deptr[x++] = 1;
            deptr[x++] = my_num + 1;
            asdu11_p->NDE++;

            *len = EXT_HEAD_LEN + 7 + x;
            return 0;
        }

        entry_p = searchEntry(index);
        if (entry_p == NULL)
        {
            *error_no = RDB_ERR_NO_ENTRY;
            return -1;
        }

        deptr[x++] = MSB(LSW(entry_p->index));
        deptr[x++] = LSB(LSW(entry_p->index));
        x++;


        entry_p = searchEntry(index);
        if (entry_p != NULL)
        {
            if (strlen((char*)&entry_p->description.gid[0]) != 0)
            {
                deptr[x++] = 10;
                deptr[x++] = entry_p->description.gdd[0];
                deptr[x++] = entry_p->description.gdd[1];
                deptr[x++] = 1;

                memcpy(&(deptr[x]), entry_p->description.gid, entry_p->description.gdd[1]);
                x += entry_p->description.gdd[1];
                asdu11_p->NDE++;
            }

            if (entry_p->actual_value.flag == CM_YES)
            {
                deptr[x++] = 1;
                deptr[x++] = entry_p->actual_value.gdd[0];
                deptr[x++] = entry_p->actual_value.gdd[1];
                deptr[x++] = 1;
                if (entry_p->actual_value.gdd[0] == 2)
                {
                    temp = entry_p->actual_value.gdd[1];
                    width = temp / 8;
                    if ((temp % 8) != 0) width++;
                    memcpy(&deptr[x], entry_p->actual_value.gid, width);
                    x = x + width;
                }
                else
                {
                    width = (u_int)(entry_p->actual_value.gdd[1]) * (u_int)(entry_p->actual_value.gdd[2]);
                    memcpy(&deptr[x], entry_p->actual_value.gid, width);
                    x = x + width;
                }
                asdu11_p->NDE++;
            }

            dp_last = entry_p->gdd_data_head;
            while (dp_last != NULL)
            {
                if (dp_last->flag == CM_YES)
                {
                    deptr[x++] = dp_last->kod;
                    deptr[x++] = dp_last->gdd[0];
                    deptr[x++] = dp_last->gdd[1];
                    deptr[x++] = dp_last->gdd[2];

                    if (dp_last->gdd[0] == 2)
                    {
                        temp = dp_last->gdd[1];
                        width = temp / 8;
                        if ((temp % 8) != 0) width++;
                        memcpy(&deptr[x], dp_last->gid, width);
                        x = x + width;
                    }
                    else
                    {
                        width = (u_int)(dp_last->gdd[1]) * (u_int)(dp_last->gdd[2]);
                        memcpy(&deptr[x], dp_last->gid, width);
                        x = x + width;
                    }
                    asdu11_p->NDE++;
                }
                dp_last = dp_last->next;
            }
        }
        *len = EXT_HEAD_LEN + 7 + x;
        return 0;
        break;
    case 244:
        dev_addr = sys_char_to_ushort(asdu21_p->head.destination_dev_addr);
        group_no = asdu21_p->GIN[0];
        entry_no = asdu21_p->GIN[1];
        index = ((u_int)(dev_addr) * 0x10000) + (u_int)(group_no) * 0x100 + entry_no;

        group_p = searchGroup(index);
        if (group_p == NULL)
        {
            *error_no = RDB_ERR_NO_GROUP;
            return -1;
        }

        if ((asdu21_p->GIN[1] == 0) && (asdu21_p->KOD == 1))
        {
            if (filter_flag == CM_YES)
            {
                my_num = search_OneGroupEntryNum(index, app_id, task_id, object_id, ASK_TYPE);
            }
            else
            {
                my_num = group_p->element_num;
            }
            if (my_num < 1)
            {
                *error_no = RDB_ERR_UNKNOW;
                return -1;
            }
            deptr[x++] = group_no;
            deptr[x++] = 0;
            deptr[x++] = 1;
            deptr[x++] = 3;
            deptr[x++] = 1;
            deptr[x++] = 1;
            deptr[x++] = my_num;
            asdu_p->NGD = 1;
            *len = EXT_HEAD_LEN + 8 + x;
            return 0;
        }
        else if ((asdu21_p->GIN[1] == 0) && (asdu21_p->KOD == 10))
        {
            deptr[x++] = group_no;
            deptr[x++] = 0;
            deptr[x++] = 10;
            deptr[x++] = 1;
            deptr[x++] = strlen(group_p->description);
            deptr[x++] = 1;
            memcpy(&deptr[x], group_p->description, strlen(group_p->description));
            x = x + strlen(group_p->description);
            asdu_p->NGD = 1;
            *len = EXT_HEAD_LEN + 8 + x;
            return 0;
        }

        entry_p = searchEntry(index);
        if (entry_p == NULL)
        {
            *error_no = RDB_ERR_NO_ENTRY;
            return -1;
        }

        deptr[x++] = MSB(LSW(entry_p->index));
        deptr[x++] = LSB(LSW(entry_p->index));
        switch (asdu21_p->KOD)
        {
        case  1:
            gp = &(entry_p->actual_value);
            break;
        case  10:
            gp = &(entry_p->description);
            break;
        default:
            gp = searchKod(entry_p, asdu21_p->KOD);
            break;
        }

        deptr[x++] = asdu21_p->KOD;
        if (gp == NULL)
        {
            deptr[x++] = 0;
            deptr[x++] = 0;
            deptr[x++] = 0;
        }
        else
        {
            if (gp->flag == CM_NO)
            {
                *error_no = RDB_ERR_ENTRY_NOT_DONE;
                return -1;
            }

            deptr[x++] = gp->gdd[0];
            if (gp->flag == CM_YES)
            {
                deptr[x++] = gp->gdd[1];
                deptr[x++] = gp->gdd[2];
                if (gp->gdd[0] == 2)
                {
                    temp = gp->gdd[1];
                    width = temp / 8;
                    if ((temp % 8) != 0) width++;
                    memcpy(&deptr[x], gp->gid, width);
                    x = x + width;
                }
                else
                {
                    width = (u_int)(gp->gdd[1]) * (u_int)(gp->gdd[2]);
                    memcpy(&deptr[x], gp->gid, width);
                    x = x + width;
                }
            }
            else
            {
                deptr[x++] = 0;
                deptr[x++] = 0;
            }
        }

        asdu_p->NGD = 1;
        *len = EXT_HEAD_LEN + 8 + x;
        return 0;
        break;
    default:
        *len = 0;
        return -1;
        break;
    }

    return 0;
}

/*获取组标题*/
extern int rdb_proc_get_group_name2
(
    /*in*/u_short  dev_addr,
    /*in*/u_char   group_no,
    /*out*/u_char* group_name
)
{
    u_int   index;
    struct  GROUP_DATA* group_p;

    group_name[0] = '\0';
    index = ((u_int)dev_addr) * 0x10000 + ((u_int)group_no) * 0x100;

    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        return -1;
    }
    else
    {
        strcpy((char*)group_name, group_p->description);
    }

    return 0;
}

/*获取组标题*/
extern int rdb_proc_get_group_type2
(
    /*in*/u_short  dev_addr,
    /*in*/u_char   group_no,
    /*out*/u_char* type
)
{
    u_int   index;
    struct  GROUP_DATA* group_p;

    index = ((u_int)dev_addr) * 0x10000 + ((u_int)group_no) * 0x100;
    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        return -1;
    }
    else
    {
        *type = group_p->type;
    }

    return 0;
}

/*******************************************************************************
* Description: 获取位串描述(一位)
* RETURNS:
*/
extern int rdb_proc_get_bit_decs2
(
    /*in*/u_short  dev_addr,
    /*in*/u_char   group_no,
    /*in*/u_char   entry_no,
    /*in*/u_char   no,                        /*位编号 0起始*/
    /*out*/u_char* decs                      /*第no位的描述 最大长度40个字节*/
)
{
    u_int   index;
    struct  DEV_DATA* dev_p;
    struct  BIT* bit_p;

    decs[0] = '\0';
    index = ((u_int)dev_addr) * 0x10000 + ((u_int)group_no) * 0x100 + (u_int)entry_no;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        return -1;
    }
    else
    {
        bit_p = dev_p->bit_desc_head;
        while (bit_p != NULL)
        {
            if (bit_p->index == index)
            {
                if (no >= bit_p->bit_num)
                {
                    return -1;
                }
                else
                {
                    strcpy((char*)decs, bit_p->bitDes[no]);
                    return 0;
                }
            }

            bit_p = bit_p->next;
        }
        return -1;
    }
}

/*******************************************************************************
* Description: 获取位串描述(一组)
* RETURNS:
*/
extern int rdb_proc_get_bits_decs2
(
    /*in*/u_short  dev_addr,
    /*in*/u_char   group_no,
    /*in*/u_char   entry_no,
    /*out*/u_char* num,                      /*位串描述个数*/
    /*out*/u_char* decs                      /*位串描述数组 最多32个位 每个描述最大长度40个字节 数组长度必须是 32*40*/
)
{
    u_int   index, i;
    struct  DEV_DATA* dev_p;
    struct  BIT* bit_p;

    for (i = 0; i < 32; i++)
    {
        decs[40 * i] = '\0';
    }
    *num = 0;

    index = ((u_int)dev_addr) * 0x10000 + ((u_int)group_no) * 0x100 + (u_int)entry_no;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        return -1;
    }
    else
    {
        bit_p = dev_p->bit_desc_head;
        while (bit_p != NULL)
        {
            if (bit_p->index == index)
            {
                *num = bit_p->bit_num;
                for (i = 0; i < bit_p->bit_num; i++)
                {
                    strcpy((char*)&(decs[i * 40]), bit_p->bitDes[i]);
                }
                return 0;
            }

            bit_p = bit_p->next;
        }

        return -1;
    }
}


/*******************************************************************************
* Description: 通过id获得属性列表
* RETURNS:
*/
extern int rdb_proc_get_prop_list_by_id2
(
    /*in*/u_int     id,                       /*属性域id*/
    /*out*/u_int* num,                     /*属性数目*/
    /*out*/u_int* props                    /*属性id数组 最大50个属性*/
)
{
    int i, j;

    *num = 0;
    for (i = 0; i < rdb_equip_ptr->num; i++)
    {
        if ((rdb_equip_ptr->equip[i]->id) == id)
        {
            if (rdb_equip_ptr->equip[i]->num > 0)
            {
                *num = rdb_equip_ptr->equip[i]->equip_data[0]->num;
                if ((*num) > 50)
                {
                    *num = 50;
                }
                for (j = 0; j < (*num); j++)
                {
                    props[j] = rdb_equip_ptr->equip[i]->equip_data[0]->prop[j]->id;
                }

                return 0;
            }
            else
            {
                return 0;
            }
        }
    }

    return -1;
}


/*******************************************************************************
* Description: 通过属性域名获得属性列表
* RETURNS:
*/
extern int rdb_proc_get_prop_list_by_name2
(
    /*in*/u_char* name,                    /*属性域名*/
    /*out*/u_int* num,                     /*属性数目*/
    /*out*/u_int* props                    /*属性id数组*/
)
{
    int i, j;

    *num = 0;
    name[49] = '\0';

    for (i = 0; i < rdb_equip_ptr->num; i++)
    {
        if (strcmp((rdb_equip_ptr->equip[i]->type_name), (char*)name) == 0)
        {
            if (rdb_equip_ptr->equip[i]->num > 0)
            {
                *num = rdb_equip_ptr->equip[i]->equip_data[0]->num;
                if ((*num) > 50)
                {
                    *num = 50;
                }
                for (j = 0; j < (*num); j++)
                {
                    props[j] = rdb_equip_ptr->equip[i]->equip_data[0]->prop[j]->id;
                }
                return 0;
            }
            else
            {
                return 0;
            }
        }
    }

    return -1;
}


/*******************************************************************************
* Description: 通过id获得属性
* RETURNS:
*/
extern int rdb_proc_get_prop_by_id2
(
    /*in*/u_int     filed_id,                 /*属性域id*/
    /*in*/u_int     no,                       /*设备的顺序号 0起始*/
    /*in*/u_int     prop_id,                  /*属性id*/
    /*out*/struct   PROP_DATA* prop_data
)
{
    int     i, j;
    int     len;
    u_int   index;
    struct  ELEMENT* entry_p;

    prop_data->gdd[0] = 0;
    prop_data->gdd[1] = 0;
    prop_data->gdd[2] = 0;
    prop_data->gid[0] = 0x00;

    for (i = 0; i < rdb_equip_ptr->num; i++)
    {
        if (rdb_equip_ptr->equip[i] == NULL)
        {
            return -1;
        }

        if ((rdb_equip_ptr->equip[i]->id) == filed_id)
        {
            if (no >= (rdb_equip_ptr->equip[i]->num))
            {
                return -1;
            }
            if (rdb_equip_ptr->equip[i]->equip_data[no] == NULL)
            {
                return -1;
            }

            for (j = 0; j < rdb_equip_ptr->equip[i]->equip_data[no]->num; j++)
            {
                if (rdb_equip_ptr->equip[i]->equip_data[no]->prop[j] == NULL)
                {
                    return -1;
                }

                if ((rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->id) == prop_id)
                {
                    prop_data->id = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->id;
                    prop_data->flag = CM_YES;
                    if (rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[0] == 15)
                    {
                        if ((rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[0] == 0)
                            && (rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[1] == 0)
                            && (rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[2] == 0)
                            && (rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[3] == 0))
                        {
                            prop_data->gdd[0] = 0;
                            prop_data->gdd[1] = 0;
                            prop_data->gdd[2] = 0;
                            prop_data->gid[0] = 0x00;
                            return 0;
                        }
                        index = (u_int)(rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[0]) * 0x1000000 +
                            (u_int)(rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[1]) * 0x10000 +
                            (u_int)(rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[2]) * 0x100 +
                            (u_int)(rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[3]);
                        entry_p = searchEntry(index);
                        if (entry_p == NULL)
                        {
                            prop_data->gdd[0] = 0;
                            prop_data->gdd[1] = 0;
                            prop_data->gdd[2] = 0;
                            prop_data->gid[0] = 0x00;
                            return 0;
                        }
                        else
                        {
                            if (entry_p->actual_value.flag == CM_YES)
                            {
                                prop_data->gdd[0] = entry_p->actual_value.gdd[0];
                                prop_data->gdd[1] = entry_p->actual_value.gdd[1];
                                prop_data->gdd[2] = entry_p->actual_value.gdd[2];
                                len = entry_p->actual_value.gdd[1] * entry_p->actual_value.gdd[2];
                                if (len > RDB_MAX_GID_LEN)
                                {
                                    len = RDB_MAX_GID_LEN;
                                }
                                memcpy(&(prop_data->gid[0]), &(entry_p->actual_value.gid[0]), len);
                                return 0;
                            }
                            else
                            {
                                prop_data->gdd[0] = 0;
                                prop_data->gdd[1] = 0;
                                prop_data->gdd[2] = 0;
                                prop_data->gid[0] = 0x00;
                                return 0;
                            }
                        }
                    }
                    else
                    {
                        prop_data->gdd[0] = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[0];
                        prop_data->gdd[1] = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[1];
                        prop_data->gdd[2] = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[2];
                        len = prop_data->gdd[1] * prop_data->gdd[2];
                        if (len > RDB_MAX_GID_LEN)
                        {
                            len = RDB_MAX_GID_LEN;
                        }
                        memcpy(&(prop_data->gid[0]), &(rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[0]), len);

                        return 0;
                    }
                }
            }
            return -1;
        }
    }
    return -1;
}

/*******************************************************************************
* Description: 通过名称获得属性
* RETURNS:
*/
extern int rdb_proc_get_prop_by_name2
(
    /*in*/u_char* filed_name,              /*属性域名*/
    /*in*/u_int     no,                       /*设备的顺序号 0起始*/
    /*in*/u_char* prop_name,               /*属性名称 长度为40*/
    /*out*/struct   PROP_DATA* prop_data
)
{
    int     i, j;
    int     len;
    u_int   id;

    id = search_prop_id((char*)filed_name, (char*)prop_name);
    if (id == 0)
    {
        return -1;
    }

    for (i = 0; i < rdb_equip_ptr->num; i++)
    {
        if (strcmp(rdb_equip_ptr->equip[i]->type_name, (char*)filed_name) == 0)
        {
            if (no >= (rdb_equip_ptr->equip[i]->num))
            {
                return -1;
            }

            for (j = 0; j < rdb_equip_ptr->equip[i]->equip_data[no]->num; j++)
            {
                if ((rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->id) == id)
                {
                    prop_data->id = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->id;
                    prop_data->flag = CM_YES;
                    prop_data->gdd[0] = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[0];
                    prop_data->gdd[1] = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[1];
                    prop_data->gdd[2] = rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gdd[2];
                    len = prop_data->gdd[1] * prop_data->gdd[2];
                    if (len > RDB_MAX_GID_LEN)
                    {
                        len = RDB_MAX_GID_LEN;
                    }
                    memcpy(&(prop_data->gid[0]), &(rdb_equip_ptr->equip[i]->equip_data[no]->prop[j]->gid[0]), len);
                    return 0;
                }
            }

            return -1;
        }
    }

    return -1;
}

/*******************************************************************************
* Description: 通过id设置属性
* RETURNS:
*/
extern int rdb_proc_set_prop_by_id2
(
    /*in*/u_int     filed_id,                 /*属性域id*/
    /*in*/u_int     no,                       /*设备的顺序号 0起始*/
    /*in*/u_int     prop_id,                  /*属性id*/
    /*in*/struct    PROP_DATA* prop_data
)
{
    return -1;
}

/*******************************************************************************
* Description: 通过名称设置属性
* RETURNS:
*/
extern int rdb_proc_set_prop_by_name2
(
    /*in*/u_char* filed_name,              /*属性域名 长度为40*/
    /*in*/u_int     no,                       /*设备的顺序号 0起始*/
    /*in*/u_char* prop_name,               /*属性名称 长度为40*/
    /*in*/struct    PROP_DATA* prop_data
)
{
    return -1;
}

/*******************************************************************************
* Description: 通过id获得一次设备数目
* RETURNS:
*/
extern int rdb_proc_get_equip_num_by_id2
(
    /*in*/u_int     filed_id,                 /*属性域id*/
    /*out*/u_int* num                      /*属性数目*/
)
{
    int i;
    if (rdb_equip_ptr == 0)
        return -1;
    for (i = 0; i < rdb_equip_ptr->num; i++)
    {
        if (rdb_equip_ptr->equip[i]->id == filed_id)
        {
            *num = rdb_equip_ptr->equip[i]->num;
            return 0;
        }
    }

    return -1;
}

/*******************************************************************************
* Description: 通过名称获得一次设备数目
* RETURNS:
*/
extern int rdb_proc_get_equip_num_by_name2
(
    /*in*/u_char* filed_name,              /*属性域名 长度为40*/
    /*out*/u_int* num                      /*属性数目*/
)
{
    int i;

    for (i = 0; i < rdb_equip_ptr->num; i++)
    {
        if (strcmp((rdb_equip_ptr->equip[i]->type_name), (char*)filed_name) == 0)
        {
            *num = rdb_equip_ptr->equip[i]->num;
            return 0;
        }
    }

    return -1;
}


/*******************************************************************************
* Description: 人工置数
* RETURNS:
*/
extern int rdb_proc_manual_set2
(
    /*in*/struct MANUAL_SET_DATA* set_data,         /*人工置数数据*/
    /*out*/struct MANUAL_SET_RESULT* result
)
{
    int     i;
    u_int   index;
    struct  ELEMENT* entry_p;
    struct  GDD_GID  my_gddgid;
    struct  GDD18* gdd18_p;
    struct  GDD19* gdd19_p;
    struct  SYS_TIME t;
    u_short msecond;


    if (set_data == NULL)
    {
        return -1;
    }

    result->num = set_data->num;
    for (i = 0; i < set_data->num; i++)
    {
        index = ((u_int)(set_data->set_entry[i].dev_addr)) * 0x10000 + ((u_int)(set_data->set_entry[i].group_no)) * 0x100 + (u_int)(set_data->set_entry[i].entry_no);
        entry_p = searchEntry(index);
        if (entry_p == NULL)
        {
            result->result[i] = CM_NO;
        }
        else
        {
            if (entry_p->actual_value.flag != CM_YES)
            {
                entry_p->manual_flag = CM_NO;
                result->result[i] = CM_NO;
            }
            if ((set_data->set_entry[i].gdd[0] == entry_p->actual_value.gdd[0]) && (set_data->set_entry[i].gdd[1] == entry_p->actual_value.gdd[1]))
            {
                entry_p->manual_flag = CM_YES;
                result->result[i] = CM_YES;
                //memcpy(&(entry_p->actual_value.gid[0]),&(set_data->set_entry[i].gid[0]),set_data->set_entry[i].gdd[1]);

                //备份数据
                memcpy(entry_p->manual_gid, &(entry_p->actual_value.gid[0]), entry_p->actual_value.gdd[1]);

                if (set_data->set_entry[i].gdd[0] == 18)
                {
                    sys_get_time(&t);
                    my_gddgid.gid = (u_char*)(malloc(6));
                    my_gddgid.gdd[0] = set_data->set_entry[i].gdd[0];
                    my_gddgid.gdd[1] = set_data->set_entry[i].gdd[1];
                    my_gddgid.gdd[2] = 1;
                    gdd18_p = (struct GDD18*)(my_gddgid.gid);

                    gdd18_p->DPI = set_data->set_entry[i].gid[0];
                    msecond = t.msecond + (u_short)(t.second) * 1000;
                    gdd18_p->time[0] = LSB(msecond);
                    gdd18_p->time[1] = MSB(msecond);
                    gdd18_p->time[2] = LSB(t.minute);
                    gdd18_p->time[3] = LSB(t.hour);

                    //赋值和时间
                    entry_p->actual_value.gid[0] = set_data->set_entry[i].gid[0];
                    entry_p->actual_value.gid[1] = gdd18_p->time[0];
                    entry_p->actual_value.gid[2] = gdd18_p->time[1];
                    entry_p->actual_value.gid[3] = gdd18_p->time[2];
                    entry_p->actual_value.gid[4] = gdd18_p->time[3];
                    entry_p->actual_value.gid[5] = set_data->set_entry[i].gid[5];

                    check_hooks(entry_p, &my_gddgid, YX_SOE);
                    if (my_gddgid.gid != NULL)
                    {
                        free(my_gddgid.gid);
                        my_gddgid.gid = NULL;
                    }
                }
                else if (set_data->set_entry[i].gdd[0] == 19)
                {
                    sys_get_time(&t);
                    my_gddgid.gid = (u_char*)(malloc(10));
                    my_gddgid.gdd[0] = set_data->set_entry[i].gdd[0];
                    my_gddgid.gdd[1] = set_data->set_entry[i].gdd[1];
                    my_gddgid.gdd[2] = 1;
                    gdd19_p = (struct GDD19*)(my_gddgid.gid);

                    gdd19_p->DPI = set_data->set_entry[i].gid[0];
                    msecond = t.msecond + (u_short)(t.second) * 1000;
                    gdd19_p->time[0] = LSB(msecond);
                    gdd19_p->time[1] = MSB(msecond);
                    gdd19_p->time[2] = LSB(t.minute);
                    gdd19_p->time[3] = LSB(t.hour);

                    //赋值和时间
                    entry_p->actual_value.gid[0] = set_data->set_entry[i].gid[0];
                    entry_p->actual_value.gid[1] = gdd18_p->time[0];
                    entry_p->actual_value.gid[2] = gdd18_p->time[1];
                    entry_p->actual_value.gid[3] = gdd18_p->time[2];
                    entry_p->actual_value.gid[4] = gdd18_p->time[3];
                    entry_p->actual_value.gid[5] = set_data->set_entry[i].gid[5];
                    entry_p->actual_value.gid[6] = set_data->set_entry[i].gid[6];
                    entry_p->actual_value.gid[7] = set_data->set_entry[i].gid[7];
                    entry_p->actual_value.gid[8] = set_data->set_entry[i].gid[8];
                    entry_p->actual_value.gid[8] = set_data->set_entry[i].gid[9];

                    check_hooks(entry_p, &my_gddgid, YX_SOE);
                    if (my_gddgid.gid != NULL)
                    {
                        free(my_gddgid.gid);
                        my_gddgid.gid = NULL;
                    }
                }
                else {
                    memcpy(&(entry_p->actual_value.gid[0]), &(set_data->set_entry[i].gid[0]), set_data->set_entry[i].gdd[1]);
                }
            }
            else
            {
                entry_p->manual_flag = CM_NO;
                result->result[i] = CM_NO;
            }
        }
    }

    return 0;
}


/*******************************************************************************
* Description: 按条目清除人工置数
* RETURNS:
*/
extern int rdb_proc_manual_clear2
(
    /*in*/u_short   dev_addr,
    /*in*/u_char    group_no,
    /*in*/u_char    entry_no,
    /*out*/u_char* result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    u_int   index;
    struct  ELEMENT* entry_p;

    struct  GDD_GID  my_gddgid;
    struct  GDD18* gdd18_p;
    struct  GDD19* gdd19_p;
    struct  SYS_TIME t;
    u_short msecond;

    index = ((u_int)dev_addr) * 0x10000 + ((u_int)group_no) * 0x100 + (u_int)entry_no;
    entry_p = searchEntry(index);
    if (entry_p == NULL)
    {
        *result = CM_NO;
    }
    else
    {
        //还原数据
        if (entry_p->manual_flag == CM_YES) {
            memcpy(&(entry_p->actual_value.gid[0]), entry_p->manual_gid, entry_p->actual_value.gdd[1]);
        }

        if (entry_p->actual_value.gdd[0] == 18)
        {
            sys_get_time(&t);
            my_gddgid.gid = (u_char*)(malloc(6));
            my_gddgid.gdd[0] = entry_p->actual_value.gdd[0];
            my_gddgid.gdd[1] = entry_p->actual_value.gdd[1];
            my_gddgid.gdd[2] = 1;
            gdd18_p = (struct GDD18*)(my_gddgid.gid);
            gdd18_p->DPI = entry_p->actual_value.gid[0];
            msecond = t.msecond + (u_short)(t.second) * 1000;
            gdd18_p->time[0] = LSB(msecond);
            gdd18_p->time[1] = MSB(msecond);
            gdd18_p->time[2] = LSB(t.minute);
            gdd18_p->time[3] = LSB(t.hour);

            //赋值和时间
            entry_p->actual_value.gid[1] = gdd18_p->time[0];
            entry_p->actual_value.gid[2] = gdd18_p->time[1];
            entry_p->actual_value.gid[3] = gdd18_p->time[2];
            entry_p->actual_value.gid[4] = gdd18_p->time[3];

            check_hooks(entry_p, &my_gddgid, YX_SOE);
            if (my_gddgid.gid != NULL)
            {
                free(my_gddgid.gid);
                my_gddgid.gid = NULL;
            }
        }
        else if (entry_p->actual_value.gdd[0] == 19)
        {
            sys_get_time(&t);
            my_gddgid.gid = (u_char*)(malloc(10));
            my_gddgid.gdd[0] = entry_p->actual_value.gdd[0];
            my_gddgid.gdd[1] = entry_p->actual_value.gdd[0];
            my_gddgid.gdd[2] = 1;
            gdd19_p = (struct GDD19*)(my_gddgid.gid);

            gdd19_p->DPI = entry_p->actual_value.gdd[0];
            msecond = t.msecond + (u_short)(t.second) * 1000;
            gdd19_p->time[0] = LSB(msecond);
            gdd19_p->time[1] = MSB(msecond);
            gdd19_p->time[2] = LSB(t.minute);
            gdd19_p->time[3] = LSB(t.hour);

            //赋值和时间
            entry_p->actual_value.gid[0] = entry_p->actual_value.gdd[0];
            entry_p->actual_value.gid[1] = gdd18_p->time[0];
            entry_p->actual_value.gid[2] = gdd18_p->time[1];
            entry_p->actual_value.gid[3] = gdd18_p->time[2];
            entry_p->actual_value.gid[4] = gdd18_p->time[3];
            entry_p->actual_value.gid[5] = entry_p->actual_value.gid[5];
            entry_p->actual_value.gid[6] = entry_p->actual_value.gid[6];
            entry_p->actual_value.gid[7] = entry_p->actual_value.gid[7];
            entry_p->actual_value.gid[8] = entry_p->actual_value.gid[8];
            entry_p->actual_value.gid[8] = entry_p->actual_value.gid[9];

            check_hooks(entry_p, &my_gddgid, YX_SOE);
            if (my_gddgid.gid != NULL)
            {
                free(my_gddgid.gid);
                my_gddgid.gid = NULL;
            }
        }

        entry_p->manual_flag = CM_NO;
        *result = CM_YES;
    }

    return 0;
}


/*******************************************************************************
* Description: 按装置清除人工置数
* RETURNS:
*/
extern int rdb_proc_manual_clear_dev2
(
    /*in*/u_short   dev_addr,
    /*out*/u_char* result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    u_int   index, i, j;
    struct  DEV_DATA* dev_p;
    struct  ELEMENT* entry_p;

    index = ((u_int)dev_addr) * 0x10000;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        *result = CM_NO;
    }
    else
    {
        for (i = 0; i < dev_p->group_num; i++)
        {
            for (j = 0; j < dev_p->group_data[i]->element_num; j++)
            {
                //dev_p->group_data[i]->element[j]->manual_flag=CM_NO;
                entry_p = dev_p->group_data[i]->element[j];

                //还原数据
                if (entry_p->manual_flag == CM_YES) {
                    memcpy(&(entry_p->actual_value.gid[0]), entry_p->manual_gid, entry_p->actual_value.gdd[1]);
                }
                entry_p->manual_flag = CM_NO;
            }
        }
        *result = CM_YES;
    }

    return 0;
}

/*******************************************************************************
* Description: 清除全部人工置数
* RETURNS:
*/
extern int rdb_proc_manual_clear_all2
(
    /*out*/u_char* result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    u_int   i, j, m;
    //struct  DEV_DATA * dev_p;
#ifdef _DATABASE_SEM_
    u_char  flag;
#endif
    struct  ELEMENT* entry_p;

#ifdef _DATABASE_SEM_
    flag = take_database_sem();
#endif

    for (m = 0; m < rdbPtr->dev_num; m++)
    {
        for (i = 0; i < rdbPtr->dev_data[m]->group_num; i++)
        {
            for (j = 0; j < rdbPtr->dev_data[m]->group_data[i]->element_num; j++)
            {
                //rdbPtr->dev_data[m]->group_data[i]->element[j]->manual_flag=CM_NO;
                entry_p = rdbPtr->dev_data[m]->group_data[i]->element[j];

                //还原数据
                if (entry_p->manual_flag == CM_YES) {
                    memcpy(&(entry_p->actual_value.gid[0]), entry_p->manual_gid, entry_p->actual_value.gdd[1]);
                }
                entry_p->manual_flag = CM_NO;
            }
        }
        *result = CM_YES;
    }

#ifdef _DATABASE_SEM_
    if (flag == CM_YES) give_database_sem();
#endif

    return 0;
}

/*******************************************************************************
* Description: 按引用表清除人工置数
* RETURNS:
*/
extern int rdb_proc_manual_clear_list2
(
    /*in*/u_int     list_appid,               /*引用表的appid*/
    /*in*/u_int     list_no,                  /*引用表号*/
    /*out*/u_char* result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    struct  LIST* list_p;
    int     i;
    struct  ELEMENT* entry_p;

    *result = CM_NO;

    list_p = rdb_proc_search_list(list_appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }

    for (i = 0; i < list_p->entry_num; i++)
    {
        if (list_p->entry[i] != NULL)
        {
            //list_p->entry[i]->manual_flag=CM_NO;
            entry_p = list_p->entry[i];

            //还原数据
            if (entry_p->manual_flag == CM_YES) {
                memcpy(&(entry_p->actual_value.gid[0]), entry_p->manual_gid, entry_p->actual_value.gdd[1]);
            }
            entry_p->manual_flag = CM_NO;
        }
    }
    *result = CM_YES;

    return 0;
}

/*******************************************************************************
* Description: 获取条目的人工置数状态
* RETURNS:
*/
extern int rdb_proc_get_manual_sta2
(
    /*in*/u_short   dev_addr,
    /*in*/u_char    group_no,
    /*in*/u_char    entry_no,
    /*out*/u_char* state
)
{
    u_int   index;
    struct  ELEMENT* entry_p;

    index = ((u_int)dev_addr) * 0x10000 + ((u_int)group_no) * 0x100 + (u_int)entry_no;
    entry_p = searchEntry(index);
    if (entry_p == NULL)
    {
        *state = CM_NO;
        return -1;
    }
    else
    {
        *state = entry_p->manual_flag;
    }

    return 0;
}

/*******************************************************************************
* Description: 获取装置建库完成状态
* RETURNS:
*/
extern int rdb_proc_dev_done_sta2
(
    /*in*/u_short   dev_addr,
    /*out*/u_char* state
)
{
    u_int   index;
    struct  DEV_DATA* dev_p;

    index = (u_int)(dev_addr) * 0x10000;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        return -1;
    }

    *state = dev_p->done_flag;
    return 0;
}


/*******************************************************************************
* Description: 获取数据库模块就绪状态
* RETURNS:
*/
extern int rdb_proc_get_rdb_sta2
(
    /*out*/u_char* state
)
{
    *state = CM_NO;
    if (configed == CM_YES)
    {
        *state = CM_YES;
    }
    return 0;
}

/*******************************************************************************
* Description: 获取品质描述
* RETURNS:
*/
extern int rdb_proc_get_entry_qds2
(
    /*in*/u_short   dev_addr,
    /*in*/u_char    group_no,
    /*in*/u_char    entry_no,
    /*out*/u_char* qds
)
{
    u_int   index;
    struct  ELEMENT* entry_p;

    index = (u_int)(dev_addr) * 0x10000 + (u_int)(group_no) * 0x100 + (u_int)(entry_no);
    entry_p = searchEntry(index);
    if (entry_p == NULL)
    {
        return -1;
    }

    *qds = entry_p->QDS;
    return 0;
}

/*******************************************************************************
* Description: 获取遥脉组号
* RETURNS:
*/
extern int rdb_proc_get_ym_group_no2
(
    /*in*/u_short   dev_addr,
    /*out*/u_char* num,
    /*out*/u_char* group_no                 /*遥脉组号  最大10个*/
)
{
    u_int   index;
    struct  DEV_DATA* dev_p;
    u_char  group_num;
    int i;

    index = (u_int)dev_addr * 0x10000;
    group_num = 0;

    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        *num = 0;
        return -1;
    }

    for (i = 0; i < dev_p->group_num; i++)
    {
        if (strcmp(dev_p->group_data[i]->description, "遥脉") == 0)
        {
            group_no[group_num] = dev_p->group_data[i]->group_no;
            group_num++;
        }
    }

    *num = group_num;

    return 0;
}

/*******************************************************************************
* Description: 注册定值变化上送
* RETURNS:
*/
extern int rdb_proc_login_set_change2
(
    /*in*/u_int     app_id,
    /*in*/u_int     task_id,
    /*in*/u_int     return_id,
    /*in*/u_char    type
)
{
    //    struct  SYS_TIME t;
    struct  SET_CHANGE_HOOK* hook_p;

    //    if(set_hook_head==NULL)
    //    {
    //        t.hour=RDB_SET_CHECK_PERIOD;t.minute=0;t.second=0;t.msecond=0;
    //        sys_insert_task(NULL,0,0,NULL,SYS_PERIOD,&t,SYS_NOT_AUTO_TASK,dispatch_other_id,SYS_MSGQ_TYPE,0,RDB_TIMER_MSG,RDB_SET_HOOK_ID);
    //    }

    hook_p = search_set_hook(app_id, task_id, return_id);
    if (hook_p == NULL)
    {
        hook_p = (struct SET_CHANGE_HOOK*)malloc(sizeof(struct SET_CHANGE_HOOK));
        if (hook_p == NULL)
        {
#ifdef _MDL_RDB_DEBUG_
            Rdb_printf("[rdb_proc_login_set_change2]: malloc err! ");
#endif
            return -1;
        }
        hook_p->next = NULL;
        hook_p->app_id = app_id;
        hook_p->task_id = task_id;
        hook_p->return_id = return_id;
        hook_p->type = type;

        if (set_hook_head == NULL)
        {
            set_hook_head = hook_p;
        }
        else
        {
            hook_p->next = set_hook_head;
            set_hook_head = hook_p;
        }
    }
    else
    {
        hook_p->type = type;
    }

    return 0;
}


/*******************************************************************************
* Description: 设置GPS状态
* RETURNS:
*/
extern int rdb_proc_set_gps_sta2
(
    /*in*/u_char    state
)
{
    sys_gps_state = (int)state;
    return 0;
}

/*******************************************************************************
* Description: 获取GPS状态
* RETURNS:
*/
extern int rdb_proc_get_gps_sta2
(
    /*out*/u_char* state
)
{
    *state = sys_gps_state;
    return 0;
}

/*******************************************************************************
* Description: 获取装置CPU信息
* RETURNS:
*/
extern int rdb_proc_get_cpu_info2
(
    /*in*/u_short   dev_addr,
    /*out*/u_char* cpu_num,
    /*out*/u_char* cpu_no
)
{
    u_int   index;
    int     i, no;
    struct  DEV_DATA* dev_p;

    index = dev_addr * 0x10000;
    dev_p = searchDev(index);
    if (dev_p == NULL)
    {
        return -1;
    }

    *cpu_num = dev_p->cpu_num;

    no = 0;
    for (i = 0; i < RDB_MAX_CPU_NUM; i++)
    {
        if (dev_p->cpu_flag[i])
        {
            cpu_no[no] = i;
            no++;
        }
        if (no >= 20) break;
    }

    return 0;
}

/*召唤文件目录*/
extern int rdb_proc_call_dir2
(
    /*in*/u_int     app_id,
    /*in*/u_int     task_id,
    /*in*/u_short   dev_addr,
    /*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配 每个模块使用一个唯一ID*/
    /*in*/u_char    type, 										/*文件类型  0:波形文件 1:配置文件 3-244:其他文件 255:所有文件*/
    /*in*/u_int     name_len,
    /*in*/u_char* dir_name,
    /*out*/int* error_no 								/*响应结果 0:正确响应 1:正在等待上一次调用返回 2:其他*/
)
{
    int     ret;
    u_char  send_buf[300];
    struct  RDB_REQ_DATA* req_data;

    *error_no = 0;

    register_cmd_id(app_id, task_id, cmd_id);
    req_data = (struct RDB_REQ_DATA*)&send_buf[0];
    req_data->interface_id = HTONL(RDB_PROC_CALL_DIR);

    req_data->req.call_dir.dev_addr = HTONS(dev_addr);
    req_data->req.call_dir.cmd_id = HTONL(cmd_id);
    req_data->req.call_dir.type = type;
    req_data->req.call_dir.name_len = HTONL(name_len);
    memcpy(req_data->req.call_dir.dir_name, dir_name, name_len);
    ret = send_msg_to_dev(dev_addr, send_buf, sizeof(struct CALL_DIR_REQ) + 4 + name_len - 1);
    if (ret < 0)
    {
        *error_no = 2;/*发送失败*/
        Rdb_printf("[rdb_proc_call_dir2]: sending command of dir to device  failed : [%d]", dev_addr);
    }
    return ret;
}

/*响应召唤文件目录*/
extern int rdb_proc_call_dir_ack2
(
    /*in*/u_short   dev_addr,
    /*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配*/
    /*in*/int       result, 									/*响应结果 0:正确响应 1:不支持该命令 2:无所召唤内容 3:其他*/
    /*in*/u_char    type, 										/*文件类型  0:波形文件 1:配置文件 3-244:其他文件 255:所有文件*/
    /*in*/u_int     name_len,
    /*in*/u_char* dir_name
)
{
    int     ret;
    u_char  send_buf[300];
    struct  RDB_REQ_DATA* req_data;

    req_data = (struct RDB_REQ_DATA*)&send_buf[0];
    req_data->interface_id = HTONL(RDB_PROC_CALL_DIR_ACK);

    req_data->req.call_dir_ack.dev_addr = HTONS(dev_addr);
    req_data->req.call_dir_ack.cmd_id = HTONL(cmd_id);
    req_data->req.call_dir_ack.result = HTONL(result);
    req_data->req.call_dir_ack.type = type;
    req_data->req.call_dir_ack.name_len = HTONL(name_len);
    memcpy(req_data->req.call_dir_ack.dir_name, dir_name, name_len);

    ret = send_msg_to_caller(cmd_id, send_buf, sizeof(struct CALL_DIR_ACK_REQ) + 4 + name_len - 1);
    if (ret < 0)
    {
        Rdb_printf("[rdb_proc_call_dir_ack2]: sending command of dir to device  failed : [%d]", dev_addr);
    }
    return ret;
}

/*召唤文件*/
extern int rdb_proc_call_file2
(
    /*in*/u_int     app_id,
    /*in*/u_int     task_id,
    /*in*/u_short   dev_addr,
    /*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配*/
    /*in*/u_int     name_len,
    /*in*/u_char* file_name,
    /*out*/int* error_no  								/*响应结果 0:正确响应 1:正在等待上一次调用返回 2:其他*/
)
{
    int     ret;
    u_char  send_buf[300];
    struct  RDB_REQ_DATA* req_data;

    *error_no = 0;
    register_cmd_id(app_id, task_id, cmd_id);
    req_data = (struct RDB_REQ_DATA*)&send_buf[0];
    req_data->interface_id = HTONL(RDB_PROC_CALL_FILE);

    req_data->req.call_file.dev_addr = HTONS(dev_addr);
    req_data->req.call_file.cmd_id = HTONL(cmd_id);
    req_data->req.call_file.name_len = HTONL(name_len);
    memcpy(req_data->req.call_file.file_name, file_name, name_len);
    ret = send_msg_to_dev(dev_addr, send_buf, sizeof(struct CALL_FILE_REQ) + 4 + name_len - 1);
    if (ret < 0)
    {
        *error_no = 2;/*发送失败*/
        Rdb_printf("[rdb_proc_call_file2]:sending command of 'get file' to device  failed : [%d]", dev_addr);
    }
    return ret;
}

/*响应召唤文件*/
extern int rdb_proc_call_file_ack2
(
    /*in*/u_short   dev_addr,
    /*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配,每个模块使用一个唯一ID*/
    /*in*/int       result, 									/*响应结果 0:正确响应 1:不支持该命令 2:无所召唤内容 3:其他*/
    /*in*/u_int     name_len,
    /*in*/u_char* file_name
)
{
    int     ret;
    u_char  send_buf[300];
    struct  RDB_REQ_DATA* req_data;

    req_data = (struct RDB_REQ_DATA*)&send_buf[0];
    req_data->interface_id = HTONL(RDB_PROC_CALL_FILE_ACK);

    req_data->req.call_file_ack.dev_addr = HTONS(dev_addr);
    req_data->req.call_file_ack.cmd_id = HTONL(cmd_id);
    req_data->req.call_file_ack.result = HTONL(result);
    req_data->req.call_file_ack.name_len = HTONL(name_len);
    memcpy(req_data->req.call_file_ack.file_name, file_name, name_len);

    ret = send_msg_to_caller(cmd_id, send_buf, sizeof(struct CALL_FILE_ACK_REQ) + 4 + name_len - 1);
    if (ret < 0)
    {
        Rdb_printf("[rdb_proc_call_file_ack2]: sending command of 'get file' to device  failed : [%d]", dev_addr);
    }
    return ret;
}



/*获取条目在应用表中的序号*/
extern int rdb_proc_get_no_in_list2
(
    /*in*/u_int     list_appid,               /*引用表的appid*/
    /*in*/u_int     list_no,                  /*引用表号*/
    /*in*/u_int     index,                  	/*条目*/
    /*out*/int* no												/*条目在应用表中的序号 >=0有效 -1未找到*/
)
{
    struct  LIST* list_p;
    int     i;

    *no = -1;

    list_p = rdb_proc_search_list(list_appid, list_no);
    if (list_p == NULL)
    {
        return -1;
    }

    for (i = 0; i < list_p->entry_num; i++)
    {
        if (list_p->entry[i] != NULL)
        {
            if (list_p->entry[i]->index == index)
            {
                *no = i;
                return 0;
            }
        }
    }

    return 0;
}


/*注册遥控闭锁条件*/
extern int rdb_proc_register_ykbs2
(
    /*in*/u_int     appid,               			/*遥控源的appid*/
    /*in*/u_int     yk_index,
    /*in*/u_int     yx_index,                	/*关联遥信*/
    /*in*/u_char    type,                  		/*1:遥控分 2遥控合 3遥控分合*/
    /*in*/u_char   	condition									/*bit1=0:遥信分闭锁遥控  bit1>0:遥信合闭锁遥控 bit8=0:遥信无效闭锁遥控 bit8=1:遥信无效不闭锁遥控 */
)
{
    struct  YK_RULE* rule_p;
    struct  ELEMENT* entry_p;

    entry_p = searchEntry(yx_index);
    if (entry_p == NULL) return -1;
    entry_p = searchEntry(yk_index);
    if (entry_p == NULL) return -1;

    if ((type & 0x03) == 1)
    {
        rule_p = (struct YK_RULE*)malloc(sizeof(struct YK_RULE));
        if (rule_p == NULL)
        {
            return -1;
        }

        rule_p->app_id = appid;
        rule_p->index = yx_index;
        rule_p->condition = condition;

        rule_p->next = entry_p->off_rule;
        entry_p->off_rule = rule_p;
    }
    else if ((type & 0x03) == 2)
    {
        rule_p = (struct YK_RULE*)malloc(sizeof(struct YK_RULE));
        if (rule_p == NULL)
        {
            return -1;
        }

        rule_p->app_id = appid;
        rule_p->index = yx_index;
        rule_p->condition = condition;

        rule_p->next = entry_p->on_rule;
        entry_p->on_rule = rule_p;
    }
    else if ((type & 0x03) == 3)
    {
        rule_p = (struct YK_RULE*)malloc(sizeof(struct YK_RULE));
        if (rule_p == NULL)
        {
            return -1;
        }

        rule_p->app_id = appid;
        rule_p->index = yx_index;
        rule_p->condition = condition;

        rule_p->next = entry_p->off_rule;
        entry_p->off_rule = rule_p;

        rule_p = (struct YK_RULE*)malloc(sizeof(struct YK_RULE));
        if (rule_p == NULL)
        {
            return -1;
        }

        rule_p->app_id = appid;
        rule_p->index = yx_index;
        rule_p->condition = condition;

        rule_p->next = entry_p->on_rule;
        entry_p->on_rule = rule_p;
    }
    else
    {
        return -1;
    }

    return 0;
}

extern  struct  SET_CHANGE_HOOK* search_set_hook
(
    /*in*/u_int     app_id,
    /*in*/u_int     task_id,
    /*in*/u_int     return_id
)
{
    struct SET_CHANGE_HOOK* hook_p;

    hook_p = set_hook_head;
    while (hook_p != NULL)
    {
        if ((hook_p->app_id == app_id) && (hook_p->task_id == task_id) && (hook_p->return_id == return_id))
        {
            return hook_p;
        }
        hook_p = hook_p->next;
    }
    return NULL;
}


/*******************************************************************************
* Description: 注册表达式事件(复合信号 遥控规则 有条件变化上送)
* RETURNS:
*/
extern int register_exp_hook
(
    /*in*/struct ELEMENT* dp,
    /*in*/u_char type,                  /*事件类型*/
    /*in*/void* object
)
{
    struct  ELEMENT* entry_p;
    struct  HOOK* hp;

    if ((dp == NULL) || (object == NULL))
    {
        return -1;
    }
    //taskLock();

    entry_p = dp;
    if ((type & EXPCALC_TYPE) != EXPCALC_TYPE)       /*非法的类型*/
    {
        //taskUnlock(); 
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[register_exp_hook]: can't regist type[0x%x]", type);
#endif
        return -1;
    }

    hp = (struct HOOK*)malloc(sizeof(struct HOOK));
    if (hp == NULL)
    {
        //taskUnlock(); 
#ifdef _MDL_RDB_DEBUG_
        Init_printf("[rdb_proc_register_hook2]: malloc fail ");
#endif
        return -1;
    }
    hp->next = NULL;
    hp->list_no = 0;
    hp->app_id = 0;
    hp->task_id = 0;
    hp->return_id = 0;
    hp->type = type;
    hp->time = 0;
    hp->time_save = 0;
    hp->object = object;

    sys_sem_take(&(Rdb_database_p->database_sem), WAIT_FOREVER, 0);
    hp->next = entry_p->first;
    entry_p->first = hp;
    //taskUnlock(); 
    sys_sem_give(&(Rdb_database_p->database_sem));

    return 0;
}
/*******************************************************************************
* Description: 按类型查找注册事件
* RETURNS:
*/
extern  struct HOOK* search_hook_with_type(struct ELEMENT* dp, u_int app_id, u_int task_id, u_int return_id, u_char type)
{
    struct   HOOK* rhp;
    u_int   appid;

    appid = sys_appid_segment | (app_id & 0x00007fff);
    if (dp == NULL)
    {
        return  NULL;
    }

    rhp = dp->first;
    while (rhp != NULL)
    {
        if ((rhp->app_id == appid) && (rhp->task_id == task_id) && ((rhp->type & type) == type))
        {
            return rhp;
        }
        rhp = rhp->next;
    }
    return  NULL;
}

/*******************************************************************************
* Description: 按注册源查找注册事件
* RETURNS:
*/
extern  struct HOOK* search_hook_with_addr(struct ELEMENT* dp, u_int app_id, u_int task_id, u_int return_id)
{
    struct   HOOK* rhp;

    if (dp == NULL)
    {
        return  NULL;
    }

    rhp = dp->first;
    while (rhp != NULL)
    {
        if ((rhp->app_id == app_id) && (rhp->task_id == task_id))
        {
            return rhp;
        }
        rhp = rhp->next;
    }
    return  NULL;
}

/*******************************************************************************
* Description: 查找一组中某种注册类型的条目数
* RETURNS:
*/
extern  int  search_EntryNum(u_short dev_addr, u_char group, u_int app_id, u_int task_id, u_int return_id, u_char type)
{
    int     i, num;
    struct  HOOK* rhp;
    struct  GROUP_DATA* group_p;
    u_int   index;


    index = (u_int)(dev_addr) * 0x10000 + (u_int)(group) * 0x100;
    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        return -1;
    }
    if (group_p->done_flag == CM_NO)
    {
        return -1;
    }

    if (group_p->trans_flag == CM_YES)
    {
        num = group_p->element_num;
        return 0;
    }
    num = 0;
    for (i = 0; i < group_p->element_num; i++)
    {
        rhp = search_hook_with_type(group_p->element[i], app_id, task_id, return_id, type);
        if (rhp != NULL) num++;
    }
    return num;
}

/*******************************************************************************
* Description: 查找一组总查询的条目
* RETURNS:
*/
extern  int  search_OneGroupEntryNum(u_int index, u_int app_id, u_int task_id, u_int return_id, u_char type)
{
    int     i, num;
    struct  GROUP_DATA* group_p;
    struct  HOOK* rhp;

    group_p = searchGroup(index);
    if (group_p == NULL)
    {
        return -1;
    }
    if (group_p->done_flag == CM_NO)
    {
        return -1;
    }

    if (group_p->type >= OTHER)
    {
        num = group_p->element_num;
        return num;
    }
    num = 0;
    for (i = 0; i < group_p->element_num; i++)
    {
        rhp = search_hook_with_type(group_p->element[i], app_id, task_id, return_id, type);
        if (rhp != NULL) num++;
    }
    return num;
}

/*******************************************************************************
* Description: 将字符串表达式转换为逆波兰表达式
* RETURNS:
*/
//static struct EXPRESSION * convert_expression
//(
///*in*/u_short len,
///*in*/char * expression
//)
//{
//    return NULL;
//}

static void Rdb_printf(const char* format, ...)
{
    char    str[MAX_DEBUG_LEN];
    va_list _ap;
    int     len;

    memset(str, 0, MAX_DEBUG_LEN);
    va_start(_ap, format);
    len = vsnprintf(str, MAX_DEBUG_LEN, format, _ap);
    va_end(_ap);
    if (len == 0) {
        return;
    }

    my_printf("[Rdb]: %s \n", str);

#ifdef  _CONSOLE_DEBUG_PRINTF_
    printf("[Rdb]: %s \n", str);
#endif

    return;
}

