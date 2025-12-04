#ifndef _DUPLICATE_COMMON_H
#define _DUPLICATE_COMMON_H


#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <sys/user.h>
#include <sys/ptrace.h>
#include <asm/ptrace.h>

#define BAK_THRD_LAYER 3
#define CHKP_ENTRY_MAX_ELEM 10

#define THRD_AHEAD_FLAG 0x0001
#define THRD_UNHEALTH_FLAGS 0x000e
#define THRD_UNHEALTH_DATAS_FLAG 0x0002
#define THRD_UNHEALTH_STACK_FLAG 0x0004
#define THRD_UNHEALTH_REGS_FLAG 0x0008
#define THRD_LP_RECOVERY_FLAG 0x0010
#define THRD_HP_RECOVERY_FLAG 0x0020
#define THRD_ROLLBACK_FLAG 0x0040
#define THRD_READBLOCK_FLAG 0x0080
#define THRD_WRITEBLOCK_FLAG 0x0100

#define __THRD_IS_AHEAD(pidinfo_p) (pidinfo_p->thrd_info & THRD_AHEAD_FLAG)
#define __THRD_IS_DATAS_UNHEALTH(pidinfo_p) (pidinfo_p->thrd_info & THRD_UNHEALTH_DATAS_FLAG)
#define __THRD_IS_STACK_UNHEALTH(pidinfo_p) (pidinfo_p->thrd_info & THRD_UNHEALTH_STACK_FLAG)
#define __THRD_IS_REGS_UNHEALTH(pidinfo_p) (pidinfo_p->thrd_info & THRD_UNHEALTH_REGS_FLAG)
#define __THRD_IS_UNHEALTHFLAGS(pidinfo_p) (pidinfo_p->thrd_info & THRD_UNHEALTH_FLAGS)
#define __THRD_IS_LP_RECOVERY(pidinfo_p) (pidinfo_p->thrd_info & THRD_LP_RECOVERY_FLAG)
#define __THRD_IS_HP_RECOVERY(pidinfo_p) (pidinfo_p->thrd_info & THRD_HP_RECOVERY_FLAG)
#define __THRD_IS_ROLLBACK(pidinfo_p) (pidinfo_p->thrd_info & THRD_ROLLBACK_FLAG)
#define __THRD_IS_READBLOCK(pidinfo_p) (pidinfo_p->thrd_info & THRD_READBLOCK_FLAG)
#define __THRD_IS_WRITEBLOCK(pidinfo_p) (pidinfo_p->thrd_info & THRD_WRITEBLOCK_FLAG)

#define __THRD_SET_AHEAD(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_AHEAD_FLAG)
#define __THRD_SET_DATAS_UNHEALTH(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_UNHEALTH_DATAS_FLAG)
#define __THRD_SET_STACK_UNHEALTH(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_UNHEALTH_STACK_FLAG)
#define __THRD_SET_REGS_UNHEALTH(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_UNHEALTH_REGS_FLAG)
#define __THRD_SET_UNHEALTHFLAGS(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_UNHEALTH_FLAGS)
#define __THRD_SET_LP_RECOVERY(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_LP_RECOVERY_FLAG)
#define __THRD_SET_HP_RECOVERY(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_HP_RECOVERY_FLAG)
#define __THRD_SET_ROLLBACK(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_ROLLBACK_FLAG)
#define __THRD_SET_READBLOCK(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info |THRD_READBLOCK_FLAG)
#define __THRD_SET_WRITEBLOCK(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info | THRD_WRITEBLOCK_FLAG)


#define __THRD_UNSET_AHEAD(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_AHEAD_FLAG))
#define __THRD_UNSET_DATAS_UNHEALTH(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_UNHEALTH_DATAS_FLAG))
#define __THRD_UNSET_STACK_UNHEALTH(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_UNHEALTH_STACK_FLAG))
#define __THRD_UNSET_REGS_UNHEALTH(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_UNHEALTH_REGS_FLAG))
#define __THRD_UNSET_UNHEALTHFLAGS(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_UNHEALTH_FLAGS))
#define __THRD_UNSET_LP_RECOVERY(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_LP_RECOVERY_FLAG))
#define __THRD_UNSET_HP_RECOVERY(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_HP_RECOVERY_FLAG))
#define __THRD_UNSET_ROLLBACK(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_ROLLBACK_FLAG))
#define __THRD_UNSET_READBLOCK(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_READBLOCK_FLAG))
#define __THRD_UNSET_WRITEBLOCK(pidinfo_p) pidinfo_p->thrd_info=(pidinfo_p->thrd_info & (~THRD_WRITEBLOCK_FLAG))


