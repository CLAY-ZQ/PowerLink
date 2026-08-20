
#include    "rdb_expcalc.h"

static void 	RdbExp_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern struct  ELEMENT* searchEntry(u_int index);
extern int register_exp_hook(struct ELEMENT *dp,u_char type,void* object);
extern  void  check_hooks(struct ELEMENT *item,struct GDD_GID *datap,u_char type);

extern  void  createExpLists(struct SYS_STRSTREAM *strp)
{
    //struct  SYS_TIME t;
    struct  EXPRESSION *exp_p;
    int     list_num, i;
    char    des_tmp[64];
    
    initExpcalcVar();
    
    memset(des_tmp, 0, 64);
    if(sys_language_flag == 1)strcpy(des_tmp, "[List of Synthesized Info]");
    else strcpy(des_tmp, "[复合信号配置表]");
    do
    {
        if (sys_strseeknext(strp) == CM_ERROR)
        {
            Init_printf("[createExpLists] config file end reached unexpectedly, line=%d ", strp->line);
            sys_exitpro();
        }
    }
    while((sys_strfind(strp, &(strp->buf[strp->pos]), des_tmp)) == CM_ERROR);
    
    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if(sys_language_flag == 1)sscanf(&(strp->buf[strp->pos]), "Number=%d", &list_num);
    else sscanf(&(strp->buf[strp->pos]), "数目=%d", &list_num);
    for(i = 0; i < list_num; i++)
    {
        if(i == 0)
        {
            Rdb_expcalc_p->exp_head = createExpList(strp);
            exp_p = Rdb_expcalc_p->exp_head;
        }
        else
        {
            exp_p->next = createExpList(strp);
            exp_p = exp_p->next;
        }
    }
    sys_checkRBrkt(strp);
    
    return;
}

static  void  initExpcalcVar(void)
{
    int i;
    
    Rdb_expcalc_p=NULL;
    Rdb_expcalc_p=(struct RDB_EXPCALC_STR *)malloc(sizeof(struct RDB_EXPCALC_STR));
    if (Rdb_expcalc_p == NULL)
    {
        Init_printf("malloc Rdb_expcalc_p failed.");
        sys_exitpro();
    }
    memset(Rdb_expcalc_p, 0, sizeof(struct RDB_EXPCALC_STR));
    
    //handle
    for(i=0; i<EXP_HANDLE_NUM; i++)
    {
        Rdb_expcalc_p->handle[i]=notused;
    }
    
    Rdb_expcalc_p->handle[0]=getyc;
    Rdb_expcalc_p->handle[1]=getyx;
    Rdb_expcalc_p->handle[2]=notused;
    Rdb_expcalc_p->handle[3]=notused;
    Rdb_expcalc_p->handle[4]=notused;
    Rdb_expcalc_p->handle[5]=getyp;
    Rdb_expcalc_p->handle[6]=immyc;
    Rdb_expcalc_p->handle[7]=not;
    Rdb_expcalc_p->handle[8]=and;
    Rdb_expcalc_p->handle[9]=or;
    Rdb_expcalc_p->handle[10]=xor;
    Rdb_expcalc_p->handle[11]=add;
    Rdb_expcalc_p->handle[12]=sub;
    Rdb_expcalc_p->handle[13]=mul;
    Rdb_expcalc_p->handle[14]=divv;
    Rdb_expcalc_p->handle[15]=getbx;
    Rdb_expcalc_p->handle[16]=greatx;
    Rdb_expcalc_p->handle[17]=equalx;
    Rdb_expcalc_p->handle[18]=lowx;
    Rdb_expcalc_p->handle[19]=greatex;
    Rdb_expcalc_p->handle[20]=lowex;
    Rdb_expcalc_p->handle[21]= notused;
    Rdb_expcalc_p->handle[22]= notused;
    Rdb_expcalc_p->handle[23]=yxtoyp;
    Rdb_expcalc_p->handle[24]=YPtoYXnstep;
    Rdb_expcalc_p->handle[25]=YPtoYC;
    Rdb_expcalc_p->handle[26]=YPtoYXbcd;
    
    //saveresult
    Rdb_expcalc_p->saveresult[0]=setyc;
    Rdb_expcalc_p->saveresult[1]=setyx;
    Rdb_expcalc_p->saveresult[2]=setym;
    Rdb_expcalc_p->saveresult[3]=setyk;
    Rdb_expcalc_p->saveresult[4]=setyt;
    Rdb_expcalc_p->saveresult[5]=setyp;
}

