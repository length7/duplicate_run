#include "duplicate_common.h"


/*
*定义记录事件的数据结构
*
*/

extern retaddr pid_a_codepatch_ret,pid_b_codepatch_ret;
extern pidinfo pid_infos[];
extern cfifo *release_cptr;
extern chkp_buff *thrdbuff;
extern comparepoint *global_compare;


pidinfo* which_trapped(int pid_chkp, pidinfo** trap_other);
int substitude(int orig_syscall);
int block(int syscall_nr);
int tmp_syscall(int pid, int cyc_num, sysevent* sysinfo);
int trace_compare(pidinfo* trap_thrd,int systype);
int thrd_syscall_exec(pidinfo* trap_thrd,int nr,long ret);
int thrd_syscall_modify(int nr);
int syscall_emu(pidinfo* trap_thrd);
int syscall_process(int pid_chkp,pidinfo* trap_thrd);