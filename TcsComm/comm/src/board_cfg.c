/********************************************************************
	created:	2017/10/11
	created:	11:10:2017   22:31
	filename: 	\\192.168.213.129\prog\lv_pb_plat\lv_pb_plat\inc\check_code.h
	file path:	\\192.168.213.129\prog\lv_pb_plat\lv_pb_plat\inc
	file base:	check_code
	file ext:	h
	author:		zhouxf
	purpose:	board config
*********************************************************************/
#ifndef _WIN32
#include <unistd.h>
#include <semaphore.h>
#include <sys/time.h>
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "file_manage.h"
#include "board_cfg.h"
#include "if_config.h"

board_config_t g_para;

int read_board_cfg (FILE * fp, board_config_t * g_p)
{
	int ret = 0, len, i, j;
	char * file_buf, tmp_buf [64];
	u_int size;

	len = get_file_len (fp, NULL) + 16;
	file_buf = (char *)malloc (len);
	
	do {
		if ((ret = get_file (fp, file_buf)) < 0) {
			break;
		}
		file_buf [ret] = 0;

		for (i = 0; i < NET_NUM; i++) {
			sprintf (tmp_buf, ETH_MAC_ADDR, i);
			if ((ret = read_item_hex_seq (file_buf, tmp_buf, g_p->if_mac_addr [i], &size)) != 0) {
				break;
			}
			if (size != 6) {
				break;
			}
			if (
				(g_p->if_mac_addr [i][0] & 0x01) ||
				(
				 (g_p->if_mac_addr [i][0] == 0x00) &&
				 (g_p->if_mac_addr [i][1] == 0x00) &&
				 (g_p->if_mac_addr [i][2] == 0x00)
				)
			   ) {
				ret = -1;
				break;
			}
		}
		if (ret != 0) {
			break;
		}

		if ((ret = read_item_u32_hex (file_buf, PROT_UART_DISTRBT_CN, (u_int *)&g_p->prot_uart_distrbt)) != 0) {
			break;
		}
		if ((ret = read_item_u32_hex (file_buf, PROT_ETH_DISTRBT_CN, (u_int *)&g_p->prot_eth_distrbt)) != 0) {
			break;
		}
		if ((ret = read_item_u32_hex (file_buf, COMM_UART_DISTRBT_CN, (u_int *)&g_p->comm_uart_distrbt)) != 0) {
			break;
		}
		if ((ret = read_item_u32_hex (file_buf, COMM_ETH_DISTRBT_CN, (u_int *)&g_p->comm_eth_distrbt)) != 0) {
			break;
		}

		for (i = 0; i < NET_NUM; i++) {
			for (j = 0; j < IP_NUM_PER_IF; j++) {
				sprintf (tmp_buf, IFx_IPx_CN, i + 1, j + 1);
				if ((ret = read_item_u32_hex (file_buf, tmp_buf, (u_int *)&g_p->ip_addr [i][j])) != 0) {
					break;
				}
				sprintf (tmp_buf, IFx_MASKx_CN, i + 1, j + 1);
				if ((ret = read_item_u32_hex (file_buf, tmp_buf, (u_int *)&g_p->subnet_mask [i][j])) != 0) {
					break;
				}
			}
			if (ret != 0) {
				break;
			}
			for (j = 0; j < GW_NUM_PER_IF; j++) {
				sprintf (tmp_buf, IFx_DSTNETx_CN, i + 1, j + 1);
				if ((ret = read_item_u32_hex (file_buf, tmp_buf, (u_int *)&g_p->dst_net [i][j])) != 0) {
					break;
				}
				sprintf (tmp_buf, IFx_GWMASKx_CN, i + 1, j + 1);
				if ((ret = read_item_u32_hex (file_buf, tmp_buf, (u_int *)&g_p->gw_mask [i][j])) != 0) {
					break;
				}
				sprintf (tmp_buf, IFx_GWx_CN, i + 1, j + 1);
				if ((ret = read_item_u32_hex (file_buf, tmp_buf, (u_int *)&g_p->gateway [i][j])) != 0) {
					break;
				}
			}
			if (ret != 0) {
				break;
			}
		}
		if (ret != 0) {
			break;
		}

		if ((ret = read_item_u32_hex (file_buf, RING_MASK_CN, (u_int *)&g_p->ring_mask)) != 0) {
			break;
		}

		if ((ret = read_item_u32_hex (file_buf, FIBER_MASK_CN, (u_int *)&g_p->fiber_mask)) != 0) {
			break;
		}
	} while (0);

	free (file_buf);

	return ret;
}

