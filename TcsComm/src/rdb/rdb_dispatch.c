#ifndef _WIN32
#include <arpa/inet.h>
#endif
#include    "rdb_dispatch.h"
#include "rdb_init.h"
#include "log.h"

struct  RDB_DISPATCH_STR* Rdb_dispatch_p;
static int not_suppt(u_int appid, u_int taskid, u_int object_id, u_short length, u_char *buf);
static void not_suppb(u_short length, u_char *buf);
static void *deal_dispatch_top_data(void *arg);
static void *deal_dispatch_bottom_data(void *arg);
static void *deal_dispatch_other_data(void *arg);
static  int set_time(u_int appid, u_int taskid, u_int object_id, u_short length, u_char *buf);
static  int generic_func(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int trans_generic_func(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int ordinary_cmd(u_int appid, u_int taskid, u_int object_id, u_short length, u_char *buf);
static  void  asdu1(u_short length, u_char *buf);
static  void  asdu2(u_short length, u_char *buf);
static  void  asdu3(u_short length, u_char *buf);
static  void  asdu4(u_short length, u_char *buf);
static  void  asdu5(u_short length, u_char *buf);
static  void  asdu6(u_short length, u_char *buf);
static  void  asdu10(u_short length, u_char *buf);
static  void  asdu11(u_short length, u_char *buf);
static  void  asdu36(u_short length, u_char *buf);
static  void  asdu37(u_short length, u_char *buf);
static  void  asdu38(u_short length, u_char *buf);
static  void  asdu39(u_short length, u_char *buf);
static  void  asdu40(u_short length, u_char *buf);
static  void  asdu41(u_short length, u_char *buf);
static  void  asdu42(u_short length, u_char *buf);
static  void  asdu43(u_short length, u_char *buf);
static  void  asdu44(u_short length, u_char *buf);
static  void  asdu45(u_short length, u_char *buf);
static  void  asdu46(u_short length, u_char *buf);
static  void  asdu47(u_short length, u_char *buf);
static  void  asdu50(u_short length, u_char *buf);
static  void  asdu64(u_short length, u_char *buf);
//static  void  asdu65(u_short length,u_char *buf);
static  void  asdu67(u_short length, u_char *buf);

static  int answer_yk_failed(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
//static  int answer_null_head(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf);
static  int answer_err_head(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int answer_err_group(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int answer_group_head(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
//static  int answer_trans_group_head(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf);
static  int answer_one_group(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int answer_one_entry(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int answer_one_entry_list(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static  int answer_allcall(u_int app_id, u_int task_id, u_int object_id, u_short length, u_char *buf);
static void ask_one_group_data(u_short dev_addr, u_char group);

static void start_update();
static void update_set_value();
static u_char dec_to_bcd(u_char data);

static  int insert_socket(u_int app_id, u_int task_id, u_char type, u_int object_id, u_char *buf, int timeout);
static  void  delete_socket(struct SOCKET_CHAIN * socket_match);
static  void  socket_timeout_check();
static struct SOCKET_CHAIN * search_with_addr_type(u_char *buf, u_char type, int timeout, u_char way);
static  int send_mon_message(u_char *buf, u_short length);
static  int send_socket_msg(struct SOCKET_CHAIN * socket_match, u_char *buf, u_short length);

static  struct  DEV_MSG_CHAIN *  search_dev_msg(u_short addr);
static  int send_dev_message(u_char *buf, u_short length);
static void save_fault_inf(struct ELEMENT *item_p, struct GDD_GID *datap);
static int check_CG_bit(struct ELEMENT *item);
static  void  period_hooks(void);
static  void  hook_one_group_value(struct HOOK *hkp, struct GROUP_DATA *group_p);
static void 	RdbDispatch_printf(const char *format,...);

extern	void	my_printf(const char *format,...);
extern  void  expcalc_calc_hook(void *dp, struct SYS_TIME *t);
extern  void  expcalc_calc(void *dp);
extern struct  LIST_OWNER * search_list_owner(u_int list_app_id,u_int list_no);
extern struct ELEMENT* search_FunInf_cpu_no_YK(u_short dev_addr, u_char  cpu_no, u_char fun, u_char inf);
extern  int  search_OneGroupEntryNum(u_int index,u_int app_id,u_int task_id,u_int return_id,u_char type);
extern struct  GDD_DATA* searchKod(struct ELEMENT * entry_p,  u_char kod);
extern int rdb_proc_dispatch_bottom2(u_short len,u_char  *buf);
extern int rdb_proc_get_dev_sta2(u_short addr,u_char *state);
extern int mdl_rdb_find_map_group(u_short dev_addr,u_char cpu_no,u_char orgin_group,u_char *map_group);
extern int rdb_check_ykbs(u_int appid,u_int yk_index,u_char type);
extern int mdl_rdb_find_orgin_group(u_short dev_addr,u_char map_group,u_char *cpu_no,u_char *orgin_group);
extern int rdb_proc_dev_done_sta2(u_short dev_addr, u_char *state);

extern void rdb_init_dispatch_var()
{
    int	ret;
    
    Rdb_dispatch_p=NULL;
    Rdb_dispatch_p=(struct RDB_DISPATCH_STR *)malloc(sizeof(struct RDB_DISPATCH_STR));
    if (Rdb_dispatch_p == NULL)
    {
        log_error("malloc Rdb_dispatch_p failed.");
        sys_exitpro();
    }
    
    Rdb_dispatch_p->dev_msg_head=NULL;
    Rdb_dispatch_p->set_time_head=NULL;
    Rdb_dispatch_p->socket_first=NULL;
    
    Rdb_dispatch_p->update_flag=CM_NO;
    Rdb_dispatch_p->update_set_fig=CM_NO;
    Rdb_dispatch_p->rdb_update_set_value_dev_no=0;
    Rdb_dispatch_p->rdb_update_set_value_group_no=0;
    
    ret=sys_sem_create(&(Rdb_dispatch_p->p_local_socket_lock_id), 1);
    if (-1 == ret)
    {
        log_error("Rdb_dispatch sys_sem_create failed.");
        sys_exitpro();
        return ;
    }
    
    return;
}

extern void rdb_init_dispatch(void)
{
    int     i,ret;
    
    for(i=0; i<256; i++) 
    {
        Rdb_dispatch_p->disp_table_top[i]=not_suppt;
    }
    Rdb_dispatch_p->disp_table_top[6]=set_time;
    Rdb_dispatch_p->disp_table_top[10]=generic_func;
    Rdb_dispatch_p->disp_table_top[20]=ordinary_cmd;
    Rdb_dispatch_p->disp_table_top[21]=generic_func;
    Rdb_dispatch_p->disp_table_top[100]=trans_generic_func;
    
    for(i=0; i<256; i++)
    {
        Rdb_dispatch_p->disp_table_bottom[i]=not_suppb;
    }
    Rdb_dispatch_p->disp_table_bottom[1]=asdu1;
    Rdb_dispatch_p->disp_table_bottom[2]=asdu2;
    Rdb_dispatch_p->disp_table_bottom[3]=asdu3;
    Rdb_dispatch_p->disp_table_bottom[4]=asdu4;
    Rdb_dispatch_p->disp_table_bottom[5]=asdu5;
    Rdb_dispatch_p->disp_table_bottom[6]=asdu6;
    Rdb_dispatch_p->disp_table_bottom[9]=asdu3;
    Rdb_dispatch_p->disp_table_bottom[10]=asdu10;
    Rdb_dispatch_p->disp_table_bottom[11]=asdu11;
    Rdb_dispatch_p->disp_table_bottom[36]=asdu36;
    Rdb_dispatch_p->disp_table_bottom[37]=asdu37;
    Rdb_dispatch_p->disp_table_bottom[38]=asdu38;
    Rdb_dispatch_p->disp_table_bottom[39]=asdu39;
    Rdb_dispatch_p->disp_table_bottom[40]=asdu40;
    Rdb_dispatch_p->disp_table_bottom[41]=asdu41; 
    Rdb_dispatch_p->disp_table_bottom[42]=asdu42; 
    Rdb_dispatch_p->disp_table_bottom[43]=asdu43; 
    Rdb_dispatch_p->disp_table_bottom[44]=asdu44; 
    Rdb_dispatch_p->disp_table_bottom[45]=asdu45; 
    Rdb_dispatch_p->disp_table_bottom[46]=asdu46; 
    Rdb_dispatch_p->disp_table_bottom[47]=asdu47; 
    Rdb_dispatch_p->disp_table_bottom[50]=asdu50;
    Rdb_dispatch_p->disp_table_bottom[51]=asdu50;
    Rdb_dispatch_p->disp_table_bottom[64]=asdu64;
    Rdb_dispatch_p->disp_table_bottom[65]=not_suppb;
    Rdb_dispatch_p->disp_table_bottom[67]=asdu67;   
    
    Rdb_dispatch_p->disp_table_bottom[101]=asdu1;
    Rdb_dispatch_p->disp_table_bottom[102]=asdu2;
    Rdb_dispatch_p->disp_table_bottom[103]=asdu3;
    Rdb_dispatch_p->disp_table_bottom[104]=asdu4;
    Rdb_dispatch_p->disp_table_bottom[105]=asdu5;
    Rdb_dispatch_p->disp_table_bottom[106]=asdu6;
    Rdb_dispatch_p->disp_table_bottom[109]=asdu3;
    Rdb_dispatch_p->disp_table_bottom[136]=asdu36;
    Rdb_dispatch_p->disp_table_bottom[137]=asdu37;
    Rdb_dispatch_p->disp_table_bottom[138]=asdu38;
    Rdb_dispatch_p->disp_table_bottom[139]=asdu39;
    Rdb_dispatch_p->disp_table_bottom[140]=asdu40;
    Rdb_dispatch_p->disp_table_bottom[141]=asdu41; 
    Rdb_dispatch_p->disp_table_bottom[142]=asdu42; 
    Rdb_dispatch_p->disp_table_bottom[143]=asdu43; 
    Rdb_dispatch_p->disp_table_bottom[144]=asdu44; 
    Rdb_dispatch_p->disp_table_bottom[145]=asdu45; 
    Rdb_dispatch_p->disp_table_bottom[146]=asdu46; 
    Rdb_dispatch_p->disp_table_bottom[147]=asdu47; 
    Rdb_dispatch_p->disp_table_bottom[150]=asdu50;
    Rdb_dispatch_p->disp_table_bottom[151]=asdu50;
    Rdb_dispatch_p->disp_table_bottom[164]=asdu64;
    
	FBInitCircle(&Rdb_dispatch_p->dispatch_top_cc, 200);
	FBInitCircle(&Rdb_dispatch_p->dispatch_btm_cc, 400);
	//FBInitCircle(&Rdb_dispatch_p->dispatch_oth_cc, 100);

	pthread_mutex_create(&Rdb_dispatch_p->mx_top);
	pthread_mutex_create(&Rdb_dispatch_p->mx_btm);

    ret=sys_thread_creat(deal_dispatch_top_data, NULL, 50000, PTHREAD_PRIORITY);
    if (ret < 0) {
        log_error("Rdb_dispatch sys_thread_creat top_data failed.");
        sys_exitpro();
        return ;
    }

    ret=sys_thread_creat(deal_dispatch_bottom_data, NULL, 50000, PTHREAD_PRIORITY);
    if (ret < 0) {
        log_error("Rdb_dispatch sys_thread_creat bottom_data failed.");
        sys_exitpro();
        return ;
    }
    ret=sys_thread_creat(deal_dispatch_other_data, NULL, 50000, PTHREAD_PRIORITY);
    if (ret < 0) {
        log_error("Rdb_dispatch sys_thread_creat other_data failed.");
        sys_exitpro();
        return ;
    }
    
    return;
}

/*******************************************************************************
* desc: 注册装置消息。对上服务（如主站104）查找装置消息，获得对下的装置，从而对下服务进行操作
* return: 
*/ 
void  rdb_proc_registerDevMsg(SB_HEAD *sb_head, u_int app_id, u_int task_id, u_short dev_addr, u_char type)
{
    struct DEV_MSG_CHAIN  *rhp,*rhp_last;
    
    //taskLock();
    sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
    rhp=Rdb_dispatch_p->dev_msg_head;
    while(rhp!=NULL)
    {
        if(rhp->dev_addr==dev_addr) 
        {
            rhp->app_id=app_id;
            rhp->task_id=task_id;
            rhp->type=type;
            //taskUnlock();
            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
            return;
        }
        rhp=rhp->next;
    }
    
    rhp=(struct DEV_MSG_CHAIN *) malloc(sizeof(struct DEV_MSG_CHAIN));
    if(rhp==NULL)
    {
        log_error("[register_dev_msg]: malloc fail !");
        //taskUnlock();
        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
        return;
    }
    rhp->next=NULL;
    rhp->app_id=app_id;
    rhp->task_id=task_id;
    rhp->dev_addr=dev_addr;
    rhp->type=type;
    if(Rdb_dispatch_p->dev_msg_head==NULL) 
    {
        Rdb_dispatch_p->dev_msg_head=rhp;
    }
    else  
    {
        rhp_last=Rdb_dispatch_p->dev_msg_head;
        while(rhp_last->next!=NULL)
        {
            rhp_last=rhp_last->next;
        }
        rhp_last->next=rhp;
    }
    //taskUnlock();
    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
}

/*******************************************************************************
* Description: 检查处理hook      
* RETURNS: 
*/  
extern  void  check_hooks(struct ELEMENT *item,struct GDD_GID *datap,u_char type)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct  HOOK      *hkp;
    struct  EXT_ASDU10  *asdu_p;
    struct  RDB_RESP_DATA   *resp_data; 
    int     CG_bit_flag;
    struct  LIST_OWNER * owner_p;
    struct  SYS_TIME t/*,t1*/;
    struct  GDD18 * dp;
    struct  GDD19 * mdp;
    struct  GDD20 * mmdp;
    struct  GDD202 * mmmdp;
    struct  GDD207 * mmmmdp;
    struct  GDD203 *gdd203p;
    struct  GDD204 *gdd204p;
    struct  GDD205 *gdd205p;
    u_short msecond;
    //u_int  time;
    
    if((item==NULL)||(datap==NULL))
    {
        return;
    }
    sys_get_time(&t);
    /* t1=t;*//*??????*/
    switch(datap->gdd[0])
    {
        case 203:
            gdd203p=(struct GDD203 *)(datap->gid);
            msecond=(u_short)(gdd203p->time[0])+(u_short)(gdd203p->time[1]);
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=gdd203p->time[2]&0x3f;
            t.hour=gdd203p->time[3]&0x1f;
            t.day=gdd203p->time[4]&0x1f;
            t.month=gdd203p->time[5]&0xf;
            t.year=gdd203p->time[6]+2000;
            break;
        case 204:
            gdd204p=(struct GDD204 *)(datap->gid);
            msecond=(u_short)(gdd204p->time[0])+(u_short)(gdd204p->time[1]);
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=gdd204p->time[2]&0x3f;
            t.hour=gdd204p->time[3]&0x1f;
            t.day=gdd204p->time[4]&0x1f;
            t.month=gdd204p->time[5]&0xf;
            t.year=gdd204p->time[6]+2000;
            break;
        case 205:
            gdd205p=(struct GDD205 *)(datap->gid);
            msecond=(u_short)(gdd205p->time[0])+(u_short)(gdd205p->time[1]);
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=gdd205p->time[2]&0x3f;
            t.hour=gdd205p->time[3]&0x1f;
            t.day=gdd205p->time[4]&0x1f;
            t.month=gdd205p->time[5]&0xf;
            t.year=gdd205p->time[6]+2000;
            break;
        case  18:
            dp=(struct GDD18 *)(datap->gid);
            msecond=(u_short)(dp->time[0])+(u_short)(dp->time[1])*256;
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=dp->time[2]&0x3f;
            t.hour=dp->time[3]&0x7f;
            break;
        case  19:
            mdp=(struct GDD19 *)(datap->gid);
            msecond=(u_short)(mdp->time[0])+(u_short)(mdp->time[1])*256;
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=mdp->time[2]&0x3f;
            t.hour=mdp->time[3]&0x7f;
            break;
        case   20:
            mmdp=(struct GDD20 *)(datap->gid);
            msecond=(u_short)(mmdp->time[0])+(u_short)(mmdp->time[1])*256;
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=mmdp->time[2]&0x3f;
            t.hour=mmdp->time[3]&0x7f;  
            break;  
        case  202:
            mmmdp=(struct GDD202 *)(datap->gid);
            msecond=(u_short)(mmmdp->time[0])+(u_short)(mmmdp->time[1])*256;
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=mmmdp->time[2]&0x3f;
            t.hour=mmmdp->time[3]&0x7f;
            break;   
        case  207:
            mmmmdp=(struct GDD207 *)(datap->gid);
            msecond=(u_short)(mmmmdp->time[0])+(u_short)(mmmmdp->time[1])*256;
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=mmmmdp->time[2]&0x3f;
            t.hour=mmmmdp->time[3]&0x7f;
            break;        
        default:
            break;
    }
    
//    ret=save_event(item,&t,datap,type);
//    if(ret<0)
//    {
//        RdbDispatch_printf("save_event err !");
//    }
    
    hkp=item->first;
    while(hkp!=NULL)
    {
        if((hkp->type&EXPCALC_TYPE)==EXPCALC_TYPE) 
        {
            //time=t.hour*0x1000000+t.minute*0x10000+t.second*1000+t.msecond;
            expcalc_calc_hook(hkp->object,&t); //复合信号
        }
        if((hkp->type&COS_TYPE)==COS_TYPE) 
        {
            resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
            asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.cos_hook_msg.buf);
            
            resp_data->result=HTONL(0);
            resp_data->interface_id=HTONL(RDB_PROC_COS_HOOK_MSG);                           
            resp_data->resp.cos_hook_msg.type=type;
            resp_data->resp.cos_hook_msg.return_id=HTONL(hkp->return_id);
            resp_data->resp.cos_hook_msg.list_app_id=HTONL(hkp->list_app_id);
            resp_data->resp.cos_hook_msg.list_no=HTONS(hkp->list_no);
            resp_data->resp.cos_hook_msg.no=HTONS(hkp->no);
            
            asdu_p->head.source_factory_addr[0]=MSB(sys_factory_addr);
            asdu_p->head.source_factory_addr[1]=LSB(sys_factory_addr);
            asdu_p->head.destination_factory_addr[0]=MSB(sys_factory_addr);
            asdu_p->head.destination_factory_addr[1]=LSB(sys_factory_addr);
            asdu_p->head.source_dev_addr[0]=MSB(MSW(item->index));
            asdu_p->head.source_dev_addr[1]=LSB(MSW(item->index));
            asdu_p->head.destination_dev_addr[0]=MSB(sys_9798_addr);
            asdu_p->head.destination_dev_addr[1]=LSB(sys_9798_addr);
            asdu_p->head.return_id[0]=MSB(MSW(hkp->return_id));
            asdu_p->head.return_id[1]=LSB(MSW(hkp->return_id));
            asdu_p->head.return_id[2]=MSB(LSW(hkp->return_id));
            asdu_p->head.return_id[3]=LSB(LSW(hkp->return_id));
            asdu_p->head.cpu_no=item->cpu_no;
            asdu_p->head.sec_no=0;
            asdu_p->head.reserve[0]=0;
            asdu_p->head.reserve[1]=0;
            
            asdu_p->asdu_type=10;
            asdu_p->vsq=0x81;
            asdu_p->cot=1;
            asdu_p->address=0;
            asdu_p->fun=254;
            asdu_p->inf=244;
            asdu_p->RII=0;
            asdu_p->NGD=1;
            asdu_p->GIN[0]=MSB(LSW(item->index));
            asdu_p->GIN[1]=LSB(LSW(item->index));
            asdu_p->KOD=1;
            asdu_p->GDD0=datap->gdd[0];
            asdu_p->GDD1=datap->gdd[1];
            asdu_p->GDD2=datap->gdd[2];
            
            memcpy(&(asdu_p->GID[0]),datap->gid,datap->gdd[1]);
            
            resp_data->resp.cos_hook_msg.len=HTONS(EXT_HEAD_LEN+datap->gdd[1]+14);
            
            if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct COS_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+datap->gdd[1]+13,send_buf)<0) 
            {
                return;     
            }
            owner_p=search_list_owner(hkp->list_app_id,hkp->list_no);
            while(owner_p!=NULL)
            {
                resp_data->resp.cos_hook_msg.return_id=HTONL(owner_p->return_id);
                if(send_SB_msg(owner_p->app_id,owner_p->task_id,sizeof(struct COS_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+datap->gdd[1]+13,send_buf)<0)
                {
                }
                owner_p=owner_p->next;
            }
        }
        
        if((hkp->type&COS_DATA_TYPE)==COS_DATA_TYPE) 
        {
            resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
            
            resp_data->result=HTONL(0);
            resp_data->interface_id=HTONL(RDB_PROC_COS_DATA_HOOK_MSG);                           
            resp_data->resp.cos_data_hook_msg.type=type;
            resp_data->resp.cos_data_hook_msg.return_id=HTONL(hkp->return_id);
            resp_data->resp.cos_data_hook_msg.list_app_id=HTONL(hkp->list_app_id);
            resp_data->resp.cos_data_hook_msg.list_no=HTONS(hkp->list_no);
            resp_data->resp.cos_data_hook_msg.no=HTONS(hkp->no);
            resp_data->resp.cos_data_hook_msg.dev_addr=HTONS(MSW(item->index));
            resp_data->resp.cos_data_hook_msg.group_no=MSB(LSW(item->index));
            resp_data->resp.cos_data_hook_msg.entry_no=LSB(LSW(item->index));
            
            resp_data->resp.cos_data_hook_msg.dpi=(datap->gid[0])&0x03;
            
            msecond=t.msecond+t.second*1000;
            resp_data->resp.cos_data_hook_msg.time[0]=LSB(msecond);
            resp_data->resp.cos_data_hook_msg.time[1]=MSB(msecond);
            resp_data->resp.cos_data_hook_msg.time[2]=t.minute;
            resp_data->resp.cos_data_hook_msg.time[3]=t.hour;
            resp_data->resp.cos_data_hook_msg.time[4]=t.day;
            resp_data->resp.cos_data_hook_msg.time[5]=t.month;
            resp_data->resp.cos_data_hook_msg.time[6]=t.year%100;
            
            if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct COS_DATA_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN,send_buf)<0) 
            {
                return;     
            }
            owner_p=search_list_owner(hkp->list_app_id,hkp->list_no);
            while(owner_p!=NULL)
            {
                resp_data->resp.cos_data_hook_msg.return_id=HTONL(owner_p->return_id);
                if(send_SB_msg(owner_p->app_id,owner_p->task_id,sizeof(struct COS_DATA_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN,send_buf)<0)
                {
                }
                owner_p=owner_p->next;
            }
        }
        else if((hkp->type&FILTER_COS_TYPE)==FILTER_COS_TYPE) 
        {
        
        }
        hkp=hkp->next;
    }
    
    if((datap->gid[0]&0x03)==2)
    {
        CG_bit_flag=CM_NO;
        CG_bit_flag=check_CG_bit(item);
        
        if(CG_bit_flag==CM_YES)
        {
            datap->gid[0]=0x01;
            item->actual_value.gid[0]=0x01;
            if(datap->gdd[0]==19)
            {
                mdp=(struct GDD19 *)(datap->gid);
                msecond=(u_short)(mdp->time[0])+(u_short)(mdp->time[1])*256;
                t.msecond=msecond%1000;
                t.second=msecond/1000;
                t.second++;
                msecond=t.second*1000+t.msecond;
                t.minute=mdp->time[2]&0x3f;
                t.hour=mdp->time[3]&0x7f;
                if(t.second>=60)
                {
                    t.second=0;
                    t.minute++;
                    if(t.minute>=60)
                    {
                        t.minute=0;
                        t.hour++;
                    }
                }   
                mdp->time[0]=LSB(msecond);
                mdp->time[1]=MSB(msecond);
                mdp->time[2]|=t.minute;
                mdp->time[3]|=t.hour;
            }
            
//            ret=save_event(item,&t,datap,type);
//            if(ret<0)
//            {
//                RdbDispatch_printf("save_event err !");
//            }
            
            hkp=item->first;
            while(hkp!=NULL)
            {
                if((hkp->type&EXPCALC_TYPE)==EXPCALC_TYPE) 
                {
                    //time=t.hour*0x1000000+t.minute*0x10000+t.second*1000+t.msecond;
                    expcalc_calc_hook(hkp->object,&t); //复合信号
                }
                
                if((hkp->type&COS_TYPE)==COS_TYPE) 
                {
                    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
                    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.cos_hook_msg.buf);
                    
                    resp_data->result=HTONL(0);
                    resp_data->interface_id=HTONL(RDB_PROC_COS_HOOK_MSG);                           
                    resp_data->resp.cos_hook_msg.type=type;
                    resp_data->resp.cos_hook_msg.return_id=HTONL(hkp->return_id);
                    resp_data->resp.cos_hook_msg.list_app_id=HTONL(hkp->list_app_id);
                    resp_data->resp.cos_hook_msg.list_no=HTONS(hkp->list_no);
                    resp_data->resp.cos_hook_msg.no=HTONS(hkp->no);
                    
                    asdu_p->head.source_factory_addr[0]=MSB(sys_factory_addr);
                    asdu_p->head.source_factory_addr[1]=LSB(sys_factory_addr);
                    asdu_p->head.destination_factory_addr[0]=MSB(sys_factory_addr);
                    asdu_p->head.destination_factory_addr[1]=LSB(sys_factory_addr);
                    asdu_p->head.source_dev_addr[0]=MSB(MSW(item->index));
                    asdu_p->head.source_dev_addr[1]=LSB(MSW(item->index));
                    asdu_p->head.destination_dev_addr[0]=MSB(sys_9798_addr);
                    asdu_p->head.destination_dev_addr[1]=LSB(sys_9798_addr);
                    asdu_p->head.return_id[0]=MSB(MSW(hkp->return_id));
                    asdu_p->head.return_id[1]=LSB(MSW(hkp->return_id));
                    asdu_p->head.return_id[2]=MSB(LSW(hkp->return_id));
                    asdu_p->head.return_id[3]=LSB(LSW(hkp->return_id));
                    asdu_p->head.cpu_no=item->cpu_no;
                    asdu_p->head.sec_no=0;
                    asdu_p->head.reserve[0]=0;
                    asdu_p->head.reserve[1]=0;
                    
                    asdu_p->asdu_type=10;
                    asdu_p->vsq=0x81;
                    asdu_p->cot=1;
                    asdu_p->address=0;
                    asdu_p->fun=254;
                    asdu_p->inf=244;
                    asdu_p->RII=0;
                    asdu_p->NGD=1;
                    asdu_p->GIN[0]=MSB(LSW(item->index));
                    asdu_p->GIN[1]=LSB(LSW(item->index));
                    asdu_p->KOD=1;
                    asdu_p->GDD0=datap->gdd[0];
                    asdu_p->GDD1=datap->gdd[1];
                    asdu_p->GDD2=datap->gdd[2];
                    
                    memcpy(&(asdu_p->GID[0]),datap->gid,datap->gdd[1]);
                    
                    resp_data->resp.cos_hook_msg.len=HTONS(EXT_HEAD_LEN+datap->gdd[1]+14);
                    
                    if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct COS_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+datap->gdd[1]+13,send_buf)<0) 
                    {
                        return;     
                    }
                    owner_p=search_list_owner(hkp->list_app_id,hkp->list_no);
                    while(owner_p!=NULL)
                    {
                        resp_data->resp.cos_hook_msg.return_id=HTONL(owner_p->return_id);
                        if(send_SB_msg(owner_p->app_id,owner_p->task_id,sizeof(struct COS_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+datap->gdd[1]+13,send_buf)<0)
                        {
                        }
                        owner_p=owner_p->next;
                    }
                }
                
                if((hkp->type&COS_DATA_TYPE)==COS_DATA_TYPE) 
                {
                    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
                    
                    resp_data->result=HTONL(0);
                    resp_data->interface_id=HTONL(RDB_PROC_COS_DATA_HOOK_MSG);                           
                    resp_data->resp.cos_data_hook_msg.type=type;
                    resp_data->resp.cos_data_hook_msg.return_id=HTONL(hkp->return_id);
                    resp_data->resp.cos_data_hook_msg.list_app_id=HTONL(hkp->list_app_id);
                    resp_data->resp.cos_data_hook_msg.list_no=HTONS(hkp->list_no);
                    resp_data->resp.cos_data_hook_msg.no=HTONS(hkp->no);
                    resp_data->resp.cos_data_hook_msg.dev_addr=HTONS(MSW(item->index));
                    resp_data->resp.cos_data_hook_msg.group_no=MSB(LSW(item->index));
                    resp_data->resp.cos_data_hook_msg.entry_no=LSB(LSW(item->index));
                    
                    resp_data->resp.cos_data_hook_msg.dpi=(datap->gid[0])&0x03;
                    
                    msecond=t.msecond+t.second*1000;
                    resp_data->resp.cos_data_hook_msg.time[0]=LSB(msecond);
                    resp_data->resp.cos_data_hook_msg.time[1]=MSB(msecond);
                    resp_data->resp.cos_data_hook_msg.time[2]=t.minute;
                    resp_data->resp.cos_data_hook_msg.time[3]=t.hour;
                    resp_data->resp.cos_data_hook_msg.time[4]=t.day;
                    resp_data->resp.cos_data_hook_msg.time[5]=t.month;
                    resp_data->resp.cos_data_hook_msg.time[6]=t.year%100;
                    
                    if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct COS_DATA_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN,send_buf)<0) 
                    {
                        return;     
                    }
                    owner_p=search_list_owner(hkp->list_app_id,hkp->list_no);
                    while(owner_p!=NULL)
                    {
                        resp_data->resp.cos_data_hook_msg.return_id=HTONL(owner_p->return_id);
                        if(send_SB_msg(owner_p->app_id,owner_p->task_id,sizeof(struct COS_DATA_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN,send_buf)<0)
                        {
                        }
                        owner_p=owner_p->next;
                    }
                }
                else if((hkp->type&FILTER_COS_TYPE)==FILTER_COS_TYPE) 
                {
                
                }
                hkp=hkp->next;
            }
        }
    }
}

extern  void  yx_soe(u_short dev_addr,u_char group,u_char entry,u_char state,int time)
{
    u_char  send_buf[60],*p;
    struct  EXT_ASDU10  *asdu_p;
    asdu_p=(struct EXT_ASDU10 *)send_buf;
    
    asdu_p->head.source_factory_addr[0]=MSB(sys_factory_addr);
    asdu_p->head.source_factory_addr[1]=LSB(sys_factory_addr);
    asdu_p->head.destination_factory_addr[0]=0;
    asdu_p->head.destination_factory_addr[1]=0;
    asdu_p->head.source_dev_addr[0]=MSB(dev_addr);
    asdu_p->head.source_dev_addr[1]=LSB(dev_addr);
    asdu_p->head.destination_dev_addr[0]=0xff;
    asdu_p->head.destination_dev_addr[1]=0xff;
    asdu_p->head.cpu_no=0;
    asdu_p->head.sec_no=0;
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=1;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=244;
    asdu_p->RII=0;
    asdu_p->NGD=1;
    asdu_p->GIN[0]=group;
    asdu_p->GIN[1]=entry;
    asdu_p->KOD=1;
    asdu_p->GDD0=18;
    asdu_p->GDD1=6;
    asdu_p->GDD2=1;
    p=&asdu_p->GID[0];
//    asdu_p->GID[0]=state;
//    asdu_p->GID[1]=LSB(LSW(time));
//    asdu_p->GID[2]=MSB(LSW(time));
//    asdu_p->GID[3]=LSB(MSW(time));
//    asdu_p->GID[4]=MSB(MSW(time));
//    asdu_p->GID[5]=0;
    p[0]=state;
    p[1]=LSB(LSW(time));
    p[2]=MSB(LSW(time));
    p[3]=LSB(MSW(time));
    p[4]=MSB(MSW(time));
    p[5]=0;
    rdb_proc_dispatch_bottom2(sizeof(struct EXT_ASDU10)+5,send_buf);
}

/*******************************************************************************
* Description: 发送软总线消息
* RETURNS: 
*/ 
extern  int send_SB_msg(u_int app_id,u_int task_id,u_short len,u_char *buf)
{
    u_char * send_buf;
    struct SOFT_BUS_HEAD *send_data;
    int errorno;
    
    if( (len+SOFT_BUS_HEAD_LEN)>RDB_NET_MAX_MSG_LEN+150) 
    {
        return -1;
    }
    send_buf=buf;

    send_data=(struct SOFT_BUS_HEAD *)send_buf;
    send_data->first_tag=0x68686868;
    send_data->length=SOFT_BUS_HEAD_LEN-SOFT_BUS_TAG_LEN+len;                            /*数据长度，下面数据的长度*/
    send_data->second_tag=0x68686868;
    send_data->service_type=1; 
    
    send_data->source_app_id=RDB_APP_ID;                /*源组件的ID*/
    send_data->source_task_id=0;                        /*数据源任务ID*/
    send_data->invoke_id=0;                             /*无效*/
    send_data->destination.app_id=app_id;
    send_data->destination_task_id=task_id;             /*目的任务ID*/  
    send_data->event_id=0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
    send_data->user_id=0;                               /*用户自用，会在返回报文中原样返回*/  
    send_data->reserval=0;                              /*保留,将来使用*/ 
    
    
    if(SBA_send((struct  SOFT_BUS_HEAD  *)send_buf,&errorno)<0) 
    {
        RdbDispatch_printf("RDB-send_SB_msg",errorno);
        return -1;    
    }
    
    return 0;
}

/*******************************************************************************
* Description: 发送软总线消息
* RETURNS: 
*/ 
extern  int send_SB_YKmsg(u_short dev_addr,u_char *buf,u_char type)
{
    u_char  send_buf[300];
    struct  SOFT_BUS_HEAD *send_data;
    int     errorno=-1,i,headlen;
    struct  ASDU10      *asdu_p;
    struct  SYS_TIME t;
    
    headlen=sizeof(struct  SOFT_BUS_HEAD);
    send_data=(struct SOFT_BUS_HEAD *)send_buf;
    asdu_p=(struct   ASDU10      *)buf;
    send_data->first_tag=0x68686868;
    send_data->length=headlen-3;                            /*数据长度，下面数据的长度*/
    send_data->second_tag=0x68686868;
    send_data->service_type=1; 
    
    send_data->source_app_id=RDB_APP_ID;                /*源组件的ID*/
    send_data->source_task_id=0;                        /*数据源任务ID*/
    send_data->invoke_id=0;                             /*无效*/
	if (dev_addr != 0xffff)
	{
		struct DEV_MSG_CHAIN  *rhp = Rdb_dispatch_p->dev_msg_head;
		while (rhp != NULL)
		{
			if (rhp->dev_addr == dev_addr)
			{
				send_data->destination.app_id = rhp->app_id;
				send_data->destination_task_id = rhp->task_id;             /*目的任务ID*/
				errorno = 0;
				break;
			}
			rhp = rhp->next;
		}
	}
	if (errorno == 0)
	{
		send_data->event_id = 0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
		send_data->user_id = 0;                               /*用户自用，会在返回报文中原样返回*/
		send_data->reserval = 0;                              /*保留,将来使用*/
		if (asdu_p->NGD == 0) {
			RdbDispatch_printf("send_SB_YKmsg dev_addr=%d", dev_addr);
			return 0;
		}
		sys_get_time(&t);
		send_buf[headlen] = MSB(dev_addr);
		send_buf[headlen + 1] = LSB(dev_addr);
		send_buf[headlen + 2] = asdu_p->GIN[0];
		send_buf[headlen + 3] = asdu_p->GIN[1];
		send_buf[headlen + 4] = type;
		i = (t.second * 1000) + t.msecond;
		send_buf[headlen + 5] = LSB(LSW(i));
		send_buf[headlen + 6] = MSB(LSW(i));
		send_buf[headlen + 7] = t.minute;
		send_buf[headlen + 8] = t.hour;
		if (SBA_send((struct  SOFT_BUS_HEAD  *)send_buf, &errorno) < 0)
		{
			RdbDispatch_printf("send_SB_YKmsg errorno=%d ", errorno);
			return -1;
		}
	}
    
    return errorno;
}

extern void regiseter_set_time_msg(u_int app_id, u_int task_id, int msg_type, int msg_id, int pipe_num, int max_msg_length)
{
    struct SET_TIME_CHAIN  *rhp,*rhp_last;
    
    //taskLock();
    sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
    rhp=Rdb_dispatch_p->set_time_head;
    while(rhp!=NULL)
    {
        if((rhp->app_id==app_id)&&(rhp->task_id==task_id)&&(rhp->msg_type==msg_type)&&(rhp->msg_id==msg_id))
        {
            //taskUnlock();
            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
            return;
        }
        rhp=rhp->next;
    }
    rhp=(struct SET_TIME_CHAIN *) malloc(sizeof(struct SET_TIME_CHAIN));
    rhp->app_id=app_id;
    rhp->task_id=task_id;
    rhp->msg_type=msg_type;
    rhp->msg_id=msg_id;
    rhp->pipe_num=pipe_num;
    rhp->max_msg_length=max_msg_length;
    rhp->next=NULL;
    if(Rdb_dispatch_p->set_time_head==NULL)
    {
        Rdb_dispatch_p->set_time_head=rhp;
    }
    else
    {
        rhp_last=Rdb_dispatch_p->set_time_head;
        while(rhp_last->next!=NULL)
        {
            rhp_last=rhp_last->next;
        }
        rhp_last->next=rhp;
    }
    //taskUnlock();
    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
}

extern void send_time_to_all_protocol(void)
{
    u_char  sendBuf[200];
    struct  SYS_TIME t;
    struct  EXT_ASDU6 *ext_asdu6_p;
    u_short msecond;
    struct  SET_TIME_CHAIN  *rhp;
    int     len,msgs;
    
    len=sizeof(struct EXT_ASDU6)+4;
    
    sys_get_time(&t);
    if((t.msecond>10)&&(sys_gps_state==CM_YES))
    {
        return;
    }
    sendBuf[0]=0xAA;
    sendBuf[1]=0xAA;
    sendBuf[2]=0xAA;
    sendBuf[3]=0xAA;
    ext_asdu6_p=(struct  EXT_ASDU6 *)(&sendBuf[4]);
    ext_asdu6_p->head.source_factory_addr[0]=MSB(sys_factory_addr);
    ext_asdu6_p->head.source_factory_addr[1]=LSB(sys_factory_addr);
    ext_asdu6_p->head.destination_factory_addr[0]=0xFF;
    ext_asdu6_p->head.destination_factory_addr[1]=0xFF;
    ext_asdu6_p->head.source_dev_addr[0]=MSB(sys_9798_addr);
    ext_asdu6_p->head.source_dev_addr[1]=LSB(sys_9798_addr);
    ext_asdu6_p->head.destination_dev_addr[0]=0xFF;
    ext_asdu6_p->head.destination_dev_addr[1]=0xFF;
    ext_asdu6_p->head.return_id[0]=0;
    ext_asdu6_p->head.return_id[1]=0;
    ext_asdu6_p->head.return_id[2]=0;
    ext_asdu6_p->head.return_id[3]=0;
    ext_asdu6_p->head.cpu_no=0;
    ext_asdu6_p->head.sec_no=0xfe;
    ext_asdu6_p->head.reserve[0]=0;
    ext_asdu6_p->head.reserve[1]=0;
    ext_asdu6_p->asdu_type=6;
    ext_asdu6_p->vsq=0x81;
    ext_asdu6_p->cot=8;
    ext_asdu6_p->address=0xff;
    ext_asdu6_p->fun=0xff;
    ext_asdu6_p->inf=0;
    msecond=t.msecond+t.second*1000;
    ext_asdu6_p->time[0]=LSB(msecond);
    ext_asdu6_p->time[1]=MSB(msecond);
    ext_asdu6_p->time[2]=t.minute&0x3f;
    ext_asdu6_p->time[3]=t.hour&0x1f;
    ext_asdu6_p->time[4]=t.day&0x1f;
    ext_asdu6_p->time[5]=t.month&0xf;
    ext_asdu6_p->time[6]=LSB(LSW(t.year-2000));
    rhp=Rdb_dispatch_p->set_time_head;
    while(rhp!=NULL)
    {
        msgs=sys_msgq_send(rhp->msg_id, (char *)sendBuf, len, 1);
		if(msgs<0) 	
		{					
			RdbDispatch_printf("send time msg failed.");					
		}
		
        rhp=rhp->next;
    }
}

extern  void  hook_set_change_data(struct ELEMENT *item,struct GDD_GID *datap,u_char type)
{
    u_char  send_buf[500];
    struct  RDB_RESP_DATA   *resp_data; 
    int     i,len;
    struct  SYS_TIME t;
    u_short msecond;
    struct  SET_CHANGE_HOOK *hkp;
    u_char  flag,width;
    
    if(item==NULL)
    {
        return;
    }
    if(datap==NULL)
    {
        return;
    }
    
    if(item->done_flag!=CM_YES)
    {
        return;
    }
    
    flag=0;
    if((datap->gdd[0]==item->actual_value.gdd[0])&&(datap->gdd[1]==item->actual_value.gdd[1]))
    {
        if(datap->gdd[0]!=2)
        {
            for(i=0;i<datap->gdd[1];i++)
            {
                if(datap->gid[i]!=item->actual_value.gid[i])
                {
                    flag=1;
                    break;
                }
            }
        }
        else
        {
            width=datap->gdd[1]/8;
            if(datap->gdd[1]%8>0)
            {
                width++;
            }
            for(i=0;i<width;i++)
            {
                if(datap->gid[i]!=item->actual_value.gid[i])
                {
                    flag=1;
                    break;
                }
            }
        }
    }
    else
    {
        return;
    }
    
    if(flag==0)
    {
        return;
    }
    sys_get_time(&t);
    
//    ret=save_event(item,&t,datap,type);
//    if(ret<0)
//        {
//        #ifdef _DISPATCH_DEBBUG_
//            RdbDispatch_printf("save_event err %d !",rdbPtr->dev_data[i]->dev_addr);
//        #endif    
//    }
    
    hkp=set_hook_head;
    while(hkp!=NULL)
    {
        if(1) 
        {
            resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
            
            resp_data->result=HTONL(0);
            resp_data->interface_id=HTONL(RDB_PROC_SET_HOOK_DATA);                           
            resp_data->resp.set_hook_data.type=type;
            resp_data->resp.set_hook_data.return_id=HTONL(hkp->return_id);
            resp_data->resp.set_hook_data.dev_addr=HTONS(MSW(item->index));
            resp_data->resp.set_hook_data.group_no=MSB(LSW(item->index));
            resp_data->resp.set_hook_data.entry_no=LSB(LSW(item->index));
            
            if(item->description.gdd[1]>49)
            {
                len=49;
            }
            else
            {
                len=item->description.gdd[1];
            }
            memcpy(resp_data->resp.set_hook_data.description,&(item->description.gid[0]),len);
            resp_data->resp.set_hook_data.description[len]='\0';
            
            resp_data->resp.set_hook_data.old_data[0]=item->actual_value.gdd[0];
            resp_data->resp.set_hook_data.old_data[1]=item->actual_value.gdd[1];
            resp_data->resp.set_hook_data.old_data[2]=item->actual_value.gdd[2];
            if(item->actual_value.gid==NULL)
            {
                return;
            }
            if(item->actual_value.gdd[1]>47)
            {
                len=47;
            }
            else
            {
                len=item->actual_value.gdd[1];
            }
            memcpy(&(resp_data->resp.set_hook_data.old_data[3]),item->actual_value.gid,len);
            
            resp_data->resp.set_hook_data.new_data[0]=datap->gdd[0];
            resp_data->resp.set_hook_data.new_data[1]=datap->gdd[1];
            resp_data->resp.set_hook_data.new_data[2]=datap->gdd[2];
            if(datap->gid==NULL)
            {
                return;
            }
            if(datap->gdd[1]>47)
            {
                len=47;
            }
            else
            {
                len=datap->gdd[1];
            }
            memcpy(&(resp_data->resp.set_hook_data.new_data[3]),datap->gid,len);
            
            msecond=t.msecond+t.second*1000;
            resp_data->resp.set_hook_data.time[0]=LSB(msecond);
            resp_data->resp.set_hook_data.time[1]=MSB(msecond);
            resp_data->resp.set_hook_data.time[2]=t.minute;
            resp_data->resp.set_hook_data.time[3]=t.hour;
            resp_data->resp.set_hook_data.time[4]=t.day;
            resp_data->resp.set_hook_data.time[5]=t.month;
            resp_data->resp.set_hook_data.time[6]=t.year%100;
            
            if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct SET_HOOK_DATA_RESP)+RESP_HEAD_LEN,send_buf)<0) 
            {
                return;     
            }
        }
        hkp=hkp->next;
    }
}


