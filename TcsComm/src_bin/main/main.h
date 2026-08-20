
#ifndef	_MAIN_H_
#define	_MAIN_H_

//#include "../../include/sys_define.h"
#include "../../include/sys_public.h"

extern int 		sys_init_dir();
extern  int     set_msgq_rlimit ();
extern  int     sys_init_variable();
extern  int     sys_debug_printf_init();
extern void 	rdb_init_dispatch_var();
extern  void    SB_init_soft_bus(u_int interface_ip);
extern  int     mdl_console_init();
extern	int 	mdl_board_manage_init();
extern  int     mdl_comtrade_init();
extern  int     realDB_Init();
extern	void    sys_protocol_init(void);
extern  void    console_regist_list();
extern 	void 	sys_init_accept_data(void);
extern  void    Init_printf(const char *format,...);
extern  int sys_get_ip();
extern void sys_get_ip_thread();


#endif
