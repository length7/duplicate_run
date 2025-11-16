#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <stdarg.h>

//daemon
#include <unistd.h>

//signal &file
#include <sys/stat.h>
#include <fcntl.h>

//init
#include <sched.h> //进程调度，绑定多核
#include <signal.h> //信号处理
#include <sys/types.h> 

//share_mem
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>

//ptrace,get context
#include <ucontext.h>
#include <sys/ptrace.h>
#include <sys/reg.h>
#include <sys/user.h>
//#include <asm/ptrace.h>
#include <linux/ptrace.h>

//ELF, symbol ,func_table , link
#include <elf.h>

#include <dlfcn.h>


#include "duplicate_init.h"
#include "duplicate_common.h"
#include "duplicate_save.h"
#include "duplicate_event.h"


//环境变量设置
#define ENVFILE_PATH "./envset"



//下面的define用于区分ptrace触发的原因
#define CHILDEXIT_TRAP (SIGTRAP|(PTRACE_EVENT_EXIT<<8))  //0x0605
#define CHILDSYSCALL_TRAP  SIGTRAP|0x80 //0xXX85？








//进程=代码、数据+PCB结构体，拼接出一个新的进程的原理，提前创建出一个PCB，共用只读的代码段，每个检查点写入增量的数据，维持一个启动时的上下文（寄存器、栈指针、PC）。
//去看vfork做了什么，步骤照搬
struct new_thread {
    
};


void *pretrap,*manualtrap,*posttrap;


 


void create_daemon () {
    //调用创建session的函数，若此时已经是session的组长会报错，所以先创建子进程，再退出，确保该终端没有联系的进程。
    pid_t pid = fork();
    if (pid == -1)
        perror("ERROR:thread daemon create failed");
    if (pid > 0)
        exit(0);
    if (setsid() == -1) 
        perror ("ERROR:thread daemon set failed");

    //成为守护进程，放在不可卸载的挂载点下。
    //守护进程默认将标准输入输出重定向到了null，可能看不到报错信息。
    chdir("/");

    //共享内存要放在此处吗？


    while(1){
    //处理信号量
    }

    return;
}

void thread_hang (pid_t pid) {
    //挂起此进程号的进程，用于暂停子进程
    //SIGSTOP，需要只停止A进程,stop信号不能被忽略、处理、阻塞
    if( pid>0 ){
        kill(pid, SIGSTOP);
    }else if (pid == 0)
    {
        /* 不应该有停止全部进程组的行为发送 */

    }else{
        /*-pid*/
    }
    
}

void hangthread (pid_t pid){

    //暂时不放
    while(1) {

    }
}


void thread_resume(){

}


// 信号处理函数，用于处理子进程B的延迟执行
void handle_sigalrm(int signum) {
    // 这里不需要实际做什么，只是为了触发alarm信号后的处理
    return;

    //对于R进程触发的段错误需要处理
    if (signum == SIGSEGV) {
        fprintf (stdout,"R thread use memory out of range \n");
        /*可以认为执行流出错了，选择进程回退*/
        raise(SIGUSR1);

    }

    if (signum == SIGSTOP) {

    }
}

void tracee_save(){
    int pid,strct,siginfo;
    ptrace(PTRACE_GETREGS,pid,0,&strct);
    ptrace(PTRACE_GETSIGINFO,pid,0,&siginfo);
    
}

void fault_inject(){
    int pid ,strct;
    ptrace(PTRACE_SETREGS,pid,0,&strct);
}

struct trapinfo {
    int trap_call_addr;
    int trap_code;
    int trap_pid;
    void *uclink ;
};