/*******************************************************************************
* Description: 比较时间
* RETURNS: 
*/ 
extern  u_char  compare_time(int last_time, int current_time, int compare_value)
{
    u_int   word_temp;
    
    if(current_time>=last_time)  
    {
        word_temp=current_time-last_time;
    }
    else  
    {
        word_temp=current_time+(86400000-last_time);
    }
    
    if(word_temp>=compare_value)    
    {
        return CM_YES;             
    }
    else 
    {
        return CM_NO;
    }
}

extern  int send_msg_to_dev(u_short dev_addr, u_char *buf, u_int  length)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct  SOFT_BUS_HEAD *send_data;
    struct  DEV_MSG_CHAIN *rhp;
    int     errorno;
    //struct  DEV_MSG_CHAIN *  hkp;
    
    if( (length)>RDB_NET_MAX_MSG_LEN) return -1;
    
    send_data=(struct SOFT_BUS_HEAD *)send_buf;
    send_data->first_tag=0x68686868;
    send_data->length=SOFT_BUS_HEAD_LEN-SOFT_BUS_TAG_LEN+length;                            /*数据长度，下面数据的长度*/
    send_data->second_tag=0x68686868;
    send_data->service_type=1; 
    
    send_data->source_app_id=RDB_APP_ID;                /*源组件的ID*/
    send_data->source_task_id=0;                        /*数据源任务ID*/
    send_data->invoke_id=0;                             /*无效*/
    send_data->event_id=0;                              /*事件号,最高位表示事件号是否有效，0：无效;1：有效*/
    send_data->user_id=0;                               /*用户自用，会在返回报文中原样返回*/  
    send_data->reserval=0;                              /*保留,将来使用*/ 
    
    memcpy(send_buf+SOFT_BUS_HEAD_LEN,buf,length);
    
    
    if(dev_addr!=0xffff) 
    {
        rhp=Rdb_dispatch_p->dev_msg_head;
        while(rhp!=NULL)
        {
            if(rhp->dev_addr==dev_addr )
            {
                send_data->destination.app_id=rhp->app_id;
                send_data->destination_task_id=rhp->task_id;             /*目的任务ID*/  			
                
                if(SBA_send((struct  SOFT_BUS_HEAD  *)send_buf,&errorno)<0) 
                {
                    RdbDispatch_printf("RDB-send_msg_to_dev",errorno);
                    return -1;    
                }
                return 0;
            }
            rhp=rhp->next;
        }
    }
    else
    {
        return -1;
    }
    
    return 0;
}

static int not_suppt(u_int appid,u_int taskid,u_int object_id,u_short length,u_char *buf)
{
    struct  EXT_ASDU  *asdu_p;
    asdu_p=(struct EXT_ASDU *)buf;
    
    RdbDispatch_printf("Unidentical asdu type = %d.",asdu_p->asdu_type);
    return -1;
}

static void not_suppb(u_short length,u_char *buf)
{
    struct  EXT_ASDU  *asdu_p;
    
    asdu_p=(struct EXT_ASDU *)buf;
    RdbDispatch_printf("Unidentical asdu type = %d.",asdu_p->asdu_type);
    return;
}

static void *deal_dispatch_top_data(void *arg)
{
    //struct  RDB_DISPATCH_STR *Rdb_dispatch_p ;
    struct  EXT_ASDU * asdu_p;
	u_char  buf[RDB_NET_MAX_MSG_LEN] = {0};
    u_int   app_id,task_id,object_id;
    int     len=0;
	
    //Rdb_dispatch_p=(struct RDB_DISPATCH_STR) arg;
    
    while(1)
    {
		len = FBReadElement(&Rdb_dispatch_p->dispatch_top_cc, (char*)buf, RDB_NET_MAX_MSG_LEN);
		if (configed == CM_NO) {
			sleep(1);
			continue;
		}
		
		while (len > 0) {
			asdu_p = (struct EXT_ASDU *)&buf[16];
			app_id = sys_char_to_uint(buf + 4);
			task_id = sys_char_to_uint(buf + 8);
			object_id = sys_char_to_uint(buf + 12);
			Rdb_dispatch_p->disp_table_top[asdu_p->asdu_type](app_id, task_id, object_id, len - 16, &buf[16]);
			len = FBReadElement(&Rdb_dispatch_p->dispatch_top_cc, (char*)buf, RDB_NET_MAX_MSG_LEN);
		}
		usleep(3000);
    }
    
    return NULL;
}

