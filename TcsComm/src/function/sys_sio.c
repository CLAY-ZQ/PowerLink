/****************************************************************
 * Description:串口数据处理接口
 *
 * Modify Log:
 ****************************************************************/

#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#ifndef _WIN32
#include <unistd.h>
#include <termios.h>
//#include <linux/fb.h>
//#include <linux/kd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#endif
#include <string.h>
#include <errno.h>


#include "sys_extern.h"
#include "sys_sio.h"

#ifdef _FORLINX_PLF
#include <linux/watchdog.h>
int sys_wdt_fd;
#endif

#ifdef KX_DEV
HMI_INFO* hmi_info_ptr;
int hmi_sem_id;

void init_kx_sr_shm_sem()
{
	hmi_info_ptr = (HMI_INFO*)create_shared_memory(RT_RD27_HMI_SHM_KEY, sizeof(HMI_INFO));
	if (hmi_info_ptr == NULL)
	{
		printf("init kx shm error!\n");
		exit(1);
	}
	hmi_sem_id = create_sem(RT_RD27_HMI_SEM_KEY, 1);
	if (hmi_sem_id < 0)
	{
		printf("init kx sem error!\n");
		exit(1);
	}
}

#endif

#ifdef _MT6816
extern srlled_info srlledinfo;

static void srlled_send(int srlid, char cmd)
{
	unsigned char idx;
	unsigned char* data = NULL;

	int i = srlid / 8;			// =1
	int j = srlid % 8;			// =0

	pthread_mutex_lock(&srlledinfo.mutex);
	if (cmd == 0x01)
		data = &srlledinfo.led_tx[2];
	else if (cmd == 0x02)
		data = &srlledinfo.led_rx[2];

	data[i] |= (1 << (7 - j));

	pthread_mutex_unlock(&srlledinfo.mutex);

	return;
}
#endif


#ifdef _WIN32
HANDLE hCom;//句柄,用于初始化串口
#endif
extern int sys_com_init(int com_no);
//static int _com_set_opt(int fd,int nSpeed, int nBits, int nEvent, int nStop);
extern 	int	sys_put_sio_msg(int com_no,u_char *buf,int len);

static 	void 	Sio_printf(const char *format,...);
extern	void	my_printf(const char *format,...);
#ifndef _WIN32
int speed_arr[] = { B115200, B57600, B38400, B19200, B9600, B4800,B2400, B1200 };
#else
int speed_arr[] = { 9600, 9600, 9600, 9600, 9600, 9600,9600, 9600 };
#endif
int name_arr[] = { 115200, 57600, 38400,  19200,  9600,  4800,  2400, 1200 };

int set_Parity(int fd, int databits, int stopbits, int parity)
{
#ifndef _WIN32
	struct termios options;
	if (tcgetattr(fd, &options) != 0)
	{
		perror("SetupSerial 1");
		return (-1);
	}
	options.c_cflag &= ~CSIZE;
	switch (databits)
	{
	case 7:
		options.c_cflag |= CS7;
		break;
	case 8:
		options.c_cflag |= CS8;
		break;
	default:
		fprintf(stderr, "Unsupported data size\n");
		return (-1);
	}
	switch (parity)
	{
	case 0:
		options.c_cflag &= ~PARENB;
		options.c_iflag &= ~INPCK;
		break;
	case 1:
		options.c_cflag |= (PARODD | PARENB);
		options.c_iflag |= INPCK;
		break;
	case 2:
		options.c_cflag |= PARENB;
		options.c_cflag &= ~PARODD;
		options.c_iflag |= INPCK;
		break;
	case 3:
		options.c_cflag &= ~PARENB;
		options.c_cflag &= ~CSTOPB;
		break;
	default:
		fprintf(stderr, "Unsupported parity\n");
		return (-1);
	}
	switch (stopbits)
	{
	case 1:
		options.c_cflag &= ~CSTOPB;
		break;
	case 2:
		options.c_cflag |= CSTOPB;
		break;
	default:
		fprintf(stderr, "Unsupported stop bits\n");
		return (-1);
	}

	options.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
	options.c_oflag &= ~OPOST;
	options.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);

	/* Set input parity option */

	if (parity != 'n')
		options.c_iflag |= INPCK;
	options.c_cc[VTIME] = 0; // 15 seconds
	options.c_cc[VMIN] = 1;
	//options.c_cc[VTIME] = 0; /* 设置超时0 seconds*/  
	//options.c_cc[VMIN] = 40; /* define the minimum bytes data to be readed*/


	tcflush(fd, TCIFLUSH); /* Update the options and do it NOW */
	if (tcsetattr(fd, TCSANOW, &options) != 0)
	{
		perror("SetupSerial 3");
		return (-1);
	}