int write_board_cfg (FILE * fp, board_config_t * g_p)
{
	int ret = 0, i, j;
	unsigned int len = 0, bytes_written;
	char file_buf [0x2000], tmp_buf [32];

	memset (file_buf, 0, sizeof (file_buf));

	len += write_cfg_header (file_buf + len, "Board Configs");

	len += write_cfg_comment (file_buf + len, "网口xIP1, 网口x掩码1", 1);
	len += write_cfg_comment (file_buf + len, "网口x目的网络1, 网口x网关掩码1, 网口x网关1", 0);
	len += write_cfg_comment (file_buf + len, "环网掩码, 以上参数请勿手动修改", 2);

	for (i = 0; i < NET_NUM; i++) {
		sprintf (tmp_buf, ETH_MAC_ADDR, i);
		len += write_item_hex_seq (file_buf + len, tmp_buf, g_p->if_mac_addr [i], 6);
	}

	len += write_item_u32_hex (file_buf + len, PROT_UART_DISTRBT_CN, g_p->prot_uart_distrbt);

	len += write_item_u32_hex (file_buf + len, COMM_UART_DISTRBT_CN, g_p->comm_uart_distrbt);

	len += write_item_u32_hex (file_buf + len, PROT_ETH_DISTRBT_CN, g_p->prot_eth_distrbt);

	len += write_item_u32_hex (file_buf + len, COMM_ETH_DISTRBT_CN, g_p->comm_eth_distrbt);

	for (i = 0; i < NET_NUM; i++) {
		for (j = 0; j < IP_NUM_PER_IF; j++) {
			sprintf (tmp_buf, IFx_IPx_CN, i + 1, j + 1);
			len += write_item_u32_hex (file_buf + len, tmp_buf, g_p->ip_addr [i][j]);

			sprintf (tmp_buf, IFx_MASKx_CN, i + 1, j + 1);
			len += write_item_u32_hex (file_buf + len, tmp_buf, g_p->subnet_mask [i][j]);
		}
		for (j = 0; j < GW_NUM_PER_IF; j++) {
			sprintf (tmp_buf, IFx_DSTNETx_CN, i + 1, j + 1);
			len += write_item_u32_hex (file_buf + len, tmp_buf, g_p->dst_net [i][j]);

			sprintf (tmp_buf, IFx_GWMASKx_CN, i + 1, j + 1);
			len += write_item_u32_hex (file_buf + len, tmp_buf, g_p->gw_mask [i][j]);

			sprintf (tmp_buf, IFx_GWx_CN, i + 1, j + 1);
			len += write_item_u32_hex (file_buf + len, tmp_buf, g_p->gateway [i][j]);
		}
	}

	len += write_item_u32_hex (file_buf + len, RING_MASK_CN, g_p->ring_mask);

	len += write_item_u32_hex (file_buf + len, FIBER_MASK_CN, g_p->fiber_mask);
	
	len += write_cfg_tailer (file_buf + len);

	file_buf [len] = 0;

	bytes_written = FWRITE (file_buf, len, 1, fp);
	if (len != bytes_written) {
		ret = -1;
	}

	return ret;
}