typedef struct s_retaddr{
    unsigned long retenter;
    unsigned long retexit;
}retaddr;


typedef struct s_sysinfo{
    int event_type; 
    int called_nr;
    long ret_value;
    long ip;
    long rsp;
    long arg0;
    long arg1;
    long arg2;
    long arg3;
    long arg4;
    long arg5;
}sysevent;

//#TODO: 考虑到最后，临时的栈的信息还是应该和寄存器上下文信息放在一起
//需要的信息有：栈基对栈底的偏移、栈帧对栈基的偏移（分配空间大小）、临时存储的指针
typedef struct s_chkpregs{
    unsigned int chkp_num;//本次写入的校验，可以通过是否有上次的校验数据判断写入是否有效。
    unsigned short traptype;//1:entry 3:exit 2:manual
    unsigned short valid;//在写入完成后检查，valid=1有效。valid=1的数据结构不能被再次分配，只能等待读取。
    struct pt_regs curr_regs;//ptarce填入
    unsigned long pad[6];//不知道为什么ptrace拿regs信息会有超出的6个long
}ucontexts;

typedef struct s_chklink{
    ucontexts save_status;
    sysevent save_events;
    unsigned long *tmp_stack;
    struct s_chklink *pre_chkp_point;
    struct s_chklink *next_chkp_point;
}cfifo;

typedef struct s_chkp_buff{
    unsigned int buffsize;
    unsigned int buffcapacity;
    cfifo *chkp_head;//头部指针指向了本次读缓存
    cfifo *chkp_rear;//尾部指针指向了本次写缓存
}chkp_buff;


typedef struct s_compare_point{
    ucontexts save_status;
    sysevent* save_events;
    cfifo tmp_slice;
    //stack start rand offset，use rsp-rbp
}comparepoint;

typedef struct s_bak_path{
    unsigned short next_path;
    unsigned short used;
    char suffix[BAK_THRD_LAYER+1];
    pthread_spinlock_t lock;
}bakpool;

typedef struct s_bak_thrd
{
    pid_t pidno_bak[BAK_THRD_LAYER];//备份pid号
    uint32_t count;//0-3
    uint32_t top;//index of pidno_bak;
    pthread_spinlock_t lock; 
}bakinfo;

typedef struct s_pidinfo{
    pid_t pidno;
    int cpuallowed;
    retaddr *so_vma;
    cfifo *wr_entry; //指向队列的写入地址，是否进度领先通过buffsize判断。
    unsigned int thrd_info; //记录进程信息，
    //[8]=写阻塞，写缓存满了。两个进程的进度差距过大。
    //[7]=读阻塞，注意读阻塞的条件是与另一个进程强写入项失败才会有的状态，也就是原子锁结束时这个标志位就要被清除，并把父进程记录下的临时数据与最新的写入项做对比
    //[6]=回退状态，[5]=高优先级选中恢复，[4]=低优先级选中恢复，
    //[3:1]=异常健康状态，regs,ss,data。[0]=领先。
    unsigned int old_verifynum;//当队列中写入检查看到的校验值不同，说明可能进度出错，或当前已不是进度领先的进程。
    uint32_t layer;//记录层级
    bakinfo *bak;
}pidinfo;



extern bakpool bak_pool;
extern bakinfo bak_infos[];
extern retaddr pid_a_codepatch_ret,pid_b_codepatch_ret;
extern pidinfo pid_infos[];
extern cfifo *release_cptr;
extern chkp_buff *thrdbuff;
extern comparepoint *global_compare;

//extern chkp_buff *chkp_pid_a,*chkp_pid_b;

int ptrace_readcntg(pid_t pid, unsigned long src, char *buf, size_t size);
int ptrace_writecntg(pid_t pid, unsigned long src, char *buf, size_t size);

#endif