#endif
	return (1);
}

int set_speed(int fd, int speed)
{
#ifndef _WIN32
	int   i;
	int   status;
	struct termios   Opt;
	tcgetattr(fd, &Opt);
	for (i = 0; i < sizeof(speed_arr) / sizeof(int); i++)
	{
		if (speed == name_arr[i])
		{
			cfsetispeed(&Opt, speed_arr[i]);
			cfsetospeed(&Opt, speed_arr[i]);
			status = tcsetattr(fd, TCSANOW, &Opt);
			if (status != 0)
			{
				perror("tcsetattr fd1");
				return -1;
			}
			else
				return 0;
		}
	}
	cfsetispeed(&Opt, B9600);
	cfsetospeed(&Opt, B9600);
	status = tcsetattr(fd, TCSANOW, &Opt);
#endif
	return 0;
}

char * getxlnx_uart_name(unsigned int uart_id)
{
	char * dev_name;

	switch (uart_id) {
	case 0:
		dev_name = UART_DEV_FMT(0);
		break;
	case 1:
		dev_name = UART_DEV_FMT(3);
		break;
	case 2:
		dev_name = UART_DEV_FMT(4);
		break;
	case 3:
		dev_name = UART_DEV_FMT(7);
		break;
	case 4:
		dev_name = UART_DEV_FMT(6);
		break;
	case 5:
		dev_name = UART_DEV_FMT(2);
		break;
	case 6:
		dev_name = UART_DEV_FMT(5);
		break;
	case 7:
		dev_name = UART_DEV_FMT(1);
		break;
	default:
		dev_name = "null0";
		break;
	}
	return dev_name;
}

#ifdef _MT6816

#define     EXAR_READ_REG                    (FIOQSIZE + 1)
#define     EXAR_WRITE_REG                   (FIOQSIZE + 2)	/* 写寄存器ioctl */
#define 	EXAR_SET_MULTIDROP_MODE_NORMAL   (FIOQSIZE + 3)
#define 	EXAR_SET_MULTIDROP_MODE_AUTO     (FIOQSIZE + 4)
#define 	EXAR_SET_REMOVE_MULTIDROP_MODE   (FIOQSIZE + 5)
#define 	EXAR_SET_NON_STANDARD_BAUDRATE   (FIOQSIZE + 6)	/* 非标波特率模式*/


#define 	EXAR_SET_MPIO_GPIO_DIR   	(FIOQSIZE + 7)		/* iocto cmd mpio to out dir */
#define 	EXAR_SET_SERIAL_WORK_MODE   (FIOQSIZE + 8)		/* iocto cmd serial work mode */

#define MT_OK 0
#define MT_ERROR -1
typedef enum
{
	CONFIG_LOOPBACK_MODE = 0,
	CONFIG_RS232_MODE = 1,
	CONFIG_RS485_HD_MODE = 2,
	CONFIG_RS485_FD_MODE = 3
}portMode_e;

typedef struct serialcfg {
	int		valid;										//有效标记
	int		flags;										//标记
	int     mode;										//模式
	int		serialid;									//ID 号
	int		baudrate;									//波特率
	int		databits;									//数据位
	int     parity;										//奇偶校验
	int		stopbits;									//停止位
	int		flowcontrol;								//流控
	char    srlname[32];
	int     type;										//类型

} SERIALCFG;



