
#ifndef _WIN32
#include "dirent.h"
#endif
#include "errno.h"
#include "stdlib.h"
#include "stdio.h"
#include <sys/stat.h> 

#include "sys_dir.h"
#include "sys_func.h"
#include "log.h"


static int sys_check_dir (char *dir);

/*============================================================================
 * 函数功能：初始化程序运行目录
 *
 *  程序启动时（main 中 chdir 到程序所在目录后）调用，检查并创建运行时
 *  依赖的目录，确保后续文件读写（PID 锁、组态配置等）有可用的落盘位置。
 *
 * 目录说明（SYS_HOME_PATH 为 "./"，即程序当前工作目录）：
 *  1. ./run — 运行目录：存放进程 PID 锁文件 PowerLink.pid
 *  2. ./ccu — 组态目录：存放配置文件 config.ini、serial_no 等
 *
 * 返回值：0 成功；-1 创建关键目录失败（已调用 sys_exitpro 退出）
 *==========================================================================*/
extern int sys_init_dir()
{
    int		ret;
    char    name[128],name1[128];
    
    memset(name, 0, sizeof(name));
    memset(name1, 0, sizeof(name1));
    
    /* 1. 检查并创建 "./run" 运行目录（存放进程 PID 锁文件） */
    sprintf(name,"%s", SYS_PROG_PATH);
    ret=sys_check_dir (name);
    if (ret < 0) {                          /* 目录不存在 */
        ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);    /* 按 0777 权限创建目录 */
        if ((ret != 0) && (errno != EEXIST)) {   /* 创建失败且非"已存在" */
            log_error("make run dir(%s) failed(err=%s).", name, strerror(errno));
            sys_exitpro();                        /* 关键目录缺失，退出程序 */
			return	-1;
        }
        else {
        	log_info("make run dir(%s) CM_OK.", name);
        }
    }
    
    /* 2. 检查并创建 "./ccu" 组态目录（存放 config.ini、serial_no 等） */
    sprintf(name,"%s",SYS_CCU_PATH);
    ret=sys_check_dir (name);
    if (ret < 0) {                          /* 目录不存在 */
        ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);    /* 按 0777 权限创建目录 */
        if ((ret != 0) && (errno != EEXIST)) {   /* 创建失败且非"已存在" */
            log_error("make ccu dir(%s) failed(err=%s).", name, strerror(errno));
            sys_exitpro();                        /* 关键目录缺失，退出程序 */
			return	-1;
        }
        else {
        	log_info("make ccu dir(%s) CM_OK.", name);
        }
    }
    
    /* 3. set/other/comtrade/temp/ccubak 等目录当前未使用，以下代码已注释停用 */
    //检查并创建"/home/comm/set"目录
    //sprintf(name,"%s",SYS_SET_PATH);
    //ret=sys_check_dir (name);
    //if (ret < 0) {
    //    ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
    //    if ((ret != 0) && (errno != EEXIST)) {
    //        Init_printf("make set dir(%s) failed(err=%s). \n", name, strerror(errno));
    //        sys_exitpro();
	//		return	-1;
    //    }
    //    else {
    //    	Init_printf("make set dir(%s) CM_OK. \n", name);
    //    }
    //}
    
    ////检查并创建"/home/comm/other"目录
    //sprintf(name,"%s",SYS_OTHER_PATH);
    //ret=sys_check_dir (name);
    //if (ret < 0) {
    //    ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
    //    if ((ret != 0) && (errno != EEXIST)) {
    //        Init_printf("make other dir(%s) failed(err=%s). \n", name, strerror(errno));
    //        sys_exitpro();
	//		return	-1;
    //    }
    //    else {
    //    	Init_printf("make other dir(%s) CM_OK. \n", name);
    //    }
    //}
    //
    ////检查并创建"/home/comm/comtrade"目录
    //sprintf(name,"%s",SYS_COMTRADE_PATH);
    //ret=sys_check_dir (name);
    //if (ret < 0) {
    //    ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
    //    if ((ret != 0) && (errno != EEXIST)) {
    //        Init_printf("make comtrade dir(%s) failed(err=%s). \n", name, strerror(errno));
    //        sys_exitpro();
	//		return	-1;
    //    }
    //    else {
    //    	Init_printf("make comtrade dir(%s) CM_OK. \n", name);
    //    }
    //}
    //
    ////检查并创建"/home/comm/temp"目录
    //sprintf(name,"%s",SYS_COMTRADE_TEMP_PATH);
    //ret=sys_check_dir (name);
    //if (ret < 0) {
    //    ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
    //    if ((ret != 0) && (errno != EEXIST)) {
    //        Init_printf("make temp dir(%s) failed(err=%s). \n", name, strerror(errno));
    //        sys_exitpro();
	//		return	-1;
    //    }
    //    else {
    //    	Init_printf("make temp dir(%s) CM_OK. \n", name);
    //    }
    //}
    //
    ////检查并创建"/home/comm/ccubak"目录
    //sprintf(name,"%s",SYS_CCU_BAK_PATH);
    //ret=sys_check_dir (name);
    //if (ret < 0) {
    //    ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
    //    if ((ret != 0) && (errno != EEXIST)) {
    //        Init_printf("make ccubak dir(%s) failed(err=%s). \n", name, strerror(errno));
    //        sys_exitpro();
	//		return	-1;
    //    }
    //    else {
    //    	Init_printf("make ccubak dir(%s) CM_OK. \n", name);
    //    }
    //}

    return (0);
}

/*============================================================================
 * 函数功能：检查目录是否存在
 * 输入参数：dir 目录路径
 * 返回值：0 目录存在；-1 目录不存在（opendir 返回 NULL）
 *==========================================================================*/
static int sys_check_dir (char *dir)
{
    DIR     *DirList;
	/* 打开目录：成功则存在，失败(NULL)则不存在 */
	DirList=opendir(dir);
	if(DirList==NULL) {
	    log_warn("dir=%s, is null.", dir);
	    return(-1);
	}
	
	closedir(DirList);
	return(0);
}
