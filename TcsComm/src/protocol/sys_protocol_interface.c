 /***************************************************************************
 * Description:	规约模块接口文件实现模块
 *
 *			1. 对于函数入口参数: 对于b_xxx变量，表明其为布尔量，只有两
 *                      种状态: true 或者 false，以CM_YES代表true，而CM_NO表示false
 *                      对于返回值有两种状态(成功或者失败),以CM_OK表示成功,CM_ERROR
 *                      表示失败。
 *
 *                      对于临时变量,推荐使用CM_YES表示成功，CM_NO表示失败
 *
 * Modify Log:
 *		1.很多模块没有经过验证,等待在后续工作中进一步细化(07年5月23日)
 *
 ***************************************************************************/
#ifndef _WIN32
#include <sys/ioctl.h>
#include <unistd.h>
#include <fcntl.h>
#endif
#include "sys_protocol_interface.h"
#include "rdb/rdb_dispatch.h"
#include "rdb/rdb_init.h"

struct STRING_MODE true_false_mode[] = 
{
	{"FALSE"},
	{"TRUE"}
};

struct STRING_MODE  yes_no_enum[] = { { "NO" },{ "YES" } };

u_char g_aDTlen[] = { 0,4,1,2,4,1,2,4,0 };

# define	Interface_printf  mdl_pro_printf
extern	void	my_printf(const char *format,...);

extern  void    sys_str_trim(char *strToTrim);
extern int mdl_rdb_find_orgin_group(u_short dev_addr,u_char map_group,u_char *cpu_no,u_char *orgin_group);

extern void sys_send_sio_msg(u_char com_no, u_char *data, int len, u_short src_dev_addr, u_short des_dev_addr)
{
	sys_put_sio_msg(com_no, data, len);
	//tql_dbg  删除
	//board_send_com_watch_data(data, len, TX_DIR, com_no, src_dev_addr, des_dev_addr);
}

/* 发送遥测 */
extern	void sys_send_yc
(
	struct	SB_HEAD *sb_head,
	u_short	dev_addr,	
	int		num,				/*个数*/
	enum	DATA_TYPE		data_type,
	enum	S_COT_TYPE		cot,
	enum	GIN_CONTINUE_TYPE	type, /*当GIN连续时，PROTOCOL_YC_DATA 中的组号条目号仅仅填写第一个即可*/
	struct 	PROTOCOL_YC_DATA	*data,
	u_char	watch_type,
	u_char	watch_no
)
{
	short	s_value;
	int	b_ok, i, ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE], str[64], float_str[32];
	u_char	send_buf[MAX_SEND_BUFFER_SIZE], base_item, last_item, item;
	u_char group, last_group, prn_ix, count, ngd;
	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);
	
	group=0;
	ix = sizeof(struct EXT_HEAD);
	send_buf[ix++] = 0x0a;  //asdutype
	send_buf[ix++] = 0x81;
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;
	
	if (1 == num) send_buf[ix++] = 0xf4;
	else		send_buf[ix++] = 0xf1;

	
	prn_ix = 0;	last_item = 0xff;	count = 0x40;
	ngd = 0;	last_group = 0xff;
	
	send_buf[ix++] = 0x00;
	send_buf[ix++] = 0x00;	/*NGD*/

	if (CONTINUE_TYPE == type)
	{
		group = data[0].group;
		base_item = data[0].entry;
	}
	
	s_value=0;
	for (i = 0; i < num; i++)
	{
		if (CONTINUE_TYPE == type)	item = base_item + i;
		else
		{
			group = data[i].group;
			item = data[i].entry;
		}

		send_buf[ix++] = group;
		send_buf[ix++] = item;
		send_buf[ix++] = 0x01;
		
		if (PE_INT16_TYPE == data_type)
		{
			send_buf[ix++] = 0x0c;
			send_buf[ix++] = 0x02;
			send_buf[ix++] = 0x01;
			s_value = data[i].data.s_value;
			if (abs(s_value) > 4095)
			{
				if (sys_language_flag)
					sprintf (str, " *Input Db Entry%d Expired, The Value is ", item);
				else
					sprintf (str, " *上送条目%d溢出, 数值为 ", item);
				sys_disp_data(watch_type, watch_no, s_value, str, CM_YES);
				s_value = (s_value > 0) ? 4095 : -4095;
			}
			s_value <<= 3;
			if (OVERFLOW_TYPE == data[i].quality)	s_value |= 0x01;	/* 溢出 */
			else if (ERROR_TYPE == data[i].quality)	s_value |= 0x02;	/* 错误 */
			send_buf[ix++] = LSB(s_value);
			send_buf[ix++] = MSB(s_value);
		}
		else
		{
			sprintf(float_str, "%f", data[i].data.f_value);
			send_buf[ix++] = 0x07;
			send_buf[ix++] = 0x04;
			send_buf[ix++] = 0x01;
			//send_buf[ix++] = data[i].data.avalue[3];
			//send_buf[ix++] = data[i].data.avalue[2];
			//send_buf[ix++] = data[i].data.avalue[1];
			//send_buf[ix++] = data[i].data.avalue[0];
			memcpy(send_buf + ix, data[i].data.avalue, 4);
			ix += 4;
		}
		
		if (CM_OK== sys_can_disp_infor(watch_type, watch_no))
		{
			if (0 == prn_ix)
			{
				if (sys_language_flag)
					sprintf (disp_str, "IED(%d)Input Meter", dev_addr);
				else
					sprintf (disp_str, "装置(%d)输入遥测", dev_addr);
				
				if (PE_INT16_TYPE == data_type)
				{
					if (sys_language_flag)
						sprintf (disp_str + strlen(disp_str), "(Integer)");
					else
						sprintf (disp_str + strlen(disp_str), "(整数)");
				}else
				{
					if (sys_language_flag)
						sprintf (disp_str + strlen(disp_str), "Float");
					else
						sprintf(disp_str + strlen(disp_str), "(浮点数)");
				}
				
				if (S_CHANGE_CODE == cot)
				{
					if (sys_language_flag)
						sprintf (disp_str + strlen(disp_str), " *CHANGED");
					else
						sprintf (disp_str + strlen(disp_str), " *变化");
				}
				
				if (sys_language_flag)
				{
					sprintf (disp_str + strlen(disp_str), " : group%d", group);
					sprintf (disp_str + strlen(disp_str), "_entry%02d=", item);
				}
				else
				{
					sprintf (disp_str + strlen(disp_str), " : 组号%d", group);
					sprintf (disp_str + strlen(disp_str), "_条目%02d=", item);
				}
								
			}
			else
			{
				b_ok = CM_NO;
				if (group != last_group)
				{
					b_ok = CM_YES;
					if (sys_language_flag)
						sprintf (str, "group%d_", group);
					else
						sprintf(str, "组号%d_", group);
					strcat(disp_str, str);
				}
				
				if (item != (last_item + 1) || b_ok)
				{
					/* 不是递增，打印出条目号 */
					if (sys_language_flag)
						sprintf(str,"entry%d=", item);					
					else
						sprintf(str,"条目号%d=", item);
					strcat(disp_str, str);	/* 正常多个条目打印一行 */
				}
			}

			if (PE_INT16_TYPE == data_type)
			{
				sprintf(str, "%d", s_value);
				strcat(disp_str, str);
			}else
			{
				strcat(disp_str, float_str);
			}

			prn_ix++;
			if (prn_ix % 10)	strcat(disp_str, ",");
			else			strcat(disp_str, "; ");
			
			if (strlen(disp_str) > 97)
			{
				prn_ix = 0;
				sys_disp_str(watch_type, watch_no, (const char *)disp_str);	
			}
		}
		last_item = item;	last_group = group;		ngd++;

		if(ix >= (200 + 16)) 
		{
			count = (~count) & 0x40;
		    ngd |= count; 
		    if (i < (num - 1))  ngd |= 0x80;	 /* 表示后面还有 */
		    send_buf[23] = ngd;
			rdb_proc_dispatch_bottom(sb_head, ix, send_buf);					
			ix = 24;	ngd = 0;			
		}
	}

	if (prn_ix)
	{
		if(cot != S_PERIOD_SEND_CODE)
			sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
	
	if (ix > 24)
	{
		count = (~count) & 0x40;	ngd |= count; 
	    send_buf[23] = ngd;
		rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	}
}

/* 发送遥信 */
extern	void sys_send_yx
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr,	
	int		num,	/*个数*/
	enum	S_COT_TYPE		cot,
	enum	GIN_CONTINUE_TYPE	type, /*当GIN连续时，PROTOCOL_YX_DATA 中的组号条目号仅仅填写第一个即可*/
	struct 	PROTOCOL_YX_DATA	*data,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	i, ix, b_ok;
	char	disp_str[MAX_DISP_BUFFER_SIZE], str[16];
	u_char	send_buf[MAX_SEND_BUFFER_SIZE], base_item, last_item, item;
	u_char group, last_group, prn_ix, count, ngd;

	if (0 == num)	return;

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);

	group=0;
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a; //asdutype
	send_buf[ix++] = 0x81; //vsq
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr); //address
	send_buf[ix++] = 0xfe; //fun
	
	if (1 == num) send_buf[ix++] = 0xf4;  //inf
	else		send_buf[ix++] = 0xf1;
	
	prn_ix = 0;		last_item = 0xff;	
	count = 0x40;	ngd = 0;	last_group = 0xff;
	
	send_buf[ix++] = 0x00;
	send_buf[ix++] = 0x00;	/*NGD*/	

	if (CONTINUE_TYPE == type)
	{
		group = data[0].group;
		base_item = data[0].entry;
	}
	
	for (i = 0; i < num; i++)
	{
		if (CONTINUE_TYPE == type)	item = base_item + i;
		else
		{
			group = data[i].group;
			item = data[i].entry;
		}

		send_buf[ix++] = group;
		send_buf[ix++] = item;
		send_buf[ix++] = 0x01;

		send_buf[ix++] = 18;
		send_buf[ix++] = 6;
		send_buf[ix++] = 1;

		send_buf[ix++] = data[i].dpi;		
		send_buf[ix++] = LSB(data[i].t.second * 1000u + data[i].t.msecond);
		send_buf[ix++] = MSB(data[i].t.second * 1000u + data[i].t.msecond);
		send_buf[ix++] = data[i].t.minute;
		send_buf[ix++] = data[i].t.hour;
		send_buf[ix++] = 0x00;

		ngd++;
		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (prn_ix == 0)
			{
				if (sys_language_flag)
				{
					sprintf(disp_str, "IED(%d)Input=>State", dev_addr);
					if (cot == S_CHANGE_CODE) sprintf(disp_str + strlen(disp_str), "CHANGED");
					sprintf(disp_str + strlen(disp_str), " : group%02d", group);	
					sprintf(disp_str + strlen(disp_str), "_entry%02d=", item);
				}
				else
				{
					sprintf(disp_str, "装置(%d)输出=>状态", dev_addr);
					if (cot == S_CHANGE_CODE) sprintf(disp_str + strlen(disp_str), "变化");
					sprintf(disp_str + strlen(disp_str), " : 组号%02d", group);	
					sprintf(disp_str + strlen(disp_str), "_条目%02d=", item);
				}
			}
			else
			{
				b_ok = CM_NO;
				if (group != last_group)
				{
					b_ok = CM_YES;
					if (sys_language_flag)
						sprintf(disp_str + strlen(disp_str), "group%d_", group);
					else
						sprintf(disp_str + strlen(disp_str), "组号%d_", group);
				}
				
				if (last_item + 1 != item || b_ok)
				{
					if (sys_language_flag)
						sprintf (disp_str + strlen(disp_str), "entry%02d=", item);
					else
						sprintf (disp_str + strlen(disp_str), "条目号%02d=", item);
				}
			}
			
			sprintf(str, "%d", data[i].dpi); 	strcat(disp_str, str);

			prn_ix++;	
			if (prn_ix % 8) strcat(disp_str, ",");
			else            strcat(disp_str, ";");
			
			if (strlen(disp_str) > 100)
			{
				sys_disp_str(watch_type, watch_no, (const char *)disp_str);
				prn_ix = 0;
			}
		}
		last_item = item;	last_group = group;

		if(ix >= (200 + 16)) 
		{
			count = (~count) & 0x40;
		    	ngd |= count; 
		    if (i < (num - 1)) 
				ngd |= 0x80;	 /* 表示后面还有 */
		    send_buf[23] = ngd;
			rdb_proc_dispatch_bottom(sb_head, ix, send_buf);						
			ix = 24;	ngd = 0;			
		}
	}

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (prn_ix) sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
	
	if (ix > 24)
	{
		count = (~count) & 0x40;	ngd |= count; 
	    send_buf[23] = ngd;
		rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	}
}

/* 比较遥测 */
extern void sys_compare_yc
(
	struct SB_HEAD* p_sb_head,
	u_short	dev_addr,
	u_char num,
	int* p_first_send_flag,
	u_char	group,
	u_char	base_item,
	float* p_old_data,
	struct PROTOCOL_YC_DATA* p_new_data,
	u_char	watch_type,
	u_char	watch_no
)
{
	u_char	ix;
	int	b_ycbh_flag = CM_NO;

	for (ix = 0; ix < num; ix++)
	{
		if (*p_first_send_flag)/*王瑞雪改动*/
		{
			p_old_data[ix] = 0;
			continue;
		}

		if (p_new_data[ix].data.f_value != p_old_data[ix])
		{
			p_old_data[ix] = p_new_data[ix].data.f_value;
			p_new_data[ix].group = group;
			p_new_data[ix].entry = base_item + ix;
			p_new_data[ix].quality = VALID_TYPE;

			b_ycbh_flag = CM_YES;
			sys_send_yc(p_sb_head, dev_addr, 1,
				PE_FLOAT_TYPE, S_CHANGE_CODE, NOT_CONTINUE_TYPE,
				&p_new_data[ix], watch_type, watch_no);
		}
	}

	*p_first_send_flag = CM_NO;

	if (b_ycbh_flag)
		return;

	sys_send_yc(p_sb_head, dev_addr, num, PE_FLOAT_TYPE, S_PERIOD_SEND_CODE, CONTINUE_TYPE,
		p_new_data, watch_type, watch_no);
}

/* 比较遥信状态, 产生全遥信或者变位遥信 */
extern void sys_compare_yx 
(
	struct SB_HEAD *p_sb_head, 
	u_short	dev_addr,
	u_char num, 
	int	*p_first_send_flag,
	u_char	group,
	u_char	base_item,
	u_char *p_old_dpi, 
	u_char *p_new_dpi,
	u_char	watch_type,
	u_char	watch_no
)
{
	u_char	ix;
	int	b_soe_flag = CM_NO;
	struct PROTOCOL_YX_DATA data[256], cos;
	
	data[0].group = group;
	data[0].entry	= base_item;

	for (ix = 0; ix < num; ix++)
	{
		sys_get_time(&data[ix].t);
		data[ix].dpi			=	p_new_dpi[ix];
		data[ix].quality		= 	VALID_TYPE;
		
		if (*p_first_send_flag)/*王瑞雪改动*/
		{
			if( p_new_dpi[ix] == DPI_OFF_TYPE )
				p_old_dpi[ix] =	DPI_ON_TYPE;
			if( p_new_dpi[ix] == DPI_ON_TYPE  ) 
				p_old_dpi[ix] =	DPI_OFF_TYPE;
			continue;
		}

		if (p_new_dpi[ix] != p_old_dpi[ix])
		{
			p_old_dpi[ix]	=	p_new_dpi[ix];
			
			b_soe_flag	=	CM_YES;
			cos.group	=	group;
			cos.entry	=	base_item + ix;
			cos.dpi	=	p_new_dpi[ix];
			cos.quality	=	VALID_TYPE;
			sys_get_time (&cos.t);

			sys_send_yx (p_sb_head, dev_addr,1,S_CHANGE_CODE,
				NOT_CONTINUE_TYPE,&cos,watch_type,watch_no);
		}
	}

	*p_first_send_flag = CM_NO;
	
	if (b_soe_flag)	
		return;
	
	sys_send_yx (p_sb_head, dev_addr,num,S_PERIOD_SEND_CODE,CONTINUE_TYPE,
		data,watch_type,watch_no);    
}


/* 发送遥脉 */
extern	void sys_send_ym
(
	struct 	SB_HEAD *sb_head ,
	u_short	dev_addr ,	
	int		num,	/*个数*/
	enum	S_COT_TYPE		cot,
	enum	GIN_CONTINUE_TYPE	type, /*当GIN连续时，PROTOCOL_YM_DATA 中的组号条目号仅仅填写第一个即可*/
	struct 	PROTOCOL_YM_DATA	*data,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	i, ix, b_ok;
	char	disp_str[MAX_DISP_BUFFER_SIZE], str[32];
	u_char	send_buf[MAX_SEND_BUFFER_SIZE], base_item, last_item, item;
	u_char	group, last_group, prn_ix, count, ngd, quality;

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);
	
	group=0;
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;
	
	if (1 == num) send_buf[ix++] = 0xf4;
	else		send_buf[ix++] = 0xf1;

	prn_ix = 0;	last_item = 0xff;
	count = 0x40;	ngd = 0;	last_group = 0xff;
	
	send_buf[ix++] = 0x00;
	send_buf[ix++] = 0x00;	/*NGD*/	

	if (CONTINUE_TYPE == type)
	{
		group = data[0].group;
		base_item = data[0].entry;
	}
	
	for (i = 0; i < num; i++)
	{
		if (CONTINUE_TYPE == type)	item = base_item + i;
		else
		{
			group = data[i].group;
			item = data[i].entry;
		}

		send_buf[ix++] = group;		
		send_buf[ix++] = item;
		send_buf[ix++] = 0x01;

		send_buf[ix++] = 201;
		send_buf[ix++] = 5;
		send_buf[ix++] = 1;
		
		//send_buf[ix++] = ((u_char *)&data[i].data)[3];
		//send_buf[ix++] = ((u_char *)&data[i].data)[2];
		//send_buf[ix++] = ((u_char *)&data[i].data)[1];
		//send_buf[ix++] = ((u_char *)&data[i].data)[0];
		memcpy(send_buf+ix, &data[i].data, 4);
		ix += 4;

		quality = 0x00;
		if (OVERFLOW_TYPE == data[i].quality)	quality = 0x20;	/* 溢出 */
		if (INVALID_TYPE == data[i].quality)	quality = 0x80;	/* 无效 */
		send_buf[ix++] = quality;

		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (0 == prn_ix)
			{
				if (sys_language_flag)
				{
					sprintf(disp_str, "IED(%d)Input=>Accumulator", dev_addr);	
					if (S_CHANGE_CODE == cot)
					{
						sprintf(disp_str + strlen(disp_str), " *CHANGED");
					}
					sprintf(disp_str + strlen(disp_str), " : group%d", group);
					sprintf(disp_str + strlen(disp_str), "_entry%02d=", item);					
				}
				else
				{
					sprintf(disp_str, "装置(%d)输出=>遥脉", dev_addr);	
					if (S_CHANGE_CODE == cot)
					{
						sprintf(disp_str + strlen(disp_str), " *变化");
					}
					sprintf(disp_str + strlen(disp_str), " : 组号%d", group);
					sprintf(disp_str + strlen(disp_str), "_条目%02d=", item);
				}
			}
			else
			{
				b_ok = CM_NO;
				if (group != last_group)
				{
					b_ok = CM_YES;
					if (sys_language_flag)
						sprintf (disp_str + strlen(disp_str), "group%d_", group);
					else
						sprintf (disp_str + strlen(disp_str), "组号%d_", group);
				}
				
				if (last_item + 1 != item || b_ok)
				{
					if (sys_language_flag)
						sprintf (disp_str + strlen(disp_str), "entry%02d=", item);
					else
						sprintf (disp_str + strlen(disp_str), "条目号%02d=", item);
				}
			}

			sprintf(str, "%u", data[i].data);
			strcat(disp_str, str);
			
			prn_ix++;
			if (prn_ix % 10)	strcat(disp_str, ",");
			else			strcat(disp_str, "; ");
			
			if (strlen(disp_str) > 97)
			{
				prn_ix = 0;
				sys_disp_str(watch_type, watch_no, (const char *)disp_str);
			}
		}
		last_item = item;	last_group = group;
		ngd++;
		
		if(ix >= (200 + 16)) 
		{
			count = (~count) & 0x40;
		    	ngd |= count; 
		    	if (i < (num - 1))  ngd |= 0x80;	 /* 表示后面还有 */
		    	send_buf[23] = ngd;
			rdb_proc_dispatch_bottom(sb_head, ix, send_buf);			
			ix = 24;	ngd = 0;			
		}
	}

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (prn_ix) sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
	
	if (ix > 24)
	{
		count = (~count) & 0x40;	ngd |= count; 
	    	send_buf[23] = ngd;
		rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	}
}

static void adjust_time(struct ACT_DATA_STRU *time_p, u_short of_ms);