static int		gst_serialfd;		//串口设备文 件描述符


/*******************************************************************************
 * tdSerialsType - 串口类型设置
 * 功能: 设置串口类型
 *	serial type:
 *		0--RS232
 *		1--RS422
 *		2--RS485
 */
int tdSerialsType(unsigned int srlid, unsigned int type)
{
	unsigned char mode = 0;

	switch (type)
	{
	case 0:					// 232
		mode = CONFIG_RS232_MODE;
		ioctl(gst_serialfd, EXAR_SET_SERIAL_WORK_MODE, &mode);
		break;

	case 1:					// 422
		mode = CONFIG_RS485_FD_MODE;
		ioctl(gst_serialfd, EXAR_SET_SERIAL_WORK_MODE, &mode);
		break;

	case 2:					// 485
		mode = CONFIG_RS485_HD_MODE;
		ioctl(gst_serialfd, EXAR_SET_SERIAL_WORK_MODE, &mode);
		break;

	default:
		mode = CONFIG_RS232_MODE;
		ioctl(gst_serialfd, EXAR_SET_SERIAL_WORK_MODE, &mode);
		break;
	}
	return MT_OK;
}

int serial_termios(int fd, SERIALCFG* serialCfg)
{
	unsigned int any_baudrate = 0;
	unsigned int	baud = 0, data = 0, parity = 0, stop = 0, flowctrl = 0;
	struct	termios	strNewTio;

	/*get old serial configura parameters*/
	if (tcgetattr(fd, &strNewTio) < 0)
	{
		close(fd);
		printf("[%s]:%d tcgetattr MT_ERROR.\r\n", __FUNCTION__, __LINE__);
		return MT_ERROR;
	}

	/*set baudrate*/
	switch (serialCfg->baudrate) {
	case 50:
		baud = B50;
		break;
	case 75:
		baud = B75;
		break;
	case 110:
		baud = B110;
		break;
	case 134:
		baud = B134;
		break;
	case 150:
		baud = B150;
		break;
	case 200:
		baud = B200;
		break;
	case 300:
		baud = B300;
		break;
	case 600:
		baud = B600;
		break;
	case 1200:
		baud = B1200;
		break;
	case 1800:
		baud = B1800;
	case 2400:
		baud = B2400;
		break;
	case 4800:
		baud = B4800;
		break;
	case 9600:
		baud = B9600;
		break;
	case 19200:
		baud = B19200;
		break;
	case 38400:
		baud = B38400;
		break;
	case 57600:
		baud = B57600;
		break;
	case 115200:
		baud = B115200;
		break;
	case 230400:
		baud = B230400;
		break;
	case 460800:
		baud = B460800;
		break;
	case 921600:
		baud = B921600;
		break;
	default:
		baud = B38400;
	}

	cfsetispeed(&strNewTio, baud);
	cfsetospeed(&strNewTio, baud);

	/*set databits*/
	switch (serialCfg->databits) {
	case 5:
		data = CS5;
		break;
	case 6:
		data = CS6;
		break;
	case 7:
		data = CS7;
		break;
	case 8:
		data = CS8;
		break;
	default:
		data = CS8;
	}

	switch (serialCfg->flowcontrol)
	{
	case 0:					// 无流控
		// flowctrl |= CRTSCTS;
		break;

	case 1:					// 软件流控
		flowctrl |= IXON | IXOFF;
		break;

	case 2:					// 硬件流控
		flowctrl |= CRTSCTS;
		break;
	}

	/*set parity*/
	switch (serialCfg->parity) {
	case 0:
		parity = 0;					//无校验
		break;
	case 1:
		parity = PARENB | PARODD; 	//奇校验
		break;
	case 2:
		parity = PARENB;			//偶校验
		break;
	default:
		parity = 0;
	}

	/*set stopbits*/
	switch (serialCfg->stopbits) {
	case 1:
		stop = 0;
		break;
	case 2:
		stop = CSTOPB;
		break;
	default:
		stop = 0;
	}

	tcflush(fd, TCIFLUSH);				//处理未接收数据


	strNewTio.c_cflag = baud | data | parity | flowctrl | stop | CREAD | CLOCAL;	//控制模式

#if 1	
	strNewTio.c_iflag = IGNBRK | flowctrl;		//输入模式
	strNewTio.c_oflag = 0;		//输出模式

	strNewTio.c_lflag = 0;		//本地模式
	strNewTio.c_cc[VMIN] = 1;
	strNewTio.c_cc[VTIME] = 5;
#endif


	if (tcsetattr(fd, TCSANOW, &strNewTio) < 0) {
		close(fd);
		printf("[%s]:%d tcsetattr MT_ERROR.\r\n", __FUNCTION__, __LINE__);
		return MT_ERROR;
	}

	return MT_OK;
}