static void *deal_dispatch_bottom_data(void *arg)
{
    //struct  RDB_DISPATCH_STR *Rdb_dispatch_p ;
    struct  EXT_ASDU * asdu_p;
    u_char  buf[RDB_NET_MAX_MSG_LEN];
    int     len;
    
    //Rdb_dispatch_p=(struct RDB_DISPATCH_STR) arg;
    
	while (1)
	{
		len = FBReadElement(&Rdb_dispatch_p->dispatch_btm_cc, (char*)buf, RDB_NET_MAX_MSG_LEN);
		if (configed == CM_NO) {
			sleep(1);
			continue;
		}

		while (len > 0) {
			asdu_p = (struct EXT_ASDU *)&buf[4];
			Rdb_dispatch_p->disp_table_bottom[asdu_p->asdu_type](len - 4, &buf[4]);
			len = FBReadElement(&Rdb_dispatch_p->dispatch_btm_cc, (char*)buf, RDB_NET_MAX_MSG_LEN);
		}

		//expcalc_calc(NULL);    存在hook，此处多余   tql
		usleep(3000);
	}
    
    return NULL;
}

static void *deal_dispatch_other_data(void *arg)
{
    //struct  RDB_DISPATCH_STR *Rdb_dispatch_p ;
    int     itcount=0;
    
    //Rdb_dispatch_p=(struct RDB_DISPATCH_STR) arg;
    
	while (1)
	{
		sleep(1);
		itcount++;

		if (configed == CM_NO) {
			continue;
		}
		period_hooks();

		if ((itcount % 2) == 1)
		{
			socket_timeout_check();
			if (Rdb_dispatch_p->update_set_fig == CM_YES) {
				Rdb_dispatch_p->update_set_fig = CM_NO;
				update_set_value();
			}
		}

		if ((itcount % (18000)) == 1) //5*3600  = 5小时
		{
			start_update();
		}
	}
    
    return NULL;
}

////////////////////////////////////////////////////
static  int set_time(u_int appid,u_int taskid,u_int object_id,u_short length,u_char *buf)
{
    struct   EXT_ASDU6 *asdu6_p;
    struct   SYS_TIME t;
    u_short  temp;
    
    asdu6_p=(struct EXT_ASDU6 *)buf;  
    if(asdu6_p->asdu_type!=6) 
    {
        return -1; 
    }
    temp=(u_short)asdu6_p->time[0]+(u_short)asdu6_p->time[1]*256;
    t.msecond=temp%1000;
    t.second=temp/1000;
    t.minute=asdu6_p->time[2];
    t.hour=asdu6_p->time[3];
    t.day=asdu6_p->time[4];
    t.month=asdu6_p->time[5];
    t.year=asdu6_p->time[6]+2000;
    
    if(check_valid_timesource(appid)==CM_YES)
    {
        sys_set_time(&t);
    }
    
    return 0;
}

static  int generic_func(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    struct  SOCKET_CHAIN * socket_match;
    struct  EXT_ASDU10 *asdu_p;
    struct  GROUP_DATA  *group_p;
    struct  HOOK *rhp;
    struct  ELEMENT *ginp;
    u_short dev_addr;
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    int     my_flag;
    u_int   index; 
    struct  SYS_TIME t;
    u_char  state;
    enum    CMD_TYPE cmd_type;
    struct  DEV_MSG_CHAIN *  hkp;
    struct  EXT_ASDU64 *asdu64_67_p;
    int     len;
    u_char  yk_flag,yk_type;
    u_char  group_old,group_map,cpu_no;
    
    memcpy(send_buf,buf,length);
    asdu_p=(struct EXT_ASDU10 *)buf;
    //send_p=(struct EXT_ASDU10 *)send_buf;
    asdu64_67_p=(struct EXT_ASDU64 *)send_buf;

    dev_addr=sys_char_to_ushort(asdu_p->head.destination_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    
    if((asdu_p->head.reserve[0]==0x55)&&(asdu_p->head.reserve[1]==0xaa))
    {
    }
    else
    {
        if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
        {
            RdbDispatch_printf("Get device state CM_ERROR dev_addr=%d",dev_addr);
            answer_err_head(app_id,task_id,object_id,length,buf);
            return -1;   //tqldebug
        }
       
        if((state&0xf0)== 0x50)            /*状态不通*/
        {
            if (asdu_p->inf == 240)
            {
                answer_group_head(app_id, task_id, object_id, length, buf);
            }
            RdbDispatch_printf("Discard cmd from disconnect dev_addr=%d, state=%d \n", dev_addr, state);
            return -1;   //tqldebug
        }
    }
    switch(asdu_p->inf) 
    {
        case  249:
        case  250:
        case  251:
        
            if(250==asdu_p->inf && 0==(asdu_p->NGD&0x3f))
            {
                hkp=search_dev_msg(dev_addr);
                if(hkp==NULL)
                {
                    RdbDispatch_printf("generic_func can't find device %d",dev_addr);
                    answer_err_group(app_id,task_id,object_id,length,buf);
                    return -1;
                }
                asdu_p->GIN[0] = hkp->group_map ;
                asdu_p->GDD0=0;
                asdu_p->GDD1=0;
                asdu_p->GDD2=0;
            }
    
            if(asdu_p->head.cpu_no&0x80)
            {	
                index=dev_addr*0x10000+asdu_p->GIN[0]*0x100+asdu_p->GIN[1]; 
                group_map=asdu_p->GIN[0];
            }
            else
            {
                group_old=asdu_p->GIN[0];
                if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
                {
					RdbDispatch_printf("generic_func can't find group_map g=%d", group_old);
                    return -1; 
                }
                index=dev_addr*0x10000+group_map*0x100+asdu_p->GIN[1]; 
            }
            group_p=searchGroup(index);
            if(group_p==NULL) 
            {
				RdbDispatch_printf("generic_func can't find group_p index=%d", index);
                return -1; 
            }
            ginp=searchEntry(index);
        
            hkp=search_dev_msg(dev_addr);
            if(hkp==NULL)
            {
				RdbDispatch_printf("generic_func can't find hkp dev_addr=%d", dev_addr);
                return -1; 
            }
            
            if(asdu_p->inf==249)
            {
                hkp->group_map=group_map;
            }
            
            my_flag=CM_NO;
            yk_flag=CM_NO;
            if(length<EXT_HEAD_LEN+8) 
            { 
                my_flag=CM_NO;
            }
            else  
            {
                if((asdu_p->NGD&0x3f)==0)
                {
                    yk_flag=CM_NO;
                    my_flag=CM_YES;
                }
                else if((strcmp(group_p->description,"遥控")==0) || (strcmp(group_p->description,"遥调")==0) 
                        || (strcmp(group_p->description,"接地试跳")==0)|| ((strcmp(group_p->description,"软压板")==0)&&(group_p->type==YXYK))) 
                {
                    yk_flag=CM_YES;
                    ginp=searchEntry(index);
                    if(ginp==NULL) 
                    {
						RdbDispatch_printf("generic_func can't find hkp dev_addr=%d", dev_addr);
                        return -1; 
                    }
                    if(asdu_p->GID[0]==0x02)
                    {
                        yk_type=1;
                    }
                    else
                    {
                        yk_type=0;
                    }
                    if(rdb_check_ykbs(app_id,index,yk_type)<0)
                    {
                        answer_yk_failed(app_id,task_id,object_id,length,buf);   		
                        RdbDispatch_printf("remote control is forbidden!");
                        return -1; 
                    }
                    rhp=search_hook_with_type(ginp,app_id,task_id,object_id,ASK_TYPE);
                    if(rhp!=NULL) 
                    {
                        my_flag=CM_YES;
                    }
                } 
                else 
                {
                    my_flag=CM_YES;     
                }      
            }
            if(my_flag!=CM_YES) 
            {
				RdbDispatch_printf("generic_func   my_flag=%d", my_flag);
                return -1; 
            }
        
            sys_get_time(&t);
            if(asdu_p->inf==249)
            {
                if((strcmp(group_p->description,"遥控")==0)||(strcmp(group_p->description,"接地试跳")==0))
                { 
                    cmd_type=CMD_YK_SELECT;
                }
                else if(strcmp(group_p->description,"遥调")==0)
                { 
                    cmd_type=CMD_YT_SELECT;
                }
                else if(strcmp(group_p->description,"定值区号")==0)
                { 
                    cmd_type=CMD_DZQH_WRITE;
                }
                else if(strstr(group_p->description,"定值")!=NULL)
                { 
                    cmd_type=CMD_DZ_WRITE;
                }   
                else if(strstr(group_p->description,"软压板")!=NULL)
                {
                    cmd_type=CMD_RYB_WRITE;
                }       
                else
                { 
                    cmd_type=CMD_OTHER;
                }
            }
            else if(asdu_p->inf==250)
            {
                if((strcmp(group_p->description,"遥控")==0)||(strcmp(group_p->description,"接地试跳")==0))
                { 
                    cmd_type=CMD_YK_EXEC;
                }
                else if(strcmp(group_p->description,"遥调")==0)
                { 
                    cmd_type=CMD_YT_EXEC;
                }
                else if(strcmp(group_p->description,"定值区号")==0)
                { 
                    cmd_type=CMD_DZQH_EXEC;
                }
                else if(strstr(group_p->description,"定值")!=NULL)
                { 
                    cmd_type=CMD_DZ_EXEC;
                }
                else if(strstr(group_p->description,"软压板")!=NULL)
                {
                    cmd_type=CMD_RYB_EXEC;
                }
                else
                { 
                    cmd_type=CMD_OTHER;
                }
            }
            else if(asdu_p->inf==251)
            {
                if((strcmp(group_p->description,"遥控")==0)||(strcmp(group_p->description,"接地试跳")==0))
                { 
                    cmd_type=CMD_YK_CANCLE;
                }
                else if(strcmp(group_p->description,"遥调")==0)
                { 
                    cmd_type=CMD_YT_CANCLE;
                }
                else if(strcmp(group_p->description,"定值区号")==0)
                { 
                    cmd_type=CMD_DZQH_CANCLE;
                }
                else if(strstr(group_p->description,"定值")!=NULL)
                { 
                    cmd_type=CMD_DZ_CANCLE;
                }
                else if(strstr(group_p->description,"软压板")!=NULL)
                {
                    cmd_type=CMD_RYB_CANCLE;
                } 
                else
                { 
                    cmd_type=CMD_OTHER;
                }
            } 
            else
            {
                cmd_type=CMD_OTHER;
            }
       
            if(cmd_type==CMD_YK_SELECT)
            {
                send_SB_YKmsg(dev_addr,(u_char *)&asdu_p->asdu_type,1);
            }
        
            if ((asdu_p->head.reserve[0] & 0xfc) != 0x64)
            {
                sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                if ((socket_match = search_with_addr_type(buf,/*GENERICFUNC*/REMOTECTRL, TIMETOLIVE, TOP_WAY)) != NULL)
                {
                    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                    RdbDispatch_printf("generic_func   socket_match=%p", socket_match);
                    return CMD_EXECUTING;
                }
                else
                {
                    insert_socket(app_id, task_id,/*GENERICFUNC*/REMOTECTRL, object_id, buf, TIMETOLIVE);
                }
                sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
            }
            
            /*---------------------------------------------------------------------*/
            if(yk_flag==CM_NO)
            {
                send_dev_message(send_buf,length);
				RdbDispatch_printf("generic_func   yk_flag=%d", yk_flag);
                return 0; 
            }
            
            if(hkp->type==CM_NO)/*遥控为asdu10类型*/
            {
                send_dev_message(send_buf,length);
			    RdbDispatch_printf("generic_func   length=%d", length);
                return 0;
            }
            else 
            {
                asdu64_67_p->head.cpu_no=group_p->cpu_no;
                if((asdu_p->GDD0==9)||(asdu_p->GDD0==18)||(asdu_p->GDD0==19))
                {
                    asdu64_67_p->asdu_type=64;
                }
                else 
                {
                    asdu64_67_p->asdu_type=67;
                }
                asdu64_67_p->vsq=1;
                asdu64_67_p->cot=12;
                asdu64_67_p->fun=ginp->fun;
                asdu64_67_p->inf=ginp->inf;
                asdu64_67_p->rii=asdu_p->RII;
                if(asdu_p->cot==40 && asdu_p->inf==249)         /*遥控选择*/ 
                {  
                    asdu64_67_p->dcc=asdu_p->GID[0]|0x80;
                    len=sizeof(struct EXT_ASDU64);
                }
                else if(asdu_p->cot==40 && asdu_p->inf==250)   /*遥控执行*/
                { 
                    asdu64_67_p->dcc=asdu_p->GID[0];
                    len=sizeof(struct EXT_ASDU64);
                }
                else if(asdu_p->cot==40 && asdu_p->inf==251)   /*遥控撤消*/
                { 
                    asdu64_67_p->dcc=asdu_p->GID[0]|0xc0;
                    len=sizeof(struct EXT_ASDU64);
                }
                send_dev_message(send_buf,len);
                return 0;
            }
            break;
        case   240:   /* 读组标题 */
            answer_group_head(app_id,task_id,object_id,length,buf);
            break;
        case   241:   /* 读一个组的值或描述 */
            if(asdu_p->head.cpu_no&0x80)
            {	
                index=dev_addr*0x10000+asdu_p->GIN[0]*0x100+asdu_p->GIN[1]; 
            }
            else
            {
                group_old=asdu_p->GIN[0];
                if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
                {
                    return -1;
                }
                
                index=dev_addr*0x10000+group_map*0x100+asdu_p->GIN[1]; 
            }
            group_p=searchGroup(index);
            if(group_p==NULL) 
            {
                return -1; 
            }
            if(group_p->done_flag==CM_NO) 
            {
                return -1; 
            }
            
            switch(asdu_p->KOD) 
            {
                case  1:
                    if((asdu_p->head.reserve[0]==0x55)&&(asdu_p->head.reserve[1]==0xaa))
                    {
                        answer_one_group(app_id,task_id,object_id,length,buf);
                        break;
                    }
                    if(strcmp(group_p->description,"保护测量")==0 ||
                        strcmp(group_p->description,"接地选线数据")==0 ||
                        strstr(group_p->description,"定值")!=NULL ||
                        ((strcmp(group_p->description,"软压板")==0)&&((group_p->type!=YX)&&(group_p->type!=YXYK))) ||
                        strcmp(group_p->description,"定值区号")==0 ||
                        strcmp(group_p->description,"装置参数")==0 ||
                        group_p->trans_flag==CM_YES) 
                    {
                        sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                        if( (socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,TOP_WAY))!=NULL)
                        {               
                            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                            return CMD_EXECUTING;
                        }
                        else 
                        { 
                            insert_socket(app_id,task_id,GENERICFUNC,object_id,buf,TIMETOLIVE);
                        }
                        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                        send_dev_message(send_buf,length);
                    }
                    else   
                    {
                        answer_one_group(app_id,task_id,object_id,length,buf);
                    }
                    break;
                case  3:
                case  5:
                case  9:
                case  10:
                    answer_one_group(app_id,task_id,object_id,length,buf);
                    break;
                default:
                    answer_one_group(app_id,task_id,object_id,length,buf);
                    break;
            }
            break;
        case   242:   /* 未用 */
        case   248:   /* 未用 */
            break;
        case   243:   /* 读单个条目的目录 */  
            if(asdu_p->head.cpu_no&0x80)
            {	
                index=dev_addr*0x10000+asdu_p->GIN[0]*0x100+asdu_p->GIN[1]; 
            }
            else
            {
                group_old=asdu_p->GIN[0];
                if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
                {
                    return -1;
                }
                
                index=dev_addr*0x10000+group_map*0x100+asdu_p->GIN[1]; 
            }
            group_p=searchGroup(index);
            
            if(group_p->trans_flag==CM_YES) 
            {
                sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                if( (socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,TOP_WAY))!=NULL)
                {            
                    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                    return CMD_EXECUTING;
                }
                else
                {
                    insert_socket(app_id,task_id,GENERICFUNC,object_id,buf,TIMETOLIVE);
                }
                sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                send_dev_message(send_buf,length);
            }
            else 
            {
                answer_one_entry_list(app_id,task_id,object_id,length,buf);
            }
            break;
        case   244:   /* 读单个条目的值和属性 */
            if(asdu_p->head.cpu_no&0x80)
            {	
                index=dev_addr*0x10000+asdu_p->GIN[0]*0x100; 
            }
            else
            {
                group_old=asdu_p->GIN[0];
                if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
                {
                    return -1; 
                }
                
                index=dev_addr*0x10000+group_map*0x100; 
            }
            switch(asdu_p->KOD) 
            {
                case  1:
                    group_p=searchGroup(index);
                    if(group_p==NULL) return -1; 
                    if(strcmp(group_p->description,"保护测量")==0 ||
                        strcmp(group_p->description,"接地选线数据")==0 ||
                        strstr(group_p->description,"定值")!=NULL ||
                        strcmp(group_p->description,"定值区号")==0 ||
                        strcmp(group_p->description,"装置参数")==0 ||
                        group_p->trans_flag==CM_YES ) 
                    {
                        sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                        if( (socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,TOP_WAY))!=NULL)
                        {                  
                            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                            return CMD_EXECUTING;
                        }
                        else 
                        {
                            insert_socket(app_id,task_id,GENERICFUNC,object_id,buf,TIMETOLIVE);
                        }
                        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                        send_dev_message(send_buf,length);
                    }
                    else 
                    {
                        answer_one_entry(app_id,task_id,object_id,length,buf);
                    }
                    break;
                case   3:
                case   5:
                case   9:
                case   10:
                    answer_one_entry(app_id,task_id,object_id,length,buf);
                    break;
                default:
                    answer_one_entry(app_id,task_id,object_id,length,buf);
                    break;
            }
            break;
        case   245:   /* 总查询 */
            answer_allcall(app_id,task_id,object_id,length,buf);
            break;
        default:
            break;
    }
    
    return 0;
}

static  int trans_generic_func(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    struct  SOCKET_CHAIN * socket_match;
    struct  EXT_ASDU10 *asdu_p,*send_p;
    struct  DEV_DATA  *dev_p;
    struct  GROUP_DATA  *group_p;
    u_short dev_addr;
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    u_int   index; 
    //struct  SYS_TIME t;
    u_char  state;
    int     ret;
    
    memcpy(send_buf,buf,length);
    asdu_p=(struct EXT_ASDU10 *)buf;
    send_p=(struct EXT_ASDU10 *)send_buf;
    
    dev_addr=sys_char_to_ushort(asdu_p->head.destination_dev_addr);
    index=(u_int)(dev_addr)*0x10000;
    dev_p=searchDev(index);
    if(dev_p==NULL)
    {
        return -1;
    } 
    
    if((app_id&0xffff8000)==sys_appid_segment_b)      /* 备机建库报文*/
    {
        ret=rdb_proc_dev_done_sta2(dev_addr,&state);	
        if(ret<0) 	
        {
            return -1;
        }
        if(state==CM_NO)
        {
            answer_err_head(app_id,task_id,object_id,length,buf);
            return 0;
        }
        
        switch(asdu_p->inf) 
        {
            case   240:   /* 读组标题 */
                break;
            case   241:   /* 读一个组的值或描述 */
                index=dev_addr*0x10000+asdu_p->GIN[0]*0x100+asdu_p->GIN[1]; 
                group_p=searchGroup(index);
                if(group_p!=NULL)
                {
                    if((group_p->done_flag==CM_YES)&&(asdu_p->KOD!=1))
                    {
                        answer_one_group(app_id,task_id,object_id,length,buf);
                        return 0;   
                    }
                }
                break;  
            default:
                break;  
        }
    
    }
    
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        if(asdu_p->inf==240) answer_err_head(app_id,task_id,object_id,length,buf);
        return -1;   
    }
    
    if((state&0xf0)== 0x50)            /*状态不通*/
    {
        if(asdu_p->inf==240) answer_err_head(app_id,task_id,object_id,length,buf);
        return -1;
    }
    
    send_p->asdu_type=21;
    switch(asdu_p->inf) 
    {
        case   240:   /* 读组标题 */
        case   241:   /* 读一个组的值或描述 */
        case   243:   /* 读单个条目的目录 */  
        case   244:   /* 读单个条目的值和属性 */
            sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
            if((socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,TOP_WAY))!=NULL)
            {          
                sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                return CMD_EXECUTING;
            }
            else 
            {
                insert_socket(app_id,task_id,GENERICFUNC,object_id,buf,TIMETOLIVE);
            }
            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
            send_dev_message(send_buf,length);
            
            break;
        case  245:   /* 总查询 */
        case  242:   /* 未用 */
        case  248:   /* 未用 */
        case  249:
        case  250:
        case  251:      
            break;    
        default:
            break;
    }
    
    return 0;
}

static  int ordinary_cmd(u_int appid,u_int taskid,u_int object_id,u_short length,u_char *buf)
{
    struct   EXT_ASDU20 *asdu_p;
    //u_char   send_buf[RDB_NET_MAX_MSG_LEN+150];
    
    asdu_p=(struct EXT_ASDU20 *)buf;
    if(asdu_p->asdu_type!=20) {
        return -1;  
    }
    
    if(send_dev_message(buf,length)<0) {
        return -1;
    }
    
    return 0;
}

/*********************** 监视方向 ************************************/
static  void  asdu1(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU1 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    u_char  state;
    u_char  cpu_no;
    
    asdu_p=(struct EXT_ASDU1 *)buf;
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    if((asdu_p->cot==21)||(asdu_p->cot==20))
    {
        return;
    }
    else 
    {
        dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
        fun=asdu_p->fun;
        inf=asdu_p->inf;
        if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
        {
            return;   
        }
        
        if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
        {
            return;
        }
        
        if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
        else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
        if(entry_p!=NULL)
        {
            if(entry_p->manual_flag==CM_YES)
            {
                return;
            }
            if(entry_p->actual_value.flag!=CM_YES)
            {
                entry_p->actual_value.gid=(u_char*)malloc(6);
                if(entry_p->actual_value.gid==NULL)
                {
                    #ifdef _DISPATCH_DEBBUG_
                    RdbDispatch_printf("[asdu1]: malloc fail !");
                    #endif
                    return;
                }
                
                entry_p->actual_value.next=NULL;                                                                       
                entry_p->actual_value.flag=CM_YES;  
                entry_p->done_flag=CM_YES;                                                                          
                entry_p->actual_value.kod=1;                                                                                  
                entry_p->actual_value.gdd[0]=18;  
                entry_p->actual_value.gdd[1]=6;
                entry_p->actual_value.gdd[2]=1;                                                                             
            }
            my_gddgid.gid=(u_char *)(&(asdu_p->dpi));
            my_gddgid.gdd[0]=18;
            my_gddgid.gdd[1]=6;
            my_gddgid.gdd[2]=1;
            
			memcpy(entry_p->actual_value.gid, my_gddgid.gid, 6);
            if(asdu_p->cot==1)
            {
                check_hooks(entry_p,&my_gddgid,YX_SOE);
            }
        }
    }
    return;
}

static  void  asdu2(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU2 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU2 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
    else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
    if(entry_p!=NULL)
    {
        if(entry_p->manual_flag==CM_YES)
        {
            return;
        }
        if(entry_p->actual_value.flag!=CM_YES)
        {
            entry_p->actual_value.gid=(u_char*)malloc(10);
            if(entry_p->actual_value.gid==NULL)
            {
                RdbDispatch_printf("[asdu2]: malloc fail !");
                return;
            }
            entry_p->actual_value.next=NULL;                                                                       
            entry_p->actual_value.flag=CM_YES;   
            entry_p->done_flag=CM_YES;                                                                         
            entry_p->actual_value.kod=1;                                                                                  
            entry_p->actual_value.gdd[0]=19;  
            entry_p->actual_value.gdd[1]=10;
            entry_p->actual_value.gdd[2]=1;                                                                             
        }
        my_gddgid.gid=(u_char *)(&(asdu_p->dpi));
        my_gddgid.gdd[0]=19;
        my_gddgid.gdd[1]=10;
        my_gddgid.gdd[2]=1;
		memcpy(entry_p->actual_value.gid, my_gddgid.gid,10);
        if(asdu_p->cot==1)
        {
            check_hooks(entry_p,&my_gddgid,YX_SOE);
        }
    }
    return;
}