/*
创建检查点
 把检查通过的物理页映射给检查点进程，写入新的上下文存在检查点进程
*/
void create_chkp(int sig, siginfo_t *info,void *ucontext) {

    fprintf(stdout,"%d get TRAP \n",info->si_pid);
    fprintf(stdout,"%d get TRAP code \n",info->si_code);
    fprintf(stdout,"%d get TRAP signo\n",info->si_signo);
    //fprintf(stdout,"%d get TRAP no\n",info->si_trapno); //only used in ARM arch

    if(info->si_addr!=NULL){
        fprintf(stdout,"%d get TRAP \n",info->si_addr);
    }
    
    if(info->si_pkey!= 0){
        fprintf(stdout,"%d get TRAP \n",info->si_pkey);
    }

    //目前是union的
    
    //判断TRAP的来源，从info里看si_pid,pid数值与结构队列的写入入口在结构体绑定，需要信号使用kill发送。SIGTRAP会填写si_addr,用si_call_addr作为队列序号匹配项.

    //SIGTRAP的si_code：TRAP_BRKPT、TRAP_TRACE、TRAP_BRANCH、TRAP_HWBKPT

    //SIGEV_SIGNAL信号填写si_int,si_ptr，si_pid,si_uid，用mq_notify提供sigev_value

    //SIGSEGV取si_addr定位mem_location出错

    //



    //取si_pkey拿到PTE错误页面



    
    //
    //shmdt();





}

/*
 *合并已经检查过的页表项。
   先使用共享内存将检查过的数据页面从子进程R中摘出来，shmdt。共享进程不提供同步机制。
   然后修改检查点进程的全局页表，加入检查通过的页表项。


*/
int pgd_merge (){

}


/*
如果CPU是多核的，设置A、R在不同核心上。
*/


int init_Rthread(){
    
}


void sigaction_handle(int sig, siginfo_t *info, void *context){

}


int ptrace_fullcontext(pid_t pid ,char *buf){

}
/*
系统调用中有ptrace_readdata()可以使用，接口一致，循环粒度是char[128],返回值是读取字节长度，所在文件kernel/ptrace.c,

根据ptrace的要求，ptrace(PTRACE_PEEKDATA, pid_t, addr, datap)
addr考虑到对齐的性能，建议机器字长对齐，每次取的时候低2位为0，在cntg函数外处理
datap是要写入的地址空间，要求内存空间的初始化需要是在用户空间进行的。每次只能给一个long
*/

/*
先用ELF64做例子，实际执行分为Elf32、Elf64以及其他的可执行文件
读取ELF文件后，为所有用户定义函数入口建立一个表项，用于后续pre_handler和ret插桩。
先解析文件头，确定格式类型
解析节头表
解析程序头

调用此函数前做文件指针有效的检查
#TODO:此处的ELF标识有架构标识，后续用elf_head.e_ident[EI_OSABI]做多平台

难点：对于动态加载的函数，推迟装载在函数执行时才能得到实际的装载地址，最初读到的地址是假的
链接时重定位link tim relocation、—— - shared
装载时重定位rebasing —— - fPIC
*/
int elffunc_table( FILE* fpelf){
    int rtdata;
    Elf64_Ehdr elf_head;
    rtdata=fread(&elf_head, sizeof(Elf64_Ehdr),1,fpelf);//datap,size,times,engi
    
    if(elf_head.e_ident[0] != EI_MAG0 ||
        elf_head.e_ident[1] != EI_MAG1 ||
        elf_head.e_ident[2] != EI_MAG2 ||
        elf_head.e_ident[3] != EI_MAG3)
    {
        rtdata = 1; 
        fprintf(stdout,"This file is not support,use elf64\n ");
        return rtdata;
    }

    Elf64_Shdr* sec_head=(Elf64_Shdr*)malloc(elf_head.e_shnum*sizeof(Elf64_Shdr));
    fseek(fpelf,elf_head.e_shoff,SEEK_SET);
    fread(sec_head,sizeof(Elf64_Shdr),elf_head.e_shnum,fpelf);

    int str_tab;

    switch(elf_head.e_ident[EI_CLASS])
    {
        case 1:
            //ELF32
        case 2:
            //ELF64


        default:
            perror("ERROR：file format\n");
            exit(1);
    }

    rewind(fpelf);
    fseek(fpelf,sec_head[elf_head.e_shstrndx].sh_offset,SEEK_SET);



}

/**
 * @function:保存信息（寄存器、）
 * @para:
 */
int save_baseinfo(){
    
}