/*******************************************************************************
 *
 * serial_dev_init - 串口设备初始化
 *
 * 功能: 打开串口，配置波特率，保存文件句柄，配置串口类型
 * 参数 srlid: 串口号 (0 -- 15)
 *
 * 返回值: MT_OK, MT_ERROR
 *
 *
 */

static int serial_dev_init(int srlid, struct	SYS_COM_INIT* init)
{
	char tyName[20] = { 0 };
	int  status = MT_OK;
	SERIALCFG serialCfg;

	sprintf(tyName, "/dev/ttyXR%d", srlid);

	gst_serialfd = open(tyName, O_RDWR | O_NOCTTY | O_NONBLOCK | O_SYNC);

	if(init->line_mode == 0)
		status = tdSerialsType(srlid, 2);		//485
	else if(init->line_mode == 2)
		status = tdSerialsType(srlid, 1);		//422
	else 
		status = tdSerialsType(srlid, 2);		//485
	/*init default baudrate 9600*/
	memset(&serialCfg, 0, sizeof(serialCfg));


	memset(&serialCfg, 0, sizeof(SERIALCFG));

	serialCfg.valid = 0;									//初始化为无效
	serialCfg.mode = 0;
	serialCfg.serialid = srlid;
	serialCfg.baudrate = init->bps;		//缺省波特率为9600
	serialCfg.databits = 8;		//缺省为8位数据位
	serialCfg.parity = 0;			//缺省无校验
	serialCfg.stopbits = 1;		//缺省1位停扯位
	serialCfg.flowcontrol = 0;	//缺省无流控
	if (init->line_mode == 0)
		serialCfg.type = CONFIG_RS485_HD_MODE;			//串口类型为RS485
	else if(init->line_mode == 2)
		serialCfg.type = CONFIG_RS485_FD_MODE;			//串口类型为RS422
	else
		serialCfg.type = CONFIG_RS485_HD_MODE;			//串口类型为RS485

	status = serial_termios(gst_serialfd, &serialCfg);

	return MT_OK;
}
#endif