static  void  asdu3(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU3 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i,num;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU3 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    num=asdu_p->vsq&0x7f;
    for(i=0;i<num;i++)
    { 
        inf=asdu_p->inf+i;
        
        if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
        else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
        if(entry_p!=NULL)
        {
            if(entry_p->manual_flag==CM_YES)
            {
                continue;
            }
            if(entry_p->actual_value.flag!=CM_YES)
            {
                entry_p->actual_value.gid=(u_char*)malloc(2);
                if(entry_p->actual_value.gid==NULL)
                {
                    #ifdef _DISPATCH_DEBBUG_
                    RdbDispatch_printf("[asdu3]: malloc fail !");
                    #endif
                    return;
                }
                entry_p->actual_value.next=NULL;                                                                       
                entry_p->actual_value.flag=CM_YES; 
                entry_p->done_flag=CM_YES;                                                                           
                entry_p->actual_value.kod=1;                                                                                  
                entry_p->actual_value.gdd[0]=12;  
                entry_p->actual_value.gdd[1]=2;
                entry_p->actual_value.gdd[2]=1;                                                                             
            }
            my_gddgid.gid=(u_char *)(&(asdu_p->mea[i*2]));
            my_gddgid.gdd[0]=12;
            my_gddgid.gdd[1]=2;
            my_gddgid.gdd[2]=1;
            
            entry_p->actual_value.gid[0]=my_gddgid.gid[0];
            entry_p->actual_value.gid[1]=my_gddgid.gid[1];
            if(asdu_p->cot==1)  
            {
                check_hooks(entry_p,&my_gddgid,YC_SOE);
            }
        }
    }
    return;
}

static  void  asdu4(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU4 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU4 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
    else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
    if(entry_p!=NULL)
    {
        if(entry_p->manual_flag==CM_YES)
        {
            return;
        }
        if(entry_p->actual_value.flag!=CM_YES)
        {
            entry_p->actual_value.gid=(u_char*)malloc(12);
            if(entry_p->actual_value.gid==NULL)
            {
                RdbDispatch_printf("[asdu4]: malloc fail !");
                return;
            }
            entry_p->actual_value.next=NULL;                                                                       
            entry_p->actual_value.flag=CM_YES;   
            entry_p->done_flag=CM_YES;                                                                         
            entry_p->actual_value.kod=1;                                                                                  
            entry_p->actual_value.gdd[0]=20;  
            entry_p->actual_value.gdd[1]=12;
            entry_p->actual_value.gdd[2]=1;                                                                             
        }
        my_gddgid.gid=(u_char *)(&(asdu_p->val[0]));
        my_gddgid.gdd[0]=20;
        my_gddgid.gdd[1]=12;
        my_gddgid.gdd[2]=1;
        
		memcpy(entry_p->actual_value.gid, my_gddgid.gid, 12);
        if(asdu_p->cot==1)  
        {
            check_hooks(entry_p,&my_gddgid,YC_SOE);
        }
    }
    return;
}

static  void  asdu5(u_short length,u_char *buf)
{
//    struct  EXT_ASDU5   *asdu_p;
//    u_short dev_addr;
//    
//    asdu_p=(struct EXT_ASDU5 *)buf;
//    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
}

static  void  asdu6(u_short length,u_char *buf)
{
    return;
}

static  void  asdu10(u_short length,u_char *buf)
{

    struct  ASDU10      *asdu_p;
    struct  EXT_ASDU10  *c_p;
    struct  GDD_GID  my_gddgid,gddgid;
    struct  ELEMENT  *ginp;
    struct  SOCKET_CHAIN * socket_match;
    struct  SYS_TIME  t;
    u_short dev_addr;
    u_char  group,group_old,group_temp,entry,KOD;
    u_int   i,x,index,width,mytemp;
    struct  GROUP_DATA  *group_p;
    u_char  state,cpu_no;
    #ifdef _DATABASE_SEM_
    	u_char	flag;
    #endif
    
    if(length<EXT_HEAD_LEN+8) 
    {
        return;
    }
    
    asdu_p=(struct ASDU10 *)&buf[EXT_HEAD_LEN];
    c_p=(struct EXT_ASDU10 *)buf;
    dev_addr=sys_char_to_ushort(c_p->head.source_dev_addr);
    cpu_no=c_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
	
    switch(asdu_p->inf) 
    {
        case  249:
        case  250:
        case  251:
        {
            sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
            socket_match=search_with_addr_type(buf,REMOTECTRL,TIMETOLIVE,BOTTOM_WAY);
            if(socket_match!=NULL)
            {
                send_socket_msg(socket_match,buf,length);
                if(asdu_p->inf==249) 
                {
                    delete_socket(socket_match);
                }
                else 
                {
                    if((asdu_p->NGD&0x80)==0 ) 
                    {
                        //send_SB_YKmsg(dev_addr,&buf[EXT_HEAD_LEN],2); //del by tql
                        delete_socket(socket_match);
                    }
                }
            }
            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
            break;
        }
        case  241:   
        case  244:   
        case  245:
        {
            sys_get_time(&t);
            /*------------------对数据读的有效但NGD=0/无效回答---------------------*/
            if ((42 == asdu_p->cot || 43 == asdu_p->cot) && 0x00 == (asdu_p->NGD & 0x3f))
            {
                sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,BOTTOM_WAY);
                if(socket_match!=NULL)
                {
                    send_socket_msg(socket_match,buf,length);
                    if((asdu_p->NGD&0x80)==0) 
                    {
                        delete_socket(socket_match);
                    }
                }
                sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                return ;
            }    
            /*------------------------------------------------------------------------------------------*/  
            x=14;
            group_old=*((u_char *)asdu_p+x-6);
            if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_temp)<0)
            {
                return;
            }
            else
            {
                group=group_temp;
            }
            
            index=dev_addr*0x10000+group*0x100;
            group_p=searchGroup(index);
            
            if(asdu_p->cot == 42 && length < 15)   
            {
                return;
            }
            #ifdef _DATABASE_SEM_
                flag=take_database_sem();
            #endif
            for(i=0;i<(asdu_p->NGD&0x3f);i++) 
            {
               // k=0;    
                if(x>=(length-EXT_HEAD_LEN))
                {
                    #ifdef _DATABASE_SEM_
                        if(flag==CM_YES) give_database_sem();
                    #endif
                    return;
                }
                group_old=*((u_char *)asdu_p+x-6);
                entry=*((u_char *)asdu_p+x-5);
                KOD=*((u_char *)asdu_p+x-4);
                if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_temp)<0)
                {
                    break;
                }
                else
                {
                    group=group_temp;
                }
                
                if(KOD==1) 
                {
                    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
                        continue;    
                    if(((state&0x0f)==DEV_STA_REPAIR)&&(group!=255))            /*检修状态 非 特殊遥信*/
                        continue;

                    index=dev_addr*0x10000+group*0x100+entry;
                    ginp=searchEntry(index);
                    if(ginp!=NULL) 
                    {
                        if(ginp->manual_flag==CM_YES)
                        {
                            if((*((u_char *)asdu_p+x-3))==2) 
                            {
                                mytemp=*((u_char *)asdu_p+x-2);
								width = ((mytemp + 7) >> 3);
                            }
                            else 
                            {
                                width=*((u_char *)asdu_p+x-2);
                                width=width*(*((u_char *)asdu_p+x-1));
                            }
                            x=x+6+width;
                            continue;
                        }
                        my_gddgid.gdd[0]=*((u_char *)asdu_p+x-3);
                        my_gddgid.gdd[1]=*((u_char *)asdu_p+x-2);
                        my_gddgid.gdd[2]=*((u_char *)asdu_p+x-1);
                        my_gddgid.gid=((u_char *)asdu_p)+x;
                        if(my_gddgid.gdd[0]==203)			/*将203类型转为18*/
                        {
                            my_gddgid.gdd[0]=18;
                            my_gddgid.gdd[1]=6;
                            /*
                            *((u_char *)asdu_p+x-3)=18;
                            *((u_char *)asdu_p+x-2)=6;
                            */
                        }
                        /**********  兼容四方103  *********/
                        else if(my_gddgid.gdd[0]==36)
                        {
                            my_gddgid.gdd[0]=2;
                            my_gddgid.gdd[1]=16;
                            *((u_char *)asdu_p+x-3)=2;
                            *((u_char *)asdu_p+x-2)=16;
                        }
                        else if(my_gddgid.gdd[0]==10)
                        {
                            my_gddgid.gdd[0]=9;
                            *((u_char *)asdu_p+x-3)=9;
                            *((u_char *)asdu_p+x)=(*((u_char *)asdu_p+x)+1)&3;
                        }
                        /**********************************/
                        if(ginp->actual_value.flag==CM_NO)
                        {
                            ginp->actual_value.gdd[0]=my_gddgid.gdd[0];
                            ginp->actual_value.gdd[1]=my_gddgid.gdd[1];
                            ginp->actual_value.gdd[2]=my_gddgid.gdd[2];
                            ginp->actual_value.flag=CM_YES;
                            if(ginp->actual_value.gid!=NULL)
                            {
                                free(ginp->actual_value.gid);
                                ginp->actual_value.gid=NULL;
                            }
                            ginp->actual_value.gid=(u_char*)malloc(my_gddgid.gdd[1]*my_gddgid.gdd[2]);
                            if(ginp->actual_value.gid==NULL)
                            {
                                #ifdef _DISPATCH_DEBBUG_
                                    RdbDispatch_printf("[asdu10]: malloc fail !");
                                #endif
                                break;
                            }
                            if((ginp->group_p->trans_flag==CM_NO)&&(ginp->done_flag==CM_NO))
                            {
                                ginp->done_flag=CM_YES;
                            }
                        }
                        
                        if(((my_gddgid.gdd[0]==ginp->actual_value.gdd[0])) && (ginp->actual_value.gdd[1]>=my_gddgid.gdd[1]))
                        {
                            if(ginp->actual_value.flag==CM_YES)
                            {
                                if(strstr(ginp->group_p->description,"定值")!=NULL)
                                {
                                    hook_set_change_data(ginp,&my_gddgid,SET_CH);
                                }
                            }
                            ginp->actual_value.flag=CM_YES;
                            
                            if(my_gddgid.gdd[0]!=2) 
                            {
                                if(((my_gddgid.gdd[0]==18)||(my_gddgid.gdd[0]==19)||(my_gddgid.gdd[0]==9)||(my_gddgid.gdd[0]==203)||(my_gddgid.gdd[0]==204))
                                        &&(asdu_p->cot!=1)&&(ginp->actual_value.gid[0]!=my_gddgid.gid[0]))
                                {
                                    if((ginp->actual_value.gid[0]&0x80)==0)
                                    {
                                        check_hooks(ginp,&my_gddgid,YX_SOE);
                                    }
                                }
                                memcpy(&(ginp->actual_value.gdd[1]),&(my_gddgid.gdd[1]),2);
                                memcpy(ginp->actual_value.gid,my_gddgid.gid,my_gddgid.gdd[1]);
                            }
                            else 
                            {
                                mytemp=my_gddgid.gdd[1];
                                width=((mytemp+7)>>3);
                                if(width<ginp->actual_value.gdd[1]) 
                                {
                                    memcpy(&(ginp->actual_value.gid[0]),&(my_gddgid.gid[0]),width);
                                }
                            }
                            ginp->QDS&=~IV;
                            ginp->done_flag=CM_YES;
                            if((strcmp(ginp->group_p->description,"故障信息")==0)
                                ||(strcmp(group_p->description,"保护事件")==0)
                                ||(strcmp(group_p->description,"启动变位")==0)
                                ||(strcmp(group_p->description,"起动变位")==0)                
                                ||(strcmp(group_p->description,"故障参数")==0)
                            )
                            {  
                                save_fault_inf(ginp,&my_gddgid);
                            }
                            else
                            {
                                if(asdu_p->cot==1)  
                                {
                                    check_hooks(ginp,&my_gddgid,YX_SOE);
                                }
                            }
                        }
                        else if(my_gddgid.gdd[0]!=ginp->actual_value.gdd[0])
                        {
                            switch(ginp->actual_value.gdd[0])
                            {
                                case 9:
                                    if((my_gddgid.gdd[0]==9)||(my_gddgid.gdd[0]==18)||(my_gddgid.gdd[0]==19)||(my_gddgid.gdd[0]==203)||(my_gddgid.gdd[0]==204))
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            gddgid.gdd[0]=9;
                                            gddgid.gdd[1]=1;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    break;
                                case 18:
                                    if(my_gddgid.gdd[0]==9)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=LSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[2]=MSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[3]=t.minute&0x3f;
                                            ginp->actual_value.gid[4]=t.hour&0x1f;
                                            gddgid.gdd[0]=18;
                                            gddgid.gdd[1]=6;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==19)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[5];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[6];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[7];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[8];
                                            gddgid.gdd[0]=18;
                                            gddgid.gdd[1]=6;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==203)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[4];
                                            gddgid.gdd[0]=18;
                                            gddgid.gdd[1]=6;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==204)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[5];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[6];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[7];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[8];
                                            gddgid.gdd[0]=18;
                                            gddgid.gdd[1]=6;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    break;
                                case 19:
                                    if(my_gddgid.gdd[0]==9)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[5]=LSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[6]=MSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[7]=t.minute&0x3f;
                                            ginp->actual_value.gid[8]=t.hour&0x1f;
                                            gddgid.gdd[0]=19;
                                            gddgid.gdd[1]=10;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==18)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[5]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[6]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[7]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[8]=my_gddgid.gid[4];
                                            gddgid.gdd[0]=19;
                                            gddgid.gdd[1]=10;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==203)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[5]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[6]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[7]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[8]=my_gddgid.gid[4];
                                            gddgid.gdd[0]=19;
                                            gddgid.gdd[1]=10;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==204)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            memcpy(ginp->actual_value.gid,my_gddgid.gid,9);
                                            gddgid.gdd[0]=19;
                                            gddgid.gdd[1]=10;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    break;
                                case 203:
                                    if(my_gddgid.gdd[0]==9)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=LSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[2]=MSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[3]=t.minute&0x3f;
                                            ginp->actual_value.gid[4]=t.hour&0x1f;
                                            ginp->actual_value.gid[5]=t.day&0x1f;
                                            ginp->actual_value.gid[6]=t.month&0xf;
                                            ginp->actual_value.gid[7]=LSB(t.year-2000);
                                            gddgid.gdd[0]=203;
                                            gddgid.gdd[1]=9;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==19)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[5];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[6];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[7];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[8];
                                            ginp->actual_value.gid[5]=t.day&0x1f;
                                            ginp->actual_value.gid[6]=t.month&0xf;
                                            ginp->actual_value.gid[7]=LSB(t.year-2000);
                                            gddgid.gdd[0]=203;
                                            gddgid.gdd[1]=9;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==18)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[4];
                                            ginp->actual_value.gid[5]=t.day&0x1f;
                                            ginp->actual_value.gid[6]=t.month&0xf;
                                            ginp->actual_value.gid[7]=LSB(t.year-2000);
                                            gddgid.gdd[0]=203;
                                            gddgid.gdd[1]=9;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==204)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[5];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[6];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[7];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[8];
                                            ginp->actual_value.gid[5]=my_gddgid.gid[9];
                                            ginp->actual_value.gid[6]=my_gddgid.gid[10];
                                            ginp->actual_value.gid[7]=my_gddgid.gid[11];
                                            gddgid.gdd[0]=203;
                                            gddgid.gdd[1]=9;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    break;
                                case 204:
                                    if(my_gddgid.gdd[0]==9)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[5]=LSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[6]=MSB(t.second*1000+t.msecond);
                                            ginp->actual_value.gid[7]=t.minute&0x3f;
                                            ginp->actual_value.gid[8]=t.hour&0x1f;
                                            ginp->actual_value.gid[9]=t.day&0x1f;
                                            ginp->actual_value.gid[10]=t.month&0xf;
                                            ginp->actual_value.gid[11]=LSB(t.year-2000);
                                            gddgid.gdd[0]=204;
                                            gddgid.gdd[1]=13;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==19)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[1]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[2]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[3]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[4]=my_gddgid.gid[4];
                                            ginp->actual_value.gid[5]=my_gddgid.gid[5];
                                            ginp->actual_value.gid[6]=my_gddgid.gid[6];
                                            ginp->actual_value.gid[7]=my_gddgid.gid[7];
                                            ginp->actual_value.gid[8]=my_gddgid.gid[8];
                                            ginp->actual_value.gid[9]=t.day&0x1f;
                                            ginp->actual_value.gid[10]=t.month&0xf;
                                            ginp->actual_value.gid[11]=LSB(t.year-2000);
                                            gddgid.gdd[0]=204;
                                            gddgid.gdd[1]=13;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==203)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[5]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[6]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[7]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[8]=my_gddgid.gid[4];
                                            ginp->actual_value.gid[9]=my_gddgid.gid[5];
                                            ginp->actual_value.gid[10]=my_gddgid.gid[6];
                                            ginp->actual_value.gid[11]=my_gddgid.gid[7];
                                            gddgid.gdd[0]=204;
                                            gddgid.gdd[1]=13;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    else if(my_gddgid.gdd[0]==18)
                                    {
                                        if(ginp->actual_value.gid[0]!=my_gddgid.gid[0])
                                        {
                                            ginp->actual_value.gid[0]=my_gddgid.gid[0];
                                            ginp->actual_value.gid[5]=my_gddgid.gid[1];
                                            ginp->actual_value.gid[6]=my_gddgid.gid[2];
                                            ginp->actual_value.gid[7]=my_gddgid.gid[3];
                                            ginp->actual_value.gid[8]=my_gddgid.gid[4];
                                            ginp->actual_value.gid[9]=t.day&0x1f;
                                            ginp->actual_value.gid[10]=t.month&0xf;
                                            ginp->actual_value.gid[11]=LSB(t.year-2000);
                                            gddgid.gdd[0]=204;
                                            gddgid.gdd[1]=13;
                                            gddgid.gdd[2]=1;
                                            gddgid.gid=ginp->actual_value.gid;
                                            check_hooks(ginp,&gddgid,YX_SOE);
                                        }
                                    }
                                    break;
                                default:
                                    break;
                            }
                        }
                    }
                }
                if((*((u_char *)asdu_p+x-3))==2) 
                {
                    mytemp=*((u_char *)asdu_p+x-2);
					width = ((mytemp + 7) >> 3);
                }
                else 
                {
                    width=*((u_char *)asdu_p+x-2);
                    width=width*(*((u_char *)asdu_p+x-1));
                }
                x=x+6+width;
            }
            #ifdef _DATABASE_SEM_
                if(flag==CM_YES) give_database_sem();
            #endif      
            
            if((asdu_p->cot!=1)&&(asdu_p->cot!=2))
            {
                if(group_p!=NULL) 
                {
                    if ((asdu_p->cot!=2)&&
                        (asdu_p->cot!=9)&& 
                        (strcmp(group_p->description,"保护测量")==0 ||
                        strcmp(group_p->description,"接地选线数据")==0 ||
                        strstr(group_p->description,"定值")!=NULL||
                        ((strcmp(group_p->description,"软压板")==0)) ||
                        strcmp(group_p->description,"定值区号")==0 ||
                        strcmp(group_p->description,"装置参数")==0 ||
                        group_p->trans_flag==CM_YES))   
                    {
                        sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                        socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,BOTTOM_WAY);
                        if(socket_match!=NULL)
                        {
                            send_socket_msg(socket_match,buf,length);
                            if((asdu_p->NGD&0x80)==0) 
                            {
                                delete_socket(socket_match);
                            }
                        }   
                        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                    }
                }
                else
                {
                    sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                    socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,BOTTOM_WAY);
                    if(socket_match!=NULL)
                    {
                        send_socket_msg(socket_match,buf,length);
                        if((asdu_p->NGD&0x80)==0) 
                        {
                            delete_socket(socket_match);
                        }
                    }         
                    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                } 
            } 
            
            if(group_p!=NULL) 
            {        
                if  ((strcmp(group_p->description,"故障信息")==0 )
                    ||(strcmp(group_p->description,"保护事件")==0)
                    ||(strcmp(group_p->description,"启动变位")==0)
                    ||(strcmp(group_p->description,"起动变位")==0)                
                    ||(strcmp(group_p->description,"故障参数")==0))
                {
                    if(rdb_proc_get_dev_sta2(dev_addr,&state)>=0)
                    {
                        if((state&0x0f)!=DEV_STA_REPAIR)            /*检修状态 非 特殊遥信*/
                        {
                            send_mon_message(buf,length);
                        }  
                    }
                }
            }
            break;
        }
        case   240:                         /*读所有组标题*/
            sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
            socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,BOTTOM_WAY);
            if(socket_match!=NULL)
            {
                send_socket_msg(socket_match,buf,length);
                if((asdu_p->NGD&0x80)==0) 
                {
                    delete_socket(socket_match);
                }
            }       
            sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
            break;  
        case   243:          
        case   242:  
            break;
        default:
            break;
    }

}

static  void  asdu11(u_short length,u_char *buf)  
{
    struct  EXT_ASDU11  *c_p;
    struct  SOCKET_CHAIN * socket_match;
    //u_short dev_addr;
    
    c_p=(struct EXT_ASDU11 *)buf;
    
    //dev_addr=sys_char_to_ushort(c_p->head.source_dev_addr);
    if(c_p->inf==243) 
    {
        sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
        socket_match=search_with_addr_type(buf,GENERICFUNC,TIMETOLIVE,BOTTOM_WAY);
        if(socket_match!=NULL)
        {
            send_socket_msg(socket_match,buf,length);
            if((c_p->NDE&0x80)==0) 
            {
                delete_socket(socket_match);
            }
        }
        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
    }
}

static  void  asdu36(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU36 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i,j,num;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU36 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    num=asdu_p->vsq&0x7f;
    for(i=0;i<num;i++)
    { 
        inf=asdu_p->inf+i;
        if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
        else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
        if(entry_p!=NULL)
        {
            if(entry_p->manual_flag==CM_YES)
            {
                continue;
            }
            if(entry_p->actual_value.flag!=CM_YES)
            {
                entry_p->actual_value.gid=(u_char*)malloc(5);
                if(entry_p->actual_value.gid==NULL)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu36]: malloc fail !");
                    #endif
                    return;
                }
                entry_p->actual_value.next=NULL;                                                                       
                entry_p->actual_value.flag=CM_YES; 
                entry_p->done_flag=CM_YES;                                                                           
                entry_p->actual_value.kod=1;                                                                                  
                entry_p->actual_value.gdd[0]=201;  
                entry_p->actual_value.gdd[1]=5;
                entry_p->actual_value.gdd[2]=1;                                                                             
            }
            my_gddgid.gid=(u_char *)(&(asdu_p->data[i*5]));
            my_gddgid.gdd[0]=201;
            my_gddgid.gdd[1]=5;
            my_gddgid.gdd[2]=1;
            
            for(j=0;j<5;j++)
            {
                entry_p->actual_value.gid[j]=my_gddgid.gid[j];
            }
            if(asdu_p->cot==1)  
            {
                check_hooks(entry_p,&my_gddgid,YM_SOE);
            }
        }
    }
    return;
}

static  void  asdu37(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU36 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i,j,num;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU36 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    num=asdu_p->vsq&0x7f;
    for(i=0;i<num;i++)
    { 
        inf=asdu_p->inf+i;
        if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
        else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
        if(entry_p!=NULL)
        {
            if(entry_p->manual_flag==CM_YES)
            {
                continue;
            }
            if(entry_p->actual_value.flag!=CM_YES)
            {
                entry_p->actual_value.gid=(u_char*)malloc(5);
                if(entry_p->actual_value.gid==NULL)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu37]: malloc fail !");
                    #endif
                    return;
                }
                entry_p->actual_value.next=NULL;                                                                       
                entry_p->actual_value.flag=CM_YES; 
                entry_p->done_flag=CM_YES;                                                                           
                entry_p->actual_value.kod=1;                                                                                  
                entry_p->actual_value.gdd[0]=201;  
                entry_p->actual_value.gdd[1]=5;
                entry_p->actual_value.gdd[2]=1;                                                                             
            }
            my_gddgid.gid=(u_char *)(&(asdu_p->data[i*9]));
            my_gddgid.gdd[0]=201;
            my_gddgid.gdd[1]=5;
            my_gddgid.gdd[2]=1;
            
            for(j=0;j<5;j++)
            {
                entry_p->actual_value.gid[i]=my_gddgid.gid[i];
            }
            if(asdu_p->cot==1)  
            {
                check_hooks(entry_p,&my_gddgid,YM_SOE);
            }
        }
    }
    return;
}