static  struct EXPRESSION *createExpList(struct SYS_STRSTREAM *strp)
{
    struct  EXPRESSION *exp_p;
    struct  ELEMENT  *dp;
    u_int   item_num, operate, tmp[4], i, index;
    char    buf[200];
    
    sys_strseeknext(strp);
    if(sys_language_flag == 1)
    {
        sys_strfind(strp, &(strp->buf[strp->pos]), "[Info");
    }
    else
    {
        sys_strfind(strp, &(strp->buf[strp->pos]), "[复合信号");
    }
    
    sys_checkLBrkt(strp);
    sys_strseeknext(strp);
    if(sys_language_flag == 1)
    {
        sscanf(&(strp->buf[strp->pos]), "Name=%s", buf);
    }
    else
    {
        sscanf(&(strp->buf[strp->pos]), "名称=%s", buf);
    }
    sys_strseeknext(strp);
    if(sys_language_flag == 1)
    {
        sscanf(&(strp->buf[strp->pos]), "Number of Operation=%d", &item_num);
    }
    else
    {
        sscanf(&(strp->buf[strp->pos]), "项目数=%d", &item_num);
    }
    item_num--;
    if(item_num <= 0)
    {
        Init_printf("[createExpList]item number should more than 1, line=%d ", strp->line);
        sys_exitpro();
    }
    exp_p = (struct EXPRESSION *)malloc(sizeof(struct EXPRESSION) + item_num *sizeof(struct iteml *));
    if(exp_p == NULL)
    {
        Init_printf("malloc!!,too many Operation items line=%d", strp->line);
        sys_exitpro();
    }
    for(i = 0; i < item_num; i++)
    {
        exp_p->myitem[i] = (struct iteml *)malloc(sizeof(struct iteml)) ;
        if(exp_p->myitem[i] == NULL)
        {
            sys_exitpro() ;
        }
    }
    exp_p->next = NULL;
    exp_p->dp = NULL;
    exp_p->item_num = item_num;
    exp_p->dp_no = -1;
    for(i = 0; i < item_num; i++)
    {
        exp_p->myitem[i]->operate = -1;
        exp_p->myitem[i]->dp = NULL;
    }
    sys_strseeknext(strp);
    if(sys_language_flag == 1)
    {
        sscanf(&(strp->buf[strp->pos]), "Operation=%d,%d,%d,%d", &operate, &tmp[2], &tmp[1], &tmp[0]);
    }
    else
    {
        sscanf(&(strp->buf[strp->pos]), "操作=%d,%d,%d,%d", &operate, &tmp[2], &tmp[1], &tmp[0]);
    }
    exp_p->dp_no = operate;
    index = tmp[2] * 0x10000 + tmp[1] * 0x100 + tmp[0];
    dp = searchEntry(index);
    if(dp == NULL)
    {
        Init_printf("can't find operation item(%x),line=%d", index, strp->line);
        free(exp_p);
        exp_p = NULL;
        sys_exitpro();
    }
    exp_p->dp = dp;
	for (i = 0; i < item_num; i++)
	{
		sys_strseeknext(strp);
		if (sys_language_flag == 1)
		{
			sscanf(&(strp->buf[strp->pos]), "Operation=%d,%d,%d,%d", &operate, &tmp[2], &tmp[1], &tmp[0]);
		}
		else
		{
			sscanf(&(strp->buf[strp->pos]), "操作=%d,%d,%d,%d", &operate, &tmp[2], &tmp[1], &tmp[0]);
		}

		exp_p->myitem[i]->operate = operate;
		index = tmp[2] * 0x10000 + tmp[1] * 0x100 + tmp[0];
		if (operate < 6)
		{
			dp = searchEntry(index);
			if (dp == NULL)
			{
				Init_printf("can't find operation item, discard, error line=%d", strp->line);
			}
			else
			{
				if (register_exp_hook(dp, EXPCALC_TYPE, exp_p) < 0)
				{
					if (exp_p != NULL)
					{
						free(exp_p);
						exp_p = NULL;
						sys_exitpro();
					}
				}
				else
				{
					exp_p->myitem[i]->dp = dp;
				}
			}
		}
		else if (operate == 6) //直接数
		{
			exp_p->myitem[i]->mdd.lmea = tmp[2];
		}
		else
		{
			if (operate >= EXP_HANDLE_NUM)
			{
				Init_printf("error line=%d (%s)(%d/%d)-- operation code err\n", strp->line, &(strp->buf[strp->pos]), operate, EXP_HANDLE_NUM);
				free(exp_p);
				exp_p = NULL;
				sys_exitpro();
			}
		}
	}
    