extern int init_uart (unsigned int uart_id, struct	SYS_COM_INIT *init)
{
	int com_fd;
	//serial_setting_t uart_setting;
	char  aUartName[32];
	char *dev_name= aUartName;
#ifdef _XILINX_PLF
	//serial_setting_t uart_setting;
	//dev_name = getxlnx_uart_name(uart_id);
	sprintf(dev_name, "/dev/rs485_%d", uart_id + 1);
#elif _FORLINX_PLF
	//if ((uart_id >= 7) && (uart_id <= 10))
	//	sprintf(dev_name, "/dev/ttyS%d", uart_id - 7);
	//else
	//	sprintf(dev_name, "/dev/ttyAT%d", uart_id);
	sprintf(dev_name, "/dev/ttymxc%d", uart_id + 1);
#elif _WIN32
	sprintf(dev_name, "COM%d", uart_id + 1);
#elif _MT6816
	
	if (serial_dev_init(uart_id, init) == MT_OK)
		com_fd = gst_serialfd;
	else com_fd = -1;
	return com_fd;
#endif

#ifdef _WIN32
	// 初始化串口
	hCom = CreateFile(TEXT(dev_name), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	// 获取和设置串口参数
	DCB myDCB;
	GetCommState(hCom, &myDCB);  // 获取串口参数
	fflush(stdout);
	myDCB.BaudRate = init->bps;       // 波特率
	myDCB.Parity = NOPARITY;   // 校验位
	myDCB.ByteSize = 8;          // 数据位
	myDCB.StopBits = ONESTOPBIT; // 停止位
	SetCommState(hCom, &myDCB);  // 设置串口参数

	return 1;
#else
	com_fd = open (dev_name, O_RDWR);
	if (com_fd < 0) {
		printf ("failed to open %s\n", dev_name);
		return -1;
	}
#endif

#ifdef _XILINX_PLF
	//uart_setting.baud = init->bps;
	//uart_setting.parity = init->parity;

	//if (ioctl(com_fd, SERIAL_SET, (unsigned long)&uart_setting) < 0) {
	//	printf("set %s baudrate fail\n", dev_name);
	//	close(com_fd);
	//	return -1;
	//}
	
	typedef struct
	{
		unsigned int baud_rate;
		unsigned int parity;   	  // 0:no parity, 1:odd parity, 2:even parity
	}RS485_SET_ARG;
	
	RS485_SET_ARG arg;
	arg.baud_rate = init->bps;
    arg.parity = init->parity;
	if(ioctl(com_fd, 0x6503, &arg) < 0)
	{
		printf ("set %s baudrate and parity fail,baud_rate=%d parity=%d\n", 
			dev_name, init->bps, init->parity);
		close(com_fd);
		return -1;
	}
#elif _FORLINX_PLF
	if(set_speed(com_fd, init->bps)<0) //设置串口波特率
	{
		printf ("set %s baudrate fail,baud_rate=%d\n", dev_name, init->bps);
		close (com_fd);
		return -1;
	}
	if(set_Parity(com_fd, init->data, init->stop, init->parity)<0) //设置8位数据位，1位停止位，无校验等其他设置
	{
		printf("set %s parity fail,parity=%d\n", dev_name, init->parity);
		close(com_fd);
		return -1;
	}
#endif
	
	return com_fd;
}

// ============================================================================
// 函数功能：读取串口的数据，以10ms一次循环等待，如果已收到数据，再下一个10ms无数据认为接收结束
// 输入参数： comId  串口号  ，buf缓存
//            iBufLen 缓存长度，timer等待时间ms
// 输出参数： 
// 返回值：  收到字节数
// ============================================================================
int serialread(int comId, char* buf, int iBufLen, int timer)
{
#ifndef _WIN32
	int       i, ret, j, com_no;
	int     len, len1, len2;
	fd_set            fs;
	struct timeval    tv;
	//canmsg_t  ReadData;
	if (comId <= 0)
		return 0;

	len = 0;
	len2 = 5; //10ms 的倍数，注意实际测得有20ms
	tv.tv_sec = 0;
	tv.tv_usec = (timer/100)*1000;
	for (i = 0; i < len2; i++)
	{
		FD_ZERO(&fs);
		FD_SET(comId, &fs);
		tv.tv_sec = 0;
		tv.tv_usec = 10000;
		ret = select(comId + 1, &fs, NULL, NULL, &tv);
		if (ret > 0)
		{
			len1 = read(comId, buf + len, iBufLen - len);
			len += len1;
			if (len1 > 0)
			{
				for (j = 0; j < SYS_COM_NUM; j++)
				{
					if (com_init_p[j].comId == comId)
					{
						com_no = j;
						break;
					}
				}
#ifdef KX_DEV
				if (j != SYS_COM_NUM)
				{
					process_mutex_take(hmi_sem_id, -1);
					set_bit(hmi_info_ptr->cdata[SERIAL_RX_LED_START_BYTE], com_no % 8);
					process_mutex_give(hmi_sem_id);
				}
#endif
#ifdef _MT6816
				if (j != SYS_COM_NUM)
				{
					srlled_send(com_no, 0x02);
				}
#endif
			}

			if (iBufLen <= len)
				break;
		}
		else if (ret == 0)
		{//超时
			if (len > 0) //收到过数据，说明本帧数据发生结束
				break;
		}
		else
		{//错误
			len = 0;
			break;
		}
	}
	return len;
#else
	if (hCom == INVALID_HANDLE_VALUE)  
	{
		return 0;
	}
	DWORD dwErrors;     // 错误信息
	COMSTAT Rcs;        // COMSTAT结构通信设备的当前信息
	DWORD length = 1024;               //用来接收读取的字节数
	ClearCommError(hCom,
		&dwErrors,
		&Rcs);                                // 获取读缓冲区数据长度
	int len = Rcs.cbInQue;
	ReadFile(hCom, buf, len, &length, NULL);   //获取字符串
	PurgeComm(hCom, PURGE_TXCLEAR | PURGE_RXCLEAR);  //清空缓冲区
	return len;
#endif
}

//打开串口
extern int sys_com_init(int com_no)
{
	struct	SYS_COM_INIT *init;
	int		fd;
	
	if((com_no >= SYS_COM_NUM) || (com_no < 0))
	{
		Sio_printf("open com failed, ComNo(%d) outof range.", com_no);
		return -1;
	}
	
	//com_no从0开始
	init=&com_init_p[com_no];
	
	fd = init_uart(init->com_no, init);

	init->comId = fd;
	
	return (fd);
}

extern 	int	sys_put_sio_msg(int com_no,u_char *buf,int len)
{
#ifndef _WIN32
	struct	SYS_COM_INIT *init;
	int slen;
	
	if((com_no >= SYS_COM_NUM) || (com_no < 0))
	{
		return -1;
	}
	
	//com_no从0开始
	init=&com_init_p[com_no];
	
	//串口未打开
	if (init->comId < 0) {
		return -1;
	}
	//usleep(200000);
	//tcflush(init->comId, TCIFLUSH);
	//发送报文
	slen = write(init->comId, buf, len);
#ifdef KX_DEV
	if (slen > 0)
	{
		process_mutex_take(hmi_sem_id, -1);
		set_bit(hmi_info_ptr->cdata[SERIAL_TX_LED_START_BYTE], com_no%8);
		process_mutex_give(hmi_sem_id);
	}
#endif
#ifdef _MT6816
	if (slen > 0)
	{
		srlled_send(com_no, 0x01);
	}
#endif
	return slen;
#else
	WriteFile(hCom, buf, len, &len, NULL); // 串口发送字符串
	PurgeComm(hCom, PURGE_TXCLEAR | PURGE_RXCLEAR);            //清空缓冲区
	return len;
#endif
}

static void Sio_printf(const char *format,...)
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
    
    my_printf("[Sio_init]: %s \n",str);
    
    #ifdef  _CONSOLE_DEBUG_PRINTF_
        printf("[Sio_init]: %s \n",str);
    #endif
    
    return;
}

#ifdef _FORLINX_PLF
int sys_open_wdt(char* name)
{
	int fd;
	if (name == NULL) fd = -1;
	fd = open(name, O_RDWR);
	return fd;
}

void sys_close_wdt(int fd)
{
	close(fd);
}

int sys_start_wdt(int fd, int sec)
{
	if (fd < 0 || sec < 0)
		return - 1;
	return ioctl(fd, WDIOC_SETTIMEOUT, &sec);
}

int sys_keepalive_wdt(int fd)
{
	if (fd < 0) return -1;
	return ioctl(fd, WDIOC_KEEPALIVE);
}
#endif