static  void  asdu38(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU38 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i;
    u_char  tap;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU38 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
    else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
    if(entry_p!=NULL)
    {
        if(entry_p->manual_flag==CM_YES)
        {
            return;
        }
        if(entry_p->actual_value.flag!=CM_YES)
        {
            entry_p->actual_value.gid=(u_char*)malloc(8);
            if(entry_p->actual_value.gid==NULL)
            {
                RdbDispatch_printf("[asdu38]: malloc fail !");
                return;
            }
            entry_p->actual_value.next=NULL;                                                                       
            entry_p->actual_value.flag=CM_YES;                     
            entry_p->done_flag=CM_YES;                                                       
            entry_p->actual_value.kod=1;                                                                                  
            entry_p->actual_value.gdd[0]=202;  
            entry_p->actual_value.gdd[1]=8;
            entry_p->actual_value.gdd[2]=1;                                                                             
        }
        my_gddgid.gid=(u_char*)malloc(8);
        if(my_gddgid.gid==NULL)
        {
            RdbDispatch_printf("[asdu38]: malloc fail !");
            return;
        }
        my_gddgid.gdd[0]=202;
        my_gddgid.gdd[1]=8;
        my_gddgid.gdd[2]=1;
        
        tap=asdu_p->vti & 0x7f;                 /*档位值。不存在负数（此时应该 B6为符号位）*/
        
        i=0;  
        my_gddgid.gid[i++]=0;                       /*千百位*/
        my_gddgid.gid[i++]=dec_to_bcd(tap);
        my_gddgid.gid[i++]=0;                       /*小数点后两位*/
        my_gddgid.gid[i++]=asdu_p->qds;             /*品质描述词(QDS=)填0 */
        my_gddgid.gid[i++]=0;                       /*四个8位位组时间*/
        my_gddgid.gid[i++]=0;
        my_gddgid.gid[i++]=0;
        my_gddgid.gid[i++]=0;
        
        for(i=0;i<8;i++)
        {
            entry_p->actual_value.gid[i]=my_gddgid.gid[i];
        }
        
        if(asdu_p->cot==1)
        {
            check_hooks(entry_p,&my_gddgid,YP_CH);
        }
        
        if(my_gddgid.gid!=NULL)
        {
            free(my_gddgid.gid);
            my_gddgid.gid=NULL;
        }
    }
    
    return;
}

static  void  asdu39(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU39 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i;
    u_char  tap;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU39 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
    else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
    if(entry_p!=NULL)
    {
        if(entry_p->manual_flag==CM_YES)
        {
            return;
        }
        if(entry_p->actual_value.flag!=CM_YES)
        {
            entry_p->actual_value.gid=(u_char*)malloc(8);
            if(entry_p->actual_value.gid==NULL)
            {
                #ifdef _DISPATCH_DEBBUG_
                    RdbDispatch_printf("[asdu39]:malloc fail !");
                #endif
                return;
            }
            entry_p->actual_value.next=NULL;                                                                       
            entry_p->actual_value.flag=CM_YES;                 
            entry_p->done_flag=CM_YES;                                                           
            entry_p->actual_value.kod=1;                                                                                  
            entry_p->actual_value.gdd[0]=202;  
            entry_p->actual_value.gdd[1]=8;
            entry_p->actual_value.gdd[2]=1;                                                                             
        }
        my_gddgid.gid=(u_char*)malloc(8);
        if(my_gddgid.gid==NULL)
        {
            #ifdef _DISPATCH_DEBBUG_
                RdbDispatch_printf("[asdu39]: malloc fail !");
            #endif
            return;
        }
        my_gddgid.gdd[0]=202;
        my_gddgid.gdd[1]=8;
        my_gddgid.gdd[2]=1;
        
        tap=asdu_p->vti & 0x7f;                 /*档位值。不存在负数（此时应该 B6为符号位）*/
        
        i=0;  
        my_gddgid.gid[i++]=0;                       /*千百位*/
        my_gddgid.gid[i++]=dec_to_bcd(tap);
        my_gddgid.gid[i++]=0;                       /*小数点后两位*/
        my_gddgid.gid[i++]=asdu_p->qds;             /*品质描述词(QDS=)填0 */
        my_gddgid.gid[i++]=asdu_p->time[0];         /*四个8位位组时间*/
        my_gddgid.gid[i++]=asdu_p->time[1]; 
        my_gddgid.gid[i++]=asdu_p->time[2]; 
        my_gddgid.gid[i++]=asdu_p->time[3]; 
        
        for(i=0;i<8;i++)
        {
            entry_p->actual_value.gid[i]=my_gddgid.gid[i];
        }
        
        if(asdu_p->cot==1)
        {
            check_hooks(entry_p,&my_gddgid,YP_SOE);
        }
        
        if(my_gddgid.gid!=NULL)
        {
            free(my_gddgid.gid);
            my_gddgid.gid=NULL;
        }
    }
    
    return;
}

static  void  asdu40(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU40 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i;
    int     num;
    u_char  dpi,data;
    u_char  state,cpu_no,vsq;
    
    asdu_p=(struct EXT_ASDU40 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    vsq=asdu_p->vsq&0x80;
    num=asdu_p->vsq&0x7f;
    if(vsq==0)
    {
        for(i=0;i<num;i++)
        {
            inf = asdu_p->inf + i ;
            data = *((u_char*)(&(asdu_p->spi))+i) ;
            
            RdbDispatch_printf("[search_FunInf]: FUN [%d], INF[%d]",fun, inf);
            
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                if(my_gddgid.gid==NULL)
                {
                    RdbDispatch_printf("[asdu40]:malloc fail !");
                    return;
                } 
                
                dpi=entry_p->actual_value.gid[0];
                if((data&0x01)==0)
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x01;
                }
                else
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x02;
                }
                
                entry_p->actual_value.gid[0]=my_gddgid.gid[0];
                
                if(dpi!=entry_p->actual_value.gid[0])
                { /*
                    check_hooks(entry_p,&my_gddgid,YX_CH);
                    */
                }
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    else
    {
        for(i=0;i<num;i++)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*3);
            data=*((u_char*)(&(asdu_p->spi))+i*3);
            
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                if(my_gddgid.gid==NULL)
                {
                    RdbDispatch_printf("[asdu40]:malloc fail !");
                    return;
                } 
                
                dpi=entry_p->actual_value.gid[0];
                if((data&0x01)==0)
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x01;
                }
                else
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x02;
                }
                
                entry_p->actual_value.gid[0]=my_gddgid.gid[0];
                
                if(dpi!=entry_p->actual_value.gid[0])
                { /*
                    check_hooks(entry_p,&my_gddgid,YX_CH);
                    */
                }
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    
    return;
}

static  void  asdu41(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU41 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i,j;
    int     num;
    u_char  data;
    struct  GDD18 *dp18;
    struct  GDD19 *dp19;
    u_char  state,cpu_no,vsq;
    
    asdu_p=(struct EXT_ASDU41 *)buf;
    
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    vsq=asdu_p->vsq&0x80;
    num=asdu_p->vsq&0x7f;
    if(vsq==0)
    {
        for(i=0;i<num;i++)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*6);
            data=*((u_char*)(&(asdu_p->spi))+i*6);
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu41]:entry flag is CM_NO");
                    #endif
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                
                if(my_gddgid.gid==NULL)
                {
                    RdbDispatch_printf("[asdu41]:malloc fail !");
                    return;
                } 
                
                //dpi=entry_p->actual_value.gid[0];
                if((data&0x01)==0)
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x01;
                }
                else
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x02;
                }
                
                switch(my_gddgid.gdd[0])
                {
                    case 18:
                        dp18=(struct  GDD18*)(my_gddgid.gid);
                        dp18->time[0]=asdu_p->time[0];  
                        dp18->time[1]=asdu_p->time[1];
                        dp18->time[2]=asdu_p->time[2];
                        dp18->time[3]=asdu_p->time[3];
                        break;
                    case 19:
                        dp19=(struct  GDD19*)(my_gddgid.gid);
                        dp19->time[0]=asdu_p->time[0];  
                        dp19->time[1]=asdu_p->time[1];
                        dp19->time[2]=asdu_p->time[2];
                        dp19->time[3]=asdu_p->time[3];      
                        break;
                    default:
                        if(my_gddgid.gid!=NULL)
                        {
                            free(my_gddgid.gid);
                            my_gddgid.gid=NULL;
                        }
                        return;
                        break;  
                }
                for(j=0;j<my_gddgid.gdd[1];j++)
                {
                    entry_p->actual_value.gid[j]=my_gddgid.gid[j];
                }
                check_hooks(entry_p,&my_gddgid,YX_SOE);
                
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    else
    {
        for(i=0;i<num;i++)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*7);
            data=*((u_char*)(&(asdu_p->spi))+i*7);
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu41]:entry flag is CM_NO");
                    #endif
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                    }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                
                if(my_gddgid.gid==NULL)
                {
                    RdbDispatch_printf("[asdu41]:malloc fail !");
                    return;
                } 
                
                //dpi=entry_p->actual_value.gid[0];
                if((data&0x01)==0)
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x01;
                }
                else
                {
                    my_gddgid.gid[0]=(data&0xf0)|0x02;
                }
                
                switch(my_gddgid.gdd[0])
                {
                    case 18:
                        dp18=(struct  GDD18*)(my_gddgid.gid);
                        dp18->time[0]=asdu_p->time[0];  
                        dp18->time[1]=asdu_p->time[1];
                        dp18->time[2]=asdu_p->time[2];
                        dp18->time[3]=asdu_p->time[3];
                        break;
                    case 19:
                        dp19=(struct  GDD19*)(my_gddgid.gid);
                        dp19->time[0]=asdu_p->time[0];  
                        dp19->time[1]=asdu_p->time[1];
                        dp19->time[2]=asdu_p->time[2];
                        dp19->time[3]=asdu_p->time[3];      
                        break;
                    default:
                        if(my_gddgid.gid!=NULL)
                        {
                            free(my_gddgid.gid);
                            my_gddgid.gid=NULL;
                        }
                        return;
                        break;  
                }
                for(j=0;j<my_gddgid.gdd[1];j++)
                {
                    entry_p->actual_value.gid[j]=my_gddgid.gid[j];
                }
                check_hooks(entry_p,&my_gddgid,YX_SOE);
                
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    return;
}

static  void  asdu42(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU42 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i;
    int     num;
    u_char  dpi,data;
    u_char  state,cpu_no,vsq;
    
    asdu_p=(struct EXT_ASDU42 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    vsq=asdu_p->vsq&0x80;
    num=asdu_p->vsq&0x7f;
    if(vsq==0)
    {
        for(i=0;i<num;i++)
        {
            inf = asdu_p->inf + i ;
            data = *((u_char*)(&(asdu_p->dpi))+i) ;
            
            RdbDispatch_printf("[search_FunInf]: FUN [%d], INF[%d]",fun, inf);
             
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu42]: entry flag is CM_NO");
                    #endif
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                if(my_gddgid.gid==NULL)
                {
                    RdbDispatch_printf("[asdu42]: malloc fail !");
                    return;
                } 
                dpi=entry_p->actual_value.gid[0];
                my_gddgid.gid[0]=data;
                entry_p->actual_value.gid[0]=my_gddgid.gid[0];
                
                if(dpi!=entry_p->actual_value.gid[0])
                {
                    /*
                    check_hooks(entry_p,&my_gddgid,YX_CH);
                    */
                }
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    else
    {
        for(i=0;i<num;i++)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*3);
            data=*((u_char*)(&(asdu_p->dpi))+i*3);
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu42]: entry flag is CM_NO");
                    #endif
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                if(my_gddgid.gid==NULL)
                {
                    RdbDispatch_printf("[asdu42]: malloc fail !");
                    return;
                } 
                dpi=entry_p->actual_value.gid[0];
                my_gddgid.gid[0]=data;
                entry_p->actual_value.gid[0]=my_gddgid.gid[0];
                
                if(dpi!=entry_p->actual_value.gid[0])
                {
                    /*
                    check_hooks(entry_p,&my_gddgid,YX_CH);
                    */
                }
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    return;
}

static  void  asdu43(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU43 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i,j;
    int     num;
    u_char  data;
    struct  GDD18 *dp18;
    struct  GDD19 *dp19;
    u_char  state,cpu_no,vsq;
    
    asdu_p=(struct EXT_ASDU43 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    vsq=asdu_p->vsq&0x80;
    num=asdu_p->vsq&0x7f;
    if(vsq==0)
    {
        for(i=0;i<num;i++)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*6); 
            data=*((u_char*)(&(asdu_p->dpi))+i*6);
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu43]: entry flag is CM_NO");
                    #endif
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                if(my_gddgid.gid==NULL)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu43]: malloc fail ");
                    #endif
                    return;
                } 
                
                //dpi=entry_p->actual_value.gid[0];
                my_gddgid.gid[0]=data;
                switch(my_gddgid.gdd[0])
                {
                    case 18:
                        dp18=(struct  GDD18*)(my_gddgid.gid);
                        dp18->time[0]=asdu_p->time[0];  
                        dp18->time[1]=asdu_p->time[1];
                        dp18->time[2]=asdu_p->time[2];
                        dp18->time[3]=asdu_p->time[3];
                        break;
                    case 19:
                        dp19=(struct  GDD19*)(my_gddgid.gid);
                        dp19->time[0]=asdu_p->time[0];  
                        dp19->time[1]=asdu_p->time[1];
                        dp19->time[2]=asdu_p->time[2];
                        dp19->time[3]=asdu_p->time[3];      
                        break;
                    default:
                        if(my_gddgid.gid!=NULL)
                        {
                            free(my_gddgid.gid);
                            my_gddgid.gid=NULL;
                        }
                        return;
                        break;  
                }
                for(j=0;j<my_gddgid.gdd[1];j++)
                {
                    entry_p->actual_value.gid[j]=my_gddgid.gid[j];
                }
                check_hooks(entry_p,&my_gddgid,YX_SOE);
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    else
    {
        for(i=0;i<num;i++)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*7);
            data=*((u_char*)(&(asdu_p->dpi))+i*7); 
            if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
            else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
            if(entry_p!=NULL)
            {
                if(entry_p->manual_flag==CM_YES)
                {
                    continue;
                }
                if(entry_p->actual_value.flag!=CM_YES)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu43]: entry flag is CM_NO");
                    #endif
                    return;
                }
                switch(entry_p->actual_value.gdd[0])
                {
                    case 18:
                        my_gddgid.gdd[0]=18;
                        my_gddgid.gdd[1]=6;
                        my_gddgid.gdd[2]=1;           
                        break;
                    case 19:
                        my_gddgid.gdd[0]=19;
                        my_gddgid.gdd[1]=10;
                        my_gddgid.gdd[2]=1;         
                        break;
                    default:
                        return;
                        break;  
                }
                
                my_gddgid.gid=(u_char*)(malloc(my_gddgid.gdd[1]));
                if(my_gddgid.gid==NULL)
                {
                    #ifdef _DISPATCH_DEBBUG_
                        RdbDispatch_printf("[asdu43]: malloc fail ");
                    #endif
                    return;
                } 
                
                //dpi=entry_p->actual_value.gid[0];
                my_gddgid.gid[0]=data;
                switch(my_gddgid.gdd[0])
                {
                    case 18:
                        dp18=(struct  GDD18*)(my_gddgid.gid);
                        dp18->time[0]=asdu_p->time[0];  
                        dp18->time[1]=asdu_p->time[1];
                        dp18->time[2]=asdu_p->time[2];
                        dp18->time[3]=asdu_p->time[3];
                        break;
                    case 19:
                        dp19=(struct  GDD19*)(my_gddgid.gid);
                        dp19->time[0]=asdu_p->time[0];  
                        dp19->time[1]=asdu_p->time[1];
                        dp19->time[2]=asdu_p->time[2];
                        dp19->time[3]=asdu_p->time[3];      
                        break;
                    default:
                        if(my_gddgid.gid!=NULL)
                        {
                            free(my_gddgid.gid);
                            my_gddgid.gid=NULL;
                        }
                        return;
                        break;  
                }
                for(j=0;j<my_gddgid.gdd[1];j++)
                {
                    entry_p->actual_value.gid[j]=my_gddgid.gid[j];
                }
                check_hooks(entry_p,&my_gddgid,YX_SOE);
                if(my_gddgid.gid!=NULL)
                {
                    free(my_gddgid.gid);
                    my_gddgid.gid=NULL;
                }
            }
        }
    }
    return;
}

static  void  asdu44(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU46 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    //struct  GDD_GID  my_gddgid;
    int     i,j;
    int     num;
    u_char  dpi,data1,data2;
    //struct  GDD18 *dp18;
    //struct  GDD19 *dp19;
    u_short st;
    u_char  state,qds,cpu_no;
    
    asdu_p=(struct EXT_ASDU46 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    num=asdu_p->vsq&0x7f;
    
    for(i=0;i<num;i++)
    {
        data1=*((u_char*)(&(asdu_p->st[0]))+i*5);
        data2=*((u_char*)(&(asdu_p->st[1]))+i*5);
        st=(u_short)(data2)*256+(u_short)(data1);
        qds=(*((u_char*)(&(asdu_p->qds))+i*5))&0xf0;
        if((qds&0xd0)==0)
        {
            for(j=0;j<16;j++)
            {
                if((st&0x0001)==0 ) 
                {
                    dpi=qds|0x01;
                }
                else  
                {
                    dpi=qds|0x02;
                }
                st>>=1;
                if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
                else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
                inf++;
                if(entry_p!=NULL)
                {
                    if(entry_p->manual_flag==CM_YES)
                    {
                        continue;
                    }
                    if(entry_p->actual_value.flag!=CM_YES)
                    {
                        #ifdef _DISPATCH_DEBBUG_
                            RdbDispatch_printf("[asdu43]:entry flag is CM_NO");
                        #endif
                        return;
                    }
                    if((entry_p->actual_value.gdd[0]==18)||(entry_p->actual_value.gdd[0]==19))
                    {
                        entry_p->actual_value.gid[0]=dpi;
                    }
                }
            }
        }   
    }
        
    return;
}

static  void  asdu45(u_short length,u_char *buf)
{
//    struct EXT_ASDU *asdu_p;
//    u_short dev_addr;
//    u_char fun,inf;
//    
//    asdu_p=(struct EXT_ASDU *)buf;
//    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
//    fun=asdu_p->fun;
//    inf=asdu_p->inf;
}

static  void  asdu46(u_short length,u_char *buf)
{
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU46 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    //struct  GDD_GID  my_gddgid;
    int     i,j;
    int     num;
    u_char  dpi,data1,data2;
    u_short st;
    u_char  state,qds,cpu_no;
    
    asdu_p=(struct EXT_ASDU46 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    num=asdu_p->vsq&0x7f;
    for(i=0;i<num;i++)
    {
        data1=*((u_char*)(&(asdu_p->st[0]))+i*5);
        data2=*((u_char*)(&(asdu_p->st[1]))+i*5);
        st=(u_short)(data2)*256+(u_short)(data1);
        qds=(*((u_char*)(&(asdu_p->qds))+i*5))&0xf0;
        if((qds&0xd0)==0)
        {
            for(j=0;j<16;j++)
            {
                dpi=qds|(st&0x0003);
                st>>=2;
                if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
                else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
                inf++;
                if(entry_p!=NULL)
                {
                    if(entry_p->manual_flag==CM_YES)
                    {
                        continue;
                    }
                    if(entry_p->actual_value.flag!=CM_YES)
                    {
                        #ifdef _DISPATCH_DEBBUG_
                            RdbDispatch_printf("[asdu43]:entry flag is CM_NO");
                        #endif
                        return;
                    }
                    if((entry_p->actual_value.gdd[0]==18)||(entry_p->actual_value.gdd[0]==19))
                    {
                        entry_p->actual_value.gid[0]=dpi;
                    }
                }
            }
        }
    }
    return;
}

static  void  asdu47(u_short length,u_char *buf)
{
//    struct  EXT_ASDU *asdu_p;
//    u_short dev_addr;
//    u_char  fun,inf;
//    
//    asdu_p=(struct EXT_ASDU *)buf;
//    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
//    fun=asdu_p->fun;
//    inf=asdu_p->inf;
}

static  void  asdu50(u_short length,u_char *buf)
{
    //int     search_result;
    struct  ELEMENT* entry_p;
    struct  EXT_ASDU50 *asdu_p;
    u_short dev_addr;
    u_char  fun,inf;
    struct  GDD_GID  my_gddgid;
    int     i,num;
    u_char  state,cpu_no;
    
    asdu_p=(struct EXT_ASDU50 *)buf;
    dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
    cpu_no=asdu_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu_p->fun;
    inf=asdu_p->inf;
    
    if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
    {
        return;   
    }
    
    if((state&0x0f)==DEV_STA_REPAIR)            /*检修状态*/
    {
        return;
    }
    
    num=asdu_p->vsq&0x7f;
    for(i=0;i<num;i++)
    { 
        if((asdu_p->vsq&0x80)==0x80)
        {
            inf=*((u_char*)(&(asdu_p->inf))+i*3);
            my_gddgid.gid=(u_char *)(&(asdu_p->mea[i*3]));
        }
        else
        {
            inf=asdu_p->inf+i;
            my_gddgid.gid=(u_char *)(&(asdu_p->mea[i*2]));
        }
        
        if(asdu_p->asdu_type>100)entry_p=search_FunInf_cpu_no(dev_addr,cpu_no,fun,inf);
        else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
        if(entry_p!=NULL)
        {
            if(entry_p->manual_flag==CM_YES)
            {
                continue;
            }
            if(entry_p->actual_value.flag!=CM_YES)
            {
                entry_p->actual_value.gid=(u_char*)malloc(2);
                if(entry_p->actual_value.gid==NULL)
                {
                    RdbDispatch_printf("[asdu50]: malloc fail !");
                    continue;
                }
                entry_p->actual_value.next=NULL;                                                                       
                entry_p->actual_value.flag=CM_YES;  
                entry_p->done_flag=CM_YES; 
                entry_p->done_flag=CM_YES;                                                                         
                entry_p->actual_value.kod=1;                                                                                  
                entry_p->actual_value.gdd[0]=12;  
                entry_p->actual_value.gdd[1]=2;
                entry_p->actual_value.gdd[2]=1;                                                                             
            }
            
            my_gddgid.gdd[0]=12;
            my_gddgid.gdd[1]=2;
            my_gddgid.gdd[2]=1;
            
            entry_p->actual_value.gid[0]=my_gddgid.gid[0];
            entry_p->actual_value.gid[1]=my_gddgid.gid[1];
            
        }
        else
        {
        }
    }
    return;
}

static  void  asdu64(u_short length,u_char *buf)
{
    struct  SOCKET_CHAIN * socket_match;
    struct  EXT_ASDU10 *asdu10_p;
    struct  ELEMENT *entry_p;
    u_short dev_addr;
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct  EXT_ASDU64 *asdu64_p;
    u_char  fun,inf,cpu_no;
    int     len;
    
    memcpy(send_buf,buf,length);
    asdu64_p=(struct EXT_ASDU64 *)&(buf[0]);
    asdu10_p=(struct EXT_ASDU10 *)&(send_buf[0]);
    dev_addr=sys_char_to_ushort(asdu64_p->head.source_dev_addr);
    cpu_no=asdu64_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu64_p->fun;
    inf=asdu64_p->inf;
    if(asdu64_p->asdu_type>100)entry_p=search_FunInf_cpu_no_YK(dev_addr,cpu_no,fun,inf);
    else entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
    if(entry_p==NULL)
    {
        return;
    }
    
    asdu10_p->asdu_type=10;
    asdu10_p->vsq=0x81;
    /*asdu10_p->cot=asdu64_p->cot;*/
    
    asdu10_p->address=LSB(dev_addr);
    asdu10_p->fun=254;
    asdu10_p->RII=asdu64_p->rii;
    asdu10_p->NGD=1;
    asdu10_p->GIN[0]=MSB(LSW(entry_p->index));
    asdu10_p->GIN[1]=LSB(LSW(entry_p->index));
    asdu10_p->KOD=1;
    asdu10_p->GDD0=9;
    asdu10_p->GDD1=1;
    asdu10_p->GDD2=1;
    asdu10_p->GID[0]=asdu64_p->dcc&0x03;
    
    switch((asdu64_p->dcc&0xc0))
    {
        case 0xc0:/*遥控撤消*/
            asdu10_p->cot=40;
            asdu10_p->inf=251;
            break;
        case 0x80:/*遥控选择*/
            if(asdu64_p->cot==0x29)asdu10_p->cot=0x29;
            else asdu10_p->cot=44;
            asdu10_p->inf=249;
            break;
        case 0x00:/*遥控执行*/
            if(asdu64_p->cot==0x29)asdu10_p->cot=0x29;
            else asdu10_p->cot=40;
            asdu10_p->inf=250;
            break;
        default:
            return;
            break;
    }
    RdbDispatch_printf("asdu64 cot=%d,asdu10_cot=%d",asdu64_p->cot,asdu10_p->cot);
    len=sizeof(struct EXT_ASDU10);
    
    sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
    socket_match=search_with_addr_type(send_buf,REMOTECTRL,TIMETOLIVE,BOTTOM_WAY);
    if(socket_match!=NULL)
    {
        switch(socket_match->GDD[0])
        {
            case 18:
                asdu10_p->GDD0=18;
                asdu10_p->GDD1=6;
                asdu10_p->GDD2=1;
                asdu10_p->GID[0]=asdu64_p->dcc&0x03;
                memcpy(&asdu10_p->GID[1],&socket_match->GID[1],5);
                len=sizeof(struct EXT_ASDU10)+5;
                break;
            case 19:
                asdu10_p->GDD0=19;
                asdu10_p->GDD1=10;
                asdu10_p->GDD2=1;
                asdu10_p->GID[0]=asdu64_p->dcc&0x03;
                memcpy(&asdu10_p->GID[1],&socket_match->GID[1],9);
                len=sizeof(struct EXT_ASDU10)+9;
                break;
            case 9:
            default:
                asdu10_p->GDD0=9;
                asdu10_p->GDD1=1;
                asdu10_p->GDD2=1;
                asdu10_p->GID[0]=asdu64_p->dcc&0x03;
                len=sizeof(struct EXT_ASDU10);
                break;	
        }
        send_socket_msg(socket_match,send_buf,len);
        if(asdu10_p->inf==249) 
        {
            delete_socket(socket_match);
        }
        else 
        {
            if((asdu10_p->NGD&0x80)==0 ) 
            {
                send_SB_YKmsg(dev_addr,&asdu10_p->asdu_type,2);
                delete_socket(socket_match);
            }
        }
    }
    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
}

//static  void  asdu65(u_short length,u_char *buf)
//{
//    return;
//}

static  void  asdu67(u_short length,u_char *buf)
{
    struct  SOCKET_CHAIN * socket_match;
    struct  EXT_ASDU10 *asdu10_p;
    struct  ELEMENT *entry_p;
    u_short dev_addr;
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct  EXT_ASDU64 *asdu67_p;
    u_char  fun,inf,cpu_no;
    int     len;
    u_char  cmd_type,flag;
    
    memcpy(send_buf,buf,length);
    asdu67_p=(struct EXT_ASDU64 *)&(buf[0]);
    asdu10_p=(struct EXT_ASDU10 *)&(send_buf[0]);
    dev_addr=sys_char_to_ushort(asdu67_p->head.source_dev_addr);
    cpu_no=asdu67_p->head.cpu_no;
    if(cpu_no>=RDB_MAX_CPU_NUM)
    {
        return;
    }
    fun=asdu67_p->fun;
    inf=asdu67_p->inf;
    entry_p=search_FunInf(dev_addr,cpu_no,fun,inf);
    if(entry_p==NULL)
    {
        return;
    }
    flag=0;
    asdu10_p->asdu_type=10;
    asdu10_p->vsq=0x81;
    asdu10_p->cot=asdu67_p->cot;
    asdu10_p->address=LSB(dev_addr);
    asdu10_p->fun=254;
    asdu10_p->RII=asdu67_p->rii;
    asdu10_p->NGD=1;
    asdu10_p->GIN[0]=MSB(LSW(entry_p->index));
    asdu10_p->GIN[1]=LSB(LSW(entry_p->index));
    asdu10_p->KOD=1;
    
    switch((asdu67_p->dcc&0xc0))
    {
        case  0xc0:/*遥控撤消*/
            asdu10_p->cot=40;
            asdu10_p->inf=251;
            if(flag!=1)asdu10_p->GID[0]=asdu10_p->GID[0]|0x40;            
            break;
        case  0x80:/*遥控选择*/
            asdu10_p->cot=44;
            asdu10_p->inf=249;
            if(flag!=1){
                asdu10_p->GID[0]=asdu10_p->GID[0]|0x80;
                asdu10_p->GID[0]=asdu10_p->GID[0]&0xbf;    
            }        
            break;
        case  0x00:/*遥控执行*/
            asdu10_p->cot=40;
            asdu10_p->inf=250;
            if(flag!=1)asdu10_p->GID[0]=asdu10_p->GID[0]&0x3f;            
            break;
        default:
            return;
            break;
    }
    
    sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
    socket_match=search_with_addr_type(send_buf,REMOTECTRL,TIMETOLIVE,BOTTOM_WAY);
    if(socket_match!=NULL)
    {
        switch(entry_p->actual_value.gdd[0])
        {
            case 18:
                asdu10_p->GDD0=18;
                asdu10_p->GDD1=6;
                asdu10_p->GDD2=1;
                asdu10_p->GID[0]=asdu67_p->dcc&0x03;
                memcpy(&asdu10_p->GID[1],&socket_match->GID[1],5);
                len=sizeof(struct EXT_ASDU10)+5;
                flag=1;
                break;
            case 19:
                asdu10_p->GDD0=19;
                asdu10_p->GDD1=10;
                asdu10_p->GDD2=1;
                asdu10_p->GID[0]=asdu67_p->dcc&0x03;
                memcpy(&asdu10_p->GID[1],&socket_match->GID[1],9);
                len=sizeof(struct EXT_ASDU10)+9;
                flag=1;
                break;
            default:
                asdu10_p->GDD0=206;
                asdu10_p->GDD1=1;
                asdu10_p->GDD2=1;
                cmd_type=asdu67_p->dcc&0x07;
                switch(cmd_type)
                {
                    case 1:/*同期方式*/
                        asdu10_p->GID[0]=1;
                        break;
                    case 2:/*不检同期方式*/
                        asdu10_p->GID[0]=3;
                        break;
                    case 3:/*检无压方式*/
                        asdu10_p->GID[0]=2;
                        break;
                    case 4:/*合环方式*/
                        asdu10_p->GID[0]=4;
                        break;            
                    default:
                        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));  	
                        return;
                        break;
                }
                asdu10_p->GID[0]=asdu10_p->GID[0]|0x10;
                len=sizeof(struct EXT_ASDU10);
                break;	
        }
        send_socket_msg(socket_match,send_buf,len);
        if(asdu10_p->inf==249) 
        {
            delete_socket(socket_match);
        }
        else 
        {
            if((asdu10_p->NGD&0x80)==0 ) 
            {
                send_SB_YKmsg(dev_addr,&asdu10_p->asdu_type,2);
                delete_socket(socket_match);
            }
        }
    }
    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
}
/*************************报文处理函数*******************************/