/*发送保护动作信号*/
extern	void sys_send_act
(
	struct		SB_HEAD *sb_head,
	u_short	dev_addr,
	struct 	PROTOCOL_ACT_DATA	*data,
	int		b_event_add_ret,	/* 是否添加延时返回信号 */
	u_char		watch_type,
	u_char		watch_no
)
{
	int	ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE], note[64];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];
	
	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);
	
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = data->cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;
	send_buf[ix++] = 0xf4;

	send_buf[ix++] = 0x00;
	send_buf[ix++] = 0x01;	/*NGD*/

	send_buf[ix++] = data->group;
	send_buf[ix++] = data->entry;
	send_buf[ix++] = 0x01;
	
	send_buf[ix++] = 19;
	send_buf[ix++] = 10;
	send_buf[ix++] = 1;
	
	memcpy(&send_buf[ix], &data->data.dpi, 9);
	ix += 9;
	send_buf[ix++] = 0x00;

	rdb_proc_dispatch_bottom(sb_head, ix, send_buf);

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
		{
			sprintf (disp_str, "IED(%d)Input=>Event", dev_addr);
			sprintf (note, "group%d entry%d: ", data->group, data->entry);

		}else
		{
			sprintf (disp_str, "装置(%d)输出=>事件", dev_addr);
			sprintf (note, "组号%d条目号%d: ", data->group, data->entry);
		}
		strcat (disp_str, note);
	
		if (0x02 == data->data.dpi)
		{
			if (sys_language_flag)
				sprintf (note, "*Occur DataType=19");
			else
				sprintf (note, "*发生 数据类型=19");
		}
		else if (0x01 == data->data.dpi)
		{
			if (sys_language_flag)
				sprintf (note, "*Normal DataType=19");
			else
				sprintf (note, "*消失 数据类型=19");
		}
		else
		{
			if (sys_language_flag)
				sprintf (note, "*State Unknown");
			else
				sprintf (note, "*状态未知");
		}
	
		strcat(disp_str, note);
		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	
		if (sys_language_flag)
		{
			sprintf
			(
				disp_str, "Time：%02d Hour %02d Minute %u MillSecond", 
				data->data.hour, 
				data->data.minute, 
				data->data.ms_l + data->data.ms_h * 0x100u
			);
		}
		else
		{
			sprintf
			(
				disp_str, "时间：%02d时%02d分%u毫秒", 
				data->data.hour, 
				data->data.minute, 
				data->data.ms_l + data->data.ms_h * 0x100u
			);
		}
		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
	
	if (b_event_add_ret && DPI_ON_TYPE == data->data.dpi)
	{
		adjust_time(&data->data, 10 * 1000u);
		memcpy(&send_buf[ix - 5], &data->data.ms_l, 4);
		send_buf[ix -10] = DPI_OFF_TYPE;                   /*added by cl 08/08/27*/
		rdb_proc_dispatch_bottom(sb_head, ix, send_buf);

		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (sys_language_flag)
			{
				sprintf
				(
					disp_str, "Normal Time：%d Hour %d Minute %u MilliSecond", 
					data->data.hour, 
					data->data.minute, 
					data->data.ms_l + data->data.ms_h * 0x100u
				);				
			}
			else
			{
				sprintf
				(
					disp_str, "消失时间：%d时%d分%u毫秒", 
					data->data.hour, 
					data->data.minute, 
					data->data.ms_l + data->data.ms_h * 0x100u
				);
			}
			sys_disp_str(watch_type, watch_no, (const char *)disp_str);
		}
	}
}

/* 发送遥控反校 */
extern	void sys_send_yk
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr,
	struct 	PROTOCOL_YK_DATA *data,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE], str[32];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
		{
			sprintf (disp_str, "IED(%d)Input=>*Control", dev_addr);
			sprintf (disp_str + strlen(disp_str), " : group%d",  data->group);
			sprintf (disp_str + strlen(disp_str), "_entry%02d=", data->entry);
		}else
		{
			sprintf (disp_str, "装置(%d)输出=>*遥控", dev_addr);
			sprintf (disp_str + strlen(disp_str), " : 组号%d",  data->group);
			sprintf (disp_str + strlen(disp_str), "_条目%02d=", data->entry);
		}

		if (0x02 == data->dpi)
		{
			if (sys_language_flag)	sprintf (str, "ON");
			else				sprintf (str, "合");
		}
		else if (0x01 == data->dpi)
		{
			if (sys_language_flag)	sprintf (str, "OFF");
			else				sprintf (str, "分");
		}
		else
		{
			if (sys_language_flag)	sprintf (str, "state unknown");
			else				sprintf (str, "状态未知");
		}
		strcat(disp_str, str);

		if (CTRL_SEL_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", select");
			else				sprintf (str, ", 选择");
		}
		else if (CTRL_EXE_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", execute");
			else				sprintf (str, ", 执行");
		}
		else if (CTRL_CANCEL_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", cancel");
			else				sprintf (str, ", 取消");
		}
		strcat(disp_str, str);
		
		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);
	
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = data->cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;

	switch (data->ctrl_type)
	{
		case CTRL_SEL_TYPE:
			send_buf[ix++] = 0xf9;
			break;
			
		case CTRL_EXE_TYPE:
			send_buf[ix++] = 0xfa;
			break;
			
		case CTRL_CANCEL_TYPE:
			send_buf[ix++] = 0xfb;
			break;
			
		default:
			if (sys_language_flag)
				sys_disp_str(watch_type, watch_no, " *control type is not correct");
			else
				sys_disp_str(watch_type, watch_no, " *遥控类型不对");
			return;
	}
	
	send_buf[ix++] = data->rii;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = data->group;
	send_buf[ix++] = data->entry;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = 0x09;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = data->dpi;
	rdb_proc_dispatch_bottom(sb_head, ix, send_buf);	
}

/*定值区号的上送*/
extern int sys_send_setting_no
(
	struct		SB_HEAD *sb_head,
	u_short		dev_addr,
	struct		PROTOCOL_SETTING_NO_DATA	*data, /*定值区号数值*/
	u_char		watch_type,
	u_char		watch_no
)
{
	int		ix;
	u_char 	send_buf[MAX_SEND_BUFFER_SIZE];
	char	key[24];
	
	if (sys_language_flag)	sprintf (key, "Setting Group");
	else				sprintf (key, "定值区号");
	sys_disp_data(watch_type, watch_no, data->data, key, CM_NO);

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = data->cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;
	send_buf[ix++] = 0xf4;
	
	send_buf[ix++] = data->rii;
	send_buf[ix++] = 1 + 1;
	
	send_buf[ix++] = data->group;
	send_buf[ix++] = 0;
	send_buf[ix++] = 1;
	send_buf[ix++] = 3;
	send_buf[ix++] = 1;
	send_buf[ix++] = 1;
	send_buf[ix++] = 1 + 1;

	send_buf[ix++] = data->group;
	send_buf[ix++] = data->entry;
	send_buf[ix++] = 1;
	send_buf[ix++] = 3;
	send_buf[ix++] = 1;
	send_buf[ix++] = 1;
	send_buf[ix++] = data->data;

	rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	
	return(0);
}

/*
	Function:	定值上送
	Parameter:
	1.	num
		个数
	2.	enum	GIN_CONTINUE_TYPE	type
		当GIN连续时，PROTOCOL_SETTING_DATA 中的组号条目号仅仅填写第一个即可
	3.	struct 	PROTOCOL_SETTING_DATA	*data
		定值队列	
*/
extern void sys_send_setting
(
	struct		SB_HEAD *sb_head,
	u_short	dev_addr,	
	int		num,
	u_char		rii,
	enum	S_COT_TYPE cot,
	enum	GIN_CONTINUE_TYPE	type,
	enum	KOD_OF_DATA_TYPE	kod,	
	struct 	PROTOCOL_SETTING_DATA	**pp_data,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	i, j, ix, b_ok;
	char	str[32], disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE], ngd, prn_ix, last_item;
	u_char group, last_group, count, item, base_item, bit_byte_num;
	
	if (num == 0) return;

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);

	group=0;
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;

	if (1 == num)	send_buf[ix++] = 0xf4;
	else		send_buf[ix++] = 0xf1;
	
	send_buf[ix++] = rii;
	send_buf[ix++] = 0;

	if (CONTINUE_TYPE == type)
	{
		group = pp_data[0]->group;
		base_item = pp_data[0]->entry;
	}

	ngd = 0;	prn_ix = 0;	
	last_item = 0xff;	count = 0x40;	last_group = 0xff;
	
	bit_byte_num=0;
	for (i = 0; i < num; i++)
	{
		if (CONTINUE_TYPE == type)	item = base_item + i;
		else
		{
			group = pp_data[i]->group;
			item = pp_data[i]->entry;
		}
		
		send_buf[ix++] = group;
		send_buf[ix++] = item;
		send_buf[ix++] = kod;
		
		if (KOD_OF_ACTUAL_VALUE_TYPE == kod)
		{
			if (PE_ASCII_TYPE == pp_data[i]->type)
			{
				send_buf[ix++] = 0x01;
				send_buf[ix++] = strlen(pp_data[i]->data.actual_value.str);
				send_buf[ix++] = 0x01;
				memcpy(&send_buf[ix], pp_data[i]->data.actual_value.str, strlen(pp_data[i]->data.actual_value.str));
				ix += strlen(pp_data[i]->data.actual_value.str);
			}
			else if (PE_BIT_STRING_TYPE == pp_data[i]->type)
			{
				bit_byte_num = (pp_data[i]->data.actual_value.bit_string.num / 8) + (pp_data[i]->data.actual_value.bit_string.num % 8 ? 1 : 0);
				send_buf[ix++] = 0x02;
				send_buf[ix++] = pp_data[i]->data.actual_value.bit_string.num;
				send_buf[ix++] = 0x01;
				memcpy(&send_buf[ix], pp_data[i]->data.actual_value.bit_string.data, bit_byte_num);
				ix += bit_byte_num;
			}
			else if (pp_data[i]->type >= PE_UINT8_TYPE && pp_data[i]->type <= PE_UINT32_TYPE)
			{
				send_buf[ix++] = 0x03;
				if (PE_UINT8_TYPE == pp_data[i]->type)
				{
					send_buf[ix++] = 0x01;
					send_buf[ix++] = 0x01;
					send_buf[ix++] = LSB(pp_data[i]->data.actual_value.ui_value);
				}
				else if (PE_UINT16_TYPE == pp_data[i]->type)
				{
					send_buf[ix++] = 0x02;
					send_buf[ix++] = 0x01;
					send_buf[ix++] = LSB(pp_data[i]->data.actual_value.ui_value);
					send_buf[ix++] = MSB(pp_data[i]->data.actual_value.ui_value);				
				}
				else
				{
					send_buf[ix++] = 0x04;
					send_buf[ix++] = 0x01;
					send_buf[ix++] = LSB(LSW(pp_data[i]->data.actual_value.ui_value));
					send_buf[ix++] = MSB(LSW(pp_data[i]->data.actual_value.ui_value));
					send_buf[ix++] = LSB(MSW(pp_data[i]->data.actual_value.ui_value));
					send_buf[ix++] = MSB(MSW(pp_data[i]->data.actual_value.ui_value));
				}
			}
			else if (pp_data[i]->type >= PE_INT8_TYPE && pp_data[i]->type <= PE_INT32_TYPE)
			{
				send_buf[ix++] = 0x04;
				if (PE_INT8_TYPE == pp_data[i]->type)
				{
					send_buf[ix++] = 0x01;
					send_buf[ix++] = 0x01;
					send_buf[ix++] = LSB(pp_data[i]->data.actual_value.i_value);
				}
				else if (PE_INT16_TYPE == pp_data[i]->type)
				{
					send_buf[ix++] = 0x02;
					send_buf[ix++] = 0x01;
					send_buf[ix++] = LSB(pp_data[i]->data.actual_value.i_value);
					send_buf[ix++] = MSB(pp_data[i]->data.actual_value.i_value);				
				}
				else
				{
					send_buf[ix++] = 0x04;
					send_buf[ix++] = 0x01;
					send_buf[ix++] = LSB(LSW(pp_data[i]->data.actual_value.i_value));
					send_buf[ix++] = MSB(LSW(pp_data[i]->data.actual_value.i_value));
					send_buf[ix++] = LSB(MSW(pp_data[i]->data.actual_value.i_value));
					send_buf[ix++] = MSB(MSW(pp_data[i]->data.actual_value.i_value));
				}
			}
			else
			{
				send_buf[ix++] = 0x07;
				send_buf[ix++] = 0x04;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.actual_value.f_value)[3];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.actual_value.f_value)[2];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.actual_value.f_value)[1];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.actual_value.f_value)[0];
			}
		}
		else if (KOD_OF_RANGE_TYPE == kod)
		{
			if (PE_FLOAT_TYPE == pp_data[i]->type)
			{
				send_buf[ix++] = 0x07;
				send_buf[ix++] = 0x04;
				send_buf[ix++] = 0x03;
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[0])[3];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[0])[2];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[0])[1];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[0])[0];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[1])[3];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[1])[2];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[1])[1];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[1])[0];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[2])[3];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[2])[2];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[2])[1];
				send_buf[ix++] = ((u_char *)&pp_data[i]->data.range.f_value[2])[0];								
			}
			else
			{
				send_buf[ix++] = 0x03;
				send_buf[ix++] = 0x02;
				send_buf[ix++] = 0x03;
				send_buf[ix++] = LSB (pp_data[i]->data.range.i_value[0]);
				send_buf[ix++] = MSB (pp_data[i]->data.range.i_value[0]);
				send_buf[ix++] = LSB (pp_data[i]->data.range.i_value[1]);
				send_buf[ix++] = MSB (pp_data[i]->data.range.i_value[1]);
				send_buf[ix++] = LSB (pp_data[i]->data.range.i_value[2]);
				send_buf[ix++] = MSB (pp_data[i]->data.range.i_value[2]);
			}
			
		}
		else if (KOD_OF_PRECISION_TYPE == kod)
		{
			send_buf[ix++] = 0x03;
			send_buf[ix++] = 0x01;
			send_buf[ix++] = 0x02;
			send_buf[ix++] = pp_data[i]->data.precision[0];
			send_buf[ix++] = pp_data[i]->data.precision[1];
		}
		else if (KOD_OF_DIMENSION_TYPE == kod)
		{
			send_buf[ix++] = 0x01;
			send_buf[ix++] = strlen (pp_data[i]->data.dimension);
			send_buf[ix++] = 0x01;
			memcpy (&send_buf[ix], pp_data[i]->data.dimension, strlen (pp_data[i]->data.dimension));
			ix += strlen (pp_data[i]->data.dimension);
		}
		else if (KOD_OF_DESCRIPTION_TYPE == kod)
		{
			send_buf[ix++] = 0x01;
			send_buf[ix++] = strlen (pp_data[i]->data.description);
			send_buf[ix++] = 0x01;
			memcpy (&send_buf[ix], pp_data[i]->data.description, strlen (pp_data[i]->data.description));
			ix += strlen (pp_data[i]->data.description);
		}
		else
		{
			if (sys_language_flag)
				sys_disp_data (watch_type, watch_no, kod, "*unknown KOD, discard", CM_NO);
			else
				sys_disp_data (watch_type, watch_no, kod, "*未知KOD，无法上送", CM_NO);
			return;
		}
	
		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (prn_ix == 0)
			{
				if (sys_language_flag)
				{
					sprintf (disp_str, "IEC(%d)Input=>", dev_addr);
					sprintf (disp_str + strlen (disp_str), "Setting");
					sprintf (disp_str + strlen (disp_str), " :group%d", group);
					sprintf (disp_str + strlen (disp_str), "_entry%02d", item);
					sprintf (disp_str + strlen (disp_str), "_kod%02d", kod);
				}
				else
				{
					sprintf (disp_str, "装置(%d)输出=>", dev_addr);
					sprintf (disp_str + strlen (disp_str), "定值");
					sprintf (disp_str + strlen (disp_str), " :组号%d", group);
					sprintf (disp_str + strlen (disp_str), "_条目号%02d", item);
					sprintf (disp_str + strlen (disp_str), "_描述类别%02d", kod);
				}
			}
			else
			{
				b_ok = CM_NO;
				if (group != last_group)
				{
					b_ok = CM_YES;
					if (sys_language_flag)
						sprintf (str, "group%d_", group);
					else
						sprintf (str, "组号%d_", group);
					strcat(disp_str, str);
				}
				
				if (item != (last_item + 1) || b_ok)
				{
					if (sys_language_flag)	sprintf (str, "entry%d=", item);
					else				sprintf (str, "条目%d=", item);
					strcat(disp_str, str);
				}
			}
			
			if (KOD_OF_ACTUAL_VALUE_TYPE == kod)
			{
				if (PE_ASCII_TYPE == pp_data[i]->type)
				{
					strcat(disp_str, pp_data[i]->data.actual_value.str);
				}
				else if (pp_data[i]->type >= PE_INT8_TYPE && pp_data[i]->type <= PE_INT32_TYPE)
				{
					sprintf(disp_str + strlen(disp_str), "%d", pp_data[i]->data.actual_value.i_value);
				}
				else if (pp_data[i]->type >= PE_UINT8_TYPE && pp_data[i]->type <= PE_UINT32_TYPE)
				{
					sprintf(disp_str + strlen(disp_str), "%u", pp_data[i]->data.actual_value.ui_value);
				}
				else if (PE_BIT_STRING_TYPE == pp_data[i]->type)
				{
					for (j = 0; j < bit_byte_num; j++)
					{
						sprintf(disp_str + strlen(disp_str), "%x", pp_data[i]->data.actual_value.bit_string.data[j]);
					}
				}
				else
				{
					sprintf(disp_str + strlen(disp_str), "%f", pp_data[i]->data.actual_value.f_value);
				}
			}
			else if (KOD_OF_RANGE_TYPE == kod)
			{
				if (PE_FLOAT_TYPE == pp_data[i]->type)
				{
					sprintf
					(
						disp_str + strlen (disp_str),
						"Min:%f_Max:%f_Step:%f",
						pp_data[i]->data.range.f_value[0],
						pp_data[i]->data.range.f_value[1],
						pp_data[i]->data.range.f_value[2]
					);
				}
				else
				{
					sprintf
					(
						disp_str + strlen (disp_str),
						"Min:%d_Max:%d_Step:%d",
						pp_data[i]->data.range.i_value[0],
						pp_data[i]->data.range.i_value[1],
						pp_data[i]->data.range.i_value[2]
					);
				}
			}
			else if (KOD_OF_PRECISION_TYPE == kod)
			{
				sprintf
				(
					disp_str + strlen (disp_str),
					"PointBefore:%d, PointAfter:%d",
					pp_data[i]->data.precision[0],
					pp_data[i]->data.precision[1]
				);
			}
			else if (KOD_OF_DIMENSION_TYPE == kod)
			{
				sprintf
				(
					disp_str + strlen (disp_str),
					"Dimension:%s",
					pp_data[i]->data.dimension
				);
			}
			else if (KOD_OF_DESCRIPTION_TYPE == kod)
			{
				sprintf
				(
					disp_str + strlen (disp_str),
					"Description:%s",
					pp_data[i]->data.description
				);
			}
			else
			{
				if (sys_language_flag)
					sys_disp_data (watch_type, watch_no, kod, "*unknown KOD, discard", CM_NO);
				else
					sys_disp_data (watch_type, watch_no, kod, "*未知KOD，无法上送", CM_NO);
				return;
			}

			prn_ix++;
			if (prn_ix % 10)	strcat(disp_str, ",");
			else			strcat(disp_str, "; ");
			
			if (strlen(disp_str) > 97)
			{
			/*	debug
				SYS_DELAY_TASK_FOR_WATCH_INFOR (watch_type, watch_no, 5);
			*/	
				prn_ix = 0;
			/*	debug
				sys_disp_str(watch_type, watch_no, (const char *)disp_str);	
			*/
			}
		}

		last_item = item;	ngd++;	last_group = group;
		if(ix >= (200 + 16)) 
		{
			count = (~count) & 0x40;
		    	ngd |= count; 
		    	if (i < (num - 1))  ngd |= 0x80;	 /* 表示后面还有 */
		    	send_buf[23] = ngd;
			rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
			ix = 24;	ngd = 0;			
		}

	}
/*
	debug
	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (prn_ix) sys_disp_str(watch_type, watch_no, (const char *)disp_str);
		
	}
*/
	
	if (ix > 24)
	{
		count = (~count) & 0x40;	ngd |= count; 
	    	send_buf[23] = ngd;
		rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	}
	
}

