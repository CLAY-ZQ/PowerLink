
//#include "../../include/sys_extern.h"
//#include "../../include/softbus.h"

#include "main.h"
#include "runstat.h"
#include "cpu.h"
#include "board_cfg.h"
#include "version.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netpacket/packet.h>
#include <net/ethernet.h> 
#include <ifaddrs.h>
#include <unistd.h>

//#include "hw/gpio_oper.h"

#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <netinet/tcp.h>

#include "log.h"


#ifdef _MT6816
#include <termios.h>
srlled_info srlledinfo;

static uint16_t GetModBusCrcData(uint8_t* buffer, uint32_t len)
{

    uint8_t temp;
    uint8_t CRC_L;
    uint8_t CRC_H;
    uint16_t wcrc = 0XFFFF;				//16bit crc 寄存器预值
    uint32_t i = 0, j = 0;

    for (i = 0; i < len; i++)
    {
        temp = *buffer & 0X00FF;
        buffer++;
        wcrc ^= temp;
        for (j = 0; j < 8; j++)
        {
            if (wcrc & 0X0001)
            {
                wcrc >>= 1;
                wcrc ^= 0XA001;
            }
            else
            {
                wcrc >>= 1;
            }
        }
    }

    CRC_L = wcrc & 0xff;
    CRC_H = wcrc >> 8;

    return ((CRC_L << 8) | CRC_H);
}

static int srlled_thread(void* arg)
{
    int ret = 0;
    int i = 0;
    unsigned short crc;
    unsigned int loopcount = 0;

    while (1)
    {
        usleep(1000 * 1000);
        pthread_mutex_lock(&srlledinfo.mutex);
        if (loopcount % 2 == 0)
        {
            srlledinfo.led_tx[0] = 0x55;
            srlledinfo.led_tx[1] = 0x01;
            crc = GetModBusCrcData(srlledinfo.led_tx, 8);
            srlledinfo.led_tx[8] = (crc >> 8) & 0xff;
            srlledinfo.led_tx[9] = crc & 0xff;
#if 0			
            printf("cfgsrltx send:");
            for (i = 0; i < 10; i++)
                printf("0x%02X ", srlledinfo.led_tx[i]);
            printf("\n");
#endif
            ret = write(srlledinfo.fd, srlledinfo.led_tx, 10);

            if (ret <= 0)
            {
                log_error("srlled send err.");
            }
            memset(srlledinfo.led_tx, 0x00, 10);

        }
        else {

            srlledinfo.led_rx[0] = 0x55;
            srlledinfo.led_rx[1] = 0x02;
            crc = GetModBusCrcData(srlledinfo.led_rx, 8);
            srlledinfo.led_rx[8] = (crc >> 8) & 0xff;
            srlledinfo.led_rx[9] = crc & 0xff;
#if 0
            printf("cfgsrlrx send:");
            for (i = 0; i < 10; i++)
                printf("0x%02X ", srlledinfo.led_rx[i]);
            printf("\n");
#endif
            ret = write(srlledinfo.fd, srlledinfo.led_rx, 10);
            if (ret <= 0)
            {
                log_error("cfgsrl send err.");
            }
            memset(srlledinfo.led_rx, 0x00, 10);
        }
        pthread_mutex_unlock(&srlledinfo.mutex);

        loopcount++;
    }
    return 1;
}

/*******************************************************************************
 *
 * srlled_init - 灯板串口初始化
 *
 * 功能: 灯板串口初始化
 *
 * 返回值: OK, ERROR
 *
 */