/*
*系统调用信息修改
*系统调用分为修改，不修改
*修改的调用分为：1.要用父进程的信息 2.要对进程状态或者外部系统做修改，对应的1.直接拿父进程信息 2.短暂等待，等两个进程同步后修改父进程状态或外部系统
*/
/*

int tmp_syscall(int pid,int cyc_num){
    
    char tmp1[4096];
    cyc_num++;
    if(cyc_num>20) 
    {
        perror("loop boom\n");
        return -1;
    }
    int ptrace_ret,nr_syscall;
    int status;

    struct ptrace_syscall_info tmp_sysinfo;
    struct pt_regs debug_regs;

    ptrace_ret=ptrace(PTRACE_GETREGS,pid,0,&debug_regs);
    ptrace_ret=ptrace(PTRACE_GET_SYSCALL_INFO,pid,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);

    if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_NONE)
        return 0;

    nr_syscall=debug_regs.orig_rax;
    fprintf(stdout,"syscall op:%d ,nr:%d ",tmp_sysinfo.op,tmp_sysinfo.entry.nr);
    
    if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_ENTRY )
    {
        //#TODO：修改系统调用逻辑
        if(tmp_sysinfo.entry.nr==39)
            debug_regs.orig_rax=110;
        
        ptrace_ret=ptrace(PTRACE_SETREGS,pid,0,&debug_regs);
        //如果需要修改，监听的结束nr也将改变
        nr_syscall=debug_regs.orig_rax;

        ptrace_readcntg(pid,tmp_sysinfo.stack_pointer,&tmp1,4096);
        //再处理同步
        
    }else if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_EXIT){
        fprintf(stdout,"syscall ret :%d\n",tmp_sysinfo.exit.rval);
        ptrace_readcntg(pid,tmp_sysinfo.stack_pointer,&tmp1,4096);

        return 0;
    }

    //#TODO 不是所有的nr都有entry和exit，还需要额外的出口给只有entry——kill、exit；只有exit——seccomp

    //单次提前return

    //entry-exit匹配的，需要直到本次syscall正确退出
    ptrace_ret=ptrace(PTRACE_SYSCALL,pid,0,0);
    waitpid(pid,&status,0);
    ptrace_ret=ptrace(PTRACE_GETREGS,pid,0,&debug_regs);
    ptrace_ret=ptrace(PTRACE_GET_SYSCALL_INFO,pid,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);

    if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_EXIT)
    {
        fprintf(stdout,"syscall ret :%d\n",tmp_sysinfo.exit.rval);
        ptrace_readcntg(pid,tmp_sysinfo.stack_pointer,&tmp1,4096);

        return 0;
    }else
    {
        fprintf(stdout,"%d %d %d\n",tmp_sysinfo.op,PTRACE_SYSCALL_INFO_EXIT,sizeof(tmp_sysinfo));
        tmp_syscall(pid,cyc_num);
    }
}
*/

/*
关于页面映射需要补充的内容，pagemap数据项的格式
[0:54]: PFN 页帧
[0:4]:swap 类型
[5:54]:swap 偏移
[55]:pte的脏页标识符，/Documentation/vm/soft-dirty.txt
[56]:页面exclusively映射
[57:60]: 保留，全零
[61]:文件页 或 共享页 匿名页
[62]:page swapped
[63]:page present
*/
int mem_addr(pid_t pid_chkp){
    //int pageSize = getpagesize();
    char pidmmp[32] ;
    sprintf(pidmmp,"/proc/%d/pagemap",pid_chkp);
 
    int fd = open(pidmmp,O_RDONLY);

    unsigned long long entry;

    if(read(fd, &entry ,sizeof(entry)))
    {
        printf("read proc mmp %s failed\n",pidmmp);
        close(fd);
        return 1;
    }
    
    close(fd);
    return 0;
}

extern char** environ;

int create_envset(){
    const char* preload_file="codepatch.so";
    const char* mypreload ="LD_PRELOAD=./codepatch.so";

    char* old_preload;
    char buff[256]="LD_PRELOAD=";
    FILE *fpfiletest,*fpenv;
    int c;

    fpfiletest = fopen(ENVFILE_PATH,"r");
    if(1)
    {
        fpfiletest=fopen(ENVFILE_PATH,"w");
        fpenv = popen("printenv","r");
        if (fpenv == NULL){
            perror("envfile create failed\n");
            exit(1);
        }else{
            //读取到的环境变量初步放在目标文件里。
            do{
                c=fgetc(fpenv);
                if(feof(fpenv))
                {
                    break;
                }
                fprintf(fpfiletest,"%c",c);
            }while(1);
        }
        pclose(fpenv);

        fseek(fpfiletest,0,SEEK_END);

        old_preload=getenv("LD_PRELOAD");
        if(old_preload)
        {
            //没有codepatch才需要添加
            if(strstr(old_preload,preload_file)==NULL){
                strncat(buff,old_preload,230);
                strncat(buff,":./",4);
                strncat(buff,preload_file,13);
                fwrite(buff,sizeof(char),(strlen(buff)+1),fpfiletest);
            }
        }else{
            fwrite(mypreload,sizeof(char),(strlen(mypreload)+1),fpfiletest);
        }
    }
    fclose(fpfiletest);
}