/*模拟量上送*/
extern void sys_send_analog
(
	struct		SB_HEAD *sb_head,
	u_short	dev_addr,	
	int		num,/*个数*/
	u_char		rii,
	enum	S_COT_TYPE cot,
	enum	GIN_CONTINUE_TYPE	type, /*当GIN连续时，PROTOCOL_SETTING_DATA 中的组号条目号仅仅填写第一个即可*/
	struct 	PROTOCOL_SETTING_DATA	*data, /*保护模拟量队列*/	
	u_char		watch_type,
	u_char		watch_no
)
{
	int	i, ix, b_ok;
	char	str[20], disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE], ngd, prn_ix, last_item;
	u_char group, last_group, count, item, base_item;
	
	if (num == 0) return;

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);

	group=0;
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xf4;

	if (1 == num)	send_buf[ix++] = 0xf4;
	else		send_buf[ix++] = 0xf1;
	
	send_buf[ix++] = rii;
	send_buf[ix++] = 0;

	if (CONTINUE_TYPE == type)
	{
		group = data[0].group;
		base_item = data[0].entry;
	}

	ngd = 0;	prn_ix = 0;	
	last_item = 0xff;	count = 0x40;	last_group = 0xff;
	
	for (i = 0; i < num; i++)
	{
		if (CONTINUE_TYPE == type)	item = base_item + i;
		else
		{
			group = data[i].group;
			item = data[i].entry;
		}
		
		send_buf[ix++] = group;
		send_buf[ix++] = item;
		send_buf[ix++] = 0x01;
		
		if (data[i].type >= PE_UINT8_TYPE && data[i].type <= PE_UINT32_TYPE)
		{
			send_buf[ix++] = 0x03;
			if (PE_UINT8_TYPE == data[i].type)
			{
				send_buf[ix++] = 0x01;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = LSB(data[i].data.actual_value.ui_value);
			}
			else if (PE_UINT16_TYPE == data[i].type)
			{
				send_buf[ix++] = 0x02;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = LSB(data[i].data.actual_value.ui_value);
				send_buf[ix++] = MSB(data[i].data.actual_value.ui_value);				
			}
			else
			{
				send_buf[ix++] = 0x04;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = LSB(LSW(data[i].data.actual_value.ui_value));
				send_buf[ix++] = MSB(LSW(data[i].data.actual_value.ui_value));
				send_buf[ix++] = LSB(MSW(data[i].data.actual_value.ui_value));
				send_buf[ix++] = MSB(MSW(data[i].data.actual_value.ui_value));
			}
		}
		else if (data[i].type >= PE_INT8_TYPE && data[i].type <= PE_INT32_TYPE)
		{
			send_buf[ix++] = 0x04;
			if (PE_INT8_TYPE == data[i].type)
			{
				send_buf[ix++] = 0x01;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = LSB(data[i].data.actual_value.i_value);
			}
			else if (PE_INT16_TYPE == data[i].type)
			{
				send_buf[ix++] = 0x02;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = LSB(data[i].data.actual_value.i_value);
				send_buf[ix++] = MSB(data[i].data.actual_value.i_value);				
			}
			else
			{
				send_buf[ix++] = 0x04;
				send_buf[ix++] = 0x01;
				send_buf[ix++] = LSB(LSW(data[i].data.actual_value.i_value));
				send_buf[ix++] = MSB(LSW(data[i].data.actual_value.i_value));
				send_buf[ix++] = LSB(MSW(data[i].data.actual_value.i_value));
				send_buf[ix++] = MSB(MSW(data[i].data.actual_value.i_value));
			}
		}
		else
		{
			send_buf[ix++] = 0x07;
			send_buf[ix++] = 0x04;
			send_buf[ix++] = 0x01;
			send_buf[ix++] = ((u_char *)&data[i].data.actual_value.f_value)[3];
			send_buf[ix++] = ((u_char *)&data[i].data.actual_value.f_value)[2];
			send_buf[ix++] = ((u_char *)&data[i].data.actual_value.f_value)[1];
			send_buf[ix++] = ((u_char *)&data[i].data.actual_value.f_value)[0];
		}
	
		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (prn_ix == 0)
			{
				if (sys_language_flag)
				{
					sprintf (disp_str, "IED(%d)Input=>", dev_addr);
					sprintf (disp_str + strlen(disp_str), "Measurement");
					sprintf (disp_str + strlen(disp_str), " :group%d", group);
					sprintf (disp_str + strlen(disp_str), "_entry%02d", item);
				}
				else
				{
					sprintf (disp_str, "装置(%d)输出=>", dev_addr);
					sprintf (disp_str + strlen(disp_str), "保护测量值");
					sprintf (disp_str + strlen(disp_str), " :组号%d", group);
					sprintf (disp_str + strlen(disp_str), "_条目号%02d", item);
				}
			}
			else
			{
				b_ok = CM_NO;
				if (group != last_group)
				{
					b_ok = CM_YES;
					if (sys_language_flag)	sprintf (str, "group%d_", group);
					else				sprintf (str, "组号%d_", group);
					strcat(disp_str, str);
				}
				
				if (item != (last_item + 1) || b_ok)
				{
					if (sys_language_flag)	sprintf (str, "entry%d=", item);
					else				sprintf (str, "条目%d=", item);
					strcat(disp_str, str);
				}
			}
			
			if (data[i].type >= PE_INT8_TYPE && data[i].type <= PE_INT32_TYPE)
			{
				sprintf(disp_str + strlen(disp_str), "%d", data[i].data.actual_value.i_value);
			}
			else if (data[i].type >= PE_UINT8_TYPE && data[i].type <= PE_UINT32_TYPE)
			{
				sprintf(disp_str + strlen(disp_str), "%u", data[i].data.actual_value.ui_value);
			}
			else
			{
				sprintf(disp_str + strlen(disp_str), "%f", data[i].data.actual_value.f_value);
			}

			prn_ix++;
			if (prn_ix % 10)	strcat(disp_str, ",");
			else			strcat(disp_str, "; ");
			
			if (strlen(disp_str) > 97)
			{
				prn_ix = 0;
				sys_disp_str(watch_type, watch_no, (const char *)disp_str);	
			}
		}

		last_item = item;	ngd++;	last_group = group;
		if(ix >= (200 + 16)) 
		{
			count = (~count) & 0x40;
		    	ngd |= count; 
		    	if (i < (num - 1))  ngd |= 0x80;	 /* 表示后面还有 */
		    	send_buf[23] = ngd;
			rdb_proc_dispatch_bottom(sb_head, ix, send_buf);			
			ix = 24;	ngd = 0;			
		}

	}

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{

		if (prn_ix) sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
	
	if (ix > 24)
	{
		count = (~count) & 0x40;	ngd |= count; 
	    	send_buf[23] = ngd;
		rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	}	
}

/* 故障信息上送:包括故障选相、故障测距、最大故障零序电流 */
extern void sys_send_fault_data
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr,
	struct		PROTOCOL_FAULT_DATA	*data,
	enum	S_COT_TYPE cot,
	u_char		watch_type,
	u_char		watch_no	
)
{
	int	i, ix;
	char	str[128], disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_NO);

	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;
	send_buf[ix++] = 0xf4;
	send_buf[ix++] = 0x00;
	send_buf[ix++] = 0x01;
	
	send_buf[ix++] = data->group;
	send_buf[ix++] = data->entry;
	send_buf[ix++] = 0x01;
	
	if (FAULT_PHASE == data->interface_id)
	{
		send_buf[ix++] = 23;
		send_buf[ix++] = 19;
		send_buf[ix++] = 1;
		
		send_buf[ix++] = 1;
		send_buf[ix++] = 1;
		send_buf[ix++] = 1;
		if (A_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase A");
			else				sprintf (str, "A相");
			send_buf[ix++] = 0x01;
		}
		else if (B_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase B");
			else				sprintf (str, "B相");
			send_buf[ix++] = 0x02;
		}
		else if (C_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase C");
			else				sprintf (str, "C相");
			send_buf[ix++] = 0x04;
		}
		else if (AB_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase AB");
			else				sprintf (str, "AB相");
			send_buf[ix++] = 0x03;
		}
		else if (BC_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase BC");
			else				sprintf (str, "BC相");
			send_buf[ix++] = 0x06;
		}						
		else if (CA_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase CA");
			else				sprintf (str, "CA相");
			send_buf[ix++] = 0x05;
		}
		else if (ABC_PHASE == data->fault_para.fault_phase)
		{
			if (sys_language_flag)	sprintf (str, "phase ABC");
			else				sprintf (str, "ABC相");
			send_buf[ix++] = 0x07;
		}
		else
		{
			if (sys_language_flag)
				sys_disp_str (watch_type, watch_no, "fault phase is unknown, not input db");
			else
				sys_disp_str (watch_type, watch_no, "上送选相未知, 不上送");
			return;
		}
	
		send_buf[ix++] = 14;
		send_buf[ix++] = 7;
		send_buf[ix++] = 1;

		send_buf[ix++] = LSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = MSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = data->t.minute;
		send_buf[ix++] = data->t.hour;
		send_buf[ix++] = data->t.day;
		send_buf[ix++] = data->t.month;
		send_buf[ix++] = data->t.year - 2000u;
		
		send_buf[ix++] = 3;
		send_buf[ix++] = 2;
		send_buf[ix++] = 1;
		send_buf[ix++] = LSB(data->fan[0]);
		send_buf[ix++] = MSB(data->fan[0]);
		
		if (sys_language_flag)
		{
			sprintf
			(
				disp_str, " *IED(%d) group(%d) entry(%d) fault phase===>", 
				dev_addr, data->group, data->entry
			);			
		}
		else
		{
			sprintf
			(
				disp_str, " *装置(%d)组号(%d)条目号(%d)上送故障选相===>", 
				dev_addr, data->group, data->entry
			);
		}
		strcat (disp_str, str);	

	}
	else if (FAULT_DISTANCE == data->interface_id)
	{
		send_buf[ix++] = 23;
		send_buf[ix++] = 22;
		send_buf[ix++] = 1;
	
		send_buf[ix++] = 7;
		send_buf[ix++] = 4;
		send_buf[ix++] = 1;
		send_buf[ix++] = ((u_char *)&data->fault_para.fault_distance)[3];
		send_buf[ix++] = ((u_char *)&data->fault_para.fault_distance)[2];
		send_buf[ix++] = ((u_char *)&data->fault_para.fault_distance)[1];
		send_buf[ix++] = ((u_char *)&data->fault_para.fault_distance)[0];
	
		send_buf[ix++] = 14;
		send_buf[ix++] = 7;
		send_buf[ix++] = 1;
	
		send_buf[ix++] = LSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = MSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = data->t.minute;
		send_buf[ix++] = data->t.hour;
		send_buf[ix++] = data->t.day;
		send_buf[ix++] = data->t.month;
		send_buf[ix++] = data->t.year - 2000u;

		send_buf[ix++] = 3;
		send_buf[ix++] = 2;
		send_buf[ix++] = 1;
		send_buf[ix++] = LSB(data->fan[0]);
		send_buf[ix++] = MSB(data->fan[0]);
		
		if (sys_language_flag)
		{
			sprintf
			(
				disp_str, 
				" *IED(%d) group(%d) entry(%d) fault distance===>%f", 
				dev_addr, data->group, data->entry, 
				data->fault_para.fault_distance
			);			
		}
		else
		{
			sprintf
			(
				disp_str, 
				" *装置(%d)组号(%d)条目号(%d)上送故障测距===>%f", 
				dev_addr, data->group, data->entry, 
				data->fault_para.fault_distance
			);
		}
	}
	else if (FAULT_MAX_ZERO_CURRENT == data->interface_id)
	{
		send_buf[ix++] = 205;
		send_buf[ix++] = 15;
		send_buf[ix++] = 1;
	
		send_buf[ix++] = ((u_char *)&data->fault_para.max_zero_current)[3];
		send_buf[ix++] = ((u_char *)&data->fault_para.max_zero_current)[2];
		send_buf[ix++] = ((u_char *)&data->fault_para.max_zero_current)[1];
		send_buf[ix++] = ((u_char *)&data->fault_para.max_zero_current)[0];
	
		send_buf[ix++] = 00;
		send_buf[ix++] = 00;
	
		send_buf[ix++] = LSB(data->fan[0]);
		send_buf[ix++] = MSB(data->fan[0]);
		
		send_buf[ix++] = LSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = MSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = data->t.minute;
		send_buf[ix++] = data->t.hour;
		send_buf[ix++] = data->t.day;
		send_buf[ix++] = data->t.month;
		send_buf[ix++] = data->t.year - 2000u;
		
		if (sys_language_flag)
		{
			sprintf
			(
				disp_str, " *IED(%d) group(%d) entry(%d) MaxZeroFaultCurrent===>%f", 
				dev_addr, data->group, data->entry,
				data->fault_para.max_zero_current
			);			
		}
		else
		{
			sprintf
			(
				disp_str, " *装置(%d)组号(%d)条目号(%d)上送最大零序电流===>%f", 
				dev_addr, data->group, data->entry,
				data->fault_para.max_zero_current
			);
		}
	}
	else if (FAULT_TABLE == data->interface_id)
	{
		send_buf[ix++] = 23;
		send_buf[ix++] = 22 + data->fan_num * 2;
		send_buf[ix++] = 1;

		send_buf[ix++] = 14;
		send_buf[ix++] = 7;
		send_buf[ix++] = 1;
		
		send_buf[ix++] = LSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = MSB(data->t.second * 1000u + data->t.msecond);
		send_buf[ix++] = data->t.minute;
		send_buf[ix++] = data->t.hour;
		send_buf[ix++] = data->t.day;
		send_buf[ix++] = data->t.month;
		send_buf[ix++] = data->t.year - 2000u;

		send_buf[ix++] = 3;
		send_buf[ix++] = 2;
		send_buf[ix++] = 1;
		send_buf[ix++] = LSB (data->nof);
		send_buf[ix++] = MSB (data->nof);

		send_buf[ix++] = 3;
		send_buf[ix++] = 2;
		send_buf[ix++] = data->fan_num;

		for (i = 0; i < data->fan_num; i++)
		{
			send_buf[ix++] = LSB (data->fan[i]);
			send_buf[ix++] = MSB (data->fan[i]);
		}
		send_buf[ix++] = 2;
		send_buf[ix++] = 1;
		send_buf[ix++] = 1;
		send_buf[ix++] = 0;

		if (sys_language_flag)
		{
			sprintf
			(
				disp_str, " *IED(%d) group(%d) entry(%d) fault table===>NOF = %d", 
				dev_addr, data->group, data->entry, data->nof
			);			
		}
		else
		{
			sprintf
			(
				disp_str, " *装置(%d)组号(%d)条目号(%d)上送故障列表===>NOF = %d", 
				dev_addr, data->group, data->entry, data->nof
			);
		}
	}
	else
	{
		if (sys_language_flag)
			sys_disp_str(watch_type, watch_no, "fault type unsupported, not input db");
		else
			sys_disp_str(watch_type, watch_no, "故障类别不支持, 无法上送");
		return;
	}
	rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
	
	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
		{
			sprintf
			(
				str, "   Time:%02dYear %02dMonth %02dDay %02dHour %02dMinute %uMillisecond", 
				data->t.year,
				data->t.month,
				data->t.day,
				data->t.hour,
				data->t.minute,
				data->t.second * 1000u + data->t.msecond
			);			
		}
		else
		{
			sprintf
			(
				str, "   时间:%02d年%02d月%02d日%02d时%02d分%u毫秒", 
				data->t.year,
				data->t.month,
				data->t.day,
				data->t.hour,
				data->t.minute,
				data->t.second * 1000u + data->t.msecond
			);
		}
		strcat(disp_str, str);
		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
}
/* 波形文件上送 */
extern int sys_send_wave
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr,			
	struct 	PROTOCOL_WAVE_DATA	*data 
)
{
	char	dest_hdr_file[48],   dest_cfg_file[48],   dest_dat_file[48];
	char	source_hdr_file[48], source_cfg_file[48], source_dat_file[48];
	char	cmd[128];
	struct WAVE_REPORT report;

	report.fan_num	= 1;	
	report.nof		= data->NOF;
	report.dev_addr 	= dev_addr;
	memcpy(&report.time, &data->t, sizeof(struct SYS_TIME));
	
	sprintf(source_hdr_file, "%s.hdr", data->source_file_path);
	sprintf(source_cfg_file, "%s.cfg", data->source_file_path);
	sprintf(source_dat_file, "%s.dat", data->source_file_path);

	sprintf(dest_hdr_file, "%s_%d.hdr", data->dest_file_path, data->NOF);
	sprintf(dest_cfg_file, "%s_%d.cfg", data->dest_file_path, data->NOF);
	sprintf(dest_dat_file, "%s_%d.dat", data->dest_file_path, data->NOF);
                                                                      
//	copy(source_hdr_file, dest_hdr_file);
//	copy(source_cfg_file, dest_cfg_file);
//	copy(source_dat_file, dest_dat_file);
	sprintf(cmd, "cp %s %s", source_hdr_file, dest_hdr_file);
	system(cmd);
	sprintf(cmd, "cp %s %s", source_cfg_file, dest_cfg_file);
	system(cmd);
	sprintf(cmd, "cp %s %s", source_dat_file, dest_dat_file);
	system(cmd);
	
//	sys_remove(source_hdr_file);
//	sys_remove(source_cfg_file);
//	sys_remove(source_dat_file);
	remove(source_hdr_file);
	remove(source_cfg_file);
	remove(source_dat_file);
	
	return CM_OK;
//	
//	if	(
//			mdl_htdb_itf_save_wavefile
//			(
//				sb_head->source_app_id, 
//				sb_head->source_task_id,
//				1,
//				dest_hdr_file,
//				dest_cfg_file,
//				dest_dat_file,
//				&report
//			) != CM_ERROR
//		)
//	{
//		return CM_OK;
//	}
//	return CM_ERROR;	
	
}

/*---------------------------对上调度调用模块---------------------------------------*/

/*
	对上规约调用此模块向数据库发送遥控报文
	RETURN: 返回包装报文长度
*/
extern	int sys_dispatch_top_yk
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr,
	struct 	PROTOCOL_YK_DATA *data,
	u_char		*p_ret,	/*返回包装报文头指针, 用于规约模块中反校校验*/
	u_char		watch_type,
	u_char		watch_no
)
{
	int	ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE], str[32];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
		{
			sprintf (disp_str, "remote telecontrol LED(%d) => *Control", dev_addr);
			sprintf (disp_str + strlen(disp_str), " : group%d",  data->group);
			sprintf (disp_str + strlen(disp_str), "_entry%02d=", data->entry);			
		}
		else
		{
			sprintf (disp_str, "调度对装置(%d)输出=>*遥控", dev_addr);
			sprintf (disp_str + strlen(disp_str), " : 组号%d",  data->group);
			sprintf (disp_str + strlen(disp_str), "_条目%02d=", data->entry);
		}

		if (0x02 == data->dpi)
		{
			if (sys_language_flag)	sprintf (str, "ON");
			else				sprintf (str, "合");
		}
		else if (0x01 == data->dpi)
		{
			if (sys_language_flag)	sprintf (str, "OFF");
			else				sprintf (str, "分");
		}
		else
		{
			if (sys_language_flag)	sprintf (str, "state unknown");
			else				sprintf (str, "状态未知");
		}
		strcat(disp_str, str);

		if (CTRL_SEL_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", select");
			else				sprintf (str, ", 选择");
		}
		else if (CTRL_EXE_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", execute");
			else				sprintf (str, ", 执行");
		}
		else if (CTRL_CANCEL_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", cancel");
			else				sprintf (str, ", 取消");
		}
		strcat(disp_str, str);
		
		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_YES);
	
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = data->cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;

	switch (data->ctrl_type)
	{
		case CTRL_SEL_TYPE:
			send_buf[ix++] = 0xf9;
			break;
			
		case CTRL_EXE_TYPE:
			send_buf[ix++] = 0xfa;
			break;
			
		case CTRL_CANCEL_TYPE:
			send_buf[ix++] = 0xfb;
			break;
			
		default:
			if (sys_language_flag)
				sys_disp_str(watch_type, watch_no, " *control type is not correct");
			else
				sys_disp_str(watch_type, watch_no, " *遥控类型不对");
			return 0;
	}
	
	send_buf[ix++] = data->rii;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = data->group;
	send_buf[ix++] = data->entry;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = 0x09;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = data->dpi;
	rdb_proc_dispatch_top(sb_head, 0, ix, send_buf);
	memcpy(p_ret, send_buf, ix);
	return ix;
}


/* 对上规约向数据库发送复归命令 */
extern	void sys_dispatch_top_reset
(
	struct 	SB_HEAD *sb_head,
	struct 	PROTOCOL_RESET_DATA *data,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
		{
			sprintf (disp_str, "remote to substation input => *reset");
			sprintf (disp_str + strlen(disp_str), " : Function%d",  data->fun);
			sprintf (disp_str + strlen(disp_str), "_Inf%02d", data->inf);
			sprintf (disp_str + strlen(disp_str), "_DCO%02d=", data->dco);
			sprintf (disp_str + strlen(disp_str), "_RII%02d=", data->rii);			
		}
		else
		{
			sprintf (disp_str, "调度对全站输出=>*复归");
			sprintf (disp_str + strlen(disp_str), " : 功能码%d",  data->fun);
			sprintf (disp_str + strlen(disp_str), "_信息码%02d", data->inf);
			sprintf (disp_str + strlen(disp_str), "_DCO控制命令%02d=", data->dco);
			sprintf (disp_str + strlen(disp_str), "_RII返回标示%02d=", data->rii);
		}

		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, 0xffff, CM_YES);
	
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x14;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = data->cot;
	send_buf[ix++] = 0xff;
	send_buf[ix++] = data->fun;
	send_buf[ix++] = data->inf;
	send_buf[ix++] = data->dco;
	send_buf[ix++] = data->rii;
	rdb_proc_dispatch_top(sb_head, 0, ix, send_buf);
}