    sys_checkRBrkt(strp);
    return  exp_p;
}
//计算复合信号
extern  void  expcalc_calc_hook(void *dp, struct SYS_TIME *t)
{
    int i;
    struct  EXPRESSION *exp_p;
    
    exp_p = (struct EXPRESSION *)dp;
    if(exp_p != NULL)
    {
		RDB_EXPCALC_Data ExpData;
		memset(&ExpData, 0, sizeof(ExpData));
        for(i = 0; i < exp_p->item_num; i++)
        {
            if((exp_p->myitem[i]->operate < EXP_HANDLE_NUM) && (exp_p->myitem[i]->operate >= 0))
            {
                (* Rdb_expcalc_p->handle[exp_p->myitem[i]->operate])(exp_p->myitem[i], &ExpData);
            }
            else
            {
                return;
            }
        }
        
        if((exp_p->dp_no < EXP_SET_HANDLE_NUM) && (exp_p->dp_no >= 0))
        {
            (*Rdb_expcalc_p->saveresult[exp_p->dp_no])(exp_p->dp,&ExpData);
        }
        else
        {
            return;
        }
    }
}

extern  void  expcalc_calc(void *dp)
{
    struct  EXPRESSION *exp_p = NULL;
    int     i;
    
    
    if(exp_p == NULL)  exp_p = Rdb_expcalc_p->exp_head;
    while(exp_p != NULL)
    {
		RDB_EXPCALC_Data ExpData;
		memset(&ExpData, 0, sizeof(ExpData));
        
        for(i = 0; i < exp_p->item_num; i++)
        {
            if((exp_p->myitem[i]->operate < EXP_HANDLE_NUM) && (exp_p->myitem[i]->operate >= 0))
            {
                (* Rdb_expcalc_p->handle[exp_p->myitem[i]->operate])(exp_p->myitem[i],&ExpData);
            }
        }
        
        if((exp_p->dp_no < EXP_SET_HANDLE_NUM) && (exp_p->dp_no >= 0))
        {
            (*Rdb_expcalc_p->saveresult[exp_p->dp_no])(exp_p->dp,&ExpData);
        }
        
        exp_p = exp_p->next;
    }
}

static  void  setyc(struct ELEMENT *dp, RDB_EXPCALC_Data *pExpData)
{
    //short temp;
    u_char *fptr;

    if(dp == NULL)
    {
        RdbExp_printf("[EXPCALC]:\tsetyc invalid param");
        return;
    }
    
    if(dp->actual_value.flag == CM_NO)
    {
        dp->actual_value.gdd[0] = 7;
        dp->actual_value.gdd[1] = 4;
        dp->actual_value.gdd[2] = 1;
        if(dp->actual_value.gid != NULL)
        {
            free(dp->actual_value.gid);
            dp->actual_value.gid = NULL;
        }
        dp->actual_value.gid = (u_char *)malloc(4);
        if(dp->actual_value.gid == NULL)
        {
            RdbExp_printf("setyc error: malloc 4 bytes error\n");
            return;
        }
        dp->actual_value.flag = CM_YES;
    }
    
    fptr = (u_char *)(&(pExpData->stack[0].fmea));
    dp->actual_value.gid[0] = fptr[0];
    dp->actual_value.gid[1] = fptr[1];
    dp->actual_value.gid[2] = fptr[2];
    dp->actual_value.gid[3] = fptr[3];
    dp->QDS = pExpData->stack_ycqds[0];
    return;
}

