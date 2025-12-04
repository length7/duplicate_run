#ifndef _DUPLICATE_INIT_H
#define _DUPLICATE_INIT_H

//init
#include <sched.h> //进程调度，绑定多核
#include <signal.h> //信号处理
#include <sys/types.h> 
#include <sys/wait.h>

//ptrace,get context
#include <ucontext.h>
#include <sys/ptrace.h>
#include <sys/user.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#include "duplicate_common.h"

#define ENVFILEA_PATH "./a_envinfo"
#define ENVFILEB_PATH "./b_envinfo"

extern retaddr pid_a_codepatch_ret,pid_b_codepatch_ret;
extern bakpool bak_pool;
extern bakinfo bak_infos[];
extern pidinfo pid_infos[];


int cpu_bonding(pid_t thd_id,int childCPU);

pid_t create_usrthd(char* usrelf, char **usrargv, int env_cpu);

int get_so_vma(pid_t pid_chkp, int pretag);

int get_taskstat(pid_t pid_chkp);

void childinfo(pid_t pid_a, pid_t pid_b);

int init_chkp();

#endif