/* 对上规约向数据库发送设点命令命令 */
extern	int sys_dispatch_top_yt
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr ,
	struct 	PROTOCOL_YT_DATA *data,
	u_char		*p_ret ,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	i, ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE], str[32];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
		{
			sprintf (disp_str, "Remote To IED(%d)Input => *Set Command", dev_addr);
			sprintf (disp_str + strlen(disp_str), " : group%d",  data->group);
			sprintf (disp_str + strlen(disp_str), "_entry%02d", data->entry);
			sprintf (disp_str + strlen(disp_str), "_cot%02d", data->cot);			
		}
		else
		{
			sprintf (disp_str, "调度对装置(%d)输出=>*设点命令", dev_addr);
			sprintf (disp_str + strlen(disp_str), " : 组号%d",  data->group);
			sprintf (disp_str + strlen(disp_str), "_条目号%02d", data->entry);
			sprintf (disp_str + strlen(disp_str), "_传送原因%02d", data->cot);
		}

		if (CTRL_SEL_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", select");
			else				sprintf (str, ", 选择");
		}
		else if (CTRL_EXE_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", execute");
			else				sprintf (str, ", 执行");
		}
		else if (CTRL_CANCEL_TYPE == data->ctrl_type)
		{
			if (sys_language_flag)	sprintf (str, ", cancel");
			else				sprintf (str, ", 取消");
		}
		strcat(disp_str, str);
		
		if (data->data_type >= PE_INT8_TYPE && data->data_type <= PE_INT32_TYPE)
		{
			if (sys_language_flag)
				sprintf (str, ", regulation value (integer type) %d", data->input.i_value);
			else
				sprintf (str, ", 遥调数值(有符号整数)%d", data->input.i_value);
		}		
		else if (data->data_type >= PE_UINT8_TYPE && data->data_type <= PE_UINT32_TYPE)
		{
			if (sys_language_flag)
				sprintf (str, ", regulation value (unsigned integer type) %d", data->input.ui_value);
			else
				sprintf (str, ", 遥调数值(无符号整数)%d", data->input.ui_value);
		}
		else if (PE_FLOAT_TYPE == data->data_type)
		{
			if (sys_language_flag)
				sprintf (str, ", regulation value (float type)%f", data->input.f_value);
			else
				sprintf (str, ", 遥调数值(浮点数)%f", data->input.f_value);
		}
		else
		{
			if (sys_language_flag)
				sprintf (str, ", regulation type%d unsupported", data->data_type);
			else
				sprintf (str, ", 遥调类型%d暂不支持", data->data_type);
		}
		strcat(disp_str, str);
		sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_YES);
	
	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = data->cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xfe;

	switch (data->ctrl_type)
	{
		case CTRL_SEL_TYPE:
			send_buf[ix++] = 0xf9;
			break;
			
		case CTRL_EXE_TYPE:
			send_buf[ix++] = 0xfa;
			break;
			
		case CTRL_CANCEL_TYPE:
			send_buf[ix++] = 0xfb;
			break;
			
		default:
			if (sys_language_flag)
				sys_disp_str (watch_type, watch_no, " *regulation type not correct");
			else
				sys_disp_str (watch_type, watch_no, " *遥调类型不对");
			return 0;
	}
	
	send_buf[ix++] = data->rii;
	send_buf[ix++] = 0x01;
	send_buf[ix++] = data->group;
	send_buf[ix++] = data->entry;
	send_buf[ix++] = 0x01;
	if (data->data_type >= PE_INT8_TYPE && data->data_type <= PE_INT32_TYPE)
	{
		send_buf[ix++] = 0x04;
		send_buf[ix++] = data->data_type - PE_INT8_TYPE + 1;
		for (i = 0; i < (data->data_type - PE_INT8_TYPE + 1); i++)
		{
			send_buf[ix++] = data->input.i_value >> (i * 8);
		}
	}
	else if (data->data_type >= PE_UINT8_TYPE && data->data_type <= PE_UINT32_TYPE)
	{
		send_buf[ix++] = 0x03;
		send_buf[ix++] = data->data_type - PE_UINT8_TYPE + 1;
		for (i = 0; i < (data->data_type - PE_UINT8_TYPE + 1); i++)
		{
			send_buf[ix++] = data->input.ui_value >> (i * 8);
		}
	}
	else if (PE_FLOAT_TYPE == data->data_type)
	{
		send_buf[ix++] = 0x07;
		send_buf[ix++] = 0x04;
		send_buf[ix++] = 0x01;
		send_buf[ix++] = ((u_char *)&data->input.f_value)[3];
		send_buf[ix++] = ((u_char *)&data->input.f_value)[2];
		send_buf[ix++] = ((u_char *)&data->input.f_value)[1];
		send_buf[ix++] = ((u_char *)&data->input.f_value)[0];
	}
	else
	{
		if (sys_language_flag)
			sprintf (str, ", regulation type%d unsupported", data->data_type);		
		else
			sprintf (str, ", 遥调类型%d暂不支持", data->data_type);		
		return 0;
	}
	rdb_proc_dispatch_top(sb_head, 0, ix, send_buf);
	memcpy(p_ret, send_buf, ix);
	return ix;
}

/* 对上规约向数据库发送过路命令, 主要用于读定值等通用分类服务命令 */
extern	void sys_dispatch_top_pass
(
	struct 	SB_HEAD *sb_head,
	u_short	dev_addr ,
	u_char		*asdu_send_buf,	/*填写ASDU内容*/
	int		asdu_len,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE];
	struct ASDU_HEAD *asdu_p;

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
			sprintf (disp_str, "remote to IED(%d) input => *passCommand", dev_addr);
		else
			sprintf (disp_str, "调度对装置(%d)输出=>*过路命令", dev_addr);
		sys_disp_buf(watch_type, watch_no, asdu_send_buf, asdu_len, (const char *)disp_str, CM_NO);

		asdu_p = (struct ASDU_HEAD *)asdu_send_buf;
		
		if (sys_language_flag)
		{
			sprintf (disp_str, " *code explained approximately as following: ");
			sprintf (disp_str + strlen(disp_str), "code type%d", asdu_p->asdu_type);
		}
		else
		{
			sprintf (disp_str, " *报文大致解释如下: ");
			sprintf (disp_str + strlen(disp_str), "报文类型%d", asdu_p->asdu_type);
		}
		if (10 == asdu_p->asdu_type || 21 == asdu_p->asdu_type)
		{
			if (sys_language_flag)
				sprintf (disp_str + strlen(disp_str), "_group%d_entry%d", asdu_send_buf[8], asdu_send_buf[9]);
			else
				sprintf (disp_str + strlen(disp_str), "_组号%d_条目号%d", asdu_send_buf[8], asdu_send_buf[9]);
		}
		sys_disp_str (watch_type, watch_no, (const char *)disp_str);
	}

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, NULL, dev_addr, CM_YES);
	
	ix = sizeof(struct EXT_HEAD);
	memcpy(&send_buf[ix], asdu_send_buf, asdu_len);
	ix += asdu_len;
	rdb_proc_dispatch_top(sb_head, 0, ix, send_buf);
}


/* 对下规约向数据库发送过路数据 */
extern	void sys_dispatch_bottom_pass
(
	struct 	SB_HEAD *sb_head,
	struct EXT_HEAD *source_head_p, 
	u_short	dev_addr ,
	u_char		*asdu_send_buf,	/*填写ASDU_HEAD内容*/
	int		asdu_len,
	u_char		watch_type,
	u_char		watch_no
)
{
	int	ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE * 4];
	struct ASDU_HEAD *asdu_p;

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (sys_language_flag)
			sprintf (disp_str, "IED(%d) to db input => *pass data", dev_addr);
		else
			sprintf (disp_str, "装置(%d)对数据库输出=>*过路数据(len=%d)", dev_addr,asdu_len);
		sys_disp_buf(watch_type, watch_no, asdu_send_buf, (asdu_len>20)?20:asdu_len, (const char *)disp_str, CM_NO);

		asdu_p = (struct ASDU_HEAD *)asdu_send_buf;
	
		if (sys_language_flag)
		{
			sprintf (disp_str, " *code explained approximately as following: ");
			sprintf (disp_str + strlen(disp_str), "code type%d", asdu_p->asdu_type);			
		}else
		{
			sprintf (disp_str, " *报文大致解释如下: ");
			sprintf (disp_str + strlen(disp_str), "报文类型%d", asdu_p->asdu_type);
		}
		if (10 == asdu_p->asdu_type || 21 == asdu_p->asdu_type)
		{
			if (sys_language_flag)
				sprintf (disp_str + strlen(disp_str), "_group%d_entry%d", asdu_send_buf[8], asdu_send_buf[9]);			
			else
				sprintf (disp_str + strlen(disp_str), "_组号%d_条目号%d", asdu_send_buf[8], asdu_send_buf[9]);
		}
		sys_disp_str (watch_type, watch_no, (const char *)disp_str);
	}

	sys_fill_ext_head((struct EXT_HEAD *)send_buf, source_head_p, dev_addr, CM_NO);
	
	if (sizeof (struct EXT_HEAD) + asdu_len > sizeof (send_buf))
	{
		if (sys_language_flag)
			sys_disp_data (watch_type, watch_no, asdu_len, "*not input db, asdu len too long", CM_NO);
		else
			sys_disp_data (watch_type, watch_no, asdu_len, "*不入库, ASDU长度太大", CM_NO);
		return;
	}
	
	ix = sizeof(struct EXT_HEAD);
	memcpy(&send_buf[ix], asdu_send_buf, asdu_len);
	ix += asdu_len;
	
	rdb_proc_dispatch_bottom (sb_head, ix, send_buf);
}

/*回复给数据库组标题*/
extern void sys_send_group_desc
(
	struct		SB_HEAD *sb_head,
	struct		EXT_HEAD *ext_head_p,
	u_short	dev_addr,	
	int		num,/*个数*/
	u_char		rii,
	enum	S_COT_TYPE cot,
	struct 	PROTOCOL_GROUP_DESC	*data, /*组标题队列*/	
	u_char		watch_type,
	u_char		watch_no
)
{
	int	i, ix;
	char	disp_str[MAX_DISP_BUFFER_SIZE];
	u_char send_buf[MAX_SEND_BUFFER_SIZE], ngd, prn_ix;
	u_char count;
	
	sys_fill_ext_head((struct EXT_HEAD *)send_buf, ext_head_p, dev_addr, CM_NO);

	ix = sizeof(struct EXT_HEAD);

	send_buf[ix++] = 0x0a;
	send_buf[ix++] = 0x81;
	send_buf[ix++] = cot;
	send_buf[ix++] = LSB(dev_addr);
	send_buf[ix++] = 0xf4;
	send_buf[ix++] = 0xf0;
	
	send_buf[ix++] = rii;
	send_buf[ix++] = 0;

	if (0 == num)
	{
		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (sys_language_flag)
			{
				sprintf (disp_str, "IED(%d) input=>", dev_addr);
				sprintf (disp_str + strlen(disp_str), "null group description");				
			}else
			{
				sprintf (disp_str, "装置(%d)输出=>", dev_addr);
				sprintf (disp_str + strlen(disp_str), "空组标题");
			}
			sys_disp_str(watch_type, watch_no, disp_str);
		}
	}


	ngd = 0;	prn_ix = 0;	count = 0x40;
	for (i = 0; i < num; i++)
	{
		send_buf[ix++] = data[i].group;
		send_buf[ix++] = 0x00;
		send_buf[ix++] = 0x0a;
		
		send_buf[ix++] = 0x01;
		send_buf[ix++] = strlen(data[i].desc);
		send_buf[ix++] = 0x01;
		memcpy(&send_buf[ix], data[i].desc, strlen(data[i].desc));
		ix += strlen(data[i].desc);
	
		if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
		{
			if (prn_ix == 0)
			{
				if (sys_language_flag)
				{
					sprintf (disp_str, "IED(%d) input=>", dev_addr);
					sprintf (disp_str + strlen(disp_str), "group description");					
				}
				else
				{
					sprintf (disp_str, "装置(%d)输出=>", dev_addr);
					sprintf (disp_str + strlen(disp_str), "组标题描述");
				}
			}
			
			if (sys_language_flag)
			{
				sprintf (disp_str + strlen(disp_str), " :group%d", data[i].group);
				sprintf (disp_str + strlen(disp_str), "_description:%s", data[i].desc);				
			}
			else
			{
				sprintf (disp_str + strlen(disp_str), " :组号%d", data[i].group);
				sprintf (disp_str + strlen(disp_str), "_描述:%s", data[i].desc);
			}

			prn_ix++;
			if (prn_ix % 10)	strcat(disp_str, "   ,");
			else			strcat(disp_str, "  ; ");
			
			if (strlen(disp_str) > 97)
			{
				prn_ix = 0;
				sys_disp_str(watch_type, watch_no, (const char *)disp_str);	
			}
		}
		ngd++;
		if(ix >= (200 + 16)) 
		{
			count = (~count) & 0x40;
		    	ngd |= count; 
		    	if (i < (num - 1))  ngd |= 0x80;	 /* 表示后面还有 */
		    	send_buf[23] = ngd;
			rdb_proc_dispatch_bottom(sb_head, ix, send_buf);			
			ix = 24;	ngd = 0;			
		}

	}

	if (CM_OK == sys_can_disp_infor(watch_type, watch_no))
	{
		if (prn_ix) sys_disp_str(watch_type, watch_no, (const char *)disp_str);
	}
	
	if (ix > 24)
	{
		count = (~count) & 0x40;	ngd |= count; 
	}
    	send_buf[23] = ngd;
	rdb_proc_dispatch_bottom(sb_head, ix, send_buf);
}

/*----------------------------------------------------------------------------------*/
extern void	sys_suspend_for_rdb(struct SB_HEAD *sb_head)
{
	u_char	rdb_state;	
	
//	FOREVER
	while(1)
	{
		if (0 == rdb_proc_get_rdb_sta(sb_head, &rdb_state)) 
		{
			if (CM_YES == rdb_state)	
				return;
		}
//		taskDelay(30);
		sleep(1);
	}
}

/*从ASCII码得到十六进制数字*/
extern u_char sys_get_hex(u_char ascii_code)
{
	if (ascii_code >= '0' && ascii_code <= '9')	
		return (ascii_code - '0');
	if (ascii_code >= 'a' && ascii_code <= 'f')
		return (ascii_code - 'a' + 0x0a);
	if (ascii_code >= 'A' && ascii_code <= 'F')
		return (ascii_code - 'A' + 0x0a);
	return 0;
}

/*从ASCII码得到二进制数字*/
extern u_char sys_get_dig_code(u_char asci_code)
{
	return (asci_code - '0');
}

/*从二进制数字得到ASCII码*/
extern u_char sys_get_ascii_code(u_char dig_code)
{
	if (dig_code >= 0x0a && dig_code <= 0x0f)	
		return (dig_code - 0x0a + 'A');	
	return (dig_code + '0');
}

/*BCD和十进制数字转换*/
extern u_char sys_bcd_to_dec(u_char bcd_code)
{
	return ((bcd_code >> 4) * 10 + (bcd_code & 0x0f));
}

/*十进制->BCD*/
extern u_char sys_dec_to_bcd(u_char dec_code)
{
	return (((dec_code / 10) << 4) | (dec_code % 10));
}

/*计算累加和*/
extern u_short sys_calc_short_sum(u_char *p_code, u_short len)
{
	u_short i = 0, sum = 0;
	
	while (i < len)	sum += p_code[i++];
	return sum;
}

extern u_char sys_calc_char_sum(u_char *p_code, u_short len)
{
	u_short i = 0;
	u_char sum = 0;

	while (i < len)	sum += p_code[i++];
	return sum;
}

/*计算异或和*/
extern u_char sys_calc_chk_of_xor(u_char *p_code, u_short len)
{
	u_char  xor = 0;
	u_short i = 0;
	
	while (i < len)	xor ^= p_code[i++];
	return xor;
}

/*计算modbus和*/
extern u_short sys_calc_chk_of_modbus(u_char *p_code, u_short len)
{
	u_short i, j, chk_code = 0xffff, poly = 0xa001;

	for (i = 0; i < len; i++)
	{
		chk_code ^= p_code[i];
		for (j = 0; j < 8; j++)
		{
			if (chk_code & 0x0001)
			{
				chk_code >>= 1;
				chk_code ^= poly;
			}
			else
			{
				chk_code >>= 1;
			}
		}
	}
	return chk_code;
}

/*判断调试工具是否打开本规约的调试开关*/
extern int sys_can_disp_infor(u_char watch_type, u_char watch_no)
{
	return (can_protocol_printf(watch_type, watch_no) == CM_YES ? CM_OK : CM_ERROR);
}

/*判断调试信息是否可以输出*/
extern int sys_can_disp_dbg_infor(u_char watch_type, u_char watch_no, int *p_old_dbg_state)
{
	int	new_dbg_state;
	
	new_dbg_state = sys_can_disp_infor(watch_type, watch_no);
	if (new_dbg_state != *p_old_dbg_state)
	{
		*p_old_dbg_state = new_dbg_state;
		if (CM_OK == new_dbg_state)	return CM_OK;
	}
	return CM_ERROR;
}

extern void sys_disp_str(u_char watch_type, u_char watch_no, const char *out_str)
{
	int  len;

	//if (CM_ERROR == sys_can_disp_infor(watch_type, watch_no))
	//	return;
	
	len = strlen(out_str);
	if (0 == len)
		return;
	protocol_printf(watch_type, watch_no, (const char *)out_str);
}

extern void sys_disp_language_str(u_char watch_type, u_char watch_no, const char *chinese_out_str, const char *english_out_str)
{
	if (sys_language_flag)
	{
		sys_disp_str(watch_type, watch_no, english_out_str);
	}
	else
	{
		sys_disp_str(watch_type, watch_no, chinese_out_str);
	}
}

extern void sys_disp_ip_addr (u_char watch_type, u_char watch_no, char *note, u_int ip_addr)
{
	char	disp_buf[128];
	if (CM_ERROR == sys_can_disp_infor (watch_type, watch_no))
		return;
	sprintf (disp_buf, "%s=%d.%d.%d.%d", note, 
		MSB (MSW (ip_addr)),LSB (MSW (ip_addr)),MSB (LSW (ip_addr)),LSB (LSW (ip_addr)));
	sys_disp_str(watch_type, watch_no, (const char *)disp_buf);
}


extern void sys_disp_data(u_char watch_type, u_char watch_no, int data, const char *note, int b_is_sign)
{
	char    disp_buf[256];
    
	if (CM_ERROR == sys_can_disp_infor(watch_type, watch_no)) return;		
	if (b_is_sign)
	{
		sprintf(disp_buf, "%s=%d", note, data);
	}
	else
	{
		sprintf(disp_buf, "%s=%u", note, data);
	}
	sys_disp_str(watch_type, watch_no, (const char *)disp_buf);
}

//打印内存到16进制,
//返回： 已转字节数
static int mdl_hex_out(unsigned char buf[], int len,unsigned char outStr[],int outLen)
{
	int i;
	unsigned char *pDst;
	unsigned char *pBuf;
	int vldLen = (outLen-2)/ 3 * 3;  //有效长度
	if (buf == NULL || len <= 0) {
		return 0;
	}
	pDst = outStr;
	pBuf = pDst;
	for (i = 0; i<len && (pBuf-pDst)<vldLen; i++)
	{
		unsigned char cT = buf[i];
		unsigned char cT1 = (cT & 0xF0);
		cT1 = (cT1 >> 4);
		if (cT1<10)
		{
			*pBuf = (cT1 + '0');
		}
		else
		{
			*pBuf = (cT1 - 10 + 'A');
		}
		pBuf++;
		cT1 = (cT & 0x0F);
		if (cT1<10)
		{
			*pBuf = (cT1 + '0');
		}
		else
		{
			*pBuf = (cT1 - 10 + 'A');
		}
		pBuf++;
		*pBuf = ' ';
		pBuf++;
	}
	*pBuf = '\n';
	pBuf++;
	*pBuf = 0;
	return i;
}

extern void sys_disp_buf(u_char watch_type, u_char watch_no, u_char *buf, int len, const char *note, int b_disp_asci)
{
	int   iFirst=1;
	char  disp_str[MAX_DISP_BUFFER_SIZE];	
	int outLen=0;
	//if (CM_ERROR == sys_can_disp_infor(watch_type, watch_no))
	//	return;
	while (outLen < len)
	{
		int iHexLen;
		if (iFirst==1)
		{
			iFirst = 0;
			if (note)   
				sprintf(disp_str, "%s : ", note);
			else        
				sprintf(disp_str, "     : ");
			iHexLen = mdl_hex_out(buf + outLen, len - outLen
				,(u_char*)( disp_str + strlen(disp_str)), MAX_DISP_BUFFER_SIZE- strlen(disp_str));
			sys_disp_str(watch_type, watch_no, (const char *)disp_str);
		}
		else
		{
			sprintf(disp_str, "     : ");
			iHexLen = mdl_hex_out(buf + outLen, len - outLen
				, (u_char*)(disp_str + strlen(disp_str)), MAX_DISP_BUFFER_SIZE - strlen(disp_str));
			sys_disp_str(watch_type, watch_no, (const char *)disp_str);
		}
		outLen += iHexLen;
	}
}

