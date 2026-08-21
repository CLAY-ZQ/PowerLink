 /****************************************************************
 * Description:   公共变量定义
 *
 * Modify Log:
 * 
 ****************************************************************/
/* INCLUDE */
//#include "vxworks.h"
//#include "stdio.h"
//#include "string.h"
//#include "pinglib.h"
//#include "fcntl.h"
//#include "netinet/tcp.h"
//#include "ioLib.h"
//#include "signal.h"
//#include "selectLib.h"
//#include "lstLib.h"
//#include "msgQLib.h"
//
//#include "../sys_function/sys_define.h"
//#include "../sys_function/sys_extern.h"
//#include "../sys_function/sys_asdu.h"
//#include "mdl_rdb_define.h"
//#include "mdl_rdb_itf.h"

#include "../../include/sys_extern.h"
#include "../../include/sys_asdu.h"
#include "../../include/rdb_itf.h"

#include "rdb_define.h"

/* DEFINE */

struct    DATABASE  *rdbPtr=NULL;                  /*实时数据库指针*/
struct    DEV_TAB *dev_tab_ptr=NULL;               /*装置总表指针*/
struct    INDEX_LIST *index_head=NULL;             /*规约引用表头指针*/
struct    TIME_SOURCES* time_ptr=NULL;             /*对时源*/
struct    EQUIPMENT_TAB * rdb_equip_ptr=NULL;      /*间隔配置指针*/
struct    LIST_OWNER_LIST * list_owner_head=NULL;  /*引用表参考对象列表头指针*/
struct    SET_CHANGE_HOOK *set_hook_head=NULL;     /*定值变化注册链表头指针*/

//u_char    dev_sta[SYS_DEV_NUM];                    /*设备状态  */
                                                   /*bit0-3: 装置运行工况 0:停运  1:运行 2:调试  3:检修 4-63:其他*/  
                                                   /*bit4-5: A网状态 0:断  1:通 */  
                                                   /*bit6-7: B网状态 0:断  1:通 */
//u_char    dev_sta_b[SYS_DEV_NUM];                                                   
struct    RDB_CONFIG_DATA  rdb_config_data;                                                 
                                  
u_char    configed=CM_NO;    
//SEM_ID    database_sem;
//SEM_ID    ccu_ini_sem;
//MSG_Q_ID  dispatch_top_id;
//MSG_Q_ID  dispatch_bottom_id;
//MSG_Q_ID  dispatch_other_id;
//u_int     proj_name[80];                           /*工程名称*/

u_char    ccu_sta;
u_char    ccu_sta_b=RDB_RET_DISCONN;
u_char    master=0;
u_char    single=0;

//u_int g_rdb_location;
//u_int g_rdb_invokeID;                  /*每次函数调用加1*/

struct  RDB_REG_STRUCT * reg_dev_sta_head=NULL;
struct	RDB_MON_STRUCT * mon_msg_head=NULL;



