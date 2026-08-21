/****************************************************************
 * Description:   组件接口实现
 *
 * Modify Log:
 * 
 ****************************************************************/
/* INCLUDE */
//#include "vxWorks.h"
//#include "sockLib.h"
//#include "netinet/in.h"
//#include "inetLib.h"
//#include "stdlib.h"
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
//#include "../mdl_softbus/softbus.h"
//#include "../sys_function/sys_asdu.h"
//#include "mdl_rdb_define.h"
//#include "mdl_rdb_itf.h"
//#include "mdl_rdb_extern.h"
//#include "mdl_rdb.h"
#ifndef _WIN32
#include <arpa/inet.h>
#endif

#include "../../include/sys_dir.h"
#include "../../include/sys_extern.h"
#include "../../include/softbus.h"
#include "../../include/rdb_itf.h"
#include "../../include/sys_func.h"
#include "../../include/sys_stream.h"
#include "rdb_define.h"
#include "rdb_init.h"

extern int rdb_proc_readYX2(u_int appid,u_int list_no,u_int begin_no,u_int num,u_int *back_num,u_char *data);
extern int rdb_proc_readYC2(u_int appid,u_int list_no,u_int begin_no,u_int num,u_int *back_num,u_short *data);
extern int rdb_proc_readYM2(u_int appid,u_int list_no,u_int begin_no,u_int num,u_int *back_num,u_char *data);
extern int rdb_proc_readYP2(u_int appid,u_int list_no,u_int begin_no,u_int num,u_int *back_num,u_char *data);
extern int rdb_proc_readYC_float2(u_int appid,u_int list_no,u_int begin_no,u_int num,u_int *back_num,float *data,u_char *quality);
extern int rdb_proc_readYC_float3(u_int appid,u_int list_no,u_int begin_no,u_int num,u_int *back_num,u_char *data);
extern int rdb_proc_get_list_num2(u_int app_id,u_int list_no,u_short *num);
extern int rdb_proc_read_list2(u_int app_id,u_int list_no,u_int begin_no,u_int num,u_char kod,u_short len,u_char *data);
extern int rdb_proc_dispatch_top2(u_int app_id,u_int task_id,u_int object_id,u_short len,u_char *buf);
extern int rdb_proc_dispatch_bottom2(u_short len,u_char *buf);

extern int rdb_proc_add_list_owner2(u_int source_appid,u_int source_taskid,u_int return_id,u_int appid,u_short list_no);
extern int rdb_proc_delete_list_owner2(u_int source_appid,u_int source_taskid,u_int return_id,u_int appid,u_short list_no);
extern int rdb_proc_get_dev_sta2(u_short addr,u_char *state);
extern int rdb_proc_get_all_dev_sta2(u_int app_id,u_int task_id,u_int period);
//extern int rdb_proc_get_all_conn_sta2(u_int app_id,u_int task_id,u_int period);
extern int rdb_proc_set_dev_net_sta2(u_short addr,u_char no,u_char state);
extern int rdb_proc_set_devs_net_sta2(struct  DEVS_NET_STA * devs_sta);

extern int rdb_proc_set_com_sta2(u_char board_no,u_char com_no,u_char state);
extern int rdb_proc_get_con_sta2(u_char board_no,u_char con_no,u_char *state);
extern int rdb_proc_get_self_con_sta2(u_char board_no,u_char con_no,u_char *state);
extern int rdb_proc_set_con_sta2(u_char board_no,u_char con_no,u_char state);
extern int rdb_proc_get_M_S_sta2(u_char *state);
extern int rdb_proc_get_time2(struct SYS_TIME *t);
extern int rdb_proc_set_time2(u_int appid,struct SYS_TIME *t,int period);
extern int rdb_proc_search_distub2(u_short addr,u_char fun,u_char inf,u_int *index,u_char *description);
extern int rdb_proc_search_with_acc2(u_short addr,u_char acc,u_int *index,u_char *dimension,u_char *description,u_char *phase);
extern int rdb_proc_get_relate2(u_int index,u_int* relate);
extern int rdb_proc_getFunInf2(u_int index,u_char *fun,u_char *inf);
extern int rdb_proc_register_list_hook2(u_int app_id,u_int task_id,u_int return_id,u_int list_app_id,u_short list_no,u_char type,u_short send_period,u_short len,u_char* expression);
extern int rdb_proc_get_group_entry2(u_int app_id,u_short list_no,u_short no,u_int *index);
extern int rdb_proc_register_hook2(u_int app_id,u_int task_id,u_int return_id,u_int list_app_id,u_short list_no,u_short no,u_short send_period,u_char type,u_short len,u_char* expression);
extern int rdb_proc_register_hookA2(u_int app_id,u_int task_id,u_int return_id,u_char list_type,u_char hook_type,u_short send_period,u_short len,u_char* expression);
extern int rdb_proc_get_dev_num2(u_short *num);
extern int rdb_proc_register_dev_stat2(u_int app_id,u_int task_id,u_int return_id);
extern int rdb_proc_register_mon_msg2(u_int app_id,u_int task_id,u_int return_id);
extern int rdb_proc_get_data_synch2(u_int app_id,u_int task_id,u_int object_id,struct EXT_ASDU21 *asdu21_p,u_char filter_flag,u_short max_len,int *error_no,u_short *len,u_char *buf);
extern int rdb_proc_get_group_name2(u_short dev_addr,u_char group_no,u_char *group_name);
extern int rdb_proc_get_group_type2(u_short dev_addr,u_char group_no,u_char *type);
extern int rdb_proc_get_bit_decs2(u_short dev_addr,u_char group_no,u_char entry_no,u_char no,u_char *decs);
extern int rdb_proc_get_bits_decs2(u_short dev_addr,u_char group_no,u_char entry_no,u_char *num,u_char *decs);
extern int rdb_proc_get_prop_list_by_id2(u_int id,u_int *num,u_int *props);
extern int rdb_proc_get_prop_list_by_name2(u_char *name,u_int *num,u_int *props);
extern int rdb_proc_get_prop_by_id2(u_int filed_id,u_int no,u_int prop_id,struct PROP_DATA *prop_data);
extern int rdb_proc_get_prop_by_name2(u_char *filed_name,u_int no,u_char *prop_name,struct PROP_DATA *prop_data);
extern int rdb_proc_set_prop_by_id2(u_int filed_id,u_int no,u_int prop_id,struct PROP_DATA *prop_data);
extern int rdb_proc_set_prop_by_name2(u_char *filed_name,u_int no,u_char *prop_name,struct PROP_DATA *prop_data);
extern int rdb_proc_get_equip_num_by_id2(u_int filed_id,u_int *num);
extern int rdb_proc_get_equip_num_by_name2(u_char *filed_name,u_int *num);
extern int rdb_proc_manual_set2(struct MANUAL_SET_DATA *set_data,struct MANUAL_SET_RESULT *result);
extern int rdb_proc_manual_clear2(u_short dev_addr, u_char group_no, u_char entry_no, u_char *result);
extern int rdb_proc_manual_clear_dev2(u_short dev_addr,u_char *result);
extern int rdb_proc_manual_clear_all2(u_char *result);
extern int rdb_proc_manual_clear_list2(u_int list_appid,u_int list_no,u_char *result);
extern int rdb_proc_get_manual_sta2(u_short dev_addr, u_char group_no, u_char entry_no, u_char *state);
extern int rdb_proc_dev_done_sta2(u_short dev_addr, u_char *state);
extern int rdb_proc_get_rdb_sta2(u_char *state);
extern int rdb_proc_get_entry_qds2(u_short dev_addr, u_char group_no, u_char entry_no, u_char *qds);
extern int rdb_proc_get_ym_group_no2(u_short dev_addr,u_char *num,u_char *group_no);
extern int rdb_proc_login_set_change2(u_int app_id,u_int task_id,u_int return_id,u_char type);
extern int rdb_proc_set_gps_sta2(u_char state);
extern int rdb_proc_get_gps_sta2(u_char *state);
extern int rdb_proc_get_cpu_info2(u_short dev_addr,u_char *cpu_num, u_char *cpu_no);
extern int rdb_proc_call_dir2(u_int app_id,u_int task_id,u_short dev_addr,u_int cmd_id,u_char type,u_int name_len,u_char *dir_name,int *error_no);
extern int rdb_proc_call_dir_ack2(u_short dev_addr,u_int cmd_id,int result,u_char type,u_int name_len,u_char *dir_name);
extern int rdb_proc_call_file2(u_int app_id, u_int task_id, u_short dev_addr,u_int cmd_id,u_int name_len,u_char *file_name,int *error_no);
extern int rdb_proc_call_file_ack2(u_short dev_addr,u_int cmd_id,int result,u_int name_len,u_char *file_name);
extern int rdb_proc_get_no_in_list2(u_int list_appid,u_int list_no,u_int index,int *no);
extern int rdb_proc_register_ykbs2(u_int appid,u_int yk_index,u_int yx_index,u_char type,u_char condition);