static  int answer_yk_failed(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN];
    struct  EXT_ASDU10  *asdu_p,*p;
    //u_short dev_addr;
    struct  RDB_RESP_DATA   *resp_data; 
    
    if( (length+5)>RDB_NET_MAX_MSG_LEN) return -1;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf;
    
    memcpy((u_char*)asdu_p,buf,length);
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];
    asdu_p->head.cpu_no=p->head.cpu_no;
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=p->head.reserve[0];
    asdu_p->head.reserve[1]=p->head.reserve[1];
    asdu_p->cot=41;
    resp_data->resp.dispatch_top.len=length;
    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+length,send_buf)<0) 
    {
        return -1;     
    }
    
    return 0;
}

static  int answer_err_head(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[300];
    struct  EXT_ASDU10  *asdu_p,*p;
    //u_short dev_addr;
    struct  RDB_RESP_DATA   *resp_data; 
    
    if( (length+5)>RDB_NET_MAX_MSG_LEN) return -1;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf;
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];
    asdu_p->head.cpu_no=p->head.cpu_no;
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0;
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=43;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=p->inf;
    asdu_p->RII=p->RII;
    asdu_p->NGD=0;
    
    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8);
    
    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+7,send_buf)<0) 
    {
        return -1;     
    }
    
    return 0;
}

static  int answer_err_group(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct EXT_ASDU10 *asdu_p,*p;
    struct RDB_RESP_DATA *resp_data;
    u_short len; 
    
    if((length)>RDB_NET_MAX_MSG_LEN) return -1;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]); 
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf; 
    
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];  
    asdu_p->head.cpu_no=p->head.cpu_no;
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=p->head.reserve[0];
    asdu_p->head.reserve[1]=p->head.reserve[1];  
    
    if(10==p->asdu_type)
    {
        asdu_p->asdu_type=10;
        asdu_p->vsq=p->vsq;
        asdu_p->cot=41;
        asdu_p->address=p->address;
        asdu_p->fun=p->fun;
        asdu_p->inf=p->inf;
        asdu_p->RII=p->RII;
        asdu_p->NGD=0;
        len=8;
    }
    else
    {
        asdu_p->asdu_type=10;
        asdu_p->vsq=p->vsq;
        asdu_p->cot=43;
        asdu_p->address=p->address;
        asdu_p->fun=p->fun;
        asdu_p->inf=p->inf;
        asdu_p->RII=p->RII;
        asdu_p->NGD=1;
        asdu_p->GIN[0]=p->GIN[0];
        asdu_p->GIN[1]=p->GIN[1];
        asdu_p->KOD=p->KOD;
        asdu_p->GDD0=22;
        asdu_p->GDD1=1;
        asdu_p->GDD2=1;
        asdu_p->GID[0]=2;
        len=15;
    }
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+len);
    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+len-1,send_buf)<0) 
    {
        return -1;
    }
    
    return 0;
}

static  int answer_group_head(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150],*deptr,ngd;
    struct  EXT_ASDU10  *asdu_p,*p;
    struct  RDB_RESP_DATA   *resp_data; 
    u_short dev_addr;
    int     j,m,x,x_temp;
    struct  DEV_DATA* dev_p;
    u_int   index;
    u_char  call_type,cpu_no;
    
    if( (length)>RDB_NET_MAX_MSG_LEN) return -1;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]); 
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf; 
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    
    dev_addr=sys_char_to_ushort(p->head.destination_dev_addr);
    index=(u_int)(dev_addr)*0x10000;
    dev_p=searchDev(index);
    if(dev_p==NULL)
    {
        #ifdef _DISPATCH_DEBBUG_
            RdbDispatch_printf("[answer_group_head]: can't find device[%d]",dev_addr);
        #endif
        return -1;
    } 
    
    if(p->head.cpu_no&0x80)
    {	
        call_type=0;
    }
    else if(p->head.cpu_no==0x7f)
    {
        call_type=1;
    }
    else
    {
        call_type=2;
    }
    
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];  
    asdu_p->head.cpu_no=p->head.cpu_no;
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0;  
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=42;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=240;
    asdu_p->RII=p->RII;
    
    deptr=(u_char *)&asdu_p->GIN[0];
    asdu_p->NGD=0;
    x=0;
    
    ngd=1;
    switch(call_type)
    {
        case 0: 
            if((p->head.cpu_no&0x7f)==0x7f)
            {
                for(j=0;j<dev_p->group_num;j++) 
                {
                    x_temp=x;
                    deptr[x]=dev_p->group_data[j]->group_no;
                    deptr[x+1]=0;
                    deptr[x+2]=10;
                    deptr[x+3]=1;
                    deptr[x+4]=strlen(dev_p->group_data[j]->description);
                    deptr[x+5]=1;
                    strcpy((char *)&deptr[x+6],dev_p->group_data[j]->description);
                    x=x+strlen(dev_p->group_data[j]->description)+6;
                    asdu_p->NGD++;
                    
                    asdu_p->head.cpu_no=dev_p->group_data[j]->cpu_no|0x80;
                    ngd=ngd^1;
                    if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                    if(j<dev_p->group_num-1)
                    {
                        asdu_p->NGD=asdu_p->NGD|0x80;
                    }
                    
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                    x=0;
                    asdu_p->NGD=0;
                }
            }
            else
            {
                cpu_no=p->head.cpu_no&0x7f;
                for(j=0;j<dev_p->group_num;j++) 
                {
                    if(dev_p->group_data[j]->cpu_no!=cpu_no)
                    {
                        continue;
                    }
                    x_temp=x;
                    deptr[x]=dev_p->group_data[j]->group_no;
                    deptr[x+1]=0;
                    deptr[x+2]=10;
                    deptr[x+3]=1;
                    deptr[x+4]=strlen(dev_p->group_data[j]->description);
                    deptr[x+5]=1;
                    strcpy((char *)&deptr[x+6],dev_p->group_data[j]->description);
                    x=x+strlen(dev_p->group_data[j]->description)+6;
                    asdu_p->NGD++;
                    /*    if((x+EXT_HEAD_LEN+8)>RDB_NET_MAX_MSG_LEN ) */
                    if((x+8)>250)
                    {
                        asdu_p->NGD--;
                        ngd=ngd^1;
                        if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                        asdu_p->NGD=asdu_p->NGD|0x80;
                        
                        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                        {
                            return -1;     
                        }
                        x=0;
                        asdu_p->NGD=0;
                        j--;
                    }
                }
                if(x>0) 
                {       
                    ngd=ngd^1;
                    if(ngd==1) 
                    { 
                        asdu_p->NGD=asdu_p->NGD|0x40;
                    }
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                }		
                else
                {
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                }		
            }
            break;  
        case 1: 
            for(m=0;m<RDB_MAX_CPU_NUM;m++)
            {
                if(dev_p->cpu_flag[m]==0)
                {
                    continue;
                }
                asdu_p->head.cpu_no=m;
                deptr=(u_char *)&asdu_p->GIN[0];
                asdu_p->NGD=0;
                x=0;
                ngd=1;
                for(j=0;j<dev_p->group_num;j++) 
                {
                    x_temp=x;
                    if(dev_p->group_data[j]->cpu_no!=m)
                    {
                        continue;
                    }
                    deptr[x]=dev_p->group_data[j]->group_no;
                    deptr[x+1]=0;
                    deptr[x+2]=10;
                    deptr[x+3]=1;
                    deptr[x+4]=strlen(dev_p->group_data[j]->description);
                    deptr[x+5]=1;
                    strcpy((char *)&deptr[x+6],dev_p->group_data[j]->description);
                    x=x+strlen(dev_p->group_data[j]->description)+6;
                    asdu_p->NGD++;
                    /*    if((x+EXT_HEAD_LEN+8)>RDB_NET_MAX_MSG_LEN ) */
                    if((x+8)>250)
                    {
                        asdu_p->NGD--;
                        ngd=ngd^1;
                        if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                        asdu_p->NGD=asdu_p->NGD|0x80;
                        
                        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                        {
                            return -1;     
                        }
                        x=0;
                        asdu_p->NGD=0;
                        j--;
                    }
                }
                
                if(x>0) 
                {       
                    ngd=ngd^1;
                    if(ngd==1) 
                    { 
                        asdu_p->NGD=asdu_p->NGD|0x40;
                    }
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                }
            }
            break; 
        case 2: 
            cpu_no=p->head.cpu_no;
            for(j=0;j<dev_p->group_num;j++) 
            {
                x_temp=x;
                if(dev_p->group_data[j]->cpu_no!=cpu_no)
                {
                    continue;
                }
                
                deptr[x]=dev_p->group_data[j]->group_no_old;
                deptr[x+1]=0;
                deptr[x+2]=10;
                deptr[x+3]=1;
                deptr[x+4]=strlen(dev_p->group_data[j]->description);
                deptr[x+5]=1;
                strcpy((char *)&deptr[x+6],dev_p->group_data[j]->description);
                x=x+strlen(dev_p->group_data[j]->description)+6;
                asdu_p->NGD++;
                /*    if((x+EXT_HEAD_LEN+8)>RDB_NET_MAX_MSG_LEN ) */
                if((x+8)>250)
                {
                    asdu_p->NGD--;
                    ngd=ngd^1;
                    if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                    asdu_p->NGD=asdu_p->NGD|0x80;
                    
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                    x=0;
                    asdu_p->NGD=0;
                    j--;
                }
            }
            if(x>0) 
            {       
                ngd=ngd^1;
                if(ngd==1) 
                { 
                    asdu_p->NGD=asdu_p->NGD|0x40;
                }
                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                {
                    return -1;     
                }
            }
            break; 
        default:
            break;	
    }
    
    return 0;
}

static  int answer_one_group(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150],*deptr,my_flag,ngd;
    struct  EXT_ASDU10  *asdu_p,*p;
    struct  RDB_RESP_DATA   *resp_data; 
    struct  GDD_DATA    *gp;
    struct  HOOK      *rhp;
    u_short dev_addr;
    u_char  group_no,group_old,group_map,cpu_no;
    int     i,x,x_temp,temp,width,my_num;
    struct  GROUP_DATA* group_p;
    u_int   index;
    
    if((length)>RDB_NET_MAX_MSG_LEN) 
    {
        return -1;
    }
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]); 
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf; 
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    
    dev_addr=sys_char_to_ushort(p->head.destination_dev_addr);
    cpu_no=p->head.cpu_no;
    group_no=p->GIN[0];
    
    if(p->head.cpu_no&0x80)
    {	
        group_map=p->GIN[0];
    }
    else
    {
        group_old=p->GIN[0];
        if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
        {
            return -1;
        }
    }
    index=((u_int)(dev_addr)*0x10000)+(u_int)(group_map)*0x100;
    
    group_p=searchGroup(index);
    if(group_p==NULL)
    {
        return -1;
    } 
    if(group_p->done_flag==CM_NO)
    {
        return -1;
    } 
    
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];  
    if(p->head.cpu_no&0x80)
    {
        asdu_p->head.cpu_no=group_p->cpu_no|0x80;;
    }
    else
    {
        asdu_p->head.cpu_no=p->head.cpu_no;
    }
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0;  
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=42;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=241;
    asdu_p->RII=p->RII;
    
    deptr=(u_char *)&asdu_p->GIN[0];
    asdu_p->NGD=0;
    x=0;
    ngd=1;
    
    if(p->KOD==1)                   
    {
        if(/*(group_p->trans_flag==CM_YES)||*/(group_p->done_flag==CM_NO))            /*转发组的实际值都为过路方式*/
        { 
            return -1;
        }
        else
        {
            my_num=search_OneGroupEntryNum(index,app_id,task_id,object_id,ASK_TYPE);
            if(my_num<1) 
            {
                return -1;
            }
            deptr[x++]=group_no;
            deptr[x++]=0;
            deptr[x++]=1;
            deptr[x++]=3;
            deptr[x++]=1;
            deptr[x++]=1;
            deptr[x++]=my_num;  
            asdu_p->NGD=1;
        }
    }
    else if(p->KOD==10) 
    {
        deptr[x++]=group_no;
        deptr[x++]=0; 
        deptr[x++]=10;
        deptr[x++]=1;
        deptr[x++]=strlen(group_p->description);
        deptr[x++]=1;
        strcpy((char *)&deptr[x],group_p->description);
        x=x+strlen(group_p->description);
        asdu_p->NGD=1;
    } 
    
    for(i=0;i<group_p->element_num;i++) 
    {
        if((group_p->trans_flag==CM_NO)&&(group_p->type<OTHER))
        {
            rhp=search_hook_with_type(group_p->element[i],app_id,task_id,object_id,ASK_TYPE);
            if(rhp==NULL)
            {
                continue;
            }
        }
        x_temp=x;
        deptr[x++]=group_no;
        deptr[x++]=LSB(LSW(group_p->element[i]->index));
        switch(p->KOD) 
        {
            case  1:
                if(/*group_p->update_flag==CM_YES*/0) 
                {
                    if(gp->flag!=CM_YES) my_flag=CM_NO;
                    else  my_flag=CM_YES;
                }
                else my_flag=CM_YES;
                
                if(my_flag==CM_YES)
                {
                    gp=&(group_p->element[i]->actual_value);
                }
                else
                {
                    gp=NULL;
                }
                break;
            case  10:
                gp=&(group_p->element[i]->description);
                break;
            default: 
                gp=searchKod(group_p->element[i],p->KOD);
                break;
        }
        
        deptr[x++]=p->KOD;
        if(gp==NULL)
        {
            /*----------------上送精度,防止后台无法显示小数点------------------*/
            if (0x05 == p->KOD)
            {
                deptr[x++] = 0x03 ;
                deptr[x++] = 0x02 ;
                deptr[x++] = 0x02 ;
                deptr[x++] = 0x06 ;		/*小数点前几位*/
                deptr[x++] = 0x00 ;
                deptr[x++] = 0x10 ;		/*小数点后几位*/
                deptr[x++] = 0x00 ;
            }
            else if (0x03 == p->KOD)
            {
                deptr[x++] = 0x03 ;
                deptr[x++] = 0x02 ;
                deptr[x++] = 0x03 ;
                deptr[x++] = 0x00 ;		/*最小值*/
                deptr[x++] = 0x00 ;
                deptr[x++] = 0xff ;		/*最大值*/
                deptr[x++] = 0x00 ;		
                deptr[x++] = 0x01 ;		/*步长*/
                deptr[x++] = 0x00 ;	
            }
            else
            {
                deptr[x++] = 0 ;
                deptr[x++] = 0 ;
                deptr[x++] = 0 ;
            }
        }
        else
        {
            if(gp->flag==CM_YES) 
            {
                deptr[x++]=gp->gdd[0];
                deptr[x++]=gp->gdd[1];
                deptr[x++]=gp->gdd[2];
                if(gp->gdd[0]==2) 
                {
                    temp=gp->gdd[1];
                    width=temp/8;
                    if((temp%8)!=0) width++;
                    memcpy(&deptr[x],gp->gid,width);
                    x=x+width;
                }
                else  
                {
                    width=(u_int)(gp->gdd[1])*(u_int)(gp->gdd[2]);
                    memcpy(&deptr[x],gp->gid,width);
                    x=x+width;
                }
            }
            else 
            {
                deptr[x++]=0;
                deptr[x++]=0;
                deptr[x++]=0;
            }
        }
        
        asdu_p->NGD++;
        /*      if((x+8)>RDB_NET_MAX_MSG_LEN ) */
        if((x+8) > 220)
        {
            asdu_p->NGD--;
            ngd=ngd^1;
            if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
            asdu_p->NGD=asdu_p->NGD|0x80;
            resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
            if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
            {
                return -1;     
            }
            
            x=0;
            asdu_p->NGD=0;
            i--;
        }
    }
    
    if(x>0) 
    {       
        ngd=ngd^1;
        if(ngd==1) 
        { 
            asdu_p->NGD=asdu_p->NGD|0x40;
        }
        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
        {
            return -1;     
        }
    }
    
    return 0;
}

static  int answer_one_entry(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150],*deptr,my_flag;
    struct  EXT_ASDU10  *asdu_p,*p;
    struct  RDB_RESP_DATA   *resp_data; 
    struct  GDD_DATA    *gp;
    struct  HOOK      *rhp;
    u_short dev_addr;
    u_char  group_no,entry_no,group_old,group_map,cpu_no;
    int     x,x_temp,temp,width,my_num;
    struct  GROUP_DATA* group_p;  
    struct  ELEMENT* entry_p;
    u_int   index;  
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]); 
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf; 
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    
    dev_addr=sys_char_to_ushort(p->head.destination_dev_addr);
    group_no=p->GIN[0];
    entry_no=p->GIN[1];
    cpu_no=p->head.cpu_no;
    
    if(p->head.cpu_no&0x80)
    {	
        group_map=p->GIN[0];
    }
    else
    {
        group_old=p->GIN[0];
        if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
        {
            return -1;
        }
    }
    index=((u_int)(dev_addr)*0x10000)+(u_int)(group_map)*0x100+(u_int)(entry_no);
    group_p=searchGroup(index);
    if(group_p==NULL)
    {
        return -1;
    }
    
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];  
    if(p->head.cpu_no&0x80)
    {	
        asdu_p->head.cpu_no=group_p->cpu_no|0x80;;
    }
    else
    {
        asdu_p->head.cpu_no=p->head.cpu_no;
    }
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0; 
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=42;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=244;
    asdu_p->RII=p->RII;
    
    deptr=(u_char *)&asdu_p->GIN[0];
    asdu_p->NGD=0;
    x=0;
    
    if(p->GIN[1]==0) 
    {
        x=0;
        switch(p->KOD) 
        {
            case 1:
                my_num=search_OneGroupEntryNum(index,app_id,task_id,object_id,ASK_TYPE);
                if(my_num<1) 
                {
                    return -1;
                }
                deptr[x++]=p->GIN[0];
                deptr[x++]=0;
                deptr[x++]=1;
                deptr[x++]=3;
                deptr[x++]=1;
                deptr[x++]=1;
                deptr[x++]=my_num+1;  
                asdu_p->NGD=1;
                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                {
                    return -1;     
                }
                return 0;
                break;      
            case 10:
                deptr[x++]=p->GIN[0];
                deptr[x++]=0; 
                deptr[x++]=10;
                deptr[x++]=1;
                deptr[x++]=strlen(group_p->description);
                deptr[x++]=1;
                strcpy((char *)&deptr[x],group_p->description);
                x=x+strlen(group_p->description);
                asdu_p->NGD=1;
                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                {
                    return -1;     
                }
                return 0;
                break;
            default:
                deptr[x++]=p->GIN[0];
                deptr[x++]=0;
                deptr[x++]=p->KOD;
                deptr[x++]=22;
                deptr[x++]=1;
                deptr[x++]=1;
                deptr[x++]=2;  
                asdu_p->NGD=1;
                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                {
                    return -1;     
                }
                return 0;
                break;
        }
        return -1;
    }
    
    entry_p=searchEntry(index);
    if(entry_p==NULL)
    {
        return -1;
    }
    
    if((group_p->trans_flag==CM_NO) && (group_p->type<OTHER))
    {
        rhp=search_hook_with_type(entry_p,app_id,task_id,object_id,ASK_TYPE);
        if(rhp==NULL)
        {
            return 0;
        }
    }
    
    x_temp=x;
    deptr[x++]=group_no;
    deptr[x++]=entry_no;
    switch(p->KOD) 
    {
        case  1:
            if(group_p->update_flag==CM_YES) 
            {
                if(entry_p->actual_value.flag!=CM_YES) my_flag=CM_NO;
                else  my_flag=CM_YES;
            }
            else my_flag=CM_YES;
            
            if(my_flag==CM_YES)
            {
                gp=&(entry_p->actual_value);
            }
            else
            {
                gp=NULL;
            }
            break;
        case  10:
            gp=&(entry_p->description);
            break;
        default: 
            gp=searchKod(entry_p,p->KOD);
            break;
    }
    
    if(gp==NULL)
    {
        deptr[x++]=p->KOD;
        deptr[x++]=22;
        deptr[x++]=1;
        deptr[x++]=1;
        deptr[x++]=2;  
        asdu_p->NGD=1;
        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
        {
            return -1;     
        }
        return 0;
    }
    
    deptr[x++]=p->KOD;
    deptr[x++]=gp->gdd[0];
    if(gp->flag==CM_YES) 
    {
        deptr[x++]=gp->gdd[1];
        deptr[x++]=gp->gdd[2];
        if(gp->gdd[0]==2) 
        {
            temp=gp->gdd[1];
            width=temp/8;
            if((temp%8)!=0) width++;
            memcpy(&deptr[x],gp->gid,width);
            x=x+width;
        }
        else  
        {
            width=(u_int)(gp->gdd[1])*(u_int)(gp->gdd[2]);
            memcpy(&deptr[x],gp->gid,width);
            x=x+width;
        }
    }
    else 
    {
        deptr[x++]=0;
        deptr[x++]=0;
    }
    asdu_p->NGD++;
    
    if(x>0) 
    {
        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
        {
            return -1;     
        }
    }
    
    return 0;
}