extern void sys_disp_language_data(u_char watch_type, u_char watch_no, int data, const char *chinese_note, const char *english_note, int b_is_sign)
{
	if (sys_language_flag)
	{
		sys_disp_data(watch_type, watch_no, data, english_note, b_is_sign);
	}
	else
	{
		sys_disp_data(watch_type, watch_no, data, chinese_note, b_is_sign);		
	}
}

extern void sys_disp_language_buf(u_char watch_type, u_char watch_no, u_char *buf, int len, const char *chinese_note, const char *english_note, int b_disp_asci)
{
	if (sys_language_flag)
	{
		sys_disp_buf(watch_type, watch_no, buf, len, english_note, b_disp_asci);
	}
	else
	{
		sys_disp_buf(watch_type, watch_no, buf, len, chinese_note, b_disp_asci);
	}
}

extern void sys_disp_ini_data_type_array (u_char watch_type, u_char watch_no, 
	int disp_num, u_char *disp_code, 
	enum DATA_TYPE data_type, const char *note)
{
	int	i, i_value;
	float	f_value;
	char	disp_str[MAX_DISP_BUFFER_SIZE], key[16];
	if (CM_ERROR == sys_can_disp_infor(watch_type, watch_no)) 
		return;
	
	if (sys_language_flag)	sprintf (key, " sum");
	else				sprintf (key, "总数");
	
	if (note)	sprintf (disp_str, "%s%s=%d : ", note, key, disp_num);
	else		sprintf (disp_str, "%s=%d : ", key, disp_num);
	
	for (i = 0; i < disp_num; i++)
	{
		if (PE_FLOAT_TYPE == data_type)
		{
			memcpy ((u_char *)&f_value, &disp_code[i * 4], 4);
			sprintf (disp_str + strlen (disp_str), "_%f", f_value);
		}
		else if (PE_INT8_TYPE == data_type || PE_UINT8_TYPE == data_type)
		{
			if (PE_INT8_TYPE == data_type)
				sprintf (disp_str + strlen (disp_str), "_%d", disp_code[i]);
			else
				sprintf (disp_str + strlen (disp_str), "_%u", disp_code[i]);
		}
		else if (PE_INT16_TYPE == data_type || PE_UINT16_TYPE == data_type)
		{
			i_value = (disp_code[i * 2] << 8) | disp_code[i * 2 + 1];
			if (PE_INT16_TYPE == data_type)
				sprintf (disp_str + strlen (disp_str), "_%d", i_value);
			else
				sprintf (disp_str + strlen (disp_str), "_%u", i_value);
		}
		else if (PE_INT32_TYPE == data_type || PE_UINT32_TYPE == data_type)
		{
			i_value = (disp_code[i * 4] << 24) | (disp_code[i * 4 + 1] << 16) |
				 	(disp_code[i * 4 + 2] << 8) | disp_code[i * 4 + 3];
			if (PE_INT16_TYPE == data_type)
				sprintf (disp_str + strlen (disp_str), "_%d", i_value);
			else
				sprintf (disp_str + strlen (disp_str), "_%u", i_value);			
		}
		else
		{
			sprintf (disp_str + strlen (disp_str), "_%u", disp_code[i]);			
		}

		if (strlen(disp_str) > 80)
		{
			sys_disp_str (watch_type, watch_no, (const char *)disp_str);
			sprintf (disp_str, "     : ");
		}
	}
	sys_disp_str (watch_type, watch_no, (const char *)disp_str);
}

//从文件读数据，读到end_name字符出现的位置
static int sys_read_file_cfg(struct SYS_STRSTREAM *strp, char *p_ret, int cfg_max_len, char *end_name)
{
	int b_ret = CM_ERROR;
	int has_read_len = 0, free_len;
	
	while (has_read_len < (cfg_max_len - 16)) 
	{
		free_len = cfg_max_len - 16 - has_read_len;
		if (NULL != fgets(p_ret, free_len, strp->fp))
		{
			if (NULL != strstr(p_ret, end_name))	
				return CM_OK;	/* 找到关键字不再读取 */
			p_ret += strlen(p_ret);
			has_read_len += strlen(p_ret);
			b_ret = CM_OK;
		}
		else
		{
			b_ret = CM_ERROR;
			break;
		}
	}
	return b_ret;
}

extern int sys_search_key_until(struct SYS_STRSTREAM *strp, const char *key)
{
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))
		{
			return CM_ERROR;
		}
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], (char *)key)) break;
	}
	
	return CM_OK;
}

extern char *sys_get_key_str_point(char *src_str, const char *english_key_str, const char *chinese_key_str)
{
	char *p_str, str[256];
	
	if (sys_language_flag) sprintf(str, "%s", english_key_str);
	else                   sprintf(str, "%s", chinese_key_str);

	p_str = strstr(src_str, str);
	if (NULL == p_str) return NULL;
	
	if (sys_language_flag) p_str += strlen(english_key_str);
	else                   p_str += strlen(chinese_key_str);
		
	return p_str;
}
//读设备配置中可变信息到缓存
extern int sys_get_dev_cfg(struct SYS_STRSTREAM *strp, int dev_addr, char *p_ret, int cfg_max_len)
{
	char key[64], *p;
	int  f_pos, ret;
	
	if (NULL == strp->fp) return CM_ERROR;

	f_pos = ftell(strp->fp);
	fseek(strp->fp, 0, SEEK_SET);

	if (sys_language_flag)	sprintf (key, "[IED Info List]");
	else				sprintf (key, "[装置信息]");
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp,&strp->buf[strp->pos], key)) 	break;
	}

	if (sys_language_flag)	sprintf (key, "[IED%d]", dev_addr);
	else				sprintf (key, "[装置%d]", dev_addr);	
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
	}

	if (sys_language_flag)	sprintf (key, "[Configurable Info]");
	else				sprintf (key, "[可变信息]");

	if (CM_ERROR == sys_read_file_cfg(strp, p_ret, cfg_max_len, key))
	{
		fseek(strp->fp, f_pos, SEEK_SET);
		return CM_ERROR;
	}
	
	p = p_ret + strlen(p_ret);
	if (CM_ERROR == sys_read_file_cfg(strp, p, cfg_max_len - strlen(p_ret), "="))
	{
		/* 一个可变相关信息 */
		fseek(strp->fp, f_pos, SEEK_SET);
		return CM_ERROR;
	}
	
	if (sys_language_flag)	sprintf (key, "Number");
	else				sprintf (key, "数目");
	ret = sys_read_ini_int_var (key, p, 0); //读可变信息数目
	
	if (ret != 0)
	{
		/* 多个可变相关信息 */
		if (sys_language_flag)	sprintf (key, "[Configurable Info%d]", ret);
		else				sprintf (key, "[可变信息%d]", ret);
		if (CM_ERROR == sys_read_file_cfg(strp, p_ret + strlen(p_ret), cfg_max_len - strlen(p_ret), key))
		{
			fseek(strp->fp, f_pos, SEEK_SET);
			return CM_ERROR;
		}
		if (CM_ERROR == sys_read_file_cfg(strp, p_ret + strlen(p_ret), cfg_max_len - strlen(p_ret), "}"))
		{
			fseek(strp->fp, f_pos, SEEK_SET);
			return CM_ERROR;
		}
	}
	
	fseek(strp->fp, f_pos, SEEK_SET);
	return CM_OK;
} 
//读入一个串口配置到缓存
extern int sys_get_com_cfg(struct SYS_STRSTREAM *strp, char *p_ret, int cfg_max_len)
{
	char	key[64];
	int 	f_pos;

	if (NULL == strp->fp) return CM_ERROR;
	f_pos = ftell(strp->fp);
	
	if (sys_language_flag)	sprintf (key, "Number of Info Subset");
	else				sprintf (key, "引用表数目");
	
	if (CM_ERROR == sys_read_file_cfg(strp, p_ret, cfg_max_len, key)) 
	{
		fseek(strp->fp, f_pos, SEEK_SET);
		return CM_ERROR;
	}
	fseek(strp->fp, f_pos, SEEK_SET);	
	return CM_OK;
}

static void chg_name_for_language (char *name)
{
	if (!sys_language_flag)	return;
	
	if (0 == strcmp (name, "Setting"))
	{
		strcpy (name, "定值");
	}
	else if (0 == strcmp (name, "Setting Group"))
	{
		strcpy (name, "定值区号");
	}
	else if (0 == strcmp (name, "Alarm"))
	{
		strcpy (name,"运行告警");
	}
	else if (0 == strcmp (name, "Self Check"))
	{
		strcpy (name, "装置自检");
	}
	else if (0 == strcmp (name, "Enabling BI"))
	{
		strcpy (name, "硬压板");
	}
	else if (0 == strcmp (name, "Virtual Enabling BI"))
	{
		strcpy (name, "软压板");
	}
	else if (0 == strcmp (name,"Measurement"))
	{
		strcpy (name, "保护测量");
	}
	else if (0 == strcmp (name, "Metering"))
	{
		strcpy (name, "遥测");
	}
	else if (0 == strcmp (name,"Binary Input"))
	{
		strcpy (name, "遥信");
	}
	else if (0 == strcmp (name,"Operation Element"))
	{
		strcpy (name, "动作元件");
	}
	else if (0 == strcmp (name,"Fault Data"))
	{
		strcpy (name,"故障信息");
	}
	else if (0 == strcmp (name,"Accumulator"))
	{
		strcpy (name, "遥脉");
	}
	else if (0 == strcmp (name, "Tap Position"))
	{
		strcpy (name, "档位");
	}
	else if (0 == strcmp (name, "Control"))
	{
		strcpy (name, "遥控");
	}
	else if (0 == strcmp (name, "Regulation"))
	{
		strcpy (name, "遥调");
	}
	else if (0 == strcmp (name, "Description"))
	{
		strcpy (name, "装置描述");
	}
	else if (0 == strcmp (name, "Parameter"))
	{
		strcpy (name, "装置参数");
	}
	else if (0 == strcmp (name, "Communtication Status"))
	{
		strcpy (name, "特殊遥信");
	}
	else if (0 == strcmp (name, "Disturbance Info List"))
	{
		strcpy (name, "扰动数据说明");
	}
	else if (0 == strcmp (name, "Control Record"))
	{
		strcpy (name, "操作信息");
	}
	else if (0 == strcmp (name, "Manufacture Info"))
	{
		strcpy (name, "制造商专用信息");
	}
	else if (0 == strcmp (name, "EF Prot Measurement"))
	{
		strcpy (name, "接地选线数据");
	}
	else if (0 == strcmp (name, "EF Identifying Trip"))
	{
		strcpy(name,"接地试跳");
	}
	else if (0 == strcmp (name, "Communication Status"))
	{
		strcpy (name, "特殊遥信");
	}	
}

extern int sys_get_dev_group_attr (struct SYS_STRSTREAM *strp, int dev_addr, struct DEVICE_GROUP_ATTR_STRU *p_dev_cfg)
{
	char key[64];
	int  f_pos, ret, grp_ix, no, group, entry;
	
	if (NULL == strp->fp) return CM_ERROR;

	f_pos = ftell(strp->fp);
	fseek(strp->fp, 0, SEEK_SET);

	if (sys_language_flag)	sprintf (key, "[IED Info List]");
	else				sprintf (key, "[装置信息]");
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp,&strp->buf[strp->pos], key)) 	break;
	}

	if (sys_language_flag)	sprintf (key, "[IED%d]", dev_addr);
	else				sprintf (key, "[装置%d]", dev_addr);	
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
	}

	if (sys_language_flag)	sprintf (key, "[Configurable Info]");
	else				sprintf (key, "[可变信息]");
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
	}
	
	if (sys_language_flag)	sprintf (key, "Number");
	else				sprintf (key, "数目");
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
	}

	ret = sys_read_ini_int_var (key, &strp->buf[strp->pos], 0);
	if (ret != 0)
	{
		/* 多个可变相关信息 */
		if (sys_language_flag)	sprintf (key, "[Configurable Info%d]", ret);
		else				sprintf (key, "[可变信息%d]", ret);

		FOREVER
		{
			if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
			if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
		}

		FOREVER
		{
			if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
			if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], "}"))		break;
		}
	}

	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], "}"))		break;
	}

	if (sys_language_flag)	sprintf (key, "Number");
	else				sprintf (key, "数目");
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
	}

	ret = sys_read_ini_int_var (key, &strp->buf[strp->pos], 0);

	p_dev_cfg->group_num = ret;
	if (p_dev_cfg->group_num > MAX_CONFIG_GROUP_NUM)
	{
		p_dev_cfg->group_num = MAX_CONFIG_GROUP_NUM;
	}

	for (grp_ix = 0; grp_ix < p_dev_cfg->group_num; grp_ix++)
	{
		sys_strseeknext (strp);
		
		sys_strcpy (strp, &strp->buf[strp->pos], &p_dev_cfg->description[grp_ix][0]);
		chg_name_for_language (&p_dev_cfg->description[grp_ix][0]);

		if (sys_language_flag)	sprintf (key, "Number");
		else				sprintf (key, "数目");
		FOREVER
		{
			if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
			if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key))		break;
		}
		ret = sys_read_ini_int_var (key, &strp->buf[strp->pos], 0);
		if (ret <= 0)	return CM_ERROR;

		p_dev_cfg->entry[grp_ix] = ret;
		
		sys_strseeknext (strp);
		sys_str_trim (&strp->buf[strp->pos]);
		
		sscanf (&strp->buf[strp->pos], "%d,%d,%d", &no, &group, &entry);
		p_dev_cfg->config_group[grp_ix] = group;
		
		if (sys_language_flag)	sprintf (key, "CPU_NO");
		else				sprintf (key, "CPU号");
		p_dev_cfg->cpu[grp_ix] = sys_read_ini_int_var (key, &strp->buf[strp->pos], 0);

		if (sys_language_flag)	sprintf (key, "PrimeGroup");
		else				sprintf (key, "原始组号"); 
		p_dev_cfg->original_group[grp_ix] = sys_read_ini_int_var (key, &strp->buf[strp->pos], 0);
	
		FOREVER
		{
			if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
			if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], "}"))		break;
		}
	}
	
	fseek(strp->fp, f_pos, SEEK_SET);
	return CM_OK;
}

