#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include  <execinfo.h>
#include <linux/sched.h>

#include <sys/ptrace.h>

#include <sched.h>
#include <signal.h>
#include <unistd.h>

#define __NR_replace_fd_file 448

__attribute__((no_instrument_function)) int bond_monitor(pid_t mon_pid){
    
}

__attribute__((no_instrument_function))  int thrd_stop(){
    int ppid=getppid();
    int ret=kill(ppid,SIGUSR1);
}

__attribute__((no_instrument_function)) int copy_thrd(int pid_chkp){

    int flag= CLONE_IO|CLONE_THREAD |CLONE_SYSVSEM|  CLONE_PTRACE;
    //把fn压入用户栈中然后引发系统调用，返回用户模式后下一条指令就是fn
    //clone(,child_stack,flag,args);

    int thrd=fork();
    raise(SIGTRAP);
    /*
    if(thrd<0){
        perror("chkp created failed\n");
    }else if(thrd==0){
        //子进程此处可TRAP暂停
        __raise(SIGTRAP);
    }else{
        __raise(SIGSTOP);
    }
    */
    
}

static int flag_firstin=1;
static int mon_pid=0;
/*
//before dlopen
__attribute__((constructor)) __attribute__((no_instrument_function)) void codepatch_init(){
    fprintf(stdout,"codepatch init \n");
    raise(SIGTRAP);
}
*/

/*
pre_handler需要根据传入指针计算出后续参数压栈的地址，传入参数值，并保留3条NOP给未来可能的其他操作
*/

extern int raise(int sig) __attribute__((no_instrument_function));


__attribute__((no_instrument_function)) void pre_handler(){

}

/*
post_handler需要拿到返回值，维护拼接线
*/
__attribute__((no_instrument_function)) void post_handler(){


}
//要将不插桩的函数注册一下
/*
    __attribute__((no_instrument_function))
*/
__attribute__((no_instrument_function)) void func_nohook(void (*callfunc)()){
    pre_handler();
    callfunc();
    post_handler();
}

/*
void __attribute__((constructor)) traceBegin(void) {
  fp_trace = fopen("func_trace.out", "w");
}

void __attribute__((destructor)) traceEnd(void) {
    if (fp_trace != NULL) {
        fclose(fp_trace);
    }
}
*/

// 必须禁用自身插桩
void __cyg_profile_func_enter(void* func_addr, void* call_site) __attribute__((no_instrument_function));

void __cyg_profile_func_exit(void* func_addr, void* call_site) __attribute__((no_instrument_function)) ;


/*
对于inline的也有效
func_enter 是在进入了func后，这里需要注意，读取传入参数是在寄存器里，寄存器与架构相关。同时，传入参数的放置约定又在ABI层，很难做到兼容。
决定先将所有的寄存器值记录下来，对于参数传引用的情况放后续补充。
1.记录当前栈指针
2.读取传入参数，（##TODO后续结合工程实例写汇编代码）
*/
void __cyg_profile_func_enter(void *func, void *caller) {
    if(__glibc_unlikely(flag_firstin)){
        mon_pid=getppid();
        //mon_pid=471081;
        raise(SIGSTOP);
        //回收子进程资源
        signal( SIGCHLD, SIG_IGN);
        flag_firstin=0;
    };
    //raise(SIGSTOP);
    __asm__ __volatile__("nop");
    __asm__ __volatile__("nop");
    __asm__ __volatile__("nop");
/*
    void *pvTraceBuf[10];
    int dwTraceSize = backtrace(pvTraceBuf,10)
    backtrace_symbols_fd(pvTraceBuf,dwTraceSize,stdout);

    unsigned long long rip;
    __asm__ volatile ("call 1f \t\n" "1: \t\n" "pop %0 \t\n"
        :"=r"(rip)
        :
        :"memory"
    );
    
    
    fprintf(stdout,"rip now func_enter :%p\n",rip);
    fprintf(stdout,"enter func : %p\n",func);
    fprintf(stdout,"enter func : %p\n",caller);
*/

    }
/*
func_exit是退出前
1.记录返回值
*/
void __cyg_profile_func_exit(void *func, void *caller) {
    int bak_flag;
    int pret;
    bak_flag=fork();
    if(bak_flag ==0 )
    {
        bond_monitor(mon_pid);
        //更改parent，备份进程指定收养人
//        pret=ptrace(PTRACE_ATTACH,mon_pid,NULL,NULL);


        //INTERRUPT的状态不发信号，WSTOPSIG(status)==SIGTRAP

        //根据手册，ATTACH附加发SIGSTOP。如果在进程附加期间有其他信号被同时送达tracer，
        //导致SIGSTOP丢失，tracer有一定可能会因收不到信号使其一直阻塞。
        raise(SIGSTOP);
    }else{
        //system("tree /tmp/dup_run");
        raise(SIGSTOP);

        syscall(__NR_replace_fd_file);
    }
    
    __asm__ __volatile__("nop");
    __asm__ __volatile__("nop");
    __asm__ __volatile__ ("nop");
    
    
    unsigned long long rip;
    __asm__ volatile ("call 1f \t\n" "1: \t\n" "pop %0 \t\n"
        :"=r"(rip)
        :
        :"memory"
    );
    //fprintf(stdout,"rip now func_enter :%p\n",rip);
    //fprintf(stdout,"func exit :%d\n",func);
}