static  int answer_one_entry_list(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150],*deptr;
    struct  EXT_ASDU11  *asdu_p;
    struct  ELEMENT  *entry_p;
    struct  GROUP_DATA  *group_p;
    struct  EXT_ASDU10 *p;
    u_short dev_addr;
    u_int   x,index;
    int     my_num,width,temp; 
    struct  GDD_DATA *dp_last;
    struct  RDB_RESP_DATA * resp_data;
    u_char  entry_no,group_old,group_map,cpu_no;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]); 
    asdu_p=(struct EXT_ASDU11 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf; 
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    
    dev_addr=sys_char_to_ushort(p->head.destination_dev_addr);
    //group_no=p->GIN[0];
    entry_no=p->GIN[1];
    cpu_no=p->head.cpu_no;
    
    if(p->head.cpu_no&0x80)
    {	
        group_map=p->GIN[0];
    }
    else
    {
        group_old=p->GIN[0];
        if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
        {
            return -1;
        }
    }
    index=((u_int)(dev_addr)*0x10000)+(u_int)(group_map)*0x100+(u_int)(entry_no);
    group_p=searchGroup(index);
    if(group_p==NULL) 
    {
        return -1;
    }
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];  
    if(p->head.cpu_no&0x80)
    {	
        asdu_p->head.cpu_no=group_p->cpu_no|0x80;
    }
    else
    {
        asdu_p->head.cpu_no=p->head.cpu_no;
    }
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0; 
    
    asdu_p->asdu_type=11;
    asdu_p->vsq=0x81;
    asdu_p->cot=42;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=243;
    asdu_p->RII=p->RII;
    
    deptr=(u_char *)&asdu_p->GIN[0];
    asdu_p->NDE=0;
    deptr[0]=p->GIN[0];
    deptr[1]=p->GIN[1];
    x=3;
    if(p->GIN[1]==0)                          /*组标题*/
    {
        deptr[x++]=10;
        deptr[x++]=1;
        deptr[x++]=strlen(group_p->description);
        deptr[x++]=1;
        strcpy((char *)&deptr[x],group_p->description);
        x=x+strlen(group_p->description);
        asdu_p->NDE++;
        my_num=search_OneGroupEntryNum(index,app_id,task_id,object_id,ASK_TYPE);
        if(my_num<1) 
        {
            return -1;
        }
        deptr[x++]=1;
        deptr[x++]=3;
        deptr[x++]=1;
        deptr[x++]=1;
        deptr[x++]=my_num+1;        
        asdu_p->NDE++;
        
        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+7+x);
        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+6,send_buf)<0) 
        {
            return -1;     
        }
        return 0;
    }
    
    entry_p=searchEntry(index);
    if(entry_p!=NULL) 
    {
        if(strlen((char *)&entry_p->description.gid[0])!=0) 
        {
            deptr[x++]=10;
            deptr[x++]=entry_p->description.gdd[0];
            deptr[x++]=entry_p->description.gdd[1];
            deptr[x++]=1;
            
            memcpy(&(deptr[x]),entry_p->description.gid,entry_p->description.gdd[1]);
            x+=entry_p->description.gdd[1];
            asdu_p->NDE++;
        }
        
        if(entry_p->actual_value.flag==CM_YES)
        {
            deptr[x++]=1;
            deptr[x++]=entry_p->actual_value.gdd[0];
            deptr[x++]=entry_p->actual_value.gdd[1];
            deptr[x++]=1;
            if(entry_p->actual_value.gdd[0]==2) 
            {
                temp=entry_p->actual_value.gdd[1];
                width=temp/8;
                if((temp%8)!=0) width++;
                memcpy(&deptr[x],entry_p->actual_value.gid,width);
                x=x+width;
            }
            else  
            {
                width=(u_int)(entry_p->actual_value.gdd[1])*(u_int)(entry_p->actual_value.gdd[2]);
                memcpy(&deptr[x],entry_p->actual_value.gid,width);
                x=x+width;
            }
            asdu_p->NDE++;
        }
        
        dp_last=entry_p->gdd_data_head;
        while(dp_last!=NULL)
        {
            if(dp_last->flag==CM_YES)
            {
                deptr[x++]=dp_last->kod;
                deptr[x++]=dp_last->gdd[0];
                deptr[x++]=dp_last->gdd[1];
                deptr[x++]=dp_last->gdd[2];
                
                if(dp_last->gdd[0]==2) 
                {
                    temp=dp_last->gdd[1];
                    width=temp/8;
                    if((temp%8)!=0) width++;
                    memcpy(&deptr[x],dp_last->gid,width);
                    x=x+width;
                }
                else  
                {
                    width=(u_int)(dp_last->gdd[1])*(u_int)(dp_last->gdd[2]);
                    memcpy(&deptr[x],dp_last->gid,width);
                    x=x+width;
                }
                asdu_p->NDE++;
            }
            dp_last=dp_last->next;
        }
        
        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+7+x);
        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+6,send_buf)<0) 
        {
            return -1;     
        }
        return 0;
    }
    
    return -1; 
}
/* 总查询 */
static  int answer_allcall(u_int app_id,u_int task_id,u_int object_id,u_short length,u_char *buf)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150],*deptr,ngd;
    struct  EXT_ASDU10  *asdu_p,*p;
    struct  RDB_RESP_DATA * resp_data;
    struct  GDD_DATA  *datap;
    struct  HOOK    *rhp;
    struct  DEV_DATA *dev_p;
    u_short dev_addr;
    int     i,j,k,x,x_temp;
    u_int   index;
    u_char  call_type,cpu_no;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]); 
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf; 
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(object_id);
    
    dev_addr=sys_char_to_ushort(p->head.destination_dev_addr);
    index=(u_int)(dev_addr)*0x10000;
    dev_p=searchDev(index);
    if(dev_p==NULL)
    {
        #ifdef _DISPATCH_DEBBUG_
            RdbDispatch_printf("[answer_allcall]: can't find device [%d]",dev_addr);
        #endif
        return -1;
    } 
    if(dev_p->done_flag==CM_NO)
    {
        /*return -1;*/	/*避免远动后台总召唤失败*/
    }  
    
    if(p->head.cpu_no&0x80)
    {	
        call_type=0;
    }
    else if(p->head.cpu_no==0x7f)
    {
        call_type=1;
    }
    else
    {
        call_type=2;
    }
    
    asdu_p->head.source_factory_addr[0]=p->head.destination_factory_addr[0];
    asdu_p->head.source_factory_addr[1]=p->head.destination_factory_addr[1];
    asdu_p->head.destination_factory_addr[0]=p->head.source_factory_addr[0];
    asdu_p->head.destination_factory_addr[1]=p->head.source_factory_addr[1];
    asdu_p->head.source_dev_addr[0]=p->head.destination_dev_addr[0];
    asdu_p->head.source_dev_addr[1]=p->head.destination_dev_addr[1];
    asdu_p->head.destination_dev_addr[0]=p->head.source_dev_addr[0];
    asdu_p->head.destination_dev_addr[1]=p->head.source_dev_addr[1];
    asdu_p->head.return_id[0]=p->head.return_id[0];
    asdu_p->head.return_id[1]=p->head.return_id[1];
    asdu_p->head.return_id[2]=p->head.return_id[2];
    asdu_p->head.return_id[3]=p->head.return_id[3];  
    asdu_p->head.cpu_no=p->head.cpu_no;
    asdu_p->head.sec_no=p->head.sec_no;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0; 
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=9;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=245;
    asdu_p->RII=p->RII; 
    
    deptr=(u_char *)&asdu_p->GIN[0];
    ngd=1;
    
    asdu_p->NGD=0;
    x=0;
    
    switch(call_type)
    {
        case 0: 
            if((p->head.cpu_no&0x7f)==0x7f)
            {
                for(i=0;i<dev_p->group_num;i++) 
                {
                    if((strcmp(dev_p->group_data[i]->description,"遥信")==0)||(strcmp(dev_p->group_data[i]->description,"硬压板")==0)
                        ||((strcmp(dev_p->group_data[i]->description,"软压板")==0)&&(dev_p->group_data[i]->type==YX))||(strcmp(dev_p->group_data[i]->description,"特殊遥信")==0)
                        ||(strcmp(dev_p->group_data[i]->description,"档位")==0)
                        ||(strcmp(dev_p->group_data[i]->description,"动作元件")==0)||(strcmp(dev_p->group_data[i]->description,"运行告警")==0))
                    {
                        asdu_p->head.cpu_no=dev_p->group_data[i]->cpu_no|0x80;
                        for(j=0;j<dev_p->group_data[i]->element_num;j++)
                        {
                            rhp=search_hook_with_type(dev_p->group_data[i]->element[j],app_id,task_id,object_id,ASK_TYPE);
                            datap=&(dev_p->group_data[i]->element[j]->actual_value);
                            if(rhp!=NULL) 
                            {
                                x_temp=x;
                                deptr[x++]=MSB(LSW(dev_p->group_data[i]->element[j]->index));
                                deptr[x++]=LSB(LSW(dev_p->group_data[i]->element[j]->index));
                                deptr[x++]=1;
                                deptr[x++]=datap->gdd[0];
                                deptr[x++]=datap->gdd[1];
                                deptr[x++]=1;
                                for(k=0;k<datap->gdd[1];k++) 
                                {
                                    deptr[x++]=datap->gid[k];
                                }
                                asdu_p->NGD++;
                                if(( (x+8)>250 )) 
                                {
                                    asdu_p->NGD--;
                                    ngd=ngd^1;
                                    if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                                    asdu_p->NGD=asdu_p->NGD|0x80;
                                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                                    {
                                        return -1;     
                                    }
                                    x=0;
                                    asdu_p->NGD=0;
                                    j--;
                                }
                            }
                        }
                    }
                    if(x>0) 
                    {
                        ngd=ngd^1;
                        if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                        
                        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                        {
                            return -1;     
                        }
                    }
                    
                    asdu_p->NGD=0;
                    x=0;
                }
                
                asdu_p->cot=10;
                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8);
                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+7,send_buf)<0) 
                {
                    return -1;     
                }
            }
            else
            {
                cpu_no=p->head.cpu_no&0x7f;
                for(i=0;i<dev_p->group_num;i++) 
                {
                    if((strcmp(dev_p->group_data[i]->description,"遥信")==0)||(strcmp(dev_p->group_data[i]->description,"硬压板")==0)
                        ||((strcmp(dev_p->group_data[i]->description,"软压板")==0)&&(dev_p->group_data[i]->type==YX))||(strcmp(dev_p->group_data[i]->description,"特殊遥信")==0)
                        ||(strcmp(dev_p->group_data[i]->description,"档位")==0)
                        ||(strcmp(dev_p->group_data[i]->description,"动作元件")==0)||(strcmp(dev_p->group_data[i]->description,"运行告警")==0))
                    {
                        if(dev_p->group_data[i]->cpu_no!=cpu_no)
                        {
                            continue;
                        }
                        for(j=0;j<dev_p->group_data[i]->element_num;j++)
                         {
                            rhp=search_hook_with_type(dev_p->group_data[i]->element[j],app_id,task_id,object_id,ASK_TYPE);
                            datap=&(dev_p->group_data[i]->element[j]->actual_value);
                            if(rhp!=NULL) 
                            {
                                x_temp=x;
                                deptr[x++]=MSB(LSW(dev_p->group_data[i]->element[j]->index));
                                deptr[x++]=LSB(LSW(dev_p->group_data[i]->element[j]->index));
                                deptr[x++]=1;
                                deptr[x++]=datap->gdd[0];
                                deptr[x++]=datap->gdd[1];
                                deptr[x++]=1;
                                for(k=0;k<datap->gdd[1];k++) 
                                {
                                    deptr[x++]=datap->gid[k];
                                }
                                asdu_p->NGD++;
                                if(( (x+8)>250 )) 
                                {
                                    asdu_p->NGD--;
                                    ngd=ngd^1;
                                    if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                                    asdu_p->NGD=asdu_p->NGD|0x80;
                                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                                    {
                                        return -1;     
                                    }
                                    x=0;
                                    asdu_p->NGD=0;
                                    j--;
                                }
                            }
                        }
                    }
                    if(x>0) 
                    {
                        ngd=ngd^1;
                        if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                        
                        resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                        if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                        {
                            return -1;     
                        }
                    }
                    
                    asdu_p->NGD=0;
                    x=0;
                }
                asdu_p->cot=10;
                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8);
                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+7,send_buf)<0) 
                {
                    return -1;     
                }
            }
            break;
        case 1: 
            for(i=0;i<dev_p->group_num;i++) 
            {
                if((strcmp(dev_p->group_data[i]->description,"遥信")==0)||(strcmp(dev_p->group_data[i]->description,"硬压板")==0)
                    ||((strcmp(dev_p->group_data[i]->description,"软压板")==0)&&(dev_p->group_data[i]->type==YX))||(strcmp(dev_p->group_data[i]->description,"特殊遥信")==0)
                    ||(strcmp(dev_p->group_data[i]->description,"档位")==0)
                    ||(strcmp(dev_p->group_data[i]->description,"动作元件")==0)||(strcmp(dev_p->group_data[i]->description,"运行告警")==0))
                {
                    for(j=0;j<dev_p->group_data[i]->element_num;j++)
                    {
                        rhp=search_hook_with_type(dev_p->group_data[i]->element[j],app_id,task_id,object_id,ASK_TYPE);
                        datap=&(dev_p->group_data[i]->element[j]->actual_value);
                        if(rhp!=NULL) 
                        {
                            x_temp=x;
                            deptr[x++]=MSB(LSW(dev_p->group_data[i]->element[j]->index));
                            deptr[x++]=LSB(LSW(dev_p->group_data[i]->element[j]->index));
                            deptr[x++]=1;
                            deptr[x++]=datap->gdd[0];
                            deptr[x++]=datap->gdd[1];
                            deptr[x++]=1;
                            for(k=0;k<datap->gdd[1];k++) 
                            {
                                deptr[x++]=datap->gid[k];
                            }
                            asdu_p->NGD++;
                            if(( (x+8)>250 )) 
                            {
                                asdu_p->NGD--;
                                ngd=ngd^1;
                                if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                                asdu_p->NGD=asdu_p->NGD|0x80;
                                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                                {
                                    return -1;     
                                }
                                x=0;
                                asdu_p->NGD=0;
                                j--;
                            }
                        }
                    }
                }
                if(x>0) 
                {
                    ngd=ngd^1;
                    if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                    
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                }
                asdu_p->NGD=0;
                x=0;
            }
            asdu_p->cot=10;
            resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8);
            if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+7,send_buf)<0) 
            {
                return -1;     
            }
            break;
        case 2: 
            for(i=0;i<dev_p->group_num;i++) 
            {
                if(dev_p->group_data[i]->cpu_no!=p->head.cpu_no)
                {
                    continue;
                }
                if((strcmp(dev_p->group_data[i]->description,"遥信")==0)||(strcmp(dev_p->group_data[i]->description,"硬压板")==0)
                    ||((strcmp(dev_p->group_data[i]->description,"软压板")==0)&&(dev_p->group_data[i]->type==YX))||(strcmp(dev_p->group_data[i]->description,"特殊遥信")==0)
                    ||(strcmp(dev_p->group_data[i]->description,"档位")==0)
                    ||(strcmp(dev_p->group_data[i]->description,"动作元件")==0)||(strcmp(dev_p->group_data[i]->description,"运行告警")==0))
                {
                    for(j=0;j<dev_p->group_data[i]->element_num;j++)
                    {
                        rhp=search_hook_with_type(dev_p->group_data[i]->element[j],app_id,task_id,object_id,ASK_TYPE);
                        datap=&(dev_p->group_data[i]->element[j]->actual_value);
                        if(rhp!=NULL) 
                        {
                            x_temp=x;
                            deptr[x++]=MSB(LSW(dev_p->group_data[i]->element[j]->index));
                            deptr[x++]=LSB(LSW(dev_p->group_data[i]->element[j]->index));
                            deptr[x++]=1;
                            deptr[x++]=datap->gdd[0];
                            deptr[x++]=datap->gdd[1];
                            deptr[x++]=1;
                            for(k=0;k<datap->gdd[1];k++) 
                            {
                                deptr[x++]=datap->gid[k];
                            }
                            asdu_p->NGD++;
                            if(( (x+8)>250 )) 
                            {
                                asdu_p->NGD--;
                                ngd=ngd^1;
                                if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                                asdu_p->NGD=asdu_p->NGD|0x80;
                                resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x_temp);
                                if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+7,send_buf)<0) 
                                {
                                    return -1;     
                                }
                                x=0;
                                asdu_p->NGD=0;
                                j--;
                            }
                        }
                    }
                }
                if(x>0) 
                {
                    ngd=ngd^1;
                    if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;
                    
                    resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8+x);
                    if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+7,send_buf)<0) 
                    {
                        return -1;     
                    }
                }
                asdu_p->NGD=0;
                x=0;
            }
            
            asdu_p->cot=10;
            resp_data->resp.dispatch_top.len=HTONS(EXT_HEAD_LEN+8);
            if(send_SB_msg(app_id,task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+7,send_buf)<0) 
            {
                return -1;     
            }
            break; 
        default:
            break;
    }
    
    return 0;
}

static void ask_one_group_data(u_short dev_addr,u_char group)
{
    u_char  buf[100];
    //int     board_addr;
    static  u_char rii=0;
    struct  EXT_ASDU21 *asdu;
    
    asdu=(struct EXT_ASDU21 *)(buf);
    asdu->head.source_factory_addr[0]=0;
    asdu->head.source_factory_addr[1]=0;
    asdu->head.source_dev_addr[0]=MSB(sys_9798_addr);
    asdu->head.source_dev_addr[1]=LSB(sys_9798_addr);
    asdu->head.destination_factory_addr[0]=0;
    asdu->head.destination_factory_addr[1]=0;
    asdu->head.destination_dev_addr[0]=MSB(dev_addr);
    asdu->head.destination_dev_addr[1]=LSB(dev_addr);
    asdu->head.return_id[0]=0;
    asdu->head.return_id[1]=0;
    asdu->head.return_id[2]=0;
    asdu->head.return_id[3]=0;
    asdu->head.cpu_no=0x80;
    asdu->head.sec_no=0;
    asdu->head.reserve[0]=0;
    asdu->head.reserve[1]=0;
    
    asdu->asdu_type=21;
    asdu->vsq=0x81;
    asdu->cot=42;
    asdu->address=0;
    asdu->fun=254;
    asdu->inf=241;
    asdu->RII=rii;
    rii++;
    asdu->NOG=1;
    asdu->GIN[0]=group;
    asdu->GIN[1]=0;
    asdu->KOD=1;
    
    send_dev_message(buf,sizeof(struct EXT_ASDU21));
}

static void start_update()
{
    Rdb_dispatch_p->update_flag=CM_YES;
    Rdb_dispatch_p->rdb_update_set_value_dev_no=0;
    Rdb_dispatch_p->rdb_update_set_value_group_no=0;
    
    update_set_value();
}

static void update_set_value()
{
    int     i,j;
    u_char  state;
    struct  SOCKET_CHAIN  *socket_p;
    u_short dev_addr;
    u_char  flag,busy_flag;
    //struct  SYS_TIME t;
    
    if(Rdb_dispatch_p->update_flag!=CM_YES)
    {
        return;
    }
    
    flag=0;
    i=Rdb_dispatch_p->rdb_update_set_value_dev_no;
    j=Rdb_dispatch_p->rdb_update_set_value_group_no;
    for(i=Rdb_dispatch_p->rdb_update_set_value_dev_no;i<rdbPtr->dev_num;i++)
    {
        if(flag==1)
        {
            Rdb_dispatch_p->rdb_update_set_value_dev_no=i;
            Rdb_dispatch_p->rdb_update_set_value_group_no=j;
            return;
        }
        
        if(rdbPtr->dev_data[i]->done_flag==CM_YES)
        {
            for(;j<rdbPtr->dev_data[i]->group_num;j++)
            {
                if(flag==1)
                {
                    Rdb_dispatch_p->rdb_update_set_value_dev_no=i;
                    Rdb_dispatch_p->rdb_update_set_value_group_no=j;
                    return;
                }
                
                if(rdbPtr->dev_data[i]->group_data[j]->done_flag==CM_YES)
                {
                    if((strstr(rdbPtr->dev_data[i]->group_data[j]->description,"定值")!=NULL)||(strcmp(rdbPtr->dev_data[i]->group_data[j]->description,"定值区号")==0))
                    {
                        dev_addr=rdbPtr->dev_data[i]->dev_addr;
                        if(rdb_proc_get_dev_sta2(dev_addr,&state)<0)
                        {
                            continue;   
                        }
                        
                        if((state&0xf0)== 0x50)            /*状态不通*/
                        {
                            continue;
                        }
                        
                        busy_flag=0;
                        
                        sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
                        socket_p=Rdb_dispatch_p->socket_first;
                        while( socket_p!=NULL )
                        {
                            if(socket_p->dev_addr==dev_addr)
                            {
                                busy_flag=CM_YES;
                                break;
                            }
                            socket_p=socket_p->next;
                        }
                        sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
                        
                        if(busy_flag==CM_YES)
                        {
                            continue;
                        }
                        
                        ask_one_group_data(rdbPtr->dev_data[i]->dev_addr,rdbPtr->dev_data[i]->group_data[j]->group_no);
                        flag=1;
                        Rdb_dispatch_p->update_set_fig=CM_YES;
                    }
                }
            }
            
            j=0;
        }
    }
    
    if(flag==0)
    {
        Rdb_dispatch_p->rdb_update_set_value_dev_no=0;
        Rdb_dispatch_p->rdb_update_set_value_group_no=0;
        Rdb_dispatch_p->update_flag=CM_NO;
    }
}

/*二进制数转BCD码*/
static u_char dec_to_bcd(u_char data) 
{
    u_char temp[2];
    
    temp[0]=data;
    temp[0]=temp[0]/10;
    temp[1]=data-temp[0]*10;
    temp[0]=temp[0]<<4; 
    return (temp[0]|temp[1]);
}