static int srlled_init(void)
{
    int  status = 1;
    uint32_t	baud = B115200, data = CS8, parity = 0, stop = 0, flowctrl = 0;

    struct	termios	strNewTio;
    pthread_t psrlledThreadID = 0;

    memset(&srlledinfo, 0x00, sizeof(srlled_info));
    pthread_mutex_init(&srlledinfo.mutex, NULL);

    srlledinfo.fd = open("/dev/ttyS1", O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (srlledinfo.fd > 0)
    {
        //printf("open /dev/ttyS1 ok, fd:%d\r\n", srlledinfo.fd);
    }
    else {
        log_error("open /dev/ttyS1 fail.");
        return -1;
    }

    /*get old serial configura parameters*/
    if (tcgetattr(srlledinfo.fd, &strNewTio) < 0)
    {
        close(srlledinfo.fd);
        log_error("tcgetattr error.");
        return -1;
    }


    cfsetispeed(&strNewTio, baud);
    cfsetospeed(&strNewTio, baud);

    tcflush(srlledinfo.fd, TCIFLUSH);				//处理未接收数据

    strNewTio.c_cflag = baud | data | parity | flowctrl | stop | CREAD | CLOCAL;	//控制模式
    strNewTio.c_iflag = IGNBRK | flowctrl;		//输入模式
    strNewTio.c_oflag = 0;		//输出模式
    strNewTio.c_lflag = 0;		//本地模式
    strNewTio.c_cc[VMIN] = 1;
    strNewTio.c_cc[VTIME] = 5;

    if (tcsetattr(srlledinfo.fd, TCSANOW, &strNewTio) < 0) {
        close(srlledinfo.fd);
        log_error("tcsetattr error.");
        return -1;
    }

    if (0 != pthread_create(&psrlledThreadID, NULL, (void*)srlled_thread, NULL))
    {
        log_error("srlled_thread failed!");
        return -1;
    }
    return 1;
}
#endif

u_int  g_hUdpsk;
struct sockaddr_in  g_tUdpAddr;
char g_udpbuf[300];
void initUdpDT()
{
    int optval = 1;
    g_hUdpsk = socket(AF_INET, SOCK_DGRAM, 0);
    // 设置广播标志
    if (setsockopt(g_hUdpsk, SOL_SOCKET, SO_BROADCAST, &optval, sizeof(optval)) < 0) {
        return;
    }
    memset((char*)&g_tUdpAddr, 0, sizeof(struct sockaddr_in));
    g_tUdpAddr.sin_family = AF_INET;
    g_tUdpAddr.sin_port = htons(6008);
    g_tUdpAddr.sin_addr.s_addr = inet_addr("198.120.1.255");
}

int check_serialno()
{
#ifdef _CHECK_SERIAL_NO
    int ret = 0;
    char mac[128];
    char cpuid[128];
    char cmd[128];
    unsigned char cmpstr[256];
    unsigned char serial_no[512];
    int i, rlen;
    FILE* fp;
    unsigned char xor_byte;
    char* serial_no_ptr;
    unsigned int val;

    sprintf(cmd, "ifconfig eth0|awk '/Ether/ {print $5}'|awk -F ':' '{print $1 $2 $3 $4 $5 $6}'");
    if (deal_cmd(cmd, mac) < 0)
        return -1;
    sprintf(cmd, "cat /proc/cpuinfo |awk '/Serial/ {print $3}'");
    if (deal_cmd(cmd, cpuid) < 0)
        return -1;
    sprintf(cmpstr, "x%sx%sy", mac, cpuid);

    fp = fopen("./ccu/serial_no", "r");
    if (fp == NULL)
        return -1;

    rlen = fread(serial_no, sizeof(char), 512, fp);
    if (rlen < 10)
    {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    if (rlen != strlen(cmpstr) * 2)
        return -1;

    serial_no_ptr = &serial_no[0];
    for (i = 0, xor_byte = 0xdf; i < strlen(cmpstr); ++i, ++xor_byte)
    {
        if (cmpstr[i] != 0 && cmpstr[i] != xor_byte)
            cmpstr[i] ^= xor_byte;
        if (sscanf(serial_no_ptr, "%02x", &val) != 1)
            return -1;
        else
        {
            if (val != cmpstr[i])
                return -1;
            serial_no_ptr += 2;
        }

    }

    return ret;
#else
    return 0;
#endif
}

static int g_iDoIt = 1;
void ctrlCfun(int cf)
{
	g_iDoIt = 0;
	log_info("Received exit signal, code=%d", cf);
}

void extern_protocol_no_init(void)
{
}

int main(int argc, char* argv[])
{
    char* pTemp;
    char aCurDir[128] = { 0 };
    log_info("===========================================");
    log_info("    Welcome to PowerLink, Version %d.%d.%d (%s)", VER_MAJOR, VER_MINOR, VER_PATCH, VER_GIT_HASH);
    log_info("    %s %s", __DATE__, __TIME__);
    log_info("    RONGTAI  COMPANY");
    log_info("===========================================");
    const char* aInstID = "./run/PowerLink.pid";
    log_info("Single instant ID is %s", aInstID);
    if (AlreadyRunning(aInstID))            //防重入检查
    {
        log_warn("I'm sorry, model is already running...");
        log_warn("=====================================================================");
        return 0;
    }
    //系列号检查
    if (check_serialno() < 0)
    {
        log_error("Serial number check failed, please check!");
        return -1;
    }

    //信号处理函数
	signal(SIGPIPE, ProcessSIG); //管道破裂，Socket通信的两个进程，写进程在写Socket的时候，读进程已经终止
	log_info("New process, pid=%d, tid=%lu.", getpid(), pthread_self());
	signal(SIGINT, ctrlCfun);
	signal(SIGTERM, ctrlCfun);

    //获取程序运行目录
	strcpy(aCurDir, argv[0]);
	pTemp=strrchr(aCurDir, '/');
	if (pTemp != 0)
		*(pTemp + 1) = 0;
	log_info("Current file=%s, dir=%s", argv[0], aCurDir);
	chdir(aCurDir);  //修改当前目录

    //调整进程资源限制
	set_msgq_rlimit();    

    //创建并初始化必要的工作目录
    sys_init_dir();

    //打开组态配置文件config.ini
    sys_init_variable();                         
    log_info ("System variables initialized successfully.");
    
    sys_debug_printf_init();                    //调试打印信息
    log_info ("Print parameters initialized successfully.");
    
    rdb_init_dispatch_var();
    log_info ("Dispatch variables initialized successfully.");
    
    SB_init_soft_bus(0);
    log_info ("Soft bus initialized successfully.");

#ifdef _XILINX_PLF
	if(sys_thread_creat((void*)&sys_get_ip_thread, NULL, 1024, 99) < 0)
	{
		log_error("IP configuration failed.");
		sys_exitpro();
	}
#else
	sys_get_ip();								  //直接获取ip
#endif

#ifdef _FORLINX_PLF
	sys_wdt_fd = sys_open_wdt("/dev/watchdog");
	if (sys_wdt_fd > 0)
		sys_start_wdt(sys_wdt_fd, 300);
#endif

#ifdef KX_DEV
    init_kx_sr_shm_sem();
#endif

    sys_init_accept_data();                       //创建信号量及IP变量赋值
    log_info ("Network parameters initialized successfully.");
    
    mdl_console_init();                           // 调试信息打印和创建调试信息信号量
    log_info ("Debug interface initialized successfully.");
    
    mdl_board_manage_init();                     //开辟空间，及启动2个线程
    log_info ("Board information initialized successfully.");
    
    realDB_Init();
    log_info ("Real-time database initialized successfully.");

    sys_protocol_init();
    log_info ("Protocol initialized successfully.");
    	
	console_regist_list();
	log_info ("Debug interface registered successfully.");
	
	log_info ("Main program initialization finished...");
#ifdef __UDP_DBG_TIME__
    initUdpDT();
#endif
#ifdef CN_LFAST_FREQ

#elif _MT6816
    srlled_init();
    FILE* cmdfd;
    while (g_iDoIt) {
        cmdfd = popen("echo 1 > /sys/class/leds/openwrt:io:wdt/brightness", "r");
        if (cmdfd != NULL) pclose(cmdfd);
        cmdfd = popen("echo 1 > /sys/class/leds/openwrt:green:run/brightness", "r");
        if (cmdfd != NULL) pclose(cmdfd);
        sleep(1);
        cmdfd = popen("echo 0 > /sys/class/leds/openwrt:io:wdt/brightness", "r");
        if (cmdfd != NULL) pclose(cmdfd);
        cmdfd = popen("echo 0 > /sys/class/leds/openwrt:green:run/brightness", "r");
        if (cmdfd != NULL) pclose(cmdfd);
        sleep(1);
    }
#else
	while(g_iDoIt) {
	    sleep(3);
#ifdef _FORLINX_PLF
        if (sys_wdt_fd > 0)
            sys_keepalive_wdt(sys_wdt_fd);
#endif
	}
#endif
	return(0);

}
