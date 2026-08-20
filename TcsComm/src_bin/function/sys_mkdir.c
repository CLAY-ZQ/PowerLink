
#ifndef _WIN32
#include "dirent.h"
#endif
#include "errno.h"
#include "stdlib.h"
#include "stdio.h"
#include <sys/stat.h> 

#include "sys_dir.h"
#include "sys_func.h"

extern  void    Init_printf(const char *format,...);

static int sys_check_dir (char *dir);

extern int sys_init_dir()
{
#ifndef _WIN32
    int		ret;
    char    name[128],name1[128];
    
    memset(name, 0, sizeof(name));
    memset(name1, 0, sizeof(name1));
    
    //检查并创建"/home/comm/run"目录
    sprintf(name,"%s", SYS_PROG_PATH);
    ret=sys_check_dir (name);
    if (ret < 0) {
        ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
        if ((ret != 0) && (errno != EEXIST)) {
            Init_printf("make run dir(%s) failed(err=%s). \n", name, strerror(errno));
            sys_exitpro();
			return	-1;
        }
        else {
        	Init_printf("make run dir(%s) CM_OK. \n", name);
        }
    }
    
    //检查并创建"/home/comm/ccu"目录
    sprintf(name,"%s",SYS_CCU_PATH);
    ret=sys_check_dir (name);
    if (ret < 0) {
        ret=mkdir(name,S_IRWXU|S_IRWXG|S_IRWXO);
        if ((ret != 0) && (errno != EEXIST)) {
            Init_printf("make ccu dir(%s) failed(err=%s). \n", name, strerror(errno));
            sys_exitpro();
			return	-1;
        }
        else {
        	Init_printf("make ccu dir(%s) CM_OK. \n", name);
        }
    }
    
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
#endif
    return (0);
}

static int sys_check_dir (char *dir)
{
#ifndef _WIN32
    DIR     *DirList;
    
	DirList=opendir(dir);
	if(DirList==NULL) {
	    Init_printf("dir=%s, is null.\n",dir);
	    return(-1);
	}
	
	closedir(DirList);
#endif
	return(0);
}