static  void  setyx(struct ELEMENT *dp, RDB_EXPCALC_Data *pExpData)
{
    struct  SYS_TIME t;
    //u_int   time;
    u_char  dpi;
    struct  GDD_GID data;
    if(dp == NULL)
    {
        RdbExp_printf("[EXPCALC]:\tsetyx invalid param");
        return;
    }
    if(dp->manual_flag==CM_YES)       /*2013-5-6 复合信号人工置数屏蔽*/
    {
        return ;
    }
    
    dpi = pExpData->stack[0].spi + 1;
    if((dp->actual_value.flag != CM_YES)||(dp->actual_value.gdd[0] != 203))
    {
        dp->actual_value.gdd[0] = 203;
        dp->actual_value.gdd[1] = 9;
        dp->actual_value.gdd[2] = 1;
        if(dp->actual_value.gid != NULL)
        {
            free(dp->actual_value.gid);
            dp->actual_value.gid = NULL;
        }
        dp->actual_value.gid = (u_char *)malloc(9);
        if(dp->actual_value.gid == NULL)
        {
            RdbExp_printf(">>error[asdu10]:malloc failed !\n");
            return;
        }
        dp->actual_value.gid[0] = 0xff;
        if(dp->done_flag == CM_NO)
        {
            dp->done_flag = CM_YES;
        }
        dp->actual_value.flag = CM_YES;
    }
    
    if(dp->actual_value.gid[0] != dpi)
    {
        sys_get_time(&t);
        dp->actual_value.gid[0] = dpi;
        dp->actual_value.gid[1] = LSB(t.second * 1000 + t.msecond);
        dp->actual_value.gid[2] = MSB(t.second * 1000 + t.msecond);
        dp->actual_value.gid[3] = t.minute & 0x3f;
        dp->actual_value.gid[4] = t.hour & 0x1f;
        dp->actual_value.gid[5] = t.day & 0x1f;
        dp->actual_value.gid[6] = t.month & 0xf;
        dp->actual_value.gid[7] = LSB(t.year - 2000);
        dp->actual_value.gid[8] = 0;
        
        memcpy(data.gdd, dp->actual_value.gdd, 3);
		data.gid = dp->actual_value.gid;
        check_hooks(dp, &data, YX_SOE);
    }
    
    //if(yx_delay_num == 0)
    {
        if(dp->index == SHIGUZHONG)
        {
            if(dp->actual_value.gid[0] == 0x02)
            {
                sys_sgz_on();
            }
            else
            {
                sys_sgz_off();
            }
        }
        if(dp->index == YUGAOZHONG)
        {
            if(dp->actual_value.gid[0] == 0x02)
            {
                sys_ygz_on();
            }
            else
            {
                sys_ygz_off();
            }
        }
    }
    
}

static  void  setym(struct ELEMENT *dp, RDB_EXPCALC_Data *pExpData)
{
    if(dp == NULL)
    {
        RdbExp_printf("[EXPCALC]:\tsetym invalid param");
        return;
    }
    dp->actual_value.gid[0] = LSB(LSW(pExpData->stack[0].ym));
    dp->actual_value.gid[1] = MSB(LSW(pExpData->stack[0].ym));
    dp->actual_value.gid[2] = LSB(MSW(pExpData->stack[0].ym));
    dp->actual_value.gid[3] = MSB(MSW(pExpData->stack[0].ym));
    dp->actual_value.gid[4] = 0;
}