extern int sys_get_dev_protocol_infor(
	struct DEVICE_GROUP_ATTR_STRU *p_dev_cfg,	/*装置库*/
	u_short dev_addr, 				/*装置地址*/
	const char *key_name, 			/*关键字: 遥测，遥信等*/
	u_char *p_ret_num, 				/*读取的组个数*/
	u_char *p_ret_group,				/*具体每组的组号*/
	u_char *p_ret_entry,				/*具体每组条目的个数*/
	u_char default_group,			/*若读取不成功, 默认组号*/
	u_int max_ret_num				/*最大返回长度，防止越限*/
)
{
	u_char i, ret;
	
	if (1 == sys_board_addr)
	{
		return rdb_proc_get_protocol_infor(dev_addr, key_name, p_ret_num, p_ret_group,
			p_ret_entry, default_group, max_ret_num);
	}
	
	if (NULL == p_dev_cfg)	return CM_ERROR;
	
	ret = 0;
	for (i = 0; i < p_dev_cfg->group_num; i++)
	{
		if (0 == strcmp (&p_dev_cfg->description[i][0], key_name))
		{
			if (ret >= max_ret_num)
			{
				*p_ret_num = ret;
				return CM_OK;
			}
			p_ret_group[ret  ] = p_dev_cfg->config_group[i];
			p_ret_entry[ret++] = p_dev_cfg->entry[i];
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

extern int sys_find_original_group
(
	struct DEVICE_GROUP_ATTR_STRU *p_dev_cfg,	/*装置库*/
	u_short dev_addr, 
	u_char map_group, 
	u_char *cpu_no, 
	u_char *original_group
)
{
	u_char i;
	
	if (1 == sys_board_addr)
	{
		return mdl_rdb_find_orgin_group (dev_addr, map_group, cpu_no, original_group);
	}
	
	if (NULL == p_dev_cfg)	return CM_ERROR;
	
	for (i = 0; i < p_dev_cfg->group_num; i++)
	{
		if (map_group == p_dev_cfg->config_group[i])
		{
			*cpu_no = p_dev_cfg->cpu[i];
			*original_group = p_dev_cfg->original_group[i];
			return CM_OK;
		}
	}
	return CM_ERROR;
}

extern u_char sys_read_ini_enum_var(char *name, char *ini_str, const struct STRING_MODE *p_mode, u_char str_num)
{
	u_char i;
	char *p, str[64];
	
	if (NULL == (p = strstr(ini_str, name)))	return	0;
	if (NULL != (p = strstr(p, "=")))
	{
		if (sscanf(p, "=%s", str) <= 0)	return 0;
	}
	
	for (i = 0; i < str_num; i++)
	{
		if (strstr(str, (p_mode + i)->mode) != NULL)	return i;
	}
	return 0;
}

extern int sys_read_ini_int_var(char *name, char *ini_str, int default_value)
{
	char  *p;
	int ret;
	
	if ((p = strstr(ini_str, name)) == NULL)  return default_value;
	if ((p = strstr(p, "=")) != NULL)
	{
		if (sscanf(p, "=%u", &ret) <= 0) return default_value;
		return ret;
	}
	
	if ((p = strstr(p, "＝")) != NULL)
	{
		if (sscanf(p, "＝%u", &ret) <= 0) return default_value;
		return ret;
	}
	
	return default_value;
}

extern float sys_read_ini_float_var (char *name, char *ini_str, float default_value)
{
	char  *p;
	float ret;
	
	if ((p = strstr(ini_str, name)) == NULL)  return default_value;
	if ((p = strstr(p, "=")) != NULL)
	{
		if (sscanf(p, "=%f", &ret) <= 0) return default_value;
		return ret;
	}
	
	if ((p = strstr(p, "＝")) != NULL)
	{
		if (sscanf(p, "＝%f", &ret) <= 0) return default_value;
		return ret;
	}
	
	return default_value;
}

extern int sys_read_ini_str_var(char *name, char *ini_str, char *p_ret)
{
	char *p;
	
	if ((p = strstr(ini_str, name)) == NULL)	return CM_ERROR;

	if ((p = strstr(p, "=")) != NULL)
	{
		//strcpy(p_ret, p + 1);
		if (sscanf(p, "=%s", p_ret) <= 0) return CM_ERROR;
	}
	return CM_OK;
}

extern int sys_read_ini_dev_addr(char *name, char *ini_str, int *p_addr, u_char no)
{
	char *p;
	u_char i = 0;
	int dev_addr;
		
	p = ini_str;
	while (i++ <= no)
	{
		if ((p = strstr(p, name)) == NULL)  return CM_ERROR;
		if (i > no)	break;		
		p += strlen(name);
	}

	if ((p = strstr(p, "=")) == NULL) 		return CM_ERROR;
	if (sscanf(p, "=%d", &dev_addr) <= 0)	return CM_ERROR;
	*p_addr = dev_addr;
	return CM_OK;
}

static char *sys_skip_invalid_char(char *p, char *p_end, int fig_flag)
{
	int out_flag;

	FOREVER
	{
		out_flag = (*p == ' ' || *p == '=' || *p == 0x0d || *p == 0x0a || *p == 0x09);
		if (fig_flag)
		{
			out_flag |= (*p == ',');
			out_flag |= (*p == '_');
			out_flag |= (*p >= '0' && *p <= '9');
			out_flag |= (*p >= 'a' && *p <= 'f');
			out_flag |= (*p >= 'A' && *p <= 'F');			
		}
		if (!out_flag) break;
		if (++p >= p_end)	break;
	}
	return p;
}

extern int sys_read_ini_int_array(char *name, char *ini_str, u_char *p_ret, int max_num, int b_read_as_hex, int b_cvt_word)
{
	char *p, *p_end, *p_char, str[50];	
	int fig, len, ret = 0;

	if ((p = strstr(ini_str, name)) == NULL) 	return ret;
	if ((p = strstr(p, "=")) == NULL)		return ret;
	p_end = sys_skip_invalid_char(p, ini_str + strlen(ini_str), CM_YES);
	
	p++;
	while (p < p_end)
	{
		p = sys_skip_invalid_char(p, p_end, CM_NO);
		
		p_char = strstr(p, ",");
		if (p_char == NULL || p_char >= p_end)
		{
			p_char = strstr(p, "_");
			if (p_char == NULL)		return ret;
			if (p_char >= p_end)		return ret;
		}
		
		len = p_char - p;
		if (len >= sizeof(str))	len = sizeof(str) - 1;
		memcpy(str, p, len);
		str[len] = '\0';
		if (b_read_as_hex)
		{
			if (sscanf(str, "%x", &fig) <= 0) continue;
		}else
		{
			if (sscanf(str, "%u", &fig) <= 0) continue;
		}
		
		if (b_cvt_word)
		{
			p_ret[ret * 2 + 0] = MSB(fig);
			p_ret[ret * 2 + 1] = LSB(fig);
		}else
		{
			p_ret[ret] = fig;
		}
		p = p_char + 1;
		if (++ret >= max_num)	return ret;
	}
	return ret;
}

extern int sys_read_ini_str_array(char *name, char *ini_str, char *end_char, char **p_ret, int max_num, int b_just_get_num)
{
	char *p, *p_end, *p_char;
	int len,ret = 0;
	
	if ((p = strstr(ini_str, name)) == NULL)   return ret;
	if ((p = strstr(p, "=")) == NULL)	        return ret;
	if ((p_end = strstr(p, end_char)) == NULL) return ret;
	
	p++;  /* 跳过"=" */
	while (p < p_end)
	{		
		p = sys_skip_invalid_char(p, p_end, CM_NO);		
		p_char = strstr(p, ",");
		if (p_char == NULL)   return ret;

		if (b_just_get_num)	ret++;
		else
		{
			if (p_ret == NULL)    return ret;			
			len = p_char - p;
			
			*p_ret = (char *)malloc(len + 1);
			if (*p_ret == NULL)   return ret;
			
			memcpy(*p_ret, p, len);
			(*p_ret)[len] = '\0';			
			ret++;		p_ret++;
		}
		p = p_char + 1;
		if (ret >= max_num) return ret;	
	}
	return ret;	
}

extern int sys_read_ini_ip_addr(char *name, char *ini_str, u_int *ip_addr)
{
	char *p;
	u_int ip1, ip2, ip3, ip4;
	
	if ((p = strstr(ini_str, name)) == NULL)	return CM_ERROR;
	if ((p = strstr(p, "=")) != NULL)
	{
		if (sscanf(p, "=%d.%d.%d.%d", &ip1, &ip2, &ip3, &ip4) < 4) return CM_ERROR;
		*ip_addr = (ip1 << 24) | (ip2 << 16) | (ip3 << 8) | ip4;
		return CM_OK;		
	}
	return CM_ERROR;
}

//检查连接状态
int socketConnectStatus(u_int hSock)
{
	int erro = 0;
#if !defined(_WIN32)
	u_int optlen;
	int sRet;
	int connError = 0;

	optlen = sizeof(connError);
	sRet = getsockopt(hSock, SOL_SOCKET, SO_ERROR, (char *)&connError, &optlen);
	if (sRet == 0)
	{
		if (connError != 0)
		{
			printf("%d: socket Connect failed. Error = %d", hSock, connError);
			erro = 1;
		}
	}
	else
	{
		printf("%d: getsockopt(...,SOL_SOCKET, SO_ERROR,...) failed, errno=%d.",
			hSock, errno);
		erro = 2;
	}
#endif /* !defined(_WIN32) */

	return erro;
}
//快速连接，并返回。需要后期判断连接状态
int connectQuick(u_long ip, u_short port)
{
	struct  sockaddr_in   serv_addr;
	int     client_addr_length, optval, socket_id;
	struct  linger   op;

	client_addr_length = sizeof(struct sockaddr_in);
	memset((u_char *)&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(port);
	serv_addr.sin_addr.s_addr = (ip);
	socket_id = socket(AF_INET, SOCK_STREAM, 0);
	if (socket_id < 0)
	{
		printf("\n0\b[网络SAC103]:\tSocket create failed,ip=%ld", ip);
		return -1;
	}
	optval = 1;
	setsockopt(socket_id, SOL_SOCKET, SO_KEEPALIVE, (char *)&optval, sizeof(optval));
	optval = 1;
	setsockopt(socket_id, IPPROTO_TCP, TCP_NODELAY, (char *)&optval, sizeof(optval));
	op.l_onoff = 1;
	op.l_linger = 0;
	setsockopt(socket_id, SOL_SOCKET, SO_LINGER, (char *)&op, sizeof(op));
#ifdef _WIN32
	ioctlsocket(socket_id, FIONBIO, &(optval));
#else
	optval = fcntl(socket_id, F_GETFL, 0);
	fcntl(socket_id, F_SETFL, optval | O_NONBLOCK);
#endif

	if (connect(socket_id, (struct sockaddr *)&serv_addr, client_addr_length) != 0)
	{
		#ifndef _WIN32
		if (errno != EINPROGRESS)    // EINPROGRESS
		{
			ts_close(socket_id);
			return -1;
		}
		#endif
	}

	return socket_id;

	//ret = connectWithTimeout(socket_id, (struct sockaddr *)&serv_addr, client_addr_length, &wait);

}
int connectWithTimeout(int sockfd, struct sockaddr *servaddr, int client_addr_length, struct timeval *timeout)
{
    int     res;
    fd_set  fdr;
    if(connect(sockfd, servaddr, client_addr_length) != 0)
    {
        if(errno != EINPROGRESS)    // EINPROGRESS
        {  
            //Interface_printf("Connect %s:%d failed ...\n", inet_ntoa(((struct sockaddr_in *)servaddr)->sin_addr), 
			//	ntohs(((struct sockaddr_in*)servaddr)->sin_port));
            return -1;
        }
    }
    else
    {
        Interface_printf("Connected %s:%d ok with no delayed ... \n", inet_ntoa(((struct sockaddr_in*)servaddr)->sin_addr),
			ntohs(((struct sockaddr_in*)servaddr)->sin_port));
        return 0;
    }
    
    FD_ZERO(&fdr);
    FD_SET(sockfd, &fdr);
    res = select(sockfd + 1, NULL, &fdr, NULL, timeout);
    if (res < 0)
    {
       Interface_printf("Connect select err[%s] \n",strerror(errno)) ;
        return -1;
    }
    else if (res == 0)
    {
        //printf("Connect server timeout \n");
        return -1;
    }
    else
    {
#ifndef _WIN32
		int iError;
		socklen_t iErrLen = sizeof(iError);
		int iRet = getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &iError, &iErrLen);
		if (iRet != 0 || iError != 0) //判断连接是否成功
		{
			//printf("Connect failure iError=%d  %d !!! \n", iError, iRet);
			return -1;
		}
#endif
    }
    return 0;
}
//通过ip发起连接请求，以非阻塞方式进行
extern int sys_get_tcp_connected_id(int port, u_int ip)
{
	char	note[32];
	int	client_addr_length, optval, socket_id, ret;
	struct	sockaddr_in   serv_addr;
	struct	linger   op;
	struct	timeval wait;
	
	sprintf
	(
		note, "%d.%d.%d.%d", 
		MSB(MSW(ip)),
		LSB(MSW(ip)),
		MSB(LSW(ip)),
		LSB(LSW(ip))
	);
			
	client_addr_length = sizeof(struct sockaddr_in);
	memset((u_char *)&serv_addr,0, sizeof(serv_addr));

	serv_addr.sin_family 	= AF_INET;
	serv_addr.sin_port 		= htons(port);
	serv_addr.sin_addr.s_addr	= htonl(ip);

	socket_id = socket(AF_INET, SOCK_STREAM, 0);
	if (socket_id < 0)
	{
		Interface_printf("socket created fail ip = %s port = %d", note, port);
		return -1;
	}
	optval = 1;
	setsockopt(socket_id, SOL_SOCKET, SO_KEEPALIVE, (char *)&optval, sizeof(optval));

	optval = 1;
	setsockopt(socket_id, IPPROTO_TCP, TCP_NODELAY, (char *)&optval, sizeof(optval));

	op.l_onoff = 1;
	op.l_linger = 0;
	setsockopt(socket_id, SOL_SOCKET, SO_LINGER, (char *)&op, sizeof(op));

	optval = CM_TRUE;
	ioctl(socket_id, FIONBIO, (int)&optval);

	wait.tv_sec  = 2;	
	wait.tv_usec = 0;	
	ret = connectWithTimeout(socket_id, (struct sockaddr *)&serv_addr,  client_addr_length, &wait);
	if(CM_OK == ret) return socket_id;
	else
	{
		//printf("Connect server timeout ip = %s port = %d\n", note, port);
		ts_close(socket_id);
		return -1;
	}
}

extern int sys_restore_ini_fp(struct SYS_STRSTREAM *strp)
{
	char	key[32];
	
	if (sys_language_flag)	sprintf (key, "Number of Info Subset=");
	else				sprintf (key, "引用表数目=");
	
	FOREVER
	{
		if (CM_ERROR == sys_strseeknext(strp))	return CM_ERROR;
		if (CM_OK == sys_strfind(strp, &strp->buf[strp->pos], key)) break;
	}
	return CM_OK;
}

static void adjust_time(struct ACT_DATA_STRU *time_p, u_short of_ms)
{
	u_int  ms;

	ms = (time_p->hour * 60ul + time_p->minute) * 60ul * 1000ul + time_p->ms_l + time_p->ms_h * 0x100ul;
	ms += of_ms;
	time_p->hour = ms / (60ul * 60ul * 1000ul);
	time_p->minute = (ms - time_p->hour * 60ul * 60ul * 1000ul) / (60ul * 1000ul);
	ms %= (60ul * 1000ul);
	time_p->ms_l = LSB(ms);
	time_p->ms_h = MSB(ms);
}

/* 实现时间的偏移计算，可以进行加减操作，精度到秒 */
extern void sys_adjust_time (struct SYS_TIME *time_p, u_int second, int sign_flag)
{
#ifndef _WIN32
	time_t		calendar_time;	
	struct tm	time, *bd_time_p;
	
	time.tm_sec		=	time_p->second;
	time.tm_min		=	time_p->minute;
	time.tm_hour		=	time_p->hour;
	time.tm_mday		=	time_p->day;
	time.tm_mon		=	time_p->month - 1;
	time.tm_year		=	time_p->year - 2000u + 100u;
	
	calendar_time		=	mktime (&time);

	if (sign_flag)	calendar_time -= second;
	else			calendar_time += second;
	
	bd_time_p = gmtime (&calendar_time);
	
	time_p->second	=	bd_time_p->tm_sec;
	time_p->minute	=	bd_time_p->tm_min;
	time_p->hour		=	bd_time_p->tm_hour;
	time_p->day		=	bd_time_p->tm_mday;
	time_p->month		=	bd_time_p->tm_mon + 1;
	time_p->year		=	bd_time_p->tm_year + 2000u - 100u;
#endif
}


/* 填送包头, 对于定值区号，定值等特别注意填写source_head_p, 对上调度规约也可以用此填写报头 */
extern void sys_fill_ext_head(struct EXT_HEAD *target_head_p, struct EXT_HEAD *source_head_p, 
	u_short dev_addr, int b_dispatch_top)		/*CM_YES 调度规约填写, CM_NO 对下规约填写*/
{
	if (NULL == source_head_p)
	{
		if (b_dispatch_top)
		{
			target_head_p->source_factory_addr[0]	 = MSB(sys_factory_addr);
			target_head_p->source_factory_addr[1] 	 = LSB(sys_factory_addr);
			target_head_p->source_dev_addr[0] 		 = MSB(sys_9798_addr);
			target_head_p->source_dev_addr[1] 		 = LSB(sys_9798_addr);
			target_head_p->destination_factory_addr[0] = 0;
			target_head_p->destination_factory_addr[1] = 0;
			target_head_p->destination_dev_addr[0] 	 = MSB(dev_addr);
			target_head_p->destination_dev_addr[1] 	 = LSB(dev_addr);
			target_head_p->return_id[0] 		 = 0;
			target_head_p->return_id[1] 		 = 0;
			target_head_p->return_id[2] 		 = 0;
			target_head_p->return_id[3] 		 = 0;
			target_head_p->cpu_no 			 = 0;
			target_head_p->sec_no 			 = 0;
			target_head_p->reserve[0] 			 = 0;
			target_head_p->reserve[1] 			 = 0;
		}
		else
		{
			target_head_p->source_factory_addr[0]	 = 0;
			target_head_p->source_factory_addr[1] 	 = 0;
			target_head_p->source_dev_addr[0] 		 = MSB(dev_addr);
			target_head_p->source_dev_addr[1] 		 = LSB(dev_addr);
			target_head_p->destination_factory_addr[0] = MSB(sys_factory_addr);
			target_head_p->destination_factory_addr[1] = LSB(sys_factory_addr);
			target_head_p->destination_dev_addr[0] 	 = MSB(sys_9798_addr);
			target_head_p->destination_dev_addr[1] 	 = LSB(sys_9798_addr);
			target_head_p->return_id[0] 		 = 0;
			target_head_p->return_id[1] 		 = 0;
			target_head_p->return_id[2] 		 = 0;
			target_head_p->return_id[3] 		 = 0;
			target_head_p->cpu_no 			 = 0;
			target_head_p->sec_no 			 = 0;
			target_head_p->reserve[0] 			 = 0;
			target_head_p->reserve[1] 			 = 0;
		}
	}else
	{
		target_head_p->source_factory_addr[0]	 = source_head_p->destination_factory_addr[0];
		target_head_p->source_factory_addr[1]	 = source_head_p->destination_factory_addr[1];
		target_head_p->source_dev_addr[0]		 = MSB(dev_addr);
		target_head_p->source_dev_addr[1]		 = LSB(dev_addr);
		target_head_p->destination_factory_addr[0] = source_head_p->source_factory_addr[0];
		target_head_p->destination_factory_addr[1] = source_head_p->source_factory_addr[1];
		target_head_p->destination_dev_addr[0]	 = source_head_p->source_dev_addr[0];
		target_head_p->destination_dev_addr[1]	 = source_head_p->source_dev_addr[1];
		target_head_p->cpu_no			 = source_head_p->cpu_no;
		target_head_p->sec_no			 = source_head_p->sec_no;
		target_head_p->reserve[0]			 = source_head_p->reserve[0];
		target_head_p->reserve[1]			 = source_head_p->reserve[1];
		memcpy(target_head_p->return_id, source_head_p->return_id, 4);
	}		

}

extern	int sys_register_period_callback(struct	SYS_CALLBACK_DATA *ndp, 
	void(*callback)(void *), void *callback_data, struct SYS_TIME *t)
{	
	struct	CALLBACK_FUNC_DATA *linker_p;	
	//u_int	second,msecond;
	linker_p = (struct CALLBACK_FUNC_DATA * )malloc(sizeof(struct CALLBACK_FUNC_DATA));
	if (NULL == linker_p) {
	    return CM_ERROR;
	}
	
	linker_p->callback = callback;
	linker_p->callback_data = callback_data;
	//linker_p->period_callback_id = ndp->period_callback_id;
		
	linker_p->next = NULL;
	linker_p->prev = NULL;
	
//	ndp->period_callback_id++;	
	if (NULL == ndp->perioid_callback_head)
	{
		ndp->perioid_callback_head = linker_p;
	}
	else
	{
		linker_p->next = ndp->perioid_callback_head;
		ndp->perioid_callback_head->prev = linker_p;
		ndp->perioid_callback_head = linker_p;
	}
	return CM_OK;
}

extern	int sys_register_com_callback(	struct SYS_CALLBACK_DATA *ndp, 
	int com_no, void (*com_callback)(void *,u_char *buf,int length), void *com_callback_data)
{	
	ndp->com_no			= com_no;
	ndp->com_callback		= com_callback;
	ndp->com_callback_data	= com_callback_data;
	
//	if (CM_ERROR == sys_login_sio_msg(ndp->com_no, ndp->msg_id, SYS_MSGQ_TYPE, RDB_NET_MAX_MSG_LEN, 0, COM_CALLBACK_ID)) 
	ndp->comId=sys_com_init(com_no);
	if (ndp->comId < 0)
	{
		if (sys_language_flag)
			Init_printf("%s com register error \n", ndp->protocol_name);
		else
			Init_printf("%s 串口注册出错 \n", ndp->protocol_name);
		return CM_ERROR;
	}
	return CM_OK;
}

extern	int sys_register_dispatchdown_callback(struct	SYS_CALLBACK_DATA *ndp, 
	u_int app_id,u_int task_id,int dev_num, u_short *dev_addr,u_char  *ctrl_type,
	void (*dispatchdown_callback)(void *,u_char *buf,int length),void *dispatchdown_callback_data)
{
	int	 i;
	struct	 SB_HEAD sb_head;
	
	if (0 == dev_num)	return CM_ERROR;
	
	sb_head.source_app_id	=	app_id;
	sb_head.source_task_id	=	1;
	sb_head.destination_app_id	=	RDB_APP_ID;
	sb_head.destination_task_id	=	1;
	
	for (i = 0; i < dev_num; i++)
	{
		rdb_proc_registerDevMsg(&sb_head, app_id, task_id, dev_addr[i], ctrl_type[i]);
	}
	ndp->dispatch_callback	=	dispatchdown_callback;
	ndp->dispatch_callback_data	=	dispatchdown_callback_data;
	ndp->b_is_init_ok		=	CM_YES;	/*原子操作*/
	return CM_OK;
}

extern int sys_register_dispatchtop_callback
(
	struct SYS_CALLBACK_DATA *ndp, 
	void (*dispatchtop_callback)(void *,u_char *buf, int length), 
	void *dispatchtop_callback_data
)
{		
	ndp->dispatch_callback	=	dispatchtop_callback;
	ndp->dispatch_callback_data	=	dispatchtop_callback_data;	
	ndp->b_is_init_ok		=	CM_YES; /*原子操作*/
	return CM_OK;
}


extern int sys_get_group_udp_id (u_int port, u_int group_addr)
{
#ifndef _WIN32
	int	udp_socket, optval;
	struct	sockaddr_in	serv_addr;
	struct	linger		op;
	struct	ip_mreq	ipMreq;

	memset((u_char *)&serv_addr,0, sizeof(serv_addr));
	
	//client_addr_length		=	sizeof (struct sockaddr_in);
	serv_addr.sin_family		=	AF_INET;
	serv_addr.sin_port		=	htons (port);
	serv_addr.sin_addr.s_addr	=	htonl (INADDR_ANY);
	udp_socket			=	socket (AF_INET,SOCK_DGRAM, 0);

	if( udp_socket < 0 )
	{
		Init_printf("udp group create failed \n");
		return -1;
	}
	
	optval = 1;
	setsockopt (udp_socket, SOL_SOCKET, SO_BROADCAST, (char *)&optval, sizeof(optval));

	op.l_onoff = 1;	op.l_linger = 0;
	setsockopt (udp_socket, SOL_SOCKET, SO_LINGER, (char *)&op,sizeof(op));

	optval = CM_TRUE;
	ioctl (udp_socket, FIONBIO, (int)&optval);

	if (bind (udp_socket, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0 )
	{
		ts_close (udp_socket);
		Init_printf("udp group bind failed \n");
		return -1;
	}

	ipMreq.imr_multiaddr.s_addr = htonl (group_addr);

	ipMreq.imr_interface.s_addr = htonl (sys_ethnet1_ip);
	setsockopt (udp_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&ipMreq, sizeof (ipMreq));

	ipMreq.imr_interface.s_addr = htonl (sys_ethnet2_ip);
	setsockopt (udp_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&ipMreq, sizeof (ipMreq));

	ipMreq.imr_interface.s_addr = htonl (sys_ethnet3_ip);
	setsockopt (udp_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&ipMreq, sizeof (ipMreq));

	ipMreq.imr_interface.s_addr = htonl (sys_ethnet4_ip);
	setsockopt (udp_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&ipMreq, sizeof (ipMreq));

	return udp_socket;
#endif
	return 0;
}

extern int sys_get_special_udp_id_by_port (u_int port, BOOL b_do_recv)
{
	int	 udp_socket, optval;
	struct	 sockaddr_in	serv_addr;
	struct	 linger	op;
	
	//client_addr_length = sizeof(struct sockaddr_in);
	memset((u_char *)&serv_addr,0, sizeof(serv_addr));

	serv_addr.sin_family		=	AF_INET;
	serv_addr.sin_port		=	htons (port);
	serv_addr.sin_addr.s_addr	=	htonl(INADDR_ANY);
	udp_socket			=	socket (AF_INET, SOCK_DGRAM, 0);

	if (udp_socket < 0)
	{
		Init_printf("udp create special port failed \n");
		return -1;
	}

	optval = 1;
	setsockopt (udp_socket, SOL_SOCKET, SO_BROADCAST, (char *)&optval, sizeof(optval));

	op.l_onoff = 1;	op.l_linger = 0;
	setsockopt (udp_socket, SOL_SOCKET, SO_LINGER, (char *)&op,sizeof(op));

	optval = CM_TRUE;
	ioctl (udp_socket, FIONBIO, (int)&optval);

	if (!b_do_recv)
	{
		optval = 0;
		setsockopt (udp_socket, SOL_SOCKET, SO_RCVBUF, (char *)&optval, sizeof(optval));	
	}

	if (bind (udp_socket, (struct sockaddr *)&serv_addr, sizeof (serv_addr)) < 0)
	{
		ts_close (udp_socket);
		Init_printf("udp bind special port failed \n");
		return -1;
	}
	return udp_socket;
}

/*-------------------------带有简单优先级的队列---------------------------------*/

/* 外部函数,暴露给用户使用 
   FUNCTION: 生成队列, que_size--->队列大小, 
             b_thread_safe: CM_YES(产生互斥); CM_NO(不产生互斥)
*/

extern struct SYS_QUE *sys_create_que(u_int que_size, int b_thread_safe)
{
	int	i,ret;
	struct SYS_QUE *que_p;

	if (que_size < 1)			return NULL;
	if (que_size > SYS_MAX_QUE_SIZE)	return NULL;

	que_p = (struct SYS_QUE *)malloc(sizeof(struct SYS_QUE));
	if(NULL == que_p)
	{
		if (sys_language_flag)	Interface_printf("create que failed");
		else				Interface_printf("创建队列失败");
		return NULL;
	}

	if (b_thread_safe)
	{
		ret = sys_sem_create(&(que_p->lock_id), 1);
		if (ret < 0)
		{
			free(que_p);
			return NULL;
		}
		que_p->lock_flag = 0;
	}
	else
	{
		que_p->lock_flag = -1;
	}

	que_p->size = que_size;
	que_p->head = 0;
	que_p->tail = 0;
	que_p->node = (struct SYS_QUE_NODE **)malloc(sizeof(struct SYS_QUE_NODE **) * que_size);
	if (NULL == que_p->node)	return NULL;
	
	for (i = 0; i < que_size; i++)		que_p->node[i] = NULL;
	return que_p;
}

/* 外部函数,暴露给用户使用 
   FUNCTION: 生成队列节点, len--->数据长度, buffer--->数据内容
*/
extern struct SYS_QUE_NODE *sys_create_que_node(u_int len, u_char *buffer)
{
	struct SYS_QUE_NODE *node_p;

	if (len > SYS_MAX_QUE_NODE_LEN)
	{
		if (sys_language_flag)	Interface_printf("que node data beyond bounds");
		else				Interface_printf("队列节点数据区过大 ");
		return NULL;
	}

	node_p = (struct SYS_QUE_NODE *)malloc(sizeof(struct SYS_QUE_NODE));
	if (NULL == node_p)	
	{
		if (sys_language_flag)	Interface_printf("create que node failed");
		else				Interface_printf("创建队列节点失败 ");
		return NULL;
	}

	node_p->len = len;
	node_p->buffer = (u_char *)malloc(len);
	if (NULL == node_p->buffer)
	{
		free(node_p);
		return NULL;
	}
	memcpy(node_p->buffer, buffer, len);
	return node_p;
}


/* 外部函数,暴露给用户使用 
   FUNCTION: 释放队列节点
*/
extern void sys_free_que_node(struct SYS_QUE_NODE *node_p)
{
	if (NULL != node_p)
	{
		if (NULL != node_p->buffer)  free(node_p->buffer);
		free(node_p);
	} 
}

/* 内部函数,不要暴露给用户使用 
   FUNCTION: 获得队列已经使用大小
*/
static u_int get_que_used_size(struct SYS_QUE *que_p)
{
	return (que_p->size + que_p->head - que_p->tail) % que_p->size;
}

/* 内部函数,不要暴露给用户使用 
   FUNCTION: 获得队列空闲大小
*/
static u_int get_que_free_size(struct SYS_QUE *que_p)
{
	return (que_p->size - 1 - get_que_used_size(que_p));
}

/* 内部函数,不要暴露给用户使用 
   FUNCTION: 将数据入列
   RETURN:   CM_ERROR, CM_OK   
   
   index 为插入序列, 0为插入tail，usedSize为插入head + 1
   index 取值范围为0到usedSize  
*/

static int insert_que(struct SYS_QUE *que_p, struct SYS_QUE_NODE *node_p, u_int index)
{
	u_int i, size;

	if( (que_p->head + 1) % que_p->size == que_p->tail)
	{
		if (sys_language_flag)	Interface_printf("que full, can't insert");
		else				Interface_printf("队列已满，无法插入");
		return CM_ERROR;
	}

	size = get_que_used_size(que_p);

	if(index > size)
	{
		if (sys_language_flag)	Interface_printf("index inserted beyond bounds");
		else				Interface_printf("插入序列过大 ");
		return CM_ERROR;
	}
	
	if(index >= size / 2)
	{
		for(i = 0; i < (size - index); i++)
		{
			que_p->node[(que_p->size + que_p->head + 1 - i) % que_p->size] = que_p->node[(que_p->size + que_p->head + 0 - i) % que_p->size];
		}
		que_p->node[(que_p->tail + index + 1) % que_p->size] = node_p;
		que_p->head = (que_p->head + 1) % que_p->size;
	}else
	{
		for(i = 0; i < index; i++)
		{
			que_p->node[(que_p->size + que_p->tail + i) % que_p->size] = que_p->node[(que_p->size + que_p->tail + 1 + i) % que_p->size];
		}
		que_p->node[(que_p->tail + index) % que_p->size] = node_p;
		que_p->tail = (que_p->size + que_p->tail - 1) % que_p->size;
	}
	return CM_OK;
}

/* 内部函数,不要暴露给用户使用 
   FUNCTION: 将数据PEEK, 不删除数据
   RETURN:   CM_OK OR CM_ERROR
   index取0到usedSize - 1之间, 取0为tail + 1,
   取usedSize - 1为head内容   
*/
static int peek_que (struct SYS_QUE *que_p, u_int index, struct SYS_QUE_NODE *p_ret)
{
	u_int  size;
	struct SYS_QUE_NODE *node_p = NULL;

	if (NULL == p_ret)	return CM_ERROR;

	if(que_p->tail == que_p->head)
	{
		if (sys_language_flag)	Interface_printf("que is empty, not peek");
		else				Interface_printf("队列为空,不能peek");
		return CM_ERROR;
	}

	size = get_que_used_size(que_p);

	if(index >= size)
	{
		if (sys_language_flag)	Interface_printf("peek beyond bounds");
		else				Interface_printf("peek序列过大");
		return CM_ERROR;
	}

	node_p = que_p->node[(que_p->tail + index + 1) % que_p->size];
	
	if (NULL == node_p)	return CM_ERROR;
	
	p_ret->len = node_p->len;
	memcpy (p_ret->buffer, node_p->buffer, node_p->len);	
	return CM_OK;
}

/* 内部函数,不要暴露给用户使用 
   FUNCTION: 将数据出列
   RETURN:   CM_ERROR, CM_OK   
   
   index取0到usedSize - 1之间, 取0为tail + 1,
   取usedSize - 1为head内容   
*/

static struct SYS_QUE_NODE *pop_que(struct SYS_QUE *que_p, u_int index)
{
	u_int i, size;
	struct SYS_QUE_NODE *node_p = NULL;

	if(que_p->tail == que_p->head)
	{
/*
		if (sys_language_flag)	Interface_printf("que is empty, not read");
		else				Interface_printf("队列为空,不能读取");
*/
		return NULL;
	}

	size = get_que_used_size(que_p);

	if(index >= size)
	{
		if (sys_language_flag)	Interface_printf("index is beyond bounds ");
		else				Interface_printf("读取序列过大");
		return NULL;
	}

	node_p = que_p->node[(que_p->tail + index + 1) % que_p->size];
	if(index >= size / 2)
	{
		for(i = 0; i < (size - index); i++)
		{
			que_p->node[(que_p->tail + index + i + 1) % que_p->size] = que_p->node[(que_p->tail + index + i + 2) % que_p->size];
		}
		que_p->node[que_p->head] = NULL;
		que_p->head = (que_p->size + que_p->head - 1) % que_p->size;
	}else
	{
		for(i = 0; i < index; i++)
		{
			que_p->node[(que_p->size + que_p->tail + index + 1 - i) % que_p->size] = que_p->node[(que_p->size + que_p->tail + index + 0 - i) % que_p->size];
		}
		que_p->node[(que_p->tail + 1) % que_p->size] = NULL;
		que_p->tail = (que_p->tail + 1) % que_p->size;
	}
	return node_p;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 获取队列的使用情况
   RETURN:   队列已经使用数据区
*/
extern int sys_get_que_used_size(struct SYS_QUE *que_p)
{
	int ret;
	
	if (NULL == que_p)	return 0;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	ret = get_que_used_size(que_p);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 获取队列的使用情况
   RETURN:   队列已经空闲数据区
*/
extern int sys_get_que_free_size(struct SYS_QUE *que_p)
{
	int ret;
	
	if (NULL == que_p)	return 0;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	ret = get_que_free_size(que_p);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}


/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 将数据添加到队列头端
   RETURN:   CM_ERROR, CM_OK   
*/

extern int sys_push_que_front(struct SYS_QUE *que_p, struct SYS_QUE_NODE *node_p)
{
	int	ret;
	u_int  used_size, index;
	
	if (NULL == que_p)	return CM_ERROR;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	used_size = get_que_used_size(que_p);
	if (0 == used_size)	index = 0;
	else			index = used_size;

	ret = insert_que(que_p, node_p, index);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 将数据添加到队列末端
   RETURN:   CM_ERROR, CM_OK   
*/

extern int sys_push_que_back(struct SYS_QUE *que_p, struct SYS_QUE_NODE *node_p)
{
	int	ret;
	
	if (NULL == que_p)	return CM_ERROR;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	
	ret = insert_que(que_p, node_p, 0);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 将数据PEEK, 不删除数据
   RETURN:   CM_OK OR CM_ERROR
   index取0到usedSize - 1之间, 取0为tail + 1,
   取usedSize - 1为head内容   
*/
extern int sys_peek_que 
(
	struct SYS_QUE *que_p, 
	u_int index,
	struct SYS_QUE_NODE *p_ret
)
{
	int	ret;

	if (NULL == que_p)	return CM_ERROR;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	ret = peek_que (que_p, index, p_ret);

	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}

	return ret;
}



/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 从队列头获取数据
   RETURN:	NULL 或者 *
*/

extern struct SYS_QUE_NODE *sys_pop_que_front(struct SYS_QUE *que_p)
{
	struct SYS_QUE_NODE *ret;

	if (NULL == que_p)	return NULL;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	ret = pop_que(que_p, get_que_used_size(que_p) - 1);

	if (-1 != que_p->lock_flag)
	{
		if (-1 == sys_sem_give(&(que_p->lock_id)))
		{
			sys_free_que_node(ret);
			return NULL;
		}
	}

	return ret;
}


/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 从队列尾巴读取数据
   RETURN:	NULL 或者 *
*/

extern struct SYS_QUE_NODE *sys_pop_que_back(struct SYS_QUE *que_p)
{
	struct SYS_QUE_NODE *ret;

	if (NULL == que_p)	return NULL;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	
	ret = pop_que(que_p, 0);
	
	if (-1 != que_p->lock_flag)
	{
		if (-1 == sys_sem_give(&(que_p->lock_id)))
		{
			sys_free_que_node(ret);
			return NULL;
		}
	}

	return ret;
}


/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 清除队列
*/
extern void sys_clear_que(struct SYS_QUE *que_p)
{
	struct SYS_QUE_NODE *node_p;

	if (NULL == que_p)	return;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	while (get_que_used_size(que_p) > 0)
	{
		node_p = pop_que(que_p, 0);
		if (node_p != NULL) sys_free_que_node(node_p);
	}

	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	
}


/*-------------------------------------------------------------------------------*/


/*
	在嵌入式操作系统中,为避免内存碎片,以下优先级队列采用静态分配原则.
	由于采用静态分配,某些拷贝性能可能不是很好,但暂时不考虑统一的内存
	管理功能
*/

/* 外部函数,暴露给用户使用 
   FUNCTION: 生成队列, que_size--->队列大小, que_node_size--->数据node数据块大小 
             b_thread_safe: CM_YES(产生互斥); CM_NO(不产生互斥)
*/
extern struct SYS_STATIC_QUE *sys_create_static_que (u_int que_size, u_int que_node_size, int b_thread_safe)
{
	int	i,ret;
	struct SYS_STATIC_QUE *que_p;

	if (que_size < 1)				return NULL;
	if (que_size > SYS_MAX_QUE_SIZE)		return NULL;

	if (0 == que_node_size)			return NULL;
	if (que_node_size > SYS_MAX_QUE_NODE_LEN)	return NULL;	
	
	que_p = (struct SYS_STATIC_QUE *) malloc (sizeof (struct SYS_STATIC_QUE));
	if (NULL == que_p)
	{
		if (sys_language_flag)	Interface_printf("create static_que failed");
		else				Interface_printf("创建静态队列失败");
		return NULL;
	}
	
	if (b_thread_safe)
	{
		ret = sys_sem_create(&(que_p->lock_id), 1);
		if (ret < 0)
		{
			free(que_p);
			return NULL;
		}
		que_p->lock_flag = 0;
	}
	else
	{
		que_p->lock_flag = -1;
	}
		
	que_p->head = 0;
	que_p->tail = 0;
	que_p->que_size = que_size;
	que_p->que_node_size = que_node_size;

	que_p->node = (struct SYS_STATIC_QUE_NODE **) malloc (que_size * sizeof (struct SYS_STATIC_QUE_NODE **));
	if (NULL == que_p->node)
	{
		free (que_p);
		return NULL;
	}

	for (i = 0; i < que_size; i++)
	{
		que_p->node[i] = (struct SYS_STATIC_QUE_NODE *) malloc (sizeof (struct SYS_STATIC_QUE_NODE));
		if (NULL == que_p->node[i])		return NULL;
		que_p->node[i]->len = 0;
		que_p->node[i]->buffer = (u_char *) malloc (que_node_size);
		if (NULL == que_p->node[i]->buffer)		return NULL;
	}

	return que_p;	
}

extern void sys_free_static_que(struct SYS_STATIC_QUE *que_p)
{
	int i;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	
	for (i = 0; i < que_p->que_size; i++)
	{
		if (NULL != que_p->node[i]->buffer) free(que_p->node[i]->buffer);
		if (NULL != que_p->node[i])         free(que_p->node[i]);
	}
	
	if (NULL != que_p->node) free(que_p->node);
	
	if (-1 != que_p->lock_flag) {
	    sys_sem_give(&(que_p->lock_id));
	}
	
	if (NULL != que_p) free(que_p);
}

static u_int get_static_que_used_size (struct SYS_STATIC_QUE *que_p)
{
	return (que_p->que_size + que_p->head - que_p->tail) % que_p->que_size;
};

static u_int get_static_que_free_size (struct SYS_STATIC_QUE *que_p)
{
	return (que_p->que_size - 1 - get_static_que_used_size(que_p));
};

static void fill_node1_by_node2 (struct SYS_STATIC_QUE_NODE *p1, struct SYS_STATIC_QUE_NODE *p2)
{
	p1->len = p2->len;
	memcpy (p1->buffer, p2->buffer, p2->len);
}


/* 内部函数,不要暴露给用户使用 
   FUNCTION: 将数据入列
   RETURN:   CM_ERROR, CM_OK   
   
   index 为插入序列, 0为插入tail，usedSize为插入head + 1
   index 取值范围为0到usedSize  
*/

static int insert_static_que (struct SYS_STATIC_QUE *que_p, struct SYS_STATIC_QUE_NODE *node_p, u_short index)
{
	u_short i, size;
	struct SYS_STATIC_QUE_NODE *p;

	if (NULL == node_p)							return CM_ERROR;
	if (NULL == node_p->buffer)						return CM_ERROR;
	if (node_p->len > SYS_MAX_QUE_NODE_LEN || 0 == node_p->len)		return CM_ERROR;

	if ((que_p->head + 1) % que_p->que_size == que_p->tail)
	{
		if (sys_language_flag)
			Interface_printf("static que is full, can't insert");
		else
			Interface_printf("静态队列已满，无法插入");
		return CM_ERROR;
	}

	size = get_static_que_used_size (que_p);

	if (index > size)
	{
		if (sys_language_flag)
			Interface_printf("static que index inserted beyond ");
		else
			Interface_printf("静态队列插入序列过大");
		return CM_ERROR;
	}

	if (index >= size / 2)
	{
		p = que_p->node[(que_p->head + 1) % que_p->que_size]; 
		for(i = 0; i < (size - index); i++)
		{
			que_p->node[(que_p->que_size + que_p->head + 1 - i) % que_p->que_size]
			= que_p->node[(que_p->que_size + que_p->head + 0 - i) % que_p->que_size];
		}
		fill_node1_by_node2 (p, node_p);
		que_p->node[(que_p->tail + index + 1) % que_p->que_size] = p;
		que_p->head = (que_p->head + 1) % que_p->que_size;
	}else
	{
		p = que_p->node[que_p->tail % que_p->que_size];
		for(i = 0; i < index; i++)
		{
			que_p->node[(que_p->que_size + que_p->tail + i) % que_p->que_size]
			= que_p->node[(que_p->que_size + que_p->tail + 1 + i) % que_p->que_size];
		}
		fill_node1_by_node2 (p, node_p);
		que_p->node[(que_p->tail + index) % que_p->que_size] = p;
		que_p->tail = (que_p->que_size + que_p->tail - 1) % que_p->que_size;
	}
	return CM_OK;
};



/* 内部函数,不要暴露给用户使用 
   FUNCTION: 将数据PEEK, 不删除数据
   RETURN:   CM_OK OR CM_ERROR
   index取0到usedSize - 1之间, 取0为tail + 1,
   取usedSize - 1为head内容   
*/

static int peek_static_que (struct SYS_STATIC_QUE *que_p, u_short index, struct SYS_STATIC_QUE_NODE *p_ret)
{
	u_short  size;
	struct SYS_STATIC_QUE_NODE *node_p;

	if (NULL == p_ret)	return CM_ERROR;

	if(que_p->tail == que_p->head)
	{
/*
		if (sys_language_flag)	Interface_printf("que is empty, not peek");
		else				Interface_printf("队列为空,不能peek");
*/
		return CM_ERROR;
	}

	size = get_static_que_used_size(que_p);

	if(index >= size)
	{
		if (sys_language_flag)	Interface_printf("peek beyond bounds");
		else				Interface_printf("peek序列过大");
		return CM_ERROR;
	}

	node_p = que_p->node[(que_p->tail + index + 1) % que_p->que_size];
	fill_node1_by_node2 (p_ret, node_p);
	return CM_OK;
}


/* 内部函数,不要暴露给用户使用 
   FUNCTION: 将数据出列
   RETURN:   CM_ERROR, CM_OK   
   
   index取0到usedSize - 1之间, 取0为tail + 1,
   取usedSize - 1为head内容   
*/
static int pop_static_que (struct SYS_STATIC_QUE *que_p, u_short index, struct SYS_STATIC_QUE_NODE *ret_node_p)
{
	u_short i, size;
	struct SYS_STATIC_QUE_NODE *node_p, *p;

	if(que_p->tail == que_p->head)
	{
/*		
		if (sys_language_flag)	Interface_printf("que is empty, not read");
		else				Interface_printf("队列为空,不能读取");
*/
		return CM_ERROR;
	}

	size = get_static_que_used_size(que_p);

	if (index >= size)
	{
		if (sys_language_flag)	Interface_printf("index is beyond bounds ");
		else				Interface_printf("读取序列过大");
		return CM_ERROR;
	}

	node_p = que_p->node[(que_p->tail + index + 1) % que_p->que_size];
	fill_node1_by_node2 (ret_node_p, node_p);

	if(index >= size / 2)
	{
		p = que_p->node[(que_p->tail + index + 1) % que_p->que_size];
		for(i = 0; i < (size - index); i++)
		{
			que_p->node[(que_p->tail + index + i + 1) % que_p->que_size]
			= que_p->node[(que_p->tail + index + i + 2) % que_p->que_size];
		}
		p->len = 0;
		que_p->node[que_p->head] = p;
		que_p->head = (que_p->que_size + que_p->head - 1) % que_p->que_size;
	}
	else
	{
		p = que_p->node[(que_p->tail + index + 1) % que_p->que_size];
		for(i = 0; i < index; i++)
		{
			que_p->node[(que_p->que_size + que_p->tail + index + 1 - i) % que_p->que_size]
			= que_p->node[(que_p->que_size + que_p->tail + index + 1 - 1 - i) % que_p->que_size];
		}
		p->len = 0;
		que_p->node[(que_p->tail + 1) % que_p->que_size] = p;
		que_p->tail = (que_p->tail + 1) % que_p->que_size;
	}
	return CM_OK;
};


/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 获取队列的使用情况
   RETURN:   队列已经使用数据区
*/
extern int sys_get_static_que_used_size (struct SYS_STATIC_QUE *que_p)
{
	int ret;
	
	if (NULL == que_p)	return 0;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	ret = get_static_que_used_size (que_p);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 获取队列的使用情况
   RETURN:   队列已经空闲数据区
*/
extern int sys_get_static_que_free_size (struct SYS_STATIC_QUE *que_p)
{
	int ret;
	
	if (NULL == que_p)	return 0;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	ret = get_static_que_free_size (que_p);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}


/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 将数据添加到队列头端
   RETURN:   CM_ERROR, CM_OK   
*/

extern int sys_push_static_que_front(struct SYS_STATIC_QUE *que_p, struct SYS_STATIC_QUE_NODE *node_p)
{
	int	ret;
	u_int  used_size, index;
	
	if (NULL == que_p)	return CM_ERROR;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	used_size = get_static_que_used_size (que_p);
	if (0 == used_size)	index = 0;
	else			index = used_size;

	ret = insert_static_que (que_p, node_p, index);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 将数据添加到队列末端
   RETURN:   CM_ERROR, CM_OK   
*/

extern int sys_push_static_que_back (struct SYS_STATIC_QUE *que_p, struct SYS_STATIC_QUE_NODE *node_p)
{
	int	ret;
	
	if (NULL == que_p)	return CM_ERROR;
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	
	ret = insert_static_que (que_p, node_p, 0);
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 将数据PEEK, 不删除数据
   RETURN:   CM_OK OR CM_ERROR
   index取0到usedSize - 1之间, 取0为tail + 1,
   取usedSize - 1为head内容   
*/
extern int sys_peek_static_que 
(
	struct SYS_STATIC_QUE *que_p, 
	u_int index,
	struct SYS_STATIC_QUE_NODE *p_ret
)
{
	int	ret;

	if (NULL == que_p)	return CM_ERROR;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	ret = peek_static_que (que_p, index, p_ret);

	if (-1 != que_p->lock_flag)
	{
        sys_sem_give(&(que_p->lock_id));
	}

	return ret;
}



/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 从队列头获取数据
   RETURN:	CM_OK 或者 CM_ERROR *
*/

extern int sys_pop_static_que_front
(
	struct SYS_STATIC_QUE *que_p, 
	struct SYS_STATIC_QUE_NODE *ret_node_p
)
{
	int ret;

	if (NULL == que_p)	return CM_ERROR;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	ret = pop_static_que (que_p, get_static_que_used_size(que_p) - 1, ret_node_p);

	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}

	return ret;
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 从队列尾巴读取数据, ret_node_p为返回值
   RETURN:	CM_OK 或者 CM_ERROR 
*/

extern int sys_pop_static_que_back
(
	struct SYS_STATIC_QUE *que_p, 
	struct SYS_STATIC_QUE_NODE *ret_node_p
)
{
	int ret;

	if (NULL == que_p)	return CM_ERROR;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	
	ret = pop_static_que (que_p, 0, ret_node_p);
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}

	return ret;
}

extern int sys_pop_static_que_by_index
(
	struct SYS_STATIC_QUE *que_p, 
	int    index,
	struct SYS_STATIC_QUE_NODE *ret_p_node
)
{
	int ret;

	if (NULL == que_p)	return CM_ERROR;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}
	
	ret = pop_static_que (que_p, index, ret_p_node);
	
	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}

	return ret;	
}

/* 涉及互斥操作,暴露给用户使用 
   FUNCTION: 清除队列
*/
extern void sys_clear_static_que (struct SYS_STATIC_QUE *que_p)
{
	if (NULL == que_p)	return;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_take(&(que_p->lock_id), WAIT_FOREVER, 0);
	}

	que_p->head = 0;
	que_p->tail = 0;

	if (-1 != que_p->lock_flag)
	{
		sys_sem_give(&(que_p->lock_id));
	}
}

/*----------------------------------------------------------------------------------*/

static u_short _dnp_crc_code[256] =
{
	0x0000, 0x365e, 0x6cbc, 0x5ae2, 0xd978, 0xef26, 0xb5c4, 0x839a, 
	0xff89, 0xc9d7, 0x9335, 0xa56b, 0x26f1, 0x10af, 0x4a4d, 0x7c13, 
	0xb26b, 0x8435, 0xded7, 0xe889, 0x6b13, 0x5d4d, 0x07af, 0x31f1, 
	0x4de2, 0x7bbc, 0x215e, 0x1700, 0x949a, 0xa2c4, 0xf826, 0xce78, 
	0x29af, 0x1ff1, 0x4513, 0x734d, 0xf0d7, 0xc689, 0x9c6b, 0xaa35, 
	0xd626, 0xe078, 0xba9a, 0x8cc4, 0x0f5e, 0x3900, 0x63e2, 0x55bc, 
	0x9bc4, 0xad9a, 0xf778, 0xc126, 0x42bc, 0x74e2, 0x2e00, 0x185e, 
	0x644d, 0x5213, 0x08f1, 0x3eaf, 0xbd35, 0x8b6b, 0xd189, 0xe7d7, 
	0x535e, 0x6500, 0x3fe2, 0x09bc, 0x8a26, 0xbc78, 0xe69a, 0xd0c4, 
	0xacd7, 0x9a89, 0xc06b, 0xf635, 0x75af, 0x43f1, 0x1913, 0x2f4d, 
	0xe135, 0xd76b, 0x8d89, 0xbbd7, 0x384d, 0x0e13, 0x54f1, 0x62af, 
	0x1ebc, 0x28e2, 0x7200, 0x445e, 0xc7c4, 0xf19a, 0xab78, 0x9d26, 
	0x7af1, 0x4caf, 0x164d, 0x2013, 0xa389, 0x95d7, 0xcf35, 0xf96b, 
	0x8578, 0xb326, 0xe9c4, 0xdf9a, 0x5c00, 0x6a5e, 0x30bc, 0x06e2, 
	0xc89a, 0xfec4, 0xa426, 0x9278, 0x11e2, 0x27bc, 0x7d5e, 0x4b00, 
	0x3713, 0x014d, 0x5baf, 0x6df1, 0xee6b, 0xd835, 0x82d7, 0xb489, 
	0xa6bc, 0x90e2, 0xca00, 0xfc5e, 0x7fc4, 0x499a, 0x1378, 0x2526, 
	0x5935, 0x6f6b, 0x3589, 0x03d7, 0x804d, 0xb613, 0xecf1, 0xdaaf, 
	0x14d7, 0x2289, 0x786b, 0x4e35, 0xcdaf, 0xfbf1, 0xa113, 0x974d, 
	0xeb5e, 0xdd00, 0x87e2, 0xb1bc, 0x3226, 0x0478, 0x5e9a, 0x68c4, 
	0x8f13, 0xb94d, 0xe3af, 0xd5f1, 0x566b, 0x6035, 0x3ad7, 0x0c89, 
	0x709a, 0x46c4, 0x1c26, 0x2a78, 0xa9e2, 0x9fbc, 0xc55e, 0xf300, 
	0x3d78, 0x0b26, 0x51c4, 0x679a, 0xe400, 0xd25e, 0x88bc, 0xbee2, 
	0xc2f1, 0xf4af, 0xae4d, 0x9813, 0x1b89, 0x2dd7, 0x7735, 0x416b, 
	0xf5e2, 0xc3bc, 0x995e, 0xaf00, 0x2c9a, 0x1ac4, 0x4026, 0x7678, 
	0x0a6b, 0x3c35, 0x66d7, 0x5089, 0xd313, 0xe54d, 0xbfaf, 0x89f1, 
	0x4789, 0x71d7, 0x2b35, 0x1d6b, 0x9ef1, 0xa8af, 0xf24d, 0xc413, 
	0xb800, 0x8e5e, 0xd4bc, 0xe2e2, 0x6178, 0x5726, 0x0dc4, 0x3b9a, 
	0xdc4d, 0xea13, 0xb0f1, 0x86af, 0x0535, 0x336b, 0x6989, 0x5fd7, 
	0x23c4, 0x159a, 0x4f78, 0x7926, 0xfabc, 0xcce2, 0x9600, 0xa05e, 
	0x6e26, 0x5878, 0x029a, 0x34c4, 0xb75e, 0x8100, 0xdbe2, 0xedbc, 
	0x91af, 0xa7f1, 0xfd13, 0xcb4d, 0x48d7, 0x7e89, 0x246b, 0x1235
};

extern u_short sys_get_dnp_crc(u_char *data, u_char len)
{
	u_short code;
	u_char  i, crc_l, crc_h;
	
	crc_l = 0;  crc_h = 0;
	
	for (i = 0; i < len; i++) 
	{
		code = _dnp_crc_code[crc_l ^ data[i]];
		crc_l = crc_h ^ LSB(code);
		crc_h = MSB(code);
	}
	
	crc_l = crc_l ^ 0xff;
	crc_h = crc_h ^ 0xff;

	return (crc_l | (crc_h << 8));
}

extern void sys_tool_fill_uchar_by_ushort(u_char *dest, u_int ushort_var, BOOL reverse_flag)
{
	if (reverse_flag)
	{
		dest[1] = LSB(ushort_var);
		dest[0] = MSB(ushort_var);
	}
	else
	{
		dest[0] = LSB(ushort_var);
		dest[1] = MSB(ushort_var);
	}
}

extern void sys_tool_fill_uchar_by_uint(u_char *dest, u_int uint_var, BOOL reverse_flag)
{
	if (reverse_flag)
	{
		dest[3] = LSB(LSW(uint_var));
		dest[2] = MSB(LSW(uint_var));
		dest[1] = LSB(MSW(uint_var));
		dest[0] = MSB(MSW(uint_var));
	}
	else
	{
		dest[0] = LSB(LSW(uint_var));
		dest[1] = MSB(LSW(uint_var));
		dest[2] = LSB(MSW(uint_var));
		dest[3] = MSB(MSW(uint_var));
	}
}

extern void sys_tool_fill_uchar_by_float(u_char *dest, float float_var, BOOL reverse_flag)
{
	u_char *p_float;
	
	p_float = (u_char *)&float_var;
	if (reverse_flag)
	{
		dest[3] = p_float[0];
		dest[2] = p_float[1];
		dest[1] = p_float[2];
		dest[0] = p_float[3];
	}
	else
	{
		dest[0] = p_float[0];
		dest[1] = p_float[1];
		dest[2] = p_float[2];
		dest[3] = p_float[3];
	}
}

extern u_short sys_tool_uchar_to_ushort(u_char *src, BOOL reverse_flag)
{
	if (reverse_flag)
	{
		return (src[1] | (src[0] << 8));
	}
	else
	{
		return (src[0] | (src[1] << 8));
	}
}

extern u_int sys_tool_uchar_to_uint(u_char *src, BOOL reverse_flag)
{
	if (reverse_flag)
	{
		return (src[3] | (src[2] << 8) | (src[1] << 16) | (src[0] << 24));
	}
	{
		return (src[0] | (src[1] << 8) | (src[2] << 16) | (src[3] << 24));
	}
}

extern struct SYS_BYTE_QUE *sys_create_byte_que(u_short size)
{
	struct SYS_BYTE_QUE *p_que;

	if (0 == size)                    return NULL;
	if (size > SYS_MAX_BYTE_QUE_SIZE) return NULL;

	p_que = (struct SYS_BYTE_QUE *)malloc(sizeof(struct SYS_BYTE_QUE));
	if (NULL == p_que) return NULL;

	p_que->buffer = (u_char *)malloc(size);
	if (NULL == p_que->buffer)
	{
		free(p_que);
		return NULL;
	}
	
	p_que->size = size;
	p_que->head = 0;
	p_que->tail = 0;
	return p_que;
};

extern void sys_free_byte_que(struct SYS_BYTE_QUE *p_que)
{
	if (NULL == p_que) return;
	
	if (NULL != p_que->buffer) free(p_que->buffer);
	
	free(p_que);
}

extern u_short sys_get_byte_que_used_size(struct SYS_BYTE_QUE *p_que)
{
	return (p_que->size + p_que->head - p_que->tail) % p_que->size;
};

extern u_short sys_get_byte_que_free_size(struct SYS_BYTE_QUE *p_que)
{
	return (p_que->size - 1 - sys_get_byte_que_used_size(p_que));
};

extern u_short sys_push_byte_que_back(struct SYS_BYTE_QUE *p_que, u_char *buffer, u_short len)
{
	u_short i, ret;

	if (NULL == p_que)  return 0;

	if ((ret = sys_get_byte_que_free_size(p_que)) > len)  ret = len;

	for (i = 0; i < ret; i++)
	{
		p_que->buffer[p_que->head] = buffer[i];
		p_que->head = (p_que->head + 1) % p_que->size;
	}
	return ret;
}

extern u_short sys_push_byte_que_front(struct SYS_BYTE_QUE *p_que, u_char *buffer, u_short len)
{
	u_short i, ret;

	if (NULL == p_que)  return 0;

	if ((ret = sys_get_byte_que_free_size(p_que)) > len)  ret = len;

	for (i = 0; i < ret; i++)
	{
		p_que->tail = (p_que->size + p_que->tail - 1) % p_que->size;
		p_que->buffer[p_que->tail] = buffer[i];
	}
	return ret;
}

extern u_short sys_pop_byte_que_front(struct SYS_BYTE_QUE *p_que, u_char *buffer, u_short max_len)
{
	u_short i, ret;

	if (p_que == NULL)  return 0;

	if ((ret = sys_get_byte_que_used_size(p_que)) == 0)  return 0;
	if (ret > max_len)  ret = max_len;

	for (i = 0; i < ret; i++)
	{
		buffer[i] = p_que->buffer[p_que->tail];
		p_que->tail = (p_que->tail + 1) % p_que->size;
	}
	return ret;
}

extern u_short sys_pop_byte_que_back(struct SYS_BYTE_QUE *p_que, u_char *buffer, u_short max_len)
{
	u_short i, ret;

	if (p_que == NULL)  return 0;

	if ((ret = sys_get_byte_que_used_size(p_que)) == 0)  return 0;
	if (ret > max_len)  ret = max_len;

	for (i = 0; i < ret; i++)
	{
		p_que->head = (p_que->size + p_que->head - 1) % p_que->size;
		buffer[i] = p_que->buffer[p_que->head];
	}
	return ret;
}

extern u_short sys_peek_byte_que_front(struct SYS_BYTE_QUE *p_que, u_char *buffer, u_short max_len)
{
	u_short i, ret;

	if (p_que == NULL)  return 0;

	if ((ret = sys_get_byte_que_used_size(p_que)) == 0)  return 0;
	if (ret > max_len)  ret = max_len;

	for (i = 0; i < ret; i++)
	{
		buffer[i] = p_que->buffer[(p_que->tail + i) % p_que->size];
	}
	return ret;
}

extern u_short sys_peek_byte_que_back(struct SYS_BYTE_QUE *p_que, u_char *buffer, u_short max_len)
{
	u_short i, ret;

	if (p_que == NULL)  return 0;

	if ((ret = sys_get_byte_que_used_size(p_que)) == 0)  return 0;
	if (ret > max_len)  ret = max_len;

	for (i = 0; i < ret; i++)
	{
		buffer[i] = p_que->buffer[(p_que->size + p_que->head - 1 - i) % p_que->size];
	}
	return ret;
}


extern void sys_clear_byte_que(struct SYS_BYTE_QUE *p_que)
{
	if (NULL == p_que)	return;

	p_que->head = 0;
	p_que->tail = 0;
}

extern int sys_tool_get_max(int *p_data, int num)
{
	int ix, max_num;
	
	max_num = p_data[0];
	
	for (ix = 0; ix < num; ix++)
	{
		if (max_num < p_data[ix]) max_num = p_data[ix];
	}
	
	return max_num;
}

#define _CONSOLE_DEBUG_PRINTF_

extern void mdl_pro_printf(const char *format,...)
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
    
    my_printf("%s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("%s \n",str);
    #endif
    
    return;
}

//解析gdd
int decode_103gdd(u_char *pbuf,int ilen, iec103_gdd *pGdd)
{
	pGdd->quality = VALID_TYPE;
	if ((pbuf[1] + 3) > ilen)
		return 0;
	switch (pbuf[0]) //类型
	{
	case 0x01://ascii8
	{
		break;
	}
	case 0x03://无符号整数
		if (pbuf[1] == 0x01)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 1);
			pGdd->uVal.float_val = pGdd->uVal.cuVal;
		}
		else if (pbuf[1] == 0x02)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 2);
			pGdd->uVal.float_val = pGdd->uVal.suVal;
		}
		else if (pbuf[1] == 0x04)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 4);
			pGdd->uVal.float_val = pGdd->uVal.uint_val;
		}
		break;
	case 0x04://整数
		if (pbuf[1] == 0x01)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 1);
			pGdd->uVal.float_val = pGdd->uVal.cVal;
		}
		else if (pbuf[1] == 0x02)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 2);
			pGdd->uVal.float_val = pGdd->uVal.sVal;
		}
		else if (pbuf[1] == 0x04)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 4);
			pGdd->uVal.float_val = pGdd->uVal.ival;
		}
		break;
	case 0x05://无符号浮点
	case 0x06://浮点数
	case 0x07://ieee短实数
		if (pbuf[1] == 4)
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 4);
		}
		break;
	case 0x08://ieee实数
		if (pbuf[1] == 8)
		{
			double dbVal = 0;
			memcpy(&dbVal, &pbuf[3], 8);
			pGdd->uVal.float_val = dbVal;
		}
		break;
	case 0x09://双点信息
		if (pbuf[1] == 1)
		{
			pGdd->uVal.suVal = (0x03 & pbuf[3]);
		}
		break;
	case 0x0A://单点信息
		if (pbuf[1] == 1)
		{
			pGdd->uVal.suVal = (pbuf[3] != 0) ? 0x02 : 0x01;
		}
		break;
	case 0x0B://带瞬变和差错的双点信息
		if (pbuf[1] == 1)
		{
			pGdd->uVal.suVal = (0x03 & pbuf[3]);
			//pGdd->quality = (0x02 & pbuf[3]);
		}
		break;
	case 0x0c://带品质描述的被测值
		if (pbuf[1] == 0x01)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 1);
			//pGdd->quality = (pGdd->uVal.cuVal & 0x03);
			pGdd->uVal.float_val = (pGdd->uVal.cVal);
		}
		else if (pbuf[1] == 0x02)//长度
		{
			//memcpy(pGdd->uVal.avalue, &pbuf[3], 2);
			//pGdd->quality = (pGdd->uVal.suVal & 0x03);
			//pGdd->uVal.float_val = (pGdd->uVal.sVal);
			int s_val;
			s_val = (pbuf[4] >> 4) & 0x01;
			if (s_val == 0)
			{
				pGdd->uVal.float_val = (pbuf[4] & 0xf) * 256 + pbuf[3];
			}
			else
			{
				pGdd->uVal.float_val = ((pbuf[4] & 0xf) * 256 + pbuf[3]) * (-1);
			}
		}
		else if (pbuf[1] == 0x04)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 4);
			//pGdd->quality = (pGdd->uVal.uint_val & 0x03);
			pGdd->uVal.float_val = (pGdd->uVal.ival);
		}
		break;
	case 0x0e://二进制时间
		if (pbuf[1] == 0x07)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[3], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[5] & 0x3f);
			pGdd->sysTime.hour = (pbuf[6] & 0x1f);
			pGdd->sysTime.day = (pbuf[7] & 0x1f);
			pGdd->sysTime.month = (pbuf[8] & 0x0f);
			pGdd->sysTime.year = (pbuf[9] & 0x7f);
		}
		break;
	case 0x12://带时标的报文
		if (pbuf[1] == 0x06)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[4], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[6] & 0x3f);
			pGdd->sysTime.hour = (pbuf[7] & 0x1f);

			pGdd->uVal.suVal = (0x03 & pbuf[3]);
		}
		break;
	case 0x13://带相对时间的时标报文
		if (pbuf[1] == 10)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[8], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[10] & 0x3f);
			pGdd->sysTime.hour = (pbuf[11] & 0x1f);

			pGdd->uVal.suVal = (0x03 & pbuf[3]);
		}
		break;
	case 0x14://带相对时间的被测值
		if (pbuf[1] == 12)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[11], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[13] & 0x3f);
			pGdd->sysTime.hour = (pbuf[14] & 0x1f);

			memcpy(pGdd->uVal.avalue, &pbuf[3], 4);
		}
		break;
	case 201: //二进制计数器读数CP40
	case 202: //CP64
		break;
	case 203://7带时标的报文  *继保附加*
		if (pbuf[1] == 0x09)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[4], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[6] & 0x3f);
			pGdd->sysTime.hour = (pbuf[7] & 0x1f);
			pGdd->sysTime.day = (pbuf[8] & 0x1f);
			pGdd->sysTime.month = (pbuf[9] & 0x0f);
			pGdd->sysTime.year = (pbuf[10] & 0x7f);

			pGdd->uVal.suVal = (0x03 & pbuf[3]);
		}
		break;
	case 204://7带相对时间的时标报文 *继保附加*
		if (pbuf[1] == 13)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[8], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[10] & 0x3f);
			pGdd->sysTime.hour = (pbuf[11] & 0x1f);
			pGdd->sysTime.day = (pbuf[12] & 0x1f);
			pGdd->sysTime.month = (pbuf[13] & 0x0f);
			pGdd->sysTime.year = (pbuf[14] & 0x7f);

			pGdd->uVal.suVal = (0x03 & pbuf[3]);
		}
		break;
	case 205://7带相对时间的被测值  *继保附加*
		if (pbuf[1] == 15)//长度
		{
			memcpy(pGdd->uVal.avalue, &pbuf[11], 2);
			pGdd->sysTime.msecond = pGdd->uVal.suVal % 1000;
			pGdd->sysTime.second = pGdd->uVal.suVal / 1000;
			pGdd->sysTime.minute = (pbuf[13] & 0x3f);
			pGdd->sysTime.hour = (pbuf[14] & 0x1f);
			pGdd->sysTime.day = (pbuf[15] & 0x1f);
			pGdd->sysTime.month = (pbuf[16] & 0x0f);
			pGdd->sysTime.year = (pbuf[17] & 0x7f);

			memcpy(pGdd->uVal.avalue, &pbuf[3], 4);
		}
		break;
	default:
		break;
	}
	return 0;
}
