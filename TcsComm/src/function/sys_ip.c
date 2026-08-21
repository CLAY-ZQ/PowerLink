/*获取网络参数

*/

#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#else
#include <WinSock2.h>
#include <Iphlpapi.h>
#pragma comment(lib,"Iphlpapi.lib")
#endif
#include "sys_extern.h"

/*
获取IP地址
*/
int sys_get_ip()
{
#ifndef _WIN32
#ifdef _XILINX_PLF
	int insock;
	struct ifreq ifr;
	insock = socket(AF_INET, SOCK_DGRAM, 0);

	strcpy(ifr.ifr_name, "eth0");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
	{
		//perror("ioctl");
		close(insock);
		return -1;
	}
	printf("eth0:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));

	sys_ethnet1_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
	sys_ethnet1_ip = htonl(sys_ethnet1_ip);

	strcpy(ifr.ifr_name, "eth1");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
	{
		//perror("ioctl");
		close(insock);
		return -1;
	}
	printf("eth1:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));

	sys_ethnet2_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
	sys_ethnet2_ip = htonl(sys_ethnet2_ip);

	strcpy(ifr.ifr_name, "eth2");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
	{
		//perror("ioctl");
		close(insock);
		return -1;
	}
	else
	{
		printf("eth2:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));
		sys_ethnet3_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
		sys_ethnet3_ip = htonl(sys_ethnet3_ip);
	}

	strcpy(ifr.ifr_name, "eth3");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
	{
		//perror("ioctl");
		close(insock);
		return -1;
	}
	else
	{
		printf("eth3:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));
		sys_ethnet4_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
		sys_ethnet4_ip = htonl(sys_ethnet4_ip);
	}
#elif defined(_INTEL_UBUNTU)
	int insock;
	struct ifreq ifr;
	insock = socket(AF_INET, SOCK_DGRAM, 0);

	strcpy(ifr.ifr_name, "enp1s0");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
		perror("enp1s0");
	printf("enp1s0:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));

	sys_ethnet1_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
	sys_ethnet1_ip = htonl(sys_ethnet1_ip);

	strcpy(ifr.ifr_name, "enp2s0");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
		perror("enp2s0");
	printf("enp2s0:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));

	sys_ethnet2_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
	sys_ethnet2_ip = htonl(sys_ethnet2_ip);

	strcpy(ifr.ifr_name, "enp4s0f0");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
		perror("enp4s0f0");
	else
	{
		printf("enp4s0f0:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));
		sys_ethnet3_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
		sys_ethnet3_ip = htonl(sys_ethnet3_ip);
	}

	strcpy(ifr.ifr_name, "enp4s0f1");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
		perror("enp4s0f1");
	else
	{
		printf("enp4s0f1:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));
		sys_ethnet4_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
		sys_ethnet4_ip = htonl(sys_ethnet4_ip);
	}
#else
	int insock;
	struct ifreq ifr;
	insock = socket(AF_INET, SOCK_DGRAM, 0);

	strcpy(ifr.ifr_name, "eth0");
	//SIOCGIFADDR标志代表获取接口地址
	if (ioctl(insock, SIOCGIFADDR, &ifr) < 0)
		perror("ioctl");
	printf("eth0:%s\n", inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr));

	sys_ethnet1_ip = ((struct sockaddr_in*)&(ifr.ifr_addr))->sin_addr.s_addr;
	sys_ethnet1_ip = htonl(sys_ethnet1_ip);
#endif
#else
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
	int  iNet = 0;
	IP_ADAPTER_INFO aIpAdapterInfo[10];// 10个网卡空间 足够了 
	PIP_ADAPTER_INFO cur = aIpAdapterInfo;
	unsigned long stSize = sizeof(IP_ADAPTER_INFO) * 10;
	// 获取所有网卡信息，参数二为输入输出参数 
	int nRel = GetAdaptersInfo(cur, &stSize);
	// 空间不足
	if (ERROR_BUFFER_OVERFLOW == nRel) {
		return 0;
	}
	// 多个网卡 通过链表形式链接起来的 
	for (; cur && iNet<4 ;cur=cur->Next) {
		printf("网卡描述：%s \n", cur->Description);
		switch (cur->Type) {
		case MIB_IF_TYPE_OTHER:
			break;
		case MIB_IF_TYPE_ETHERNET:
		{
			IP_ADDR_STRING *pIpAddrString = &(cur->IpAddressList);
			u_int tmp_ip = inet_addr(pIpAddrString->IpAddress.String);
			tmp_ip = htonl(tmp_ip);
			if (iNet == 0)
				sys_ethnet1_ip= tmp_ip;
			else if(iNet == 1)
				sys_ethnet2_ip = tmp_ip;
			else if (iNet == 2)
				sys_ethnet3_ip = tmp_ip;
			else
				sys_ethnet4_ip = tmp_ip;

			iNet++;
			printf("IP%d:%s 子网掩码: %s \n", iNet, pIpAddrString->IpAddress.String, pIpAddrString->IpMask.String);
		}
		break;
		case MIB_IF_TYPE_TOKENRING:
			break;
		case MIB_IF_TYPE_FDDI:
			break;
		case MIB_IF_TYPE_PPP:
			break;
		case MIB_IF_TYPE_LOOPBACK:
			break;
		case MIB_IF_TYPE_SLIP:
			break;
		default://无线网卡,Unknown type
		{
			IP_ADDR_STRING *pIpAddrString = &(cur->IpAddressList);
			u_int tmp_ip = inet_addr(pIpAddrString->IpAddress.String);
			tmp_ip = htonl(tmp_ip);
			if (iNet == 0)
				sys_ethnet1_ip = tmp_ip;
			else if (iNet == 1)
				sys_ethnet2_ip = tmp_ip;
			else if (iNet == 2)
				sys_ethnet3_ip = tmp_ip;
			else
				sys_ethnet4_ip = tmp_ip;
			iNet++;
			printf("WxIP%d:%s 子网掩码: %s \n", iNet,pIpAddrString->IpAddress.String, pIpAddrString->IpMask.String);
		}
		break;
		}
		//char hex[16] = { '0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F' };
		//// mac 地址一般6个字节 
		//// mac 二进制转16进制字符串
		//char macStr[18] = { 0 };//12+5+1
		//int k = 0;
		//for (int j = 0; j < cur->AddressLength; j++) {
		//	macStr[k++] = hex[(cur->Address[j] & 0xf0) >> 4];
		//	macStr[k++] = hex[cur->Address[j] & 0x0f];
		//	macStr[k++] = '-';
		//}
		//macStr[k - 1] = 0;
	}
#endif
	return 1;
}

//等待ip配置成功
void sys_get_ip_thread()
{
	while (!sys_ip_success_flg)
	{
		if (sys_get_ip() < 0)
		{
			sleep(2);
			continue;
		}
		sys_ip_success_flg = CM_YES;
	}
}



//需要Iphlpapi.lib库 ,devc++中 项目 -> 项目选项-> 参数 -> 添加链接库 libiphlpapi.a （D:\Program Files (x86)\Dev-Cpp\MinGW64\x86_64-w64-mingw32\lib\libiphlpapi.a） 