static  void  setyk(struct ELEMENT *dp, RDB_EXPCALC_Data *pExpData)
{
    RdbExp_printf("calc -- invalid oprator encountered\n");
}

static  void  setyt(struct ELEMENT *dp, RDB_EXPCALC_Data *pExpData)
{
    RdbExp_printf("calc -- invalid oprator encountered\n");
}

static  void  setyp(struct ELEMENT *dp, RDB_EXPCALC_Data *pExpData)
{
    struct  SYS_TIME t;
    u_int   time;
    u_int   temp[3];
    struct  GDD_GID data;
    
	pExpData->g_first_flag = 0;
    if(dp == NULL)
    {
        RdbExp_printf("[EXPCALC]:\tsetyp invalid param");
        return;
    }
    
    temp[1] = (dp->actual_value.gid[1] & 0x0f) + ((dp->actual_value.gid[1] / 16) * 10);
    temp[2] = (dp->actual_value.gid[2] & 0x0f) + ((dp->actual_value.gid[2] / 16) * 10);
    temp[0] = temp[1] + (temp[2] * 100);
    if(temp[0] != pExpData->stack[0].yp)
    {
        temp[0] = pExpData->stack[0].yp % 100;
        temp[1] = (pExpData->stack[0].yp / 100) % 100;
        temp[0] = ((temp[0] / 10) * 16) + (temp[0] % 10);
        temp[1] = ((temp[1] / 10) * 16) + (temp[1] % 10);
        dp->actual_value.gid[0] = 0;
        dp->actual_value.gid[1] = temp[0];
        dp->actual_value.gid[2] = temp[1];
        dp->actual_value.gid[3] = 0;
        sys_get_time(&t);
        time = t.hour * 0x1000000 + t.minute * 0x10000 + t.second * 1000 + t.msecond;
        dp->actual_value.gid[4] = LSB(LSW(time));
        dp->actual_value.gid[5] = MSB(LSW(time));
        dp->actual_value.gid[6] = LSB(MSW(time));
        dp->actual_value.gid[7] = MSB(MSW(time));
        dp->actual_value.gid[8] = t.day;
        dp->actual_value.gid[9] = t.month;
        dp->actual_value.gid[10] = t.year;
        
        memcpy(data.gdd, dp->actual_value.gdd, 3);
        data.gid=dp->actual_value.gid;
        check_hooks(dp, &data, YP_CH);
    }
    

}

static  void  notused(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    RdbExp_printf("calc -- invalid oprator encountered\n");
}

static  void  getyc(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    short   temp;
    float   ftemp;
    //u_char  buf[4];
    u_int   uint_temp, temp_decimal, j;
	struct ELEMENT *dp = pOpr->dp;
    if(dp == NULL)
    {
        pExpData->stack[pExpData->sp].fmea = 0;
    }
    else
    {
        if(dp->actual_value.flag == CM_YES)
        {
            switch(dp->actual_value.gdd[0])
            {
                case 12:
                    temp = (short)((u_short)dp->actual_value.gid[0] + (u_short)dp->actual_value.gid[1] * 256);
                    pExpData->stack[pExpData->sp].fmea = (float)(temp >> 3);
                    pExpData->stack_ycqds[pExpData->sp] = ((temp & 0x01) | ((temp & 0x02) << 6));
                    break;
                case 7:
					memcpy(&ftemp, dp->actual_value.gid, 4);
                    pExpData->stack[pExpData->sp].fmea = ftemp;
                    pExpData->stack_ycqds[pExpData->sp] = dp->QDS;
                    break;
                case 3:
                    uint_temp = 0;
                    temp_decimal = 1;
                    for(j = 0; j < dp->actual_value.gdd[1]; j++)
                    {
                        uint_temp += dp->actual_value.gid[j] * temp_decimal;
                        temp_decimal *= 10;
                    }
                    pExpData->stack[pExpData->sp].fmea = (float)(uint_temp);
                    pExpData->stack_ycqds[pExpData->sp] = 0;
                    break;
                default:
                    pExpData->stack_ycqds[pExpData->sp] = 0;
                    pExpData->stack[pExpData->sp].fmea = 0;
                    break;
            }
        }
        else
        {
            pExpData->stack_ycqds[pExpData->sp] = IV;
            pExpData->stack[pExpData->sp].fmea = 0;
        }
    }
    pExpData->sp++;
}