int def_board_cfg (board_config_t * g_p)
{
	int i;

	regen_mac_addr (g_p->if_mac_addr [0]);
	for (i = 1; i < NET_NUM; i++) {
		memcpy (g_p->if_mac_addr [i], g_p->if_mac_addr [i - 1], sizeof (mac_addr_t));
		g_p->if_mac_addr [i][5]++;
	}

	g_p->prot_uart_distrbt = 0x07;		/* CPU三个口默认分给保护 */
	g_p->comm_uart_distrbt = 0xf8;		/* 扩展口默认分给通信 */
	g_p->prot_eth_distrbt = 0x03;		/* 保护用1,2口 */
	g_p->comm_eth_distrbt = 0x0c;		/* 通讯用3,4口 */

	memset (g_p->ip_addr, 0, sizeof (g_p->ip_addr));
	memset (g_p->subnet_mask, 0, sizeof (g_p->subnet_mask));
	memset (g_p->dst_net, 0, sizeof (g_p->dst_net));
	memset (g_p->gateway, 0, sizeof (g_p->gateway));
	memset (g_p->gw_mask, 0, sizeof (g_p->gw_mask));

	for (i = 0; i < NET_NUM; i++) {
		g_p->ip_addr [i][0] = DEF_IF_IPx(i);
		g_p->subnet_mask [i][0] = DEF_IF_MASKx(i);
		g_p->dst_net [i][0] = DEF_DST_NETx(i);
		g_p->gateway [i][0] = DEF_GWx(i);
		g_p->gw_mask [i][0] = DEF_GW_MASKx(i);
	}

	g_p->ring_mask = 0x00;		/* 默认不启用环网 */
	g_p->fiber_mask = 0x00;		/* 默认全电口 */

	return 0;
}

int chk_board_cfg (board_config_t * g_p)
{
	int i, j, ret = 0;
	mac_addr_t1 * pmac;

	for (i = 0; i < NET_NUM; i++) {
		pmac = &g_p->if_mac_addr [i];
		if ((* pmac) [0] & 0x01) {
			printf ("err: mac%d is a multicast address\n", i);
			ret = -1;
		}
	}

	if ((g_p->prot_uart_distrbt & 0xff) != g_p->prot_uart_distrbt) {
		printf ("err: protect uart distributes 0x%x\n", g_p->prot_uart_distrbt);
		ret = -1;
	}

	if ((g_p->comm_uart_distrbt & 0xff) != g_p->comm_uart_distrbt) {
		printf ("err: comm uart distributes 0x%x\n", g_p->comm_uart_distrbt);
		ret = -1;
	}

	if ((g_p->prot_uart_distrbt & g_p->comm_uart_distrbt) != 0) {
		printf ("err: protect or comm uart distributes 0x%x:0x%x\n",g_p->prot_uart_distrbt, g_p->comm_uart_distrbt);
		ret = -1;
	}

	if ((g_p->prot_eth_distrbt & 0x0f) != g_p->prot_eth_distrbt) {
		printf ("err: protect ethernet port distributes 0x%x\n", g_p->prot_eth_distrbt);
		ret = -1;
	}

	if ((g_p->comm_eth_distrbt & 0x0f) != g_p->comm_eth_distrbt) {
		printf ("err: comm ethernet port distributes 0x%x\n", g_p->comm_eth_distrbt);
		ret = -1;
	}

	if ((g_p->prot_eth_distrbt & g_p->comm_eth_distrbt) != 0) {
		printf ("err: protect or comm ethernet port distributes 0x%x:0x%x\n",g_p->prot_eth_distrbt, g_p->comm_eth_distrbt);
		ret = -1;
	}

	for (i = 0; i < NET_NUM; i++) {
		for (j = 0; j < IP_NUM_PER_IF; j++) {
			if (/*g_p->ip_addr [i][j] == 0 || */g_p->ip_addr [i][j] == 0xffffffff) {
				printf ("err: net %d ip %d 0x%x\n", i, j, g_p->ip_addr [i][j]);
				ret = -1;
			}
			if (/*g_p->subnet_mask [i][j] == 0 || */g_p->subnet_mask [i][j] == 0xffffffff) {
				printf ("err: net %d subnet_mask %d 0x%x\n", i, j, g_p->ip_addr [i][j]);
				ret = -1;
			}
		}

		for (j = 0; j < GW_NUM_PER_IF; j++) {
			if (/*g_p->dst_net [i][j] == 0 || */g_p->dst_net [i][j] == 0xffffffff) {
				printf ("err: net %d dst_net %d 0x%x\n", i, j, g_p->dst_net [i][j]);
				ret = -1;
			}
			if (/*g_p->gw_mask [i][j] == 0 || */g_p->gw_mask [i][j] == 0xffffffff) {
				printf ("err: net %d gw_mask %d 0x%x\n", i, j, g_p->gw_mask [i][j]);
				ret = -1;
			}
			if (/*g_p->gateway [i][j] == 0 || */g_p->gateway [i][j] == 0xffffffff) {
				printf ("err: net %d gateway %d 0x%x\n", i, j, g_p->gateway [i][j]);
				ret = -1;
			}
		}
	}

	if ((g_p->ring_mask & 0x0f) != g_p->ring_mask) {
		printf ("err: ring mask 0x%x\n", g_p->ring_mask);
		ret = -1;
	}

	if ((g_p->fiber_mask & 0x0f) != g_p->fiber_mask) {
		printf ("err: fiber mask 0x%x\n", g_p->fiber_mask);
		ret = -1;
	}

	return ret;
}