int read_elfgot(){

}



void fatherhandler(){
    
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <executable_file> [arguments...]\n", argv[0]);
        return 1;
    }

    /*
    sa_handler()；与signum绑定，可以使用SIG_DFL、SIG_IGN、或者指向处理函数，此处理函数的参数只能用signal num
    sa_sigaction()；若是sa_flag设置成了SA_SIGINFO,sigaction会取代sa_handler,此函数能接收三个参数
    sa_mask=阻塞的信号，但是若设置sa_flag是SA_NODEFER时不会阻塞
    sa_flags=SA_SIGINFO
    sa_restorer(),此项POSIX不支持
    */
    
    struct sigaction trap_act, rollb_act, oldact;
    trap_act.sa_flags=SA_SIGINFO;//带参数的信号处理函数
    trap_act.sa_sigaction= create_chkp;

   
    //捕获函数，页面创建检查点，需要区分发出此信号的子进程号，需要携带额外信息。
    sigaction (SIGTRAP, &trap_act, &oldact);

    //捕获函数，回滚
    signal ( SIGUSR1, rollback);//SIGROLLBACK=SIGUSR1
    signal ( SIGUSR2, rollback);
    
    //捕获函数，用户恢复运行子进程
    signal ( SIGCONT, thread_resume);//不能阻塞

    pid_t pid_a, pid_b, pid_chkp; //静态的,“全局”方便在进程A、进程R中切换检查点进程
    int bond1=1;
    int bond2=2;
    int fd; //用于交换页面，文件描述符。

    //创建文件，存环境环境变量
  
    init_chkp();
     
    setenv("LD_PRELOAD","./codepatch.so",1);//name，value,overwrite=1

  /*
    void *dlhandler=dlopen("./codepatch.so",RTLD_LAZY);
    
    if(dlhandler){
        pretrap=dlsym(dlhandler,"__cyg_profile_func_enter");
        posttrap=dlsym(dlhandler,"__cyg_profile_func_exit");
        fprintf(stdout,"__cyg_enter:%p\n__cyg_exit:%p\n",pretrap,posttrap);
    }else{
        perror("dlopen error\n");
        return 1;//#TODO,失败就用elf读取的rela.plt处理
    }
  */


    
    create_chkpbuff(CHKP_ENTRY_MAX_ELEM);//没有判断是否分配成功

    //给子进程的独特的信号处理要写在子进程创建时
    pid_a = create_usrthd(argv[1],&argv[2], bond1);
    //sleep(1);//如果此处保留5秒的延迟，在终端的输出只能看到pid_a的执行，ps观测pid_b是T状态，被信号暂停，kill一个SIGCONT后可正常执行。
    //延迟注释后，两个进程同步执行，pid_b进入T状态原因待查。
    //注释后偶尔也会有只能看到pid_b输出的情况。
    pid_b = create_usrthd(argv[1],&argv[2], bond2);

    childinfo(pid_a,pid_b);

        //在子进程暂停时修改ptrace设置，用于区分系统调用的代码
        //在子进程因退出触发trace是，父进程waitpid(&status),拿到返回值status>>8 == (SIGTRAP | (PTRACE_EVENT_EXIT<<8))
        //PTARCE_O_TRACEEXIT选项打开后,PTRACE_EVENT_EXIT事件会出现在被跟踪进程实际的死亡之前，也就是在exit被调用前抛出。
        
    int ptrace_ret;
    ptrace_ret=ptrace(PTRACE_SETOPTIONS,pid_a,NULL,PTRACE_O_EXITKILL | PTRACE_O_TRACECLONE | PTRACE_O_TRACEEXIT | PTRACE_O_TRACESYSGOOD);
    //用signal_number ==(SIGTRAP | 0x80)区分出系统调用导致的trap
    ptrace_ret=ptrace(PTRACE_SETOPTIONS,pid_b,NULL,PTRACE_O_EXITKILL | PTRACE_O_TRACECLONE | PTRACE_O_TRACESYSGOOD);
    /*
    这个位置可以给父进程挂独享的异常处理、信号捕获。
    */

    fatherhandler();


    siginfo_t entry_a_stop,entry_b_stop,trace_stopsig;
    int status;
    
    while(entry_a_stop.si_signo == SIGSTOP & entry_b_stop.si_signo == SIGSTOP){
         ptrace(PTRACE_GETSIGINFO,pid_a,NULL,&entry_a_stop);
         ptrace(PTRACE_GETSIGINFO,pid_b,NULL,&entry_b_stop);
         sleep(1);
         fprintf(stdout,"entry_a %d , entry_b %d",entry_a_stop.si_signo,entry_b_stop.si_signo);
    }

    ptrace(PTRACE_CONT,pid_a,NULL,NULL);
    ptrace(PTRACE_CONT,pid_b,NULL,NULL);
    get_so_vma(pid_a,bond1);
    get_so_vma(pid_b,bond2);


    /*
    #TODO：后续需要补充子进程pid与缓冲队列写入端口的链接
    */

    

      //增加对系统调用的修改。
    //ptrace(PTRACE_SYSCALL,pid_a,0,0);
    //增加对系统调用的修改。
    //ptrace(PTRACE_SYSCALL,pid_b,0,0);
    

    /*
    等待捕获检查点信号，记录检查点捕获的信息。
    */



    int systype;
    int thrdstatus;
    int record_verifynum=0;
    cfifo* compare=&(global_chkp->tmp_slice);

    
    pidinfo *trap_thrd;

    struct ptrace_syscall_info tmp_sysinfo;
    struct pt_regs debug_regs;
        
    while(1)
    {

        //等待所有子进程的返回信息、暂停信息
        pid_chkp=waitpid(-1, &status,0L);//0
        

        if(pid_infos[0].pidno==pid_chkp)
        {
            trap_thrd=&pid_infos[0];
        }else{
            trap_thrd=&pid_infos[1];
        }

        ptrace_ret=ptrace(PTRACE_PEEKSIGINFO,pid_chkp,sizeof(siginfo_t),&trace_stopsig);
        //ptrace_ret=ptrace(PTRACE_PEEKSIGINFO,pid_chkp,sizeof(siginfo_t),&trace_stopsig);
        fprintf(stdout,"get signal status:%x ,pid:%d \n",status,pid_chkp);

        if(__WIFSTOPPED(status))
        {
            thrdstatus=thrd_update_status(pid_chkp, record_verifynum, compare);
            //##TODO 这里有返回值用于写阻塞
            if(thrdstatus==THRD_WRITEBLOCK_FLAG){
                continue;
            }

            switch(__WSTOPSIG(status))
            {
                case (0x80|SIGTRAP):
                    //syscall处
                    //分类修改/不修改
                    //ptrace_ret=ptrace(PTRACE_GETSIGINFO,pid_chkp,sizeof(siginfo_t),&trace_stopsig);
                    //syscall-entry-stop
                    systype=tmp_syscall(pid_chkp,0,&(trap_thrd->wr_entry->save_events));

                    //##TODO 结果比较，出队
                    if(__THRD_IS_AHEAD(trap_thrd)==0)
                    {
                        trace_compare(trap_thrd,systype);
                        thrdstatus_set(trap_thrd,record_verifynum);
                    }else{
                        if(systype<0){
                            thrd_update_verifynum(&record_verifynum,trap_thrd);
                            continue;
                        }
                    }
                    thrd_update_verifynum(&record_verifynum,trap_thrd);
                    ptrace_ret=ptrace(PTRACE_SYSCALL,pid_chkp,0,0);

                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    fprintf(stdout," rip %lx \n",debug_regs.rip);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    fprintf(stdout," rip %lx \n",debug_regs.rip);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    fprintf(stdout," rip %lx \n",debug_regs.rip);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    fprintf(stdout," rip %lx \n",debug_regs.rip);
                    ptrace(PTRACE_SINGLESTEP,pid_chkp,0,0);
                    ptrace_ret=ptrace(PTRACE_GETREGS,pid_chkp,0,&debug_regs);
                    fprintf(stdout," rip %lx \n",debug_regs.rip);
                    
                    //syscall-exit-stop

                    
                    break;
                case SIGSTOP:
                    //so_vma判断
                    //thrd_update_verifynum(&record_verifynum,trap_thrd);
                    ptrace(PTRACE_SYSCALL,pid_chkp,0,0);

                case SIGTRAP:
                    ptrace(PTRACE_SYSCALL,pid_chkp,0,0);
                
            }
        }
        if(__WIFEXITED(status))
        {
            //#等所有进程结束
            break;
        }

        
    }
    free_chkpbuff();
    return 0;
}