static  void  getyx(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    char  a;
	struct ELEMENT *dp = pOpr->dp;
    if(dp == NULL)
    {
        a = 0;
    }
    else
    {
        if(dp->actual_value.flag == CM_YES)
        {
            if((dp->actual_value.gid[0] & 0x03) == 0x02)
            {
                a = 1;
            }
            else
            {
                a = 0;
            }
            a |= ((dp->actual_value.gid[0]) & 0x80);
        }
        else
        {
            a = 0;
        }
    }
    pExpData->stack[pExpData->sp].spi = a;
    pExpData->sp++;
}

static  void  getyp(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    u_int temp[3];
	struct ELEMENT *dp = pOpr->dp;
    if(dp == NULL)
    {
        temp[0] = 0;
    }
    else
    {
        if(dp->actual_value.flag == CM_YES)
        {
            temp[1] = (u_int)(dp->actual_value.gid[1] & 0x0f) + ((u_int)((dp->actual_value.gid[1] / 16))) * 10;
            temp[2] = (u_int)(dp->actual_value.gid[2] & 0x0f) + ((u_int)((dp->actual_value.gid[2] / 16))) * 10;
            temp[0] = temp[1] + temp[2] * 100;
        }
        else
        {
            temp[0] = 0;
        }
    }
    pExpData->stack[pExpData->sp].yp = temp[0];
    pExpData->sp++;
}

static  void  immyc(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    pExpData->stack[pExpData->sp].fmea = pOpr->mdd.lmea;
    pExpData->sp++;
}

static  void  not(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    pExpData->stack[pExpData->sp-1].spi ^= 0x01;
}

static  void  and(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = ((pExpData->stack[pExpData->sp-1].spi) & (pExpData->stack[pExpData->sp].spi)) | (((pExpData->stack[pExpData->sp-1].spi) & 0x80) | ((pExpData->stack[pExpData->sp].spi) & 0x80));
}

static  void  or(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    u_char spi1, spi2;
    
    pExpData->sp--;
    spi1 = pExpData->stack[pExpData->sp].spi;
    spi2 = pExpData->stack[pExpData->sp-1].spi;
    
    if(((spi1 & 0x80) == 0x00) && ((spi2 & 0x80) == 0x00))
    {
        pExpData->stack[pExpData->sp-1].spi = spi1 | spi2;
    }
    else if(((spi1 & 0x80) == 0x00) && ((spi2 & 0x80) == 0x80))
    {
        pExpData->stack[pExpData->sp-1].spi = spi1;
    }
    else if(((spi1 & 0x80) == 0x80) && ((spi2 & 0x80) == 0x00))
    {
        pExpData->stack[pExpData->sp-1].spi = spi2;
    }
    else if(((spi1 & 0x80) == 0x80) && ((spi2 & 0x80) == 0x80))
    {
        pExpData->stack[pExpData->sp-1].spi = spi2;
    }
    else
    {
        pExpData->stack[pExpData->sp-1].spi = 0x00;
    }
    /*  	pExpData->stack[pExpData->sp-1].spi|=pExpData->stack[pExpData->sp].spi;*/
}

static  void  xor(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = ((((pExpData->stack[pExpData->sp-1].spi) & 0x7f)) ^ ((pExpData->stack[pExpData->sp].spi) & 0x7f)) | (((pExpData->stack[pExpData->sp-1].spi) & 0x80) | ((pExpData->stack[pExpData->sp].spi) & 0x80));
}