int reset_board_cfg ()
{
	char cmd_buf [64];

	sprintf (cmd_buf, "cp %s %s.bak", BOARD_CFG, BOARD_CFG);
	system (cmd_buf);

	return def_board_cfg (&g_para);
}

int open_board_cfg ()
{
	FILE * fp;
	int ret = 0;

	fp = sys_fopen (BOARD_CFG, "r");
	if (fp == NULL) {
		printf ("fail to open board cfg file\n");
		return -1;
	}

	if (read_board_cfg (fp, &g_para) != 0) {
		printf ("fail to read board cfg\n");
		ret = -1;
	}
	sys_fclose (fp);

	return ret;
}

int save_board_cfg ()
{
	FILE * fp;
	int ret = 0;

	fp = sys_fopen (BOARD_CFG, "w");
	if (fp == NULL) {
		printf ("fail to create board cfg file\n");
		return -1;
	}

	if (write_board_cfg (fp, &g_para) != 0) {
		printf ("fail to write board cfg\n");
		ret = -1;
	}
	sys_fclose (fp);

	return ret;
}

int check_board_cfg ()
{
	return chk_board_cfg (&g_para);
}

int show_board_cfg ()
{
	int i, j;
	unsigned int temp1, temp2, temp3;

	printf ("Board Configs:\n");
	printf (" prot_uart_distrbt : 0x%04X\n", g_para.prot_uart_distrbt);
	printf (" comm_uart_distrbt : 0x%04X\n", g_para.comm_uart_distrbt);
	printf (" prot_eth_distrbt  : 0x%04X\n", g_para.prot_eth_distrbt);
	printf (" comm_eth_distrbt  : 0x%04X\n", g_para.comm_eth_distrbt);

	for (i = 0; i < NET_NUM; i++) {
		printf (" %s: MAC %02x:%02x:%02x:%02x:%02x:%02x\n", if_name [i],
			g_para.if_mac_addr [i][0], g_para.if_mac_addr [i][1], g_para.if_mac_addr [i][2],
			g_para.if_mac_addr [i][3], g_para.if_mac_addr [i][4], g_para.if_mac_addr [i][5]);
		for (j = 0; j < IP_NUM_PER_IF; j++) {
			temp1 = g_para.ip_addr [i][j];
			temp2 = g_para.subnet_mask [i][j];
			printf ("     IP%d %d.%d.%d.%d Mask %d.%d.%d.%d\n", j,
				(temp1 >> 24) & 0xff, (temp1 >> 16) & 0xff, (temp1 >> 8) & 0xff, temp1 & 0xff,
				(temp2 >> 24) & 0xff, (temp2 >> 16) & 0xff, (temp2 >> 8) & 0xff, temp2 & 0xff);
		}
		for (j = 0; j < GW_NUM_PER_IF; j++) {
			temp1 = g_para.dst_net [i][j];
			temp2 = g_para.gw_mask [i][j];
			temp3 = g_para.gateway [i][j];
			printf ("     DstNet%d %d.%d.%d.%d GW Mask %d.%d.%d.%d GW %d.%d.%d.%d\n", j,
				(temp1 >> 24) & 0xff, (temp1 >> 16) & 0xff, (temp1 >> 8) & 0xff, temp1 & 0xff,
				(temp2 >> 24) & 0xff, (temp2 >> 16) & 0xff, (temp2 >> 8) & 0xff, temp2 & 0xff,
				(temp3 >> 24) & 0xff, (temp3 >> 16) & 0xff, (temp3 >> 8) & 0xff, temp3 & 0xff);
		}
	}

	printf (" ring_mask         : 0x%04X\n", g_para.ring_mask);
	printf (" fiber_mask        : 0x%04X\n", g_para.fiber_mask);

	return 0;
}