//        pid_chkp=waitpid(-1, &status, WUNTRACED);WUNTRACED可返回停止的子进程的pid
        /*
        status参数记录子进程退出信息
        对于正常终止的情况 [15:8]:退出状态，退出码, [7:0]:全零
        一般情况下被信号杀 [15:8]:unused, [7]: core dump标志，打开SYSCALL判断时用于识别syscall

        正常状态退出 status&0x7F == 0，WEXITSTATUS(status)返回退出码
        ptrace不符号一般情况，高8位被用于记录ptrace events
        */
        /*
        if(status & 0x7F ){
        */    /*信号处理部分*/
        /*    switch(status){
                case CHILDSYSCALL_TRAP:
                    fprintf(stdout,"system_call,%X",status);
                    break; //系统调用，不要处理
                case CHILDEXIT_TRAP:
                //#TODO,这里是一个进程即将exit，还不能保证结果正确，需要等另一个进程的结果做核对，如果不正确还需要从最近的存储恢复。
                    fprintf(stdout,"%d pid_t thread quit successful\n",pid_chkp);
                    //exit(0);
                default :
                    fprintf(stdout,"%d pid_t thread raise signo %X\n",pid_chkp,(status&0x7F));
                    //tracedata(pid_chkp);
                    
            }
        }else{
        */    /*子进程正常退出，看退出原因*/
       /*
            fprintf(stdout,"%d pid_t thread quit successful,exitcode %X\n",pid_chkp,WEXITSTATUS(status));
        }
        
        //int signal_terminate =WIFSIGNALED(status);
        if(WIFSTOPPED(status)){
            ptrace_ret=ptrace(PTRACE_PEEKSIGINFO,pid_chkp,sizeof(siginfo_t),&trace_stopsig);
            //ptrace_ret=ptrace(PTRACE_GETSIGINFO,pid_chkp,sizeof(siginfo_t),&trace_stopsig);
            //ptrace(PTRACE_GETSIGINFO,pid_chkp,0,&trace_stopsig);
            tmp_syscall(pid_chkp);
        
        }
        
        printf("get signal status:%x ,retv:%d \n",status,pid_chkp);
        
    }*/