extern struct  ELEMENT* searchEntry(u_int index);
extern  int search_no_in_dev_tab(u_int addr);
extern  void  yx_soe(u_short dev_addr, u_char group, u_char entry, u_char state, int time);

static void RdbItf_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern  struct  RDB_DISPATCH_STR    *Rdb_dispatch_p;
extern struct  RDB_DATABASE_STR    *Rdb_database_p;

static u_char run_state_str[4][14] = {
	"UNRUN ",
	"RUN   ",
	"REPA. ",
	"OTHER ",
};
/***************************************************************************
*Description: 设置装置通信状态上送方式 组号255 条目号3 的上送方式 0通信正常上送2 
*                                                                 1通信正常上送1
*RETURN:   整数
*
******************************************************************************/
extern int rdb_proc_set_devStaMode(u_char mode)
{
     FILE   *fp;
     char   path[80];
     
     sprintf(path,"%s/%s",SYS_SET_PATH,SYS_STATMODE_FILE_NAME);
     fp=fopen(path,"wb");
     if(fp!=NULL){
          fprintf(fp,"通信状态上送形式=%d",mode);
          fclose(fp);
          return 1;
     }
     else{
          return -1;
     }
}
/*******************************************************************************
* Description: 读遥信
* RETURNS: 
*/  
extern int rdb_proc_readYX
(
/*in*/SB_HEAD *sb_head,                   /*软总线报文信息*/
/*in*/u_int   appid,                      /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
/*in*/u_int   num,                        /*读取数目*/
/*out*/u_int  *back_num,                  /*返回条目数目*/
/*out*/u_char *data
)
{
    if(rdb_proc_readYX2(appid,list_no,begin_no,num,back_num,data)<0)
    {
        RdbItf_printf("rdb_proc_readYX2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读遥测
* RETURNS: 
*/  
extern int rdb_proc_readYC
(
/*in*/SB_HEAD *sb_head,                    /*软总线报文信息*/
/*in*/u_int   appid,                      /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
/*in*/u_int   num,                        /*读取数目*/
/*out*/u_int  *back_num,                  /*返回条目数目*/
/*out*/u_short *data
)
{
    if(rdb_proc_readYC2(appid,list_no,begin_no,num,back_num,data)<0)
    {
        RdbItf_printf("rdb_proc_readYC2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读遥脉
* RETURNS: 
*/  
extern int rdb_proc_readYM
(
/*in*/SB_HEAD *sb_head,                   /*软总线报文信息*/
/*in*/u_int   appid,                      /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
/*in*/u_int   num,                        /*读取数目*/
/*out*/u_int  *back_num,                  /*返回条目数目*/
/*out*/u_char *data
)
{
    if(rdb_proc_readYM2(appid,list_no,begin_no,num,back_num,data)<0)
    {
        RdbItf_printf("rdb_proc_readYM2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读遥步
* RETURNS: 
*/  
extern int rdb_proc_readYP
(
/*in*/SB_HEAD *sb_head,                   /*软总线报文信息*/
/*in*/u_int   appid,                      /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
/*in*/u_int   num,                        /*读取数目*/
/*out*/u_int  *back_num,                  /*返回条目数目*/
/*out*/u_char *data
)
{
    if(rdb_proc_readYP2(appid,list_no,begin_no,num,back_num,data)<0)
    {
        RdbItf_printf("rdb_proc_readYP2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读遥测(按浮点)
* RETURNS: 
*/  
extern int rdb_proc_readYC_float
(
/*in*/SB_HEAD *sb_head,                    /*软总线报文信息*/
/*in*/u_int   appid,                      /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
/*in*/u_int   num,                        /*读取数目*/
/*out*/u_int  *back_num,                  /*返回条目数目*/
/*out*/float  *data,
/*out*/u_char *quality										/*品质描述*/
)
{
    if(rdb_proc_readYC_float2(appid,list_no,begin_no,num,back_num,data,quality)<0)
    {
        RdbItf_printf("rdb_proc_readYC_float2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读取引用表的引用条目数目
* RETURNS: 
*/  
extern int rdb_proc_get_list_num
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   app_id,                     /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*out*/u_short   *num                     /*引用表条目数*/
)
{
    if(rdb_proc_get_list_num2(app_id,list_no,num)<0)
    {
        RdbItf_printf("rdb_proc_get_list_num2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 按引用表读
* RETURNS: 
*/  
extern int rdb_proc_read_list
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   app_id,                     /*规约的APP_ID*/
/*in*/u_int   list_no,                    /*引用表号*/
/*in*/u_int   begin_no,                   /*条目数*/  /*从0开始编号*/
/*in*/u_int   num,                        /*读取数目*/
/*in*/u_char  kod,
/*in*/u_short len,                        /*缓冲的长度*/
/*out*/u_char   *data 
)
{
    if(rdb_proc_read_list2(app_id,list_no,begin_no,num,kod,len,data)<0)
    {
        RdbItf_printf("rdb_proc_read_list return error");
        return -1;
    }
    else
    {
        return 0;
    }
}


/*******************************************************************************
* Description: 下发报文
* RETURNS: 
*/ 
extern int rdb_proc_dispatch_top
(
/*in*/SB_HEAD *sbhead,                    /*软总线报文信息*/
/*in*/u_int   return_id,
/*in*/u_short len,
/*in*/u_char  *buf
)
{
    if(rdb_proc_dispatch_top2(sbhead->source_app_id,sbhead->source_task_id,return_id,len,buf)<0)
    {
        RdbItf_printf("rdb_proc_dispatch_top2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 上发报文
* RETURNS: 
*/
extern int rdb_proc_dispatch_bottom
(
/*in*/SB_HEAD *sbhead,                    /*软总线报文信息*/
/*in*/u_short len,
/*in*/u_char  *buf
)
{
    if(rdb_proc_dispatch_bottom2(len,buf)<0)
    {
        RdbItf_printf("rdb_proc_dispatch_bottom2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 注册条目事件
* RETURNS: 
*/
extern int rdb_proc_register_hook
(
/*in*/SB_HEAD *sb_head,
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
    if(rdb_proc_register_hook2(app_id,task_id,return_id,list_app_id,list_no,no,send_period,type,len,expression)<0)
    {
        RdbItf_printf("rdb_proc_register_hook2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 注册所有条目的事件
* RETURNS: 
*/
extern int rdb_proc_register_hookA
(
/*in*/SB_HEAD *sb_head,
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
    if(rdb_proc_register_hookA2(app_id,task_id,return_id,list_type,hook_type,send_period,len,expression)<0)
    {
        RdbItf_printf("rdb_proc_register_list_hookA2 return error");
        return -1;
    }
    else
    {
//        RdbItf_printf(">>>rdb_proc_register_list_hookA2 return CM_OK");
        return 0;
    }
}

/*******************************************************************************
* Description: 注册一个引用表的所有条目的hook
* RETURNS: 
*/
extern int rdb_proc_register_list_hook
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int app_id,                 /*注册者的app_id*/
/*in*/u_int task_id,                /*注册者的task_id*/
/*in*/u_int return_id,              /*注册者的return_id*/
/*in*/u_int list_app_id,            /*引用表的app_id*/
/*in*/u_short list_no,              /*引用表的编号*/
/*in*/u_char type,                  /*事件类型*/  /* 0x01:变化 */
                                                  /* 0x02:定时  */  
                                                  /* 0x04:问答  */  
                                                  /* 0x08:有条件变化上送 */   
/*in*/u_short send_period,  
/*in*/u_short len,
/*in*/u_char* expression            /*条件变化上送表达式*/           
)
{
    if(rdb_proc_register_list_hook2(app_id,task_id,return_id,list_app_id,list_no,type,send_period,len,expression)<0)
    {
        RdbItf_printf("rdb_proc_register_list_hook2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}


/*******************************************************************************
* Description: 注册关联条目
* RETURNS: 
*/
extern int rdb_proc_registerRelate
(
/*in*/SB_HEAD *sb_head,                    /*软总线报文信息*/
/*in*/u_int index,
/*in*/u_int relate
)
{
	struct  ELEMENT* entry;

	entry = searchEntry(index);
	if (entry == NULL)
	{
#ifdef _MDL_RDB_DEBUG_
		RdbItf_printf("[rdb_proc_registerRelate2]:can't find [index=0x%x]", index);
#endif
		return -1;
	}
	else
	{
		entry->relate = relate;
		return 0;
	}
}

/*******************************************************************************
* Description: 注册引用表的引用对象
* RETURNS: 
*/
extern int rdb_proc_add_list_owner
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int source_appid,   
/*in*/u_int source_taskid,                       
/*in*/u_int return_id,
/*in*/u_int appid,                        /*规约的APP_ID*/                
/*in*/u_short list_no                     /*引用表号*/   
)
{

    if(rdb_proc_add_list_owner2(source_appid,source_taskid,return_id,appid,list_no)<0)
    {
        RdbItf_printf("rdb_proc_add_list_owner2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 删除引用表的引用对象
* RETURNS: 
*/
extern int rdb_proc_delete_list_owner
(
/*in*/SB_HEAD *sb_head,                   /*软总线报文信息*/
/*in*/u_int source_appid,   
/*in*/u_int source_taskid,                       
/*in*/u_int return_id,
/*in*/u_int appid,                        /*规约的APP_ID*/
/*in*/u_short list_no                       /*引用表号*/
)
{

    if(rdb_proc_delete_list_owner2(source_appid,source_taskid,return_id,appid,list_no)<0)
    {
        RdbItf_printf("rdb_proc_delete_list_owner2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读单个装置通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_dev_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_short addr,
/*out*/u_char *state
)
{
    if(rdb_proc_get_dev_sta2(addr,state)<0)
    {
        RdbItf_printf("rdb_proc_get_dev_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读所有装置通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_all_dev_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   period					/*上送周期(ms) 0:单次上送*/
)
{
    if(rdb_proc_get_all_dev_sta2(sb_head->source_app_id,sb_head->source_task_id,period)<0)
    {
        RdbItf_printf("rdb_proc_get_dev_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}


/*******************************************************************************
* Description: 读所有连接通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_all_conn_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   period					/*上送周期(ms) 0:单次上送*/
)
{
  
    if(rdb_proc_get_all_conn_sta2(sb_head->source_app_id,sb_head->source_task_id,period)<0)
    {
        RdbItf_printf("rdb_proc_get_all_conn_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}


/*******************************************************************************
* Description: 写单个装置通讯状态
* RETURNS: 
*/
extern int rdb_proc_set_dev_net_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_short addr,
/*in*/u_char no,                          /*0x01:A网  0x02:B网   0x03: 双网(装置状态) */
/*in*/u_char state
)
{
    if(rdb_proc_set_dev_net_sta2(addr,no,state)<0)
    {
        RdbItf_printf("rdb_proc_set_dev_net_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}



extern int rdb_proc_set_devs_net_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/struct  DEVS_NET_STA * devs_sta
)
{
    if(rdb_proc_set_devs_net_sta2(devs_sta)<0)
    {
        RdbItf_printf("rdb_proc_set_devs_net_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}
  

/*******************************************************************************
* Description: 写单个装置通讯状态
* RETURNS: 
*/
extern int rdb_proc_set_dev_run_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_short addr,
/*in*/u_char state
)
{
	struct  SYS_TIME t;
	int     time;
	int     dev_no;
	u_char  sta;
	u_char  dpi;

	if (state>3)
	{
		return -1;
	}
	dev_no = search_no_in_dev_tab(addr);
	if (dev_no<0)
	{
#ifdef _MDL_RDB_DEBUG_
		RdbItf_printf("can't find device [%d]!", addr);
#endif
		return -1;
	}

	sys_get_time(&t);
	time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;

	sta = Rdb_database_p->dev_sta[dev_no];
	sta = sta & 0xF0;
	sta = sta | state;

	if (sta != Rdb_database_p->dev_sta[dev_no])
	{
		if (configed == CM_YES)
		{
			Rdb_database_p->dev_sta[dev_no] = sta;
#ifdef _MDL_RDB_DEBUG_    
			RdbItf_printf("device state [%d] %s", addr, run_state_str[state]);
#endif

			if (state == DEV_STA_REPAIR)
			{
				dpi = 0x02;
			}
			else
			{
				dpi = 0x01;
			}
			yx_soe(addr, 255, 4, dpi, time);
		}
	}
	save_dev_run_sta();
	return 0;
}

/*******************************************************************************
* Description: 读单个串口通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_com_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char board_no,  
/*in*/u_char com_no,
/*out*/u_char *state
)
{
	if (board_no<1)
	{
		return -1;
	}

	if ((board_no - 1<SYS_BOARD_NUM) && (com_no<SYS_COM_NUM))
	{
		if (sys_dccu_precept == 2)
		{
			if (rdb_config_data.board_data[board_no - 1].com_use_flag[com_no] >= 512)				/*对下规约连接*/
			{
				if (sys_ccu_running == SYS_ACTIVE)
				{
					*state = rdb_config_data.board_data[board_no - 1].com_sta[com_no];
				}
				else
				{
					*state = rdb_config_data.board_data[board_no - 1].com_sta_b[com_no];
				}
			}
			else
			{
				*state = rdb_config_data.board_data[board_no - 1].com_sta[com_no];
			}
		}
		else
		{
			*state = rdb_config_data.board_data[board_no - 1].com_sta[com_no];
		}

		return 0;
	}
	return -1;
}

/*******************************************************************************
* Description: 读单个串口通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_self_com_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char board_no,  
/*in*/u_char com_no,
/*out*/u_char *state
)
{
	if (board_no<1)
	{
		return -1;
	}
	if ((board_no - 1<SYS_BOARD_NUM) && (com_no<SYS_COM_NUM))
	{
		*state = rdb_config_data.board_data[board_no - 1].com_sta[com_no];
		return 0;
	}

	return -1;
}

/*******************************************************************************
* Description: 写单个串口通讯状态
* RETURNS: 
*/
extern int rdb_proc_set_com_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char board_no,  
/*in*/u_char com_no,
/*in*/u_char state
)
{
    if(rdb_proc_set_com_sta2(board_no,com_no,state)<0)
    {
        RdbItf_printf("rdb_proc_set_com_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}
/*******************************************************************************
* Description: 读单个网络口通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_con_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char board_no,  
/*in*/u_char con_no,
/*out*/u_char *state
)
{
    if(rdb_proc_get_con_sta2(board_no,con_no,state)<0)
    {
        RdbItf_printf("rdb_proc_get_con_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 读单个网络口通讯状态
* RETURNS: 
*/
extern int rdb_proc_get_self_con_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char board_no,  
/*in*/u_char con_no,
/*out*/u_char *state
)
{
    if(rdb_proc_get_self_con_sta2(board_no,con_no,state)<0)
    {
        RdbItf_printf("rdb_proc_get_self_con_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 写单个网络口通讯状态
* RETURNS: 
*/
extern int rdb_proc_set_con_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char board_no,
/*in*/u_char con_no,
/*in*/u_char state
)
{
    if(rdb_proc_set_con_sta2(board_no,con_no,state)<0)
    {
		//tql_debug
        //RdbItf_printf("rdb_proc_set_con_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 获取当前通讯装置的主备运行状态
* RETURNS: 
*/
extern int rdb_proc_get_M_S_sta
(
/*in*/SB_HEAD *sb_head,
/*out*/u_char *state
)
{
    if(rdb_proc_get_M_S_sta2(state)<0)
    {
        RdbItf_printf("rdb_proc_get_M_S_sta2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
}    

/*******************************************************************************
* Description: 获取当前时间
* RETURNS: 
*/
extern int rdb_proc_get_time
(
/*in*/SB_HEAD *sb_head,
/*out*/struct SYS_TIME *t
)
{
    if(rdb_proc_get_time2(t)<0)
    {
        RdbItf_printf("rdb_proc_get_time2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 设置当前时间
* RETURNS: 
*/
extern int rdb_proc_set_time
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   appid,                      /*时间源的appid*/
/*in*/struct SYS_TIME *t,
/*in*/int  period                         /*对时周期*/
)
{
    if(rdb_proc_set_time2(appid,t,period)<0)
    {
        RdbItf_printf("rdb_proc_set_time2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 查找扰动数据说明(状态量)
* RETURNS: 
*/
extern int rdb_proc_search_distub
(
/*in*/SB_HEAD *sb_head,
/*in*/u_short addr,
/*in*/u_char  fun,
/*in*/u_char  inf,
/*out*/u_int  *index, 
/*out*/u_char   *description
)
{
    description[0]='\0';  
    
    if(rdb_proc_search_distub2(addr,fun,inf,index,description)<0)
    {
        RdbItf_printf("rdb_proc_search_distub2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 查找扰动数据说明(模拟量)
* RETURNS: 
*/
extern int rdb_proc_search_with_acc
(
/*in*/SB_HEAD *sb_head,
/*in*/u_short addr,
/*in*/u_char  acc,
/*out*/u_int  *index, 
/*out*/u_char *dimension,
/*out*/u_char *description,
/*out*/u_char *phase
)
{
    dimension[0]='\0';  
    description[0]='\0';  
    
    if(rdb_proc_search_with_acc2(addr,acc,index,dimension,description,phase)<0)
    {
        RdbItf_printf("rdb_proc_search_with_acc2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 获取关联条目
* RETURNS: 
*/
extern int rdb_proc_get_relate
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   index,
/*out*/u_int* relate
)
{
    if(rdb_proc_get_relate2(index,relate)<0)
    {
        RdbItf_printf("rdb_proc_getRelate2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 获取FUN INF
* RETURNS: 
*/
extern int rdb_proc_getFunInf
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   index,
/*out*/u_char *fun,
/*out*/u_char *inf
)
{
    if(rdb_proc_getFunInf2(index,fun,inf)<0)
    {
        RdbItf_printf("rdb_proc_getFunInf2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 根据实际引用表条目查找组号条目号
* RETURNS: 
*/
extern int rdb_proc_get_group_entry
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int app_id,                       /*引用表的app_id*/
/*in*/u_short list_no,                    /*引用表号*/              
/*in*/u_short no,                         /*引用序号*/  
/*out*/u_int *index                 
)
{

    if(rdb_proc_get_group_entry2(app_id,list_no,no,index)<0)
    {
        RdbItf_printf("rdb_proc_get_group_entry2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 获取装置的个数，包括虚装置
* RETURNS: 
*/  
extern int rdb_proc_get_dev_num
(
/*in*/SB_HEAD *sb_head,
/*out*/u_short *num                 
)
{
    if(rdb_proc_get_dev_num2(num)<0)
    {
        RdbItf_printf("rdb_proc_get_dev_num2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 注册装置状态消息
* RETURNS: 
*/  
extern int rdb_proc_register_dev_stat
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int  app_id,
/*in*/u_int  task_id,
/*in*/u_int  return_id
)
{
    if(rdb_proc_register_dev_stat2(app_id,task_id,return_id)<0)
    {
        RdbItf_printf("rdb_proc_register_dev_stat2 return error");
        return -1;
    }
    else
    {
        return 0;
}
} 

/*******************************************************************************
* Description: 注册故障信息报文
* RETURNS: 
*/  
extern int rdb_proc_register_mon_msg
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int  app_id,
/*in*/u_int  task_id,
/*in*/u_int  return_id
)
{
    if(rdb_proc_register_mon_msg2(app_id,task_id,return_id)<0)
    {
        RdbItf_printf("rdb_proc_register_mon_msg2 return error");
        return -1;
    }
    else
    {
        return 0;
    }
} 


/*******************************************************************************
* Description: 根据装置no获取装置地址
* RETURNS: 
*/  
extern int rdb_proc_get_dev_addr
(
/*in*/SB_HEAD *sb_head,
/*in*/u_short  dev_no,
/*out*/u_short  *real_addr,
/*out*/u_short  *dummy_addr
)
{
	if (dev_no >= dev_tab_ptr->dev_num)
	{
		return -1;
	}

	*real_addr = dev_tab_ptr->dev[dev_no].addr;
	*dummy_addr = dev_tab_ptr->dev[dev_no].dummy_addr;

	return 0;
} 

/*******************************************************************************
* Description: 同步报文查询
* RETURNS: 
*/  
extern int rdb_proc_get_data_synch
(
/*in*/SB_HEAD *sb_head,
/*in*/u_int   app_id,
/*in*/u_int   task_id,
/*in*/u_int   object_id,
/*in*/struct  EXT_ASDU21 *asdu_p,         /*装置真实地址*/
/*in*/u_char  filter_flag,                /*过滤标记  =CM_YES:过滤方式*/
/*in*/u_short max_len,                    /*运行返回报文最大长度*/
/*out*/int    *error_no,                  /* 0:未知  
                                             1:该装置不存在 
                                             2:该装置数据未建立完成 
                                             3:
                                                         */
/*out*/u_short *len,                      /*asdu报文长度*/
/*out*/u_char  *buf                       /*asdu报文*/
)
{
    if(rdb_proc_get_data_synch2(app_id,task_id,object_id,asdu_p,filter_flag,max_len,error_no,len,buf)<0)
    {
        return -1;
    }
    else
    {
        return 0;
    }
}

/*获取组标题*/
extern int rdb_proc_get_group_name
(
/*in*/SB_HEAD  *sb_head,
/*in*/u_short  dev_addr,
/*IN*/u_char   group_no,
/*out*/u_char  *group_name
)
{
    if(rdb_proc_get_group_name2(dev_addr,group_no,group_name)<0)
    {
        RdbItf_printf("rdb_proc_get_group_name2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}
  
/*获取组类型*/
extern int rdb_proc_get_group_type
(
/*in*/SB_HEAD  *sb_head,
/*in*/u_short  dev_addr,
/*IN*/u_char   group_no,
/*out*/u_char  *type
)
{
    if(rdb_proc_get_group_type2(dev_addr,group_no,type)<0)
    {
        RdbItf_printf("rdb_proc_get_group_type2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 获取位串描述
* RETURNS: 
*/  
extern int rdb_proc_get_bit_decs
(
/*in*/SB_HEAD  *sb_head,
/*in*/u_short  dev_addr,
/*in*/u_char   group_no,
/*in*/u_char   entry_no,
/*in*/u_char   no,                        /*位编号 0起始*/
/*out*/u_char  *decs                      /*第no位的描述 最大长度40个字节*/ 
)
{
    if(rdb_proc_get_bit_decs2(dev_addr,group_no,entry_no,no,decs)<0)
    {
        RdbItf_printf("rdb_proc_get_bit_decs2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 获取位串描述(一组)
* RETURNS: 
*/  
extern int rdb_proc_get_bits_decs
(
/*in*/SB_HEAD  *sb_head,
/*in*/u_short  dev_addr,
/*in*/u_char   group_no,
/*in*/u_char   entry_no,
/*out*/u_char  *num,                      /*位串描述个数*/
/*out*/u_char  *decs                      /*位串描述数组 最多32个位 每个描述最大长度40个字节 数组长度必须是 32*40*/ 
)
{
    if(rdb_proc_get_bits_decs2(dev_addr,group_no,entry_no,num,decs)<0)
    {
        RdbItf_printf("rdb_proc_get_bits_decs2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 



/*******************************************************************************
* Description: 通过id获得属性列表
* RETURNS: 
*/  
extern int rdb_proc_get_prop_list_by_id
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_int     id,                       /*属性域id*/
/*out*/u_int    *num,                     /*属性数目*/
/*out*/u_int    *props                    /*属性id数组 最大50个属性*/
)
{
    if(rdb_proc_get_prop_list_by_id2(id,num,props)<0)
    {
        RdbItf_printf("rdb_proc_get_prop_list_by_id return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 通过属性域名获得属性列表
* RETURNS: 
*/  
extern int rdb_proc_get_prop_list_by_name
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_char    *name,                    /*属性域名*/
/*out*/u_int    *num,                     /*属性数目*/
/*out*/u_int    *props                    /*属性id数组*/
)
{
    name[39]='\0'; 
    
    if(rdb_proc_get_prop_list_by_name2(name,num,props)<0)
    {
        RdbItf_printf("rdb_proc_get_prop_list_by_name2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 


/*******************************************************************************
* Description: 通过id获得属性
* RETURNS: 
*/ 
extern int rdb_proc_get_prop_by_id
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_int     filed_id,                 /*属性域id*/     
/*in*/u_int     no,                       /*设备的顺序号 0起始*/ 
/*in*/u_int     prop_id,                  /*属性id*/            
/*out*/struct   PROP_DATA *prop_data
)
{
    if(rdb_proc_get_prop_by_id2(filed_id,no,prop_id,prop_data)<0)
    {
        RdbItf_printf("rdb_proc_get_prop_by_id2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 通过名称获得属性
* RETURNS: 
*/ 
extern int rdb_proc_get_prop_by_name
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_char    *filed_name,              /*属性域名 长度为40*/  
/*in*/u_int     no,                       /*设备的顺序号 0起始*/ 
/*in*/u_char    *prop_name,               /*属性id*/            
/*out*/struct   PROP_DATA *prop_data
)
{
    if(rdb_proc_get_prop_by_name2(filed_name,no,prop_name,prop_data)<0)
    {
        RdbItf_printf("rdb_proc_get_prop_list_by_name2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 通过id设置属性
* RETURNS: 
*/ 
extern int rdb_proc_set_prop_by_id
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_int     filed_id,                 /*属性域id*/     
/*in*/u_int     no,                       /*设备的顺序号 0起始*/ 
/*in*/u_int     prop_id,                  /*属性id*/            
/*in*/struct    PROP_DATA *prop_data
)
{
    if(rdb_proc_set_prop_by_id2(filed_id,no,prop_id,prop_data)<0)
    {
        RdbItf_printf("rdb_proc_set_prop_by_id2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 通过名称设置属性
* RETURNS: 
*/ 
extern int rdb_proc_set_prop_by_name
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_char    *filed_name,              /*属性域名 长度为40*/  
/*in*/u_int     no,                       /*设备的顺序号 0起始*/ 
/*in*/u_char    *prop_name,               /*属性名称 长度为40*/            
/*in*/struct    PROP_DATA *prop_data
)
{
    filed_name[39]='\0'; 
    prop_name[39]='\0'; 
    
    if(rdb_proc_set_prop_by_name2(filed_name,no,prop_name,prop_data)<0)
    {
        RdbItf_printf("rdb_proc_set_prop_by_name2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 通过id获得一次设备数目
* RETURNS: 
*/ 
extern int rdb_proc_get_equip_num_by_id
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_int     filed_id,                 /*属性域id*/   
/*out*/u_int    *num                      /*属性数目*/
)
{
    if(rdb_proc_get_equip_num_by_id2(filed_id,num)<0)
    {
        RdbItf_printf("rdb_proc_get_equip_num_by_id2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 通过名称获得一次设备数目
* RETURNS: 
*/ 
extern int rdb_proc_get_equip_num_by_name
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_char    *filed_name,              /*属性域名 长度为40*/  
/*out*/u_int    *num                      /*属性数目*/
)
{
    filed_name[39]='\0'; 
    
    if(rdb_proc_get_equip_num_by_name2(filed_name,num)<0)
    {
        RdbItf_printf("rdb_proc_get_equip_num_by_name2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 


/*******************************************************************************
* Description: 人工置数
* RETURNS: 
*/ 
extern int rdb_proc_manual_set
(
/*in*/SB_HEAD   *sb_head,
/*in*/struct MANUAL_SET_DATA *set_data,         /*人工置数数据*/
/*out*/struct MANUAL_SET_RESULT *result
)
{
    if(rdb_proc_manual_set2(set_data,result)<0)
    {
        RdbItf_printf("rdb_proc_manual_set2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
} 

/*******************************************************************************
* Description: 按条目清除人工置数
* RETURNS: 
*/ 
extern int rdb_proc_manual_clear
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_short   dev_addr, 
/*in*/u_char    group_no, 
/*in*/u_char    entry_no, 
/*out*/u_char   *result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    if(rdb_proc_manual_clear2(dev_addr,group_no,entry_no,result)<0)
    {
        RdbItf_printf("rdb_proc_manual_clear2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 按装置清除人工置数
* RETURNS: 
*/ 
extern int rdb_proc_manual_clear_dev
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_short   dev_addr,
/*out*/u_char   *result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    if(rdb_proc_manual_clear_dev2(dev_addr,result)<0)
    {
        RdbItf_printf("rdb_proc_manual_clear_dev2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 清除全部人工置数
* RETURNS: 
*/ 
extern int rdb_proc_manual_clear_all
(
/*in*/SB_HEAD   *sb_head,
/*out*/u_char   *result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    if(rdb_proc_manual_clear_all2(result)<0)
    {
        RdbItf_printf("rdb_proc_manual_clear_all2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 按引用表清除人工置数
* RETURNS: 
*/ 
extern int rdb_proc_manual_clear_list
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_int     list_appid,               /*引用表的appid*/
/*in*/u_int     list_no,                  /*引用表号*/
/*out*/u_char   *result                   /*返回结构 CM_NO 失败  CM_YES 成功*/
)
{
    if(rdb_proc_manual_clear_list2(list_appid,list_no,result)<0)
    {
        RdbItf_printf("rdb_proc_manual_clear_list2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}



/*******************************************************************************
* Description: 获取条目的人工置数状态
* RETURNS: 
*/ 
extern int rdb_proc_get_manual_sta
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_short   dev_addr, 
/*in*/u_char    group_no, 
/*in*/u_char    entry_no, 
/*out*/u_char   *state   
)
{
    if(rdb_proc_get_manual_sta2(dev_addr,group_no,entry_no,state)<0)
    {
        RdbItf_printf("rdb_proc_get_manual_sta2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 获取遥脉组号
* RETURNS: 
*/ 
extern int rdb_proc_get_ym_group_no
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_short   dev_addr,
/*out*/u_char   *num,
/*out*/u_char   *group_no                 /*遥脉组号  最大10个*/
)
{
    if(rdb_proc_get_ym_group_no2(dev_addr,num,group_no)<0)
    {
        RdbItf_printf("rdb_proc_get_ym_group_no return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 获取装置建库完成状态
* RETURNS: 
*/  
extern int rdb_proc_dev_done_sta
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_short   dev_addr, 
/*out*/u_char   *state   
)
{
    if(rdb_proc_dev_done_sta2(dev_addr,state)<0)
    {
        RdbItf_printf("rdb_proc_dev_done_sta2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    } 
}

/*******************************************************************************
* Description: 获取数据库模块就绪状态
* RETURNS: 
*/ 
extern int rdb_proc_get_rdb_sta
(
/*in*/SB_HEAD   *sb_head,
/*out*/u_char   *state   
)
{
    if(rdb_proc_get_rdb_sta2(state)<0)
    {
        RdbItf_printf("rdb_proc_get_rdb_sta2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 获取品质描述
* RETURNS: 
*/ 
extern int rdb_proc_get_entry_qds
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_short   dev_addr, 
/*in*/u_char    group_no, 
/*in*/u_char    entry_no, 
/*out*/u_char   *qds   
)
{
    if(rdb_proc_get_entry_qds2(dev_addr,group_no,entry_no,qds)<0)
    {
        RdbItf_printf("rdb_proc_get_entry_qds2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    } 
}

/*******************************************************************************
* Description: 注册定值变化上送
* RETURNS: 
*/ 
extern int rdb_proc_login_set_change
(
/*in*/SB_HEAD   *sb_head,
/*in*/u_int     app_id,
/*in*/u_int     task_id,
/*in*/u_int     return_id,
/*in*/u_char    type
)
{
    if(rdb_proc_login_set_change2(app_id,task_id,return_id,type)<0)
    {
        RdbItf_printf("rdb_proc_login_set_change2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 设置GPS状态
* RETURNS: 
*/ 
extern int rdb_proc_set_gps_sta
(
/*in*/SB_HEAD *sb_head,
/*in*/u_char    state
)
{
    if(rdb_proc_set_gps_sta2(state)<0)
    {
        RdbItf_printf("rdb_proc_set_gps_sta2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}


/*******************************************************************************
* Description: 获取GPS状态
* RETURNS: 
*/ 
extern int rdb_proc_get_gps_sta
(
/*in*/SB_HEAD   *sb_head,
/*out*/u_char   *state
)
{
    if(rdb_proc_get_gps_sta2(state)<0)
    {
        RdbItf_printf("rdb_proc_get_gps_sta2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
* Description: 获取装置CPU信息
* RETURNS: 
*/ 
extern int rdb_proc_get_cpu_info
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_short   dev_addr, 
/*out*/u_char   *cpu_num, 
/*out*/u_char   *cpu_no		
)
{
    if(rdb_proc_get_cpu_info2(dev_addr,cpu_num,cpu_no)<0)
    {
        RdbItf_printf("rdb_proc_get_cpu_info2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*召唤文件目录*/
extern int rdb_proc_call_dir
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_short   dev_addr, 
/*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配 每个模块使用一个唯一ID*/
/*in*/u_char    type, 										/*文件类型  0:波形文件 1:配置文件 3-244:其他文件 255:所有文件*/
/*in*/u_int     name_len,	
/*in*/u_char    *dir_name,			
/*out*/int      *error_no 								/*响应结果 0:正确响应 1:正在等待上一次调用返回 2:其他*/	
)
{
    if(rdb_proc_call_dir2(sb_head->source_app_id,sb_head->source_task_id,dev_addr,cmd_id,type,name_len,dir_name,error_no)<0)
    {
        RdbItf_printf("rdb_proc_call_dir2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }	
}

/*响应召唤文件目录*/
extern int rdb_proc_call_dir_ack
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_short   dev_addr, 
/*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配*/
/*in*/int       result, 									/*响应结果 0:正确响应 1:不支持该命令 2:无所召唤内容 3:其他*/
/*in*/u_char    type, 										/*文件类型  0:波形文件 1:配置文件 3-244:其他文件 255:所有文件*/
/*in*/u_int     name_len,	
/*in*/u_char    *dir_name			
)
{
    if(rdb_proc_call_dir_ack2(dev_addr,cmd_id,result,type,name_len,dir_name)<0)
    {
        RdbItf_printf("rdb_proc_call_dir_ack2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }		
}

/*召唤文件*/
extern int rdb_proc_call_file
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_short   dev_addr, 
/*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配*/
/*in*/u_int     name_len,	
/*in*/u_char    *file_name,
/*out*/int      *error_no  								/*响应结果 0:正确响应 1:正在等待上一次调用返回 2:其他*/			
)
{
    if(rdb_proc_call_file2(sb_head->source_app_id,sb_head->source_task_id,dev_addr,cmd_id,name_len,file_name,error_no)<0)
    {
        RdbItf_printf("rdb_proc_call_file2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}

/*响应召唤文件*/
extern int rdb_proc_call_file_ack
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_short   dev_addr, 
/*in*/u_int     cmd_id, 									/*招唤命令标识，用于跟返回匹配,每个模块使用一个唯一ID*/
/*in*/int       result, 									/*响应结果 0:正确响应 1:不支持该命令 2:无所召唤内容 3:其他*/
/*in*/u_int     name_len,	
/*in*/u_char    *file_name			
)
{
    if(rdb_proc_call_file_ack2(dev_addr,cmd_id,result,name_len,file_name)<0)
    {
        RdbItf_printf("rdb_proc_call_file_ack2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }		
}

/*获取条目在应用表中的序号*/
extern int rdb_proc_get_no_in_list
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_int     list_appid,               /*引用表的appid*/
/*in*/u_int     list_no,                  /*引用表号*/
/*in*/u_int     index,                  	/*条目*/
/*out*/int     	*no												/*条目在应用表中的序号 >=0有效 -1未找到*/	
)
{
    if(rdb_proc_get_no_in_list2(list_appid,list_no,index,no)<0)
    {
        RdbItf_printf("rdb_proc_get_no_in_list2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }
}


/*注册遥控闭锁条件*/
extern int rdb_proc_register_ykbs
(
/*in*/SB_HEAD   *sb_head,	
/*in*/u_int     appid,               			/*遥控源的appid*/
/*in*/u_int     yk_index,
/*in*/u_int     yx_index,                  	/*关联遥信*/
/*in*/u_char    type,                  		/*1:遥控分 2遥控合 3遥控分合*/
/*in*/u_char   	condition									/*bit1=0:遥信分闭锁遥控  bit1>0:遥信合闭锁遥控 bit8=0:遥信无效闭锁遥控 bit8=1:遥信无效不闭锁遥控 */
)
{
    if(rdb_proc_register_ykbs2(appid,yk_index,yx_index,type,condition)<0)
    {
        RdbItf_printf("rdb_proc_register_ykbs2 return error! ");
        return -1;
    }
    else
    {
        return 0;
    }	
}


static	void	sys_sortIndex(struct SYS_INDEX_LIST * lp)
{
	int	i,j,no;
	u_int	num0,num1,num2;
	int	current,cur_no,index_num1;	
	
	if(lp->item_num<=1) return;
	for(i=1;i<lp->item_num;i++){
		current=lp->item[i]._index;
		cur_no =lp->item[i]._no;
		num0=0;num2=i-1;num1=num2/2;		
		if(current<lp->item[num0]._index)no=num0;
		else	{
			if(current>lp->item[num2]._index)no=i;
			else	{
				while(1){
					index_num1=lp->item[num1]._index;
					if(current< index_num1){
						num2=num1;
						num1=(num0+num2)/2;
						if(num1<=num0){
							no=num2;
							break;
						}
					}
					else {
						num0=num1;
						num1=(num0+num2)/2;
						if(num1<=num0){
							no=num2;
							break;
						}
					}
				}
			}
		}
		for(j=i;j>no;j--){
			lp->item[j]._index=lp->item[j-1]._index;
			lp->item[j]._no   =lp->item[j-1]._no;
		}
		lp->item[no]._index=current;
		lp->item[no]._no=cur_no;
	}
}

extern	struct	SYS_INDEX_LIST *sys_createIndexlist(struct SYS_STRSTREAM *strp,u_int app_id,u_int  task_id,u_int user_id,int event_type)
{
	int	 item_num,i,list_no,ret,tmp[6];
	struct	 SYS_INDEX_LIST 	*lp;
	struct 	 SB_HEAD	 	sh;
	char	 description[60];
	
	sh.source_app_id=app_id; 
  	sh.source_task_id=task_id;
  	sh.destination_app_id=RDB_APP_ID;
  	sh.destination_task_id=1;   	
	sys_strseeknext(strp);
  if(sys_language_flag==1){
        sscanf(&(strp->buf[strp->pos]),"ID of Info Subset=%d",&list_no);
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]),"Type of Info Subset=%d",&i);
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]),"Name of Info Subset=%s",description);
        sys_strseeknext(strp);
        sscanf(&(strp->buf[strp->pos]),"Number of Info Entry=%d",&item_num);
    }
    else{
      sscanf(&(strp->buf[strp->pos]),"引用表库号=%d",&list_no);
      sys_strseeknext(strp);
      sscanf(&(strp->buf[strp->pos]),"引用表类型=%d",&i);
      sys_strseeknext(strp);
      sscanf(&(strp->buf[strp->pos]),"引用表描述=%s",description);
      sys_strseeknext(strp);
      sscanf(&(strp->buf[strp->pos]),"表元素数目=%d",&item_num);
    }
	lp=(struct SYS_INDEX_LIST *)malloc(sizeof(struct SYS_INDEX_LIST)+(item_num-1)*sizeof(struct SYS_INDEX_ELEMENT));
	if(lp==NULL){
		RdbItf_printf("createIndexlist -- allocate memory failed,item_num=%d,line=%d!n",item_num,strp->line);
		sys_exitpro();
	}
	lp->list_no=list_no;
	lp->item_num=item_num;	
	for(i=0;i<item_num;i++){
		sys_strseeknext(strp);        /* 板卡地址，装置地址，组号，条目号，FUN,INF*/
		if(sys_language_flag==1)sscanf(&(strp->buf[strp->pos]),"Entry=%d,%d,%d,%d,%d",&tmp[0],&tmp[1],&tmp[2],&tmp[3],&tmp[4]);
		else		sscanf(&(strp->buf[strp->pos]),"引用=%d,%d,%d,%d,%d",&tmp[0],&tmp[1],&tmp[2],&tmp[3],&tmp[4]);
		lp->item[i].index=tmp[0]*0x10000+tmp[1]*0x100+tmp[2];	
		lp->item[i]._index=lp->item[i].index;
		lp->item[i]._no=i;
		lp->item[i].user_id=user_id;
		lp->item[i].fun_inf=tmp[3]*0x100+tmp[4];
		lp->item[i].bord_addr=tmp[0];	
	}
	sys_sortIndex(lp);
	if(event_type!=-1) {
		ret=rdb_proc_register_list_hook(&sh,app_id,task_id,user_id,app_id,lp->list_no,event_type,0,0,NULL);  	
  		if(ret!=0) {
  			RdbItf_printf("sys_createIndexlist err,the prog will exit ");
  			sys_exitpro();
  		}
  	}
	return	lp;
}

static void RdbItf_printf(const char *format,...)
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
    
    my_printf("[rdb_itf]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[rdb_itf]: %s \n",str);
    #endif
    
    return;
}