static  void  add(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    float   a, b;
    u_char  c1, c2, qds1, qds2;
    
    c1 = 0;
    c2 = 0;
    qds1 = 0;
    qds2 = 0;
    pExpData->sp--;
    qds1 = pExpData->stack_ycqds[pExpData->sp];
    if((qds1 & 0x80) == 0x00)
    {
        a = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        a = 0;
        c1++;
    }
    
    pExpData->sp--;
    qds2 = pExpData->stack_ycqds[pExpData->sp];
    if((qds2 & 0x80) == 0x00)
    {
        b = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        b = 0;
        c2++;
    }
    
    if((c1 == 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = a + b;
        pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
        pExpData->stack_ycqds[pExpData->sp] |= (qds1 | qds2);
    }
    if((c1 > 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = b;
        pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
        pExpData->stack_ycqds[pExpData->sp] |= qds2;
    }
    if((c1 == 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = a;
        pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
        pExpData->stack_ycqds[pExpData->sp] |= qds1;
    }
    if((c1 > 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    pExpData->sp++;
}

static  void  sub(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    float   a, b;
    u_char  c1, c2, qds1, qds2;
    
    c1 = 0;
    c2 = 0;
    qds1 = 0;
    qds2 = 0;
    pExpData->sp--;
    qds1 = pExpData->stack_ycqds[pExpData->sp];
    if((qds1 & 0x80) == 0x00)
    {
        a = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        a = 0;
        c1++;
    }
    
    pExpData->sp--;
    qds2 = pExpData->stack_ycqds[pExpData->sp];
    if((qds2 & 0x80) == 0x00)
    {
        b = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        b = 0;
        c2++;
    }
    
    if((c1 == 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = b - a;
        pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
        pExpData->stack_ycqds[pExpData->sp] |= (qds1 | qds2);
    }
    if((c1 > 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = b;
        pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
        pExpData->stack_ycqds[pExpData->sp] |= qds2;
    }
    if((c1 == 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    if((c1 > 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    pExpData->sp++;
}

static  void  mul(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    float   a, b;
    u_char  c1, c2, qds1, qds2;
    
    c1 = 0;
    c2 = 0;
    qds1 = 0;
    qds2 = 0;
    pExpData->sp--;
    qds1 = pExpData->stack_ycqds[pExpData->sp];
    if((qds1 & 0x80) == 0x00)
    {
        a = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        a = 1;
        c1++;
    }
    
    pExpData->sp--;
    qds2 = pExpData->stack_ycqds[pExpData->sp];
    if((qds2 & 0x80) == 0x00)
    {
        b = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        b = 1;
        c2++;
    }
    
    if((c1 == 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = a * b;
        pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
        pExpData->stack_ycqds[pExpData->sp] |= (qds1 | qds2);
    }
    if((c1 > 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    if((c1 == 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    if((c1 > 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    pExpData->sp++;
}

static  void  divv(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    float   a, b;
    u_char  c1, c2, qds1, qds2;
    
    c1 = 0;
    c2 = 0;
    qds1 = 0;
    qds2 = 0;
    pExpData->sp--;
    qds1 = pExpData->stack_ycqds[pExpData->sp];
    if((qds1 & 0x80) == 0x00)
    {
        a = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        a = 1;
        c1++;
    }
    
    pExpData->sp--;
    qds2 = pExpData->stack_ycqds[pExpData->sp];
    if((qds2 & 0x80) == 0x00)
    {
        b = pExpData->stack[pExpData->sp].fmea;
    }
    else
    {
        b = 1;
        c2++;
    }
    
    if((c1 == 0) && (c2 == 0))
    {
        if(a != 0)
        {
            pExpData->stack[pExpData->sp].fmea = b / a;
            pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
            pExpData->stack_ycqds[pExpData->sp] |= (qds1 | qds2);
        }
        else
        {
            pExpData->stack[pExpData->sp].fmea = 0x80000000;
            pExpData->stack_ycqds[pExpData->sp] = pExpData->stack_ycqds[pExpData->sp] & 0x7f;
            pExpData->stack_ycqds[pExpData->sp] |= (qds1 | qds2 | 0x01);
        }
    }
    if((c1 > 0) && (c2 == 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    if((c1 == 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    if((c1 > 0) && (c2 > 0))
    {
        pExpData->stack[pExpData->sp].fmea = 0;
        pExpData->stack_ycqds[pExpData->sp] = 0x80;
    }
    pExpData->sp++;
}

static  void  getbx(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData) //获得bit位
{
	if (pExpData->sp < 2)
		return;
	pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = (pExpData->stack[pExpData->sp-1].yp >> pExpData->stack[pExpData->sp].lmea) & 0x01;
}

static  void  greatx(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)//大于
{
	if (pExpData->sp < 2)
		return;
	pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = (pExpData->stack[pExpData->sp-1].fmea > pExpData->stack[pExpData->sp].lmea);
}

static  void  equalx(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)//等于
{
	if (pExpData->sp < 2)
		return;
	pExpData->sp--;
	int iLeft = (int )pExpData->stack[pExpData->sp - 1].fmea;
    pExpData->stack[pExpData->sp-1].spi = (iLeft == pExpData->stack[pExpData->sp].lmea);
}

static  void  lowx(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)//小于
{
	if (pExpData->sp < 2)
		return;
	pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = (pExpData->stack[pExpData->sp - 1].fmea < pExpData->stack[pExpData->sp].lmea);
}

static  void  greatex(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData) //大于等于
{
	if (pExpData->sp < 2)
		return;
	pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = (pExpData->stack[pExpData->sp - 1].fmea >= pExpData->stack[pExpData->sp].lmea);
}

static  void  lowex(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData) //小于等于
{
	if (pExpData->sp < 2)
		return;
	pExpData->sp--;
    pExpData->stack[pExpData->sp-1].spi = (pExpData->stack[pExpData->sp - 1].fmea <= pExpData->stack[pExpData->sp].lmea);
}


static  void  yxtoyp(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    int vti = 0;
    
    if(pExpData->sp == 1)
    {
        pExpData->stack[pExpData->sp-1].yp = pExpData->stack[pExpData->sp-1].spi & 0x01;
        return;
    }
    
    pExpData->sp--;
    if(pExpData->g_first_flag == 0)
    {
        pExpData->stack[pExpData->sp-1].yp = pExpData->stack[pExpData->sp-1].spi;
        pExpData->g_first_flag = 255;
    }
    vti = pExpData->stack[pExpData->sp-1].yp;
    vti <<= 1;
    vti |= pExpData->stack[pExpData->sp].spi & 0x01;
    pExpData->stack[pExpData->sp-1].yp = vti;
}

static  void  YPtoYXnstep(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    int num;
    
    pExpData->sp--;
    num = (int)(pExpData->stack[pExpData->sp].fmea);
    pExpData->sp--;
    if(num == pExpData->stack[pExpData->sp].yp)
    {
        pExpData->stack[pExpData->sp].spi = 0x01;
    }
    else
    {
        pExpData->stack[pExpData->sp].spi = 0x00;
    }
    pExpData->sp++;
}

static  void  YPtoYC(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    pExpData->sp--;
    pExpData->stack[pExpData->sp].fmea = (float)(pExpData->stack[pExpData->sp].yp);
    pExpData->sp++;
}

static  void  YPtoYXbcd(struct iteml *pOpr, RDB_EXPCALC_Data *pExpData)
{
    u_char  num, bcd;
    
    pExpData->sp--;
    num = (u_char)(pExpData->stack[pExpData->sp].fmea);
    pExpData->sp--;
    if(num < 4)
    {
        bcd = pExpData->stack[pExpData->sp].yp % 10;
        pExpData->stack[pExpData->sp].spi = (bcd >> num) & 0x01;
    }
    else
    {
        num -= 4;
        bcd = pExpData->stack[pExpData->sp].yp / 10;
        pExpData->stack[pExpData->sp].spi = (bcd >> num) & 0x01;
    }
    pExpData->sp++;
}

static void RdbExp_printf(const char *format,...)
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
    
    my_printf("[rdb_exp]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[rdb_exp]: %s \n",str);
    #endif
    
    return;
}
