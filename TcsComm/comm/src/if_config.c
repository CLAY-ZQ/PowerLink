/********************************************************************
	created:	2016/08/19
	created:	19:8:2016   10:40
	filename: 	D:\rd\src_code\F28M35_PRJ\dtu\dtu_arm\source\ip_config.c
	file path:	D:\rd\src_code\F28M35_PRJ\dtu\dtu_arm\source
	file base:	ip_config
	file ext:	c
	author:		
	purpose:	ip config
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

#include "data_types.h"
#include "if_config.h"
#include "board_cfg.h"

char * if_name [NET_NUM] = {
	"eth1", "eth2", "eth3", "eth4"
};

int regen_mac_addr (mac_addr_t mac_addr)
{
	time_t seed;
	int rand_num;

	seed = time (NULL) + (int)mac_addr;

	srand (seed);
	rand_num = rand ();

	mac_addr [0] = OUI_ZD_0;
	mac_addr [1] = OUI_ZD_1;
	mac_addr [2] = OUI_ZD_2;
	mac_addr [3] = (rand_num) & 0xff;
	mac_addr [4] = (rand_num >> 4) & 0xff;
	mac_addr [5] = (rand_num >> 8) & 0xff;

	return 0;
}

int set_if_ip_addr (char * et, u_int ip_no, u_int ip_addr, u_int net_mask)
{
	char eth_name [16];
	char cmd_buf [100];

	if (ip_no == 0) {
		strcpy (eth_name, et);
	}
	else {
		sprintf (eth_name, "%s:%d", et, ip_no - 1);
	}

	sprintf (cmd_buf, "ifconfig %s %d.%d.%d.%d netmask %d.%d.%d.%d up", 
		eth_name,
		(ip_addr >> 24) & 0xff,
		(ip_addr >> 16) & 0xff,
		(ip_addr >> 8) & 0xff,
		ip_addr & 0xff,
		(net_mask >> 24) & 0xff,
		(net_mask >> 16) & 0xff,
		(net_mask >> 8) & 0xff,
		net_mask & 0xff);

	system (cmd_buf);

	return 0;
}

int set_if_gateway (u_int dst_net, u_int dst_mask, u_int gateway)
{
	char cmd_buf [100];

	sprintf (cmd_buf, "route add -net %d.%d.%d.%d netmask %d.%d.%d.%d gw %d.%d.%d.%d", 
		(dst_net >> 24) & 0xff,
		(dst_net >> 16) & 0xff,
		(dst_net >> 8) & 0xff,
		dst_net & 0xff,
		(dst_mask >> 24) & 0xff,
		(dst_mask >> 16) & 0xff,
		(dst_mask >> 8) & 0xff,
		dst_mask & 0xff,
		(gateway >> 24) & 0xff,
		(gateway >> 16) & 0xff,
		(gateway >> 8) & 0xff,
		gateway & 0xff);

	system (cmd_buf);
	
	return 0;
}

int get_mac_addr (char * eth, mac_addr_t mac_addr)
{
	int i;

	for (i = 0; i < NET_NUM; i++) {
		if (strcmp (eth, if_name [i]) == 0) {
			memcpy (mac_addr, g_para.if_mac_addr [i], 6);
			break;
		}
	}

	return 0;
}

int set_mac_addr (char * eth, mac_addr_t mac_addr)
{
	int i;
	char cmd_buf [100];

	for (i = 0; i < NET_NUM; i++) {
		if (strcmp (eth, if_name [i]) == 0) {
			memcpy (g_para.if_mac_addr [i], mac_addr, 6);
			break;
		}
	}

	if (i < NET_NUM) {
		sprintf (cmd_buf, "ifconfig %s down", eth);
		system (cmd_buf);

		sprintf (cmd_buf, "ifconfig %s hw ether %02x:%02x:%02x:%02x:%02x:%02x", 
			eth,
			mac_addr [0], mac_addr [1],	mac_addr [2],
			mac_addr [3], mac_addr [4],	mac_addr [5]);
		system (cmd_buf);

		sprintf (cmd_buf, "ifconfig %s up", eth);
		system (cmd_buf);

		if (save_board_cfg () != 0) {
			printf ("save board cfg error\n");
			return -1;
		}
	}

	return 0;
}