/*
    
    //attach可跟踪子进程以外的进程。
    ptrace(PTRACE_ATTACH,pid_a,NULL,NULL); 

        //在父进程中继续创建子进程B,vfork的创建是阻塞父进程的，新的进程exec或者退出后父进程才继续执行，exec前共享地址空间
        pid_b = vfork();
        
    ptrace(PTRACE_ATTACH,pid_b,NULL,NULL); 

    for (int i=0;i<10;i++){
        // 父进程等待子进程A和子进程B结束
        int status;
        waitpid(pid_a, &status, 0);
        if (WIFEXITED(status)) {
            printf("子进程A正常结束，退出状态码: %d \n", WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("子进程A被信号终止，信号编号: %d \n", WTERMSIG(status));
        }

        waitpid(pid_b, &status, 0);
        if (WIFEXITED(status)) {
            printf("子进程B正常结束，退出状态码: %d \n", WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("子进程B被信号终止，信号编号: %d \n", WTERMSIG(status));
        }
    }

*/
    //dlclose(dlhandler);




int duplicate_run(char * argc, char *argv){
    /*main-thread will be vfork,MMU flga with NC;change the swap stragtegy LRU to double-checked*/

    /*MMU management:default page is read-only.
    main-thread: fork from write page copy from origin page will be r/w.after write set AF .
    copy-thread: share PGD from parentPGD,*/

    /*doublue-checked:*/


    /*copy-thread*/

}