static  int insert_socket(u_int app_id, u_int task_id, u_char type, u_int object_id, u_char *buf, int timeout)
{
    struct  EXT_ASDU10   *asdu_p;
    struct  SOCKET_CHAIN *socket_p;
    //u_short dev_addr;
    
    asdu_p=(struct EXT_ASDU10 *)buf;
    socket_p=(struct SOCKET_CHAIN * )malloc(sizeof(struct SOCKET_CHAIN));
    if(socket_p==NULL) 
    {
        #ifdef _DISPATCH_DEBBUG_
            RdbDispatch_printf("[insert_socket]: malloc fail !");
        #endif
        return -1;
    }
    socket_p->next=NULL;
    socket_p->prev=NULL;
    socket_p->app_id=app_id;
    socket_p->task_id=task_id;
    socket_p->object_id=object_id;
    socket_p->asdu_type=asdu_p->asdu_type;
    socket_p->address=asdu_p->address;
    socket_p->GIN[0]=asdu_p->GIN[0];
    socket_p->GIN[1]=asdu_p->GIN[1];
    socket_p->rii=asdu_p->RII;
    socket_p->timeout=timeout;
    socket_p->type=type;
    socket_p->pre_time=sys_get_soft_timer();
    socket_p->factory_addr=sys_char_to_ushort(asdu_p->head.destination_factory_addr);
    socket_p->dev_addr=sys_char_to_ushort(asdu_p->head.destination_dev_addr);
    socket_p->cpu_no=asdu_p->head.cpu_no;
    socket_p->sec_no=asdu_p->head.sec_no;
    socket_p->GDD[0]=asdu_p->GDD0;
    socket_p->GDD[1]=asdu_p->GDD1;
    socket_p->GDD[2]=asdu_p->GDD2;
    if(asdu_p->GDD1>20)
    {
        memcpy(socket_p->GID,asdu_p->GID,20);
    }
    else {
        memcpy(socket_p->GID,asdu_p->GID,asdu_p->GDD1);
    }
    
    if(socket_p->cpu_no&0x80)
    {
        socket_p->cpu_old=0;
    }
    else
    {
        socket_p->cpu_old=1;
    }
    
    if(Rdb_dispatch_p->socket_first==NULL) 
    { 
        Rdb_dispatch_p->socket_first=socket_p;
    }
    else  
    {
        socket_p->next=Rdb_dispatch_p->socket_first;
        Rdb_dispatch_p->socket_first->prev=socket_p;
        Rdb_dispatch_p->socket_first=socket_p;
    }
    
    return 0;
}

static  void  delete_socket(struct SOCKET_CHAIN * socket_match)
{
    
    if(socket_match->next==NULL)
    {
        if(socket_match==Rdb_dispatch_p->socket_first)
        {
            Rdb_dispatch_p->socket_first=NULL;
        }
        else
        {
            socket_match->prev->next=NULL;
        }
    }
    else 
    {
        if(socket_match==Rdb_dispatch_p->socket_first)
        {
            socket_match->next->prev=NULL;
            Rdb_dispatch_p->socket_first=socket_match->next;
        }
        else   
        {
            socket_match->prev->next=socket_match->next;
            socket_match->next->prev=socket_match->prev;
        }
    }
    
    if(socket_match!=NULL)
    {
        free(socket_match);
        socket_match=NULL;
    }
}

static  void  socket_timeout_check()
{
    struct  SOCKET_CHAIN *  socket_p,* socket_p1;
    time_t  t;
    
    sys_sem_take(&(Rdb_dispatch_p->p_local_socket_lock_id), WAIT_FOREVER, 0);
    socket_p=Rdb_dispatch_p->socket_first;
    while(socket_p!=NULL)
    {
        socket_p1=socket_p->next;
        t=sys_get_soft_timer()-socket_p->pre_time;
        if(t>=socket_p->timeout) 
        {
            #ifdef _DISPATCH_DEBBUG_
                RdbDispatch_printf("socket is delet for time out f.d:%d.%d f.i=%d.%d",socket_p->factory_addr,socket_p->dev_addr,socket_p->fun,socket_p->inf);
            #endif
            delete_socket(socket_p);
        }
        socket_p=socket_p1;
    }
    sys_sem_give(&(Rdb_dispatch_p->p_local_socket_lock_id));
}

static struct SOCKET_CHAIN * search_with_addr_type(u_char *buf, u_char type, int timeout, u_char way)
{
    struct  EXT_ASDU10  *asdu_p;        
    struct  SOCKET_CHAIN  *socket_p;
    u_short dev_addr;
    
    socket_p=Rdb_dispatch_p->socket_first;
    asdu_p=(struct EXT_ASDU10 *)buf;
    while( socket_p!=NULL )
    {
        if(way==TOP_WAY) 
        {
            //factory_addr=sys_char_to_ushort(asdu_p->head.destination_factory_addr);
            dev_addr=sys_char_to_ushort(asdu_p->head.destination_dev_addr);
        }
        else 
        {
            //factory_addr=sys_char_to_ushort(asdu_p->head.source_factory_addr);
            dev_addr=sys_char_to_ushort(asdu_p->head.source_dev_addr);
        }
        
        if((socket_p->type==type)&&(socket_p->dev_addr==dev_addr)
			&& (socket_p->GIN[0] == asdu_p->GIN[0]) && socket_p->GIN[1] == asdu_p->GIN[1]) //add tql 同一个装置可以多点控制，同一个点不行
        {

            if(way==BOTTOM_WAY)
            {    		
                if(socket_p->rii==asdu_p->RII)
                {
                    socket_p->timeout=timeout;
                    socket_p->pre_time=sys_get_soft_timer();
                    return  socket_p;
                }
                else
                {
                    return  NULL;
                }
            }
            else
            {
                return  socket_p;
            }
        }
        
        socket_p=socket_p->next;
    }
    return  NULL;
}

static  int send_mon_message(u_char *buf,u_short length)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct  EXT_ASDU10  *asdu_p;
    struct  RDB_RESP_DATA   *resp_data; 
    struct  RDB_MON_STRUCT  *rhp;
    
    if( (length+5)>RDB_NET_MAX_MSG_LEN) 
    {
        return -1;
    }
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    //p=(struct EXT_ASDU10 *)buf;
    
    rhp=mon_msg_head;
    while(rhp!=NULL)
    {
        resp_data->result=HTONL(0);
        resp_data->interface_id=HTONL(RDB_PROC_MON_MSG);                           
        resp_data->resp.mon_msg.return_id=HTONL(rhp->return_id);  
        
        memcpy(asdu_p,buf,length);
        resp_data->resp.dispatch_top.len=HTONS(length);
        if(send_SB_msg(rhp->app_id,rhp->task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN/*+EXT_HEAD_LEN*/+length-1,send_buf)<0)/*modified by wangrb 20140731*/
        {
        } 
        rhp=rhp->next;
    }
    
    return 0;
}

static  int send_socket_msg(struct SOCKET_CHAIN * socket_match, u_char *buf, u_short length)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    struct  EXT_ASDU10  *asdu_p,*p;
    struct  EXT_ASDU11  *asdu11_p;
    struct  EXT_ASDU10  *asdu10_p;
    struct  RDB_RESP_DATA   *resp_data; 
    u_char  ngd;
    u_char  group_map,group_old,cpu_no;
    u_char  *dptr;
    int     i,x,width;
    u_short dev_addr;
    
    if( (length+5)>RDB_NET_MAX_MSG_LEN) return -1;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
    p=(struct EXT_ASDU10 *)buf;
    dev_addr=sys_char_to_ushort(p->head.source_dev_addr);
    p->RII=socket_match->rii;
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_DISPATCH_TOP);                           
    resp_data->resp.dispatch_top.return_id=HTONL(socket_match->object_id);  
    memcpy(asdu_p,buf,length);
    resp_data->resp.dispatch_top.len=HTONS(length);
    
    if(socket_match->cpu_old==0)			/*不区分CPU*/
    {
        switch(asdu_p->asdu_type)
        {
            case 10:
                asdu10_p=(struct EXT_ASDU10 *)(resp_data->resp.dispatch_top.buf);
                ngd=asdu10_p->NGD&0x3f;
                cpu_no=asdu10_p->head.cpu_no;
                if(ngd>0)
                {
                    group_old=asdu10_p->GIN[0];
                    if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
                    {
                        return(-1);
                    }
                    asdu10_p->head.cpu_no=0x80|cpu_no;
                    if(asdu10_p->head.sec_no==0xfe)
                    {
                        asdu10_p->head.sec_no=0;
                    }
                    dptr=&(asdu10_p->GIN[0]);
                    x=0;
                    for(i=0;i<ngd;i++)
                    {
                        dptr[x]=group_map;
                        if(dptr[x+3]==2)
                        {
                            width=dptr[x+4]/8;
                            if((dptr[x+4]%8)!=0) 
                            {
                                width++;
                            }
                        }
                        else
                        {
                            width=dptr[x+4]*dptr[x+5];
                        }
                        x+=width+6;
                    }
                }
                break;
            case 11:
                asdu11_p=(struct EXT_ASDU11 *)(resp_data->resp.dispatch_top.buf);
                cpu_no=asdu11_p->head.cpu_no;
                
                group_old=asdu11_p->GIN[0];
                if(mdl_rdb_find_map_group(dev_addr,cpu_no,group_old,&group_map)<0)
                {
                    return(-1);
                }
                asdu11_p->head.cpu_no=0x80;
                asdu11_p->GIN[0]=group_map;
                break;
            default:
                break;	
        }  	
    }
    if(send_SB_msg(socket_match->app_id,socket_match->task_id,sizeof(struct DISPATCH_TOP_RESP)+RESP_HEAD_LEN/*+EXT_HEAD_LEN*/+length-1,send_buf)<0) /*modified by wangrb 20140731*/
    {
        return -1;     
    }
    
    return 0;
}

/*******************************************************************************
* Description: 查找装置消息
* RETURNS: 
*/ 
static  struct  DEV_MSG_CHAIN *  search_dev_msg(u_short addr)
{
    struct DEV_MSG_CHAIN  *rhp;
    rhp=Rdb_dispatch_p->dev_msg_head;
    while(rhp!=NULL)
    {
        if(rhp->dev_addr==addr) return rhp;
        rhp=rhp->next;
    }
    return NULL;
}

/*******************************************************************************
* Description: 向装置发送消息
* RETURNS: 
*/ 
static  int send_dev_message(u_char *buf, u_short length)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150];
    u_short dev_addr;
    struct  DEV_MSG_CHAIN *rhp;
    struct  EXT_ASDU *asdu_p,*p;
    struct  EXT_ASDU10 *asdu10_p;
    struct  EXT_ASDU21 *asdu21_p;
    struct  RDB_RESP_DATA   *resp_data; 
    u_char  ngd;
    u_char  group_map,group_old,cpu_no;
    u_char  *dptr;
    int     i,x,width;
    struct  DEV_MSG_CHAIN *  hkp;
    struct  DEV_MSG_CHAIN dev_tmp[512];
    int     send_flag;
    
    if( (length)>RDB_NET_MAX_MSG_LEN) return -1;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
    asdu_p=(struct EXT_ASDU *)(resp_data->resp.dev_msg.buf);
    p=(struct EXT_ASDU *)buf;
    dev_addr=sys_char_to_ushort(p->head.destination_dev_addr);
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_REGISTER_DEVMSG);                           
    resp_data->resp.dev_msg.len=HTONS(length);
    memcpy(asdu_p,buf,length);
    
    if(p->head.cpu_no&0x80)			/*不区分CPU*/
    {
        switch(p->asdu_type)
        {
            case 10:
                asdu10_p=(struct EXT_ASDU10 *)(resp_data->resp.dev_msg.buf);
                ngd=asdu10_p->NGD&0x3f;
                if(ngd>0)
                {
                    group_map=asdu10_p->GIN[0];
                    if(mdl_rdb_find_orgin_group(dev_addr,group_map,&cpu_no,&group_old)<0)
                    {
                        return(-1);
                    }
                    asdu10_p->head.cpu_no=cpu_no;
                    dptr=&(asdu10_p->GIN[0]);
                    x=0;
                    for(i=0;i<ngd;i++)
                    {
                        if(group_map!=dptr[x])
                        {
                            group_map=dptr[x];
                            if(mdl_rdb_find_orgin_group(dev_addr,group_map,&cpu_no,&group_old)<0)
                            {
                                RdbDispatch_printf("group(%d) find orgin group err ! down send", group_map);
                                return(-1);
                            }
                        }

                        dptr[x]=group_old;
                        if(dptr[x+3]==2)
                        {
                            width=dptr[x+4]/8;
                            if((dptr[x+4]%8)!=0) 
                            {
                                width++;
                            }
                        }
                        else
                        {
                            width=dptr[x+4]*dptr[x+5];
                        }
                        x+=width+6;
                    }
                }
                else
                {
                    if(p->inf==250)
                    {
                        hkp=search_dev_msg(dev_addr);
                        if(hkp==NULL)
                        {
                            return(-1);
                        }
                        group_map=hkp->group_map;
                        if(mdl_rdb_find_orgin_group(dev_addr,group_map,&cpu_no,&group_old)<0)
                        {
                            return(-1);
                        }
                        asdu10_p->head.cpu_no=cpu_no;
                    }
                }
                break;
            case 21:
                asdu21_p=(struct EXT_ASDU21 *)(resp_data->resp.dev_msg.buf);
                switch(p->inf)
                {
                    case 240:
                    case 245:
                        break;
                    case 241:
                    case 243:
                    case 244:
                        group_map=asdu21_p->GIN[0];
                        if(mdl_rdb_find_orgin_group(dev_addr,group_map,&cpu_no,&group_old)<0)
                        {
                            return(-1);
                        }
                        asdu21_p->head.cpu_no=cpu_no;
                        asdu21_p->GIN[0]=group_old;
                        
                        break;
                }
                break;
            default:
                break;	
        }  	
    }
    
    if(dev_addr!=0xffff) 
    {
        rhp=Rdb_dispatch_p->dev_msg_head;
        while(rhp!=NULL)
        {
            if(rhp->dev_addr==dev_addr )
            {
                if(send_SB_msg(rhp->app_id,rhp->task_id,sizeof(struct DISPATCH_BOTTOM_RESP)+RESP_HEAD_LEN+length-1,send_buf)<0) 
                {
					RdbDispatch_printf("send_SB_msg failed,rhp->app_id=%d,rhp->task_id=%d ",rhp->app_id, rhp->task_id);
                    return -1;
                }
				break;
            }
            rhp=rhp->next;
        }
    }
    else
    {
        memset(dev_tmp,0,sizeof(dev_tmp));
        rhp=Rdb_dispatch_p->dev_msg_head;
        while(rhp!=NULL)
        {
            send_flag=1;
            if(20 == p->asdu_type)
            {
                for(i=0;i<512;i++)
                {
                    if(0==dev_tmp[i].app_id && 0==dev_tmp[i].task_id)
                    {
                        memcpy(&dev_tmp[i],rhp,sizeof(struct DEV_MSG_CHAIN));
                        send_flag=1;
                        break;
                    }
                    else if(rhp->app_id==dev_tmp[i].app_id && rhp->task_id==dev_tmp[i].task_id)
                    {
                        send_flag=0;
                        break;
                    }
                }
            }
            
            if(send_flag)
            {
                if(send_SB_msg(rhp->app_id,rhp->task_id,sizeof(struct DISPATCH_BOTTOM_RESP)+RESP_HEAD_LEN+length-1,send_buf)<0) 
                { 
                    return -1;
                }
            }
            
            rhp=rhp->next;
        }
    }
    
    return 0;
}

static void save_fault_inf(struct ELEMENT *item_p,struct GDD_GID *datap)
{
    struct  SYS_TIME t;
    //u_int   time;
    //int     ret;
    u_short msecond;
    struct  GDD205 * dp205;
    struct  GDD23_19	*dp23_19;	
    struct  GDD23_22	*dp23_22;	
    struct  GDD23_27	*dp23_27;	
    struct  GDD23_18_2N	*dp23_18_2N;	
    //u_int   index;
    
    
    if((item_p==NULL)||(datap==NULL))
    {
        return;
    }
    sys_get_time(&t);
    switch(datap->gdd[0])
    {  
        case 25:
            msecond=datap->gid[11];
            msecond=msecond*0x100+datap->gid[10];
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=datap->gid[12];
            t.hour=datap->gid[13];
            break;
        case  205:
            dp205=(struct GDD205 *)(datap->gid);
            msecond=(u_short)(dp205->time[0])+(u_short)(dp205->time[1])*256;
            t.msecond=msecond%1000;
            t.second=msecond/1000;
            t.minute=dp205->time[2]&0x3f;
            t.hour=dp205->time[3]&0x7f;
            break;
        case  23:
            if(datap->gdd[1]==19)
            {
                dp23_19=(struct GDD23_19 *)(datap->gid);
                msecond=(u_short)(dp23_19->time[0])+(u_short)(dp23_19->time[1])*256;
                t.msecond=msecond%1000;
                t.second=msecond/1000;
                t.minute=dp23_19->time[2]&0x3f;
            }
            else if(datap->gdd[1]==22)	
            {
                dp23_22=(struct GDD23_22 *)(datap->gid);
                msecond=(u_short)(dp23_22->time[0])+(u_short)(dp23_22->time[1])*256;
                t.msecond=msecond%1000;
                t.second=msecond/1000;
                t.minute=dp23_22->time[2]&0x3f;				
            }
            else if(datap->gdd[1]==27)	
            {
                dp23_27=(struct GDD23_27 *)(datap->gid);
                msecond=(u_short)(dp23_27->time[0])+(u_short)(dp23_27->time[1])*256;
                t.msecond=msecond%1000;
                t.second=msecond/1000;
                t.minute=dp23_27->time[2]&0x3f;				
            }
            else if(datap->gdd[1]>20)
            {
                if(datap->gdd[1]==18+2*datap->gid[17])											
                {
                    dp23_18_2N=(struct GDD23_18_2N *)(datap->gid);
                    msecond=(u_short)(dp23_18_2N->time[0])+(u_short)(dp23_18_2N->time[1])*256;
                    t.msecond=msecond%1000;
                    t.second=msecond/1000;
                    t.minute=dp23_18_2N->time[2]&0x3f;			
                }
            }	
            break;  
        default:
            break;
    }
    
//    ret=save_event(item_p,&t,datap,0);
//    if(ret<0)
//    {
//        RdbDispatch_printf("save_event err !");
//    }
}

static int check_CG_bit(struct ELEMENT *item)
{
    struct GDD_DATA* gdd_data;
    
    gdd_data=item->gdd_data_head;
    while(gdd_data!=NULL)
    {
        if(gdd_data->kod==24)
        {
            if(gdd_data->gid[0]==1)return CM_YES;
            else return CM_NO;
        }
        gdd_data=gdd_data->next;
    }
    return CM_NO;
}

static  void  period_hooks(void)
{
    struct  HOOK   *hkp;
    int     i,j,k;
    u_char  state;
    u_char  flag;
    
    for(i=0;i<rdbPtr->dev_num;i++) 
    {
        if(rdb_proc_get_dev_sta2(rdbPtr->dev_data[i]->dev_addr,&state)<0)
        {
            continue;   
        }
        
        if((state&0xf0)==0x50)            /*状态不通*/
        {
            continue;
        }
        
        for(j=0;j<rdbPtr->dev_data[i]->group_num;j++) 
        {
            if(rdbPtr->dev_data[i]->group_data[j]->type==OTHER)
            {
                continue;
            }
            if(rdbPtr->dev_data[i]->group_data[j]->done_flag==CM_YES)
            {
                flag=0;
                for(k=0;k<rdbPtr->dev_data[i]->group_data[j]->element_num;k++) 
                {
                    //index=rdbPtr->dev_data[i]->group_data[j]->element[k]->index;
                    hkp=rdbPtr->dev_data[i]->group_data[j]->element[k]->first;
                    while(hkp!=NULL)
                    {
                        if((hkp->type&PERIOD_TYPE)==PERIOD_TYPE) 
                        {
                            hkp->time=hkp->time-RDB_HOOK_PERIOD;
                            if(hkp->time<=0) 
                            {
                                hook_one_group_value(hkp,rdbPtr->dev_data[i]->group_data[j]);
                                hkp->time=hkp->time_save;
                            }
                            flag=1;
                        }
                        hkp=hkp->next;
                    }
                    if(flag==1)
                    {
                        break;
                    }
                }
            }
        }
    }
}

static  void  hook_one_group_value(struct HOOK *hkp,struct GROUP_DATA *group_p)
{
    u_char  send_buf[RDB_NET_MAX_MSG_LEN+150],*deptr,ngd;
    struct  EXT_ASDU10  *asdu_p;
    struct  RDB_RESP_DATA   *resp_data; 
    struct  GDD_DATA    *datap;
    struct  HOOK      *rhp;
    int     j,k,x,x_temp;
    struct  LIST_OWNER *owner_p;
    
    resp_data=((struct RDB_RESP_DATA *)&send_buf[SOFT_BUS_HEAD_LEN]);
    asdu_p=(struct EXT_ASDU10 *)(resp_data->resp.period_hook_msg.buf);
    
    resp_data->result=HTONL(0);
    resp_data->interface_id=HTONL(RDB_PROC_PERIOD_HOOK_MSG);                           
    
    resp_data->resp.period_hook_msg.return_id=HTONL(hkp->return_id);
    
    asdu_p->head.source_factory_addr[0]=MSB(sys_factory_addr);
    asdu_p->head.source_factory_addr[1]=LSB(sys_factory_addr);
    asdu_p->head.destination_factory_addr[0]=MSB(sys_factory_addr);
    asdu_p->head.destination_factory_addr[1]=LSB(sys_factory_addr);
    asdu_p->head.source_dev_addr[0]=MSB(group_p->devp->dev_addr);
    asdu_p->head.source_dev_addr[1]=LSB(group_p->devp->dev_addr);
    asdu_p->head.destination_dev_addr[0]=MSB(sys_9798_addr);
    asdu_p->head.destination_dev_addr[1]=LSB(sys_9798_addr);
    asdu_p->head.return_id[0]=MSB(MSW(hkp->return_id));
    asdu_p->head.return_id[1]=LSB(MSW(hkp->return_id));
    asdu_p->head.return_id[2]=MSB(LSW(hkp->return_id));
    asdu_p->head.return_id[3]=LSB(LSW(hkp->return_id));
    asdu_p->head.cpu_no=0;
    asdu_p->head.sec_no=0;
    asdu_p->head.reserve[0]=0;
    asdu_p->head.reserve[1]=0;
    
    asdu_p->asdu_type=10;
    asdu_p->vsq=0x81;
    asdu_p->cot=2;
    asdu_p->address=0;
    asdu_p->fun=254;
    asdu_p->inf=241;
    asdu_p->RII=0;
    
    deptr=(u_char *)&asdu_p->GIN[0];
    asdu_p->NGD=0;
    x=0;
    ngd=1;
    for(j=0;j<group_p->element_num;j++) 
    {
        rhp=search_hook_with_type(group_p->element[j],hkp->app_id,hkp->task_id,hkp->return_id,PERIOD_TYPE);
        if(rhp!=NULL) 
        {
            x_temp=x;
            datap=&group_p->element[j]->actual_value;
            if(datap->flag!=CM_YES) 
            {
                continue;
            }
            deptr[x++]=MSB(LSW(group_p->element[j]->index));
            deptr[x++]=LSB(LSW(group_p->element[j]->index));
            deptr[x++]=1;
            deptr[x++]=datap->gdd[0];
            deptr[x++]=datap->gdd[1];
            deptr[x++]=1;
            for(k=0;k<datap->gdd[1];k++) 
            {
                deptr[x++]=datap->gid[k];
            }
            asdu_p->NGD++;
            if(((x+13)>RDB_NET_MAX_MSG_LEN ) ||((asdu_p->NGD & 0x3f) > 60))
            {
                asdu_p->NGD--;
                ngd=ngd^1;
                if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;  
                asdu_p->NGD=asdu_p->NGD|0x80;
                resp_data->resp.period_hook_msg.len=HTONS(EXT_HEAD_LEN+x_temp+8);
                
                if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct PERIOD_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+13,send_buf)<0) 
                {
                    return;     
                }    
                owner_p=search_list_owner(hkp->list_app_id,hkp->list_no);
                while(owner_p!=NULL)
                {
                    if(send_SB_msg(owner_p->app_id,owner_p->task_id,sizeof(struct PERIOD_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x_temp+13,send_buf)<0)
                    {
                    }
                    owner_p=owner_p->next;
                }   
                x=0;
                asdu_p->NGD=0;
                j--;
            }     
        }
    }
    
    if(x>0) 
    {
        ngd=ngd^1;
        if(ngd==1) asdu_p->NGD=asdu_p->NGD|0x40;  
        resp_data->resp.period_hook_msg.len=HTONS(EXT_HEAD_LEN+x+8);
        
        if(send_SB_msg(hkp->app_id,hkp->task_id,sizeof(struct PERIOD_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+13,send_buf)<0) 
        {
            return;     
        } 
        owner_p=search_list_owner(hkp->list_app_id,hkp->list_no);
        while(owner_p!=NULL)
        {
            if(send_SB_msg(owner_p->app_id,owner_p->task_id,sizeof(struct PERIOD_HOOK_MSG_RESP)+RESP_HEAD_LEN+EXT_HEAD_LEN+x+13,send_buf)<0)
            {
            }
            owner_p=owner_p->next;
        }   
    }
    
    return;
}


static void RdbDispatch_printf(const char *format,...)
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
    
    my_printf("[rdb_dispatch]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        log_info("[rdb_dispatch]: %s", str);
    #endif
    
    return;
}
