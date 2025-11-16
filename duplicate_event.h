#include "duplicate_common.h"


/*
*定义记录事件的数据结构
*
*/

pidinfo* which_trapped(int pid_chkp);
int substitude(int orig_syscall);
int block(int syscall_nr);
int tmp_syscall(int pid, int cyc_num, sysevent* sysinfo);
int trace_compare(pidinfo* trap_thrd,int systype);
int syscall_emu(pidinfo* trap_thrd);