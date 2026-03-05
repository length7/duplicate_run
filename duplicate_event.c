#include "duplicate_common.h"
#include "duplicate_event.h"
#include "duplicate_save.h"
#include "duplicate_init.h"
#include "duplicate_chkp.h"
#include "gen_sysidt.h"
#include <linux/ptrace.h>
#include <sys/wait.h>
#include <sys/syscall.h>
#include <sys/reg.h>
#include <unistd.h>


pidinfo* which_trapped(int pid_chkp, pidinfo** trap_other){
    pidinfo *trap_thrd;
    if(pid_infos[0].pidno==pid_chkp)
    {
        trap_thrd=&pid_infos[0];
        *trap_other=&pid_infos[1];
    }else{
        trap_thrd=&pid_infos[1];
        *trap_other=&pid_infos[0];
    }
    return trap_thrd;
}

int trace_compare(pidinfo* trap_thrd,int systype){
    int res;
    cfifo* cfifo_ro=cfifo_r();
    if(cfifo_ro==NULL)
    {
        //读到数据是空，说明缓存中没有待检测的数据，当前wr_entr y拿到的是最新的数据
        //应将此进程设置成AHEAD
        //但此前的verify_num检测应该已经校正过AHEAD,也就是说写入是不连续。这里应报错
        fprintf(stdout,"THRD seq error，trap_oldvernum:%llx,cfifoItem:%d \n",trap_thrd->old_verifynum,cfifo_items());
        //exit(1);
    }
    res = memcmp((void *)&(trap_thrd->wr_entry->save_events),(void *)&(cfifo_ro->save_events),sizeof(int)+sizeof(int)); 
    fprintf(stdout,"read thrd:%d checkstatus %d",trap_thrd->pidno,res);
    if(res)
    {
        __THRD_SET_ROLLBACK(trap_thrd);
         //比较没有通过的话，先做健康状态的更新
        unhealth_chk();
        //选中回退的进程，向选中的进程发送暂停信号，检查点搬进去
        rollback();
        //如果落后进程RB状态，缓存不动，若领先进程RB，缓存清空并把读进程的写数据memcpy放头上
        //把读进程的数据放头上需要看读数据是不有效的，落后进程每次对比后的写项指针应该在对比后清空NUll
        //更新状态：，缓存清除RB、健康标志。

    
    }else {
        if(systype<0){
            syscall_emu(trap_thrd);

            //父进程模拟后必定要让两个进程恢复执行，解block  
        }
            

    }
                
}

/**
 * 判断检查点的类型
 * @param thdregs.rsp 
 * @return 1.进入检查点; 2.手动检查点; 3.返回检查点;
 * @ 函数入口在全局变量void *pretrap,*posttrap;
 */
int traptype(pidinfo *trapthrd){

    pid_t pid_chkp=trapthrd->pidno;
    unsigned long chkp_rsp=trapthrd->wr_entry->save_status.curr_regs.rsp;
        
    const int rsp_offset=0xC8;//偏移处是TRAP陷入结束后返回的下一条用户程序的地址，抛异常前压栈
    
    unsigned long raise_ret=0;

    //获取子进程SIGTRAP后的返回地址,这个地址是用户进程的虚拟地址
    chkp_rsp=chkp_rsp + rsp_offset;//chkp_rsp=chkp_rsp+19*sizeof(unsigned long);

    unsigned long ret_tmp[200];
    
    //ptrace_readcntg(pid_chkp, chkp_rsp, &ret_tmp, 200*sizeof(unsigned long));
    raise_ret=ptrace(PTRACE_PEEKDATA,pid_chkp,chkp_rsp,0);
    //int pret = ptrace(PTRACE_PEEKDATA,pid_chkp,chkp_rsp,raise_ret);
    
    fprintf(stdout,"tracedata:SIGTRAP in %llx \n",raise_ret );

    if(raise_ret==trapthrd->so_vma->retenter)
        return 1;
    else if (raise_ret==trapthrd->so_vma->retexit)
        return 3;
    else 
        return 2;
} 

/*
*@return:返回覆盖原有数据的系统调用号
*/
int substitude(int orig_syscall){
    int substitude_nr= system_substitude[orig_syscall];
    return substitude_nr;
}

int substitude_args(struct pt_regs* debugregs){
    
}

/*
*@return:返回系统调用类型
* -1 ：写阻塞类型，不允许单独执行，父进程模拟
*  0 ：无需同步
*  1 ：取领先进程结果
*/
int block(int syscall_nr){
    int chkp_type=system_block[syscall_nr];
    return chkp_type;
    /*
    if(syscall_nr!=0)
    {
        return syscall_block[syscall_nr]/syscall_nr;
    }else{
        return syscall_block[syscall_nr];
    }*/
}

int rerun_thrd(int pid){
    ptrace(PTRACE_SYSCALL,pid,0,0);
}
int thrd_syscall_modify(int nr){
    long pad[4];
    struct pt_regs debug_regs={0};
    int pid_a,status_a;
    int pid_b,status_b;
    pid_a=pid_infos[0].pidno;
    pid_b=pid_infos[1].pidno;
    

    switch(nr){
        case SYS_write:
            status_a=ptrace(PTRACE_GETREGS,pid_a,0,&debug_regs);
            debug_regs.rdx=0;
            status_a=ptrace(PTRACE_SETREGS,pid_a,0,&debug_regs);
            status_b=ptrace(PTRACE_GETREGS,pid_b,0,&debug_regs);
            debug_regs.rdx=0;
            status_b=ptrace(PTRACE_SETREGS,pid_b,0,&debug_regs);
            break;
        default:
    }
    return 0;
}

int thrd_syscall_exec(pidinfo* trap_thrd,int nr,long ret){
    long pad[4];
    struct pt_regs debug_regs={0};
    int pid_a,status_a;
    int pid_b,status_b;
    pid_a=pid_infos[0].pidno;
    pid_b=pid_infos[1].pidno;

    struct ptrace_syscall_info tmp_sysinfo;

    ptrace(PTRACE_SYSCALL,pid_a,0,0);
    waitpid(pid_a,&status_a,0);
    ptrace(PTRACE_GETREGS,pid_a,0,&debug_regs);
    ptrace(PTRACE_GET_SYSCALL_INFO,pid_a,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);
    
    //debug_regs.orig_rax=1;
    debug_regs.rax=ret;
    debug_regs.rdx=ret;
    ptrace(PTRACE_SETREGS,pid_a,0,&debug_regs);

    ptrace(PTRACE_SYSCALL,pid_b,0,0);
    waitpid(pid_b,&status_b,0);
    ptrace(PTRACE_GETREGS,pid_b,0,&debug_regs);
    ptrace(PTRACE_GET_SYSCALL_INFO,pid_b,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);
    //debug_regs.orig_rax=1;
    debug_regs.rax=ret;
    debug_regs.rdx=ret;
    ptrace(PTRACE_SETREGS,pid_b,0,&debug_regs);

    if(trap_thrd->pidno==pid_a)
        ptrace(PTRACE_SYSCALL,pid_b,0,0);
    else
        ptrace(PTRACE_SYSCALL,pid_a,0,0);

    return 0;
}


/*
*仿真写，拦截写操作后，获取fd目标，写入
*/
int syscall_emu(pidinfo* trap_thrd){
    int targetfd;
    int count;
    char buff[4096];
    int flag=0;
    int emu_ret;
    int offset;
    int nr=trap_thrd->wr_entry->save_events.called_nr;
    // 1. 获取目标进程的 pidfd
    int pidfd = syscall(SYS_pidfd_open, trap_thrd->pidno, 0);
    if (pidfd == -1) {
        perror("pidfd_open failed");
        return 1;
    }

    snprintf(buff,sizeof(5),"emu:");
    //确定函数参数
    switch(nr)
    {
        case SYS_write:
            targetfd=trap_thrd->wr_entry->save_events.arg0;
            count=trap_thrd->wr_entry->save_events.arg2;
            count=count+4;
            ptrace_readcntg(trap_thrd->pidno,trap_thrd->wr_entry->save_events.arg1,&(buff[4]),count);

        case SYS_pwrite64:
            targetfd=trap_thrd->wr_entry->save_events.arg0;
            count=trap_thrd->wr_entry->save_events.arg2;
            count=count+4;
            offset=trap_thrd->wr_entry->save_events.arg3;
            ptrace_readcntg(trap_thrd->pidno,trap_thrd->wr_entry->save_events.arg1,&(buff[4]),count);
        
        case SYS_process_vm_writev:

    }

    //重定向
    int ret= syscall(SYS_pidfd_getfd, pidfd, targetfd, flag);
    if (ret == -1) {
        perror("pidfd_getfd failed");
        close(pidfd);
        return 1;
    }
    fprintf(stdout,"getfd ret %d \n",ret);

    //父进程模拟执行
    switch(nr)
    {
        case SYS_write:
            emu_ret=write(ret,buff,count);
        case SYS_pwrite64:
            emu_ret=pwrite(ret,buff,count,offset);
    }
    
    fprintf(stdout,"check write success %d \n",emu_ret);
    close(ret);
    close(pidfd);

    //子进程接收模拟结果
    thrd_syscall_modify(nr);
    thrd_syscall_exec(trap_thrd,nr,emu_ret);

    return 0;

}

//流程，仅用于梳理思路
int tracedata(pid_t pid_chkp){

    //用最初的初始化校验值，后续此初始化被忽略。
    static unsigned int record_verifynum = 0; 
    
    siginfo_t info;
    static int retstatus;
    static long peekdata;
    static struct pt_regs thdregs;

    static cfifo chk_rbuff ;
    cfifo *cfifo_ptr,*cfifo_ro;
    char* raddr ;
    pidinfo *trap_thrd,*trap_other;

    //GETSIGINFO拿到的是这个子进程最新的信号量,非SIGTRAP提前返回，返回值1
    ptrace(PTRACE_PEEKSIGINFO, pid_chkp, 0, &info);
    if(info.si_signo!=SIGTRAP){
        fprintf(stdout,"NOT IN SIGTRAP, trace terminate\n");
        return 1; 
    }else{
        fprintf(stdout,"tracedata check siginfo ,signo %d, sigcode(user) %d\n",info.si_signo,info.si_code);
    }

    trap_thrd=which_trapped(pid_chkp,&(trap_other));    

    if(__glibc_unlikely(__THRD_IS_ROLLBACK(trap_thrd))){
        //设置进程回退到检查点。

        //UNHEALTH标识取消
        //AHEAD标识取消
        //rollback标志取消
        //然后开始执行 CNT
        
    }

    int status=0;//0 = 状态正确，继续执行， else可以提前返回，不要触发cont pid
    cfifo_ro = NULL;

    //应先修正AHEAD状态，再用状态分配空间
    if(cfifo_items()==CHKP_ENTRY_MAX_ELEM)
    {
        if(__THRD_IS_AHEAD(trap_thrd)==0)
        {
            __THRD_SET_AHEAD(trap_thrd);
            //clear writeblock flag and weakup sleep thrd
            if(__THRD_IS_WRITEBLOCK(trap_other)){
                //trap_other->wr_entry=tmp_slice;
                __THRD_UNSET_WRITEBLOCK(trap_other);
                
            }

        }
        fprintf(stdout,"thrd set ahead\n");
    }

    //fprintf(stdout,"stdout 1 \n status %lx \t thrdinfo %lx\n",status, trap_thrd->thrd_info);
    if(__THRD_IS_AHEAD(trap_thrd)!=0)
    {
        status=check_verifynum(record_verifynum,trap_thrd);
        //已经更正了AHEAD状态。到这里可以保证AHEAD标志都是对的，WBLOCK也对的。
    }

    //fprintf(stdout,"record verifynum %llx \n",record_verifynum);

    if(status == THRD_WRITEBLOCK_FLAG)
    {
        //写阻塞了，不需要后续的CONT，挂着
        fprintf(stdout,"event:write block \n",status);
        return status;
    }
    //fprintf(stdout,"stdout 2 \n %lx \t %lx \n",status, trap_thrd->thrd_info);

    if(__THRD_IS_AHEAD(trap_thrd)==0)
    {
        trap_thrd->wr_entry=&chk_rbuff;
        cfifo_ro=cfifo_r();
        if(cfifo_ro==NULL)
        {
            //读到数据是空，说明缓存中没有待检测的数据，当前wr_entr y拿到的是最新的数据
            //应将此进程设置成AHEAD
            //但此前的verify_num检测应该已经校正过AHEAD,也就是说写入是不连续。这里应报错
            fprintf(stdout,"THRD seq error，thrd oldverifynum:%llx,trap_oldvernum:%llx,cfifoItem:%d \n",record_verifynum,trap_thrd->old_verifynum,cfifo_items());
            //exit(1);
        }
    }

    //到此处，进程的写指针已经设好了，对于需要读的情况，读指针的进度也设置好了

    //存储空间分配完成后，读取寄存器组、判断断点类型、生成新校验值
    peekdata=ptrace(PTRACE_GETREGS, trap_thrd->pidno, NULL, &(trap_thrd->wr_entry->save_status.curr_regs));
    trap_thrd->wr_entry->save_status.traptype=traptype(trap_thrd);//##TODO:后续应该把栈数据读取顺便放在检查点类型判断里面
    trap_thrd->wr_entry->save_status.chkp_num=new_verifynum(trap_thrd->wr_entry);
    
    fprintf(stdout,"stdout 3 \n %lx \t %lx \t items%d\t type %d\n",status, trap_thrd->thrd_info,cfifo_items(),trap_thrd->wr_entry->save_status.traptype);
    //非领先状态的进程要做比较
    if(__THRD_IS_AHEAD(trap_thrd)==0)
    {
        
        //fprintf(stdout,"read thrd:%d type cfifo %lx thrd %lx \n",trap_thrd->pidno,cfifo_ro->save_status.traptype,trap_thrd->wr_entry->save_status.traptype);
        fprintf(stdout,"read thrd:%d chkp_num cfifo %lx thrd %lx \n",trap_thrd->pidno,cfifo_ro->save_status.chkp_num,trap_thrd->wr_entry->save_status.chkp_num);
        status=memcmp((void *)&(trap_thrd->wr_entry->save_status),(void *)&(cfifo_ro->save_status),sizeof(int)+sizeof(short)); //checknum+valid+type
        
        //fprintf(stdout,"read thrd:%lx checkstatus %lx",trap_thrd->wr_entry->save_status.chkp_num,cfifo_ro->save_status.chkp_num);
        fprintf(stdout,"read thrd:%d checkstatus %d",trap_thrd->pidno,status);
        if(status)
        {
            //比较没有通过的话，先做健康状态的更新
            unhealth_chk();
            //选中回退的进程，向选中的进程发送暂停信号，检查点搬进去
            rollback();
            //如果落后进程RB状态，缓存不动，若领先进程RB，缓存清空并把读进程的写数据memcpy放头上
            //把读进程的数据放头上需要看读数据是不有效的，落后进程每次对比后的写项指针应该在对比后清空NUll
            //更新状态：，缓存清除RB、健康标志。
           
            

        }else{
            //要更新检查点了
            save_chkp();
        }
    }
    
    thrd_update_verifynum(&record_verifynum,trap_thrd);

    //到这里，缓存的处理已经完成，要处理的的是检查点的数据与进程项信息独立出来。
    


    



    //到这里说明是SIGTRAP，区分抛出的检查点的类型
    //先去取子进程当前的所有寄存器的场景，避免放在后面取时现场被ptrace破坏掉。用PC值区分类型。
    peekdata=ptrace(PTRACE_GETREGS, pid_chkp, NULL, &thdregs);//copy_regset_to_user(child,&user_arm_view, REGSET_GPR,0, sizeof(struct pt_regs), datap);

    //ptrace_readcntg(pid_chkp, thdregs.rsp, &tmp1, 1024);
    //ptrace_readcntg(pid_chkp, thdregs.rsp, (char *) (tmp1), 1024);
    


    

    //根据栈针的位置预先分配一段连续空间用于复制当前的栈。每一次函数调用calloc一段，在函数返回时可以直接free掉分配的空间
    //这就要求函数的进入和退出的匹配的，会不会有风险
    //利用kprob实现，后续将栈的分配写在kprob的前置和后置处理里面。
    //raddr = (char*) calloc(1,(thdregs.rsp)*sizeof(char)); 
    
    //retstatus=ptrace(PTRACE_PEEKDATA,pid_chkp,raddr,peekdata);//generic_ptrace_peekdata(child, addr, data), addr put in,read data put into *data    
    //peekdata=ptrace(PTRACE_GETREGSET,pid_chkp,tmp,0);
    

    //retstatus=ptrace(PTRACE_PEEKUSER,pid_chkp,PT_DATA_ADDR,&tmp2);//ptrace_read_user(tsk,off,ret) offset=addr ret=datap
    //#TODO:注意！！此处在x86平台上编译时，rocky9 x86 gcc，会提示此处定义是PTRACE_PEEKUSER，但根据代码定义应该是PEEKUSR。
    //PEEKUSR在Arm平台上可以返回关键端的起始地址和寄存器
    //PEEKUSR在x86平台主要就是看寄存器的，要求写入的addr的低两位必须是0b00，否则-EOF，datap传入写空间指针

    ptrace(PTRACE_SYSCALL,pid_chkp,NULL,NULL);
    



}
/*
*系统调用信息修改
*系统调用分为修改，不修改
*修改的调用分为：1.要用父进程的信息 2.要对进程状态或者外部系统做修改，对应的1.直接拿父进程信息 2.短暂等待，等两个进程同步后修改父进程状态或外部系统
*要注意有一部分系统调用的入口出口特殊的情况，12不匹配
*有一部分系统调用嵌套的情况，入口后不是立刻拿到出口，后续执行一次继续执行拿到的调用信息是NONE型。解决方案是0就退出，入口出口分开，给出口更高的优先级！
*/
/*
*调用处理
*return -2：递归深度问题
*return -1：父进程模拟类型
*return 0：直接处理
*return 1：领先进程缓存结果，落后进程读缓存
*return 2：SYSNONE类型
*return 5: 退出函数
*/
int tmp_syscall(int pid, int cyc_num,sysevent* sysinfo) {
    cyc_num++;
    if(cyc_num>20) 
    {
        rollback();
        perror("loop boom\n");
        return -2;
    }

    int ptrace_ret,nr_syscall;
    int status;
    struct ptrace_syscall_info tmp_sysinfo;
    struct pt_regs debug_regs;
    pidinfo *trap_thrd,*trap_other;
    char tmp1[4096];
    trap_thrd=which_trapped(pid,&trap_other);

    ptrace_ret=ptrace(PTRACE_GETREGS,pid,0,&debug_regs);
    ptrace_ret=ptrace(PTRACE_GET_SYSCALL_INFO,pid,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);
    
    if(tmp_sysinfo.op==PTRACE_SYSCALL_INFO_NONE){
        //嵌套在此处逃逸，需要避免逃逸后历史项的有效位被设置
        memset(sysinfo,0,sizeof(sysevent));
        return 2;
    }
    
    if(tmp_sysinfo.op==PTRACE_SYSCALL_INFO_EXIT){
        if(sysinfo->event_type=DEFAULT_SYSTYPE){
            sysinfo->ret_value=tmp_sysinfo.exit.rval;
        }        
        if(cyc_num==1){
            //如果不是从entry进入的，就抹去call_nr,防止历史数据被置为有效位
            sysinfo->called_nr=0;
        }
        return 0;
    }

    //nr_syscall=debug_regs.orig_rax;
    nr_syscall=tmp_sysinfo.entry.nr;
    fprintf(stdout,"syscall op:%d ,nr:%d \n",tmp_sysinfo.op,tmp_sysinfo.entry.nr);
    //ptrace_readcntg(pid,tmp_sysinfo.stack_pointer,tmp1,4096);
    if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_ENTRY )
    {
        //#TODO：修改系统调用逻辑
        debug_regs.orig_rax=substitude(nr_syscall);
        substitude_args(&debug_regs);

        ptrace_ret=ptrace(PTRACE_SETREGS,pid,0,&debug_regs);
        //如果需要修改，监听的结束nr也将改变
        nr_syscall=debug_regs.orig_rax;

        sysinfo->event_type=block(nr_syscall);
        sysinfo->called_nr = debug_regs.orig_rax;
        sysinfo->ip=tmp_sysinfo.instruction_pointer;
        sysinfo->arg0=tmp_sysinfo.entry.args[0];
        sysinfo->arg1=tmp_sysinfo.entry.args[1];
        sysinfo->arg2=tmp_sysinfo.entry.args[2];
        sysinfo->arg3=tmp_sysinfo.entry.args[3];
        sysinfo->arg4=tmp_sysinfo.entry.args[4];
        sysinfo->arg5=tmp_sysinfo.entry.args[5];
    }

     
    //再处理同步，
    if( tmp_sysinfo.op == PTRACE_SYSCALL_INFO_ENTRY & sysinfo->event_type < 0){
        //写阻塞同步
        return sysinfo->event_type;
    }else{
        //前面非入口已经提前返回，所以只有event_type==0 或event_type>0

        //先处理特殊情况，程序退出
        if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_ENTRY & (nr_syscall ==231 | nr_syscall == 60 )){
            return 5;//5作为结束组标识
        }
        else{
            //entry-exit匹配的，需要直到本次syscall正确退出
            ptrace_ret=ptrace(PTRACE_SYSCALL,pid,0,0);
            waitpid(pid,&status,0);
            ptrace_ret=ptrace(PTRACE_GETREGS,pid,0,&debug_regs);
            ptrace_ret=ptrace(PTRACE_GET_SYSCALL_INFO,pid,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);
            if(tmp_sysinfo.op == PTRACE_SYSCALL_INFO_EXIT) //##要不要加上IP或SP做校验？
            {
                //无特殊处理的匹配
                if(sysinfo->event_type==DEFAULT_SYSTYPE)
                {
                    sysinfo->ret_value=tmp_sysinfo.exit.rval;
                    sysinfo->ip=tmp_sysinfo.instruction_pointer;
                    sysinfo->rsp=tmp_sysinfo.stack_pointer;
                    fprintf(stdout,"event528：syscall ret :%d\n",tmp_sysinfo.exit.rval);
                    ptrace_ret=ptrace(PTRACE_GET_SYSCALL_INFO,pid,sizeof(struct ptrace_syscall_info),&tmp_sysinfo);
                    return sysinfo->event_type;
                }else{
                //需要覆盖返回值的匹配    
                    if((__THRD_IS_AHEAD(trap_thrd)==0 ) & (thrdbuff->chkp_head->save_events.called_nr == nr_syscall)){
                        sysinfo->ret_value=thrdbuff->chkp_head->save_events.ret_value;
                        sysinfo->ip=tmp_sysinfo.instruction_pointer;
                        sysinfo->rsp=tmp_sysinfo.stack_pointer;
                        fprintf(stdout,"event537：syscall ret :%d\n",sysinfo->ret_value);
                        debug_regs.rax=sysinfo->ret_value;
                    }else{
                        sysinfo->ret_value=tmp_sysinfo.exit.rval;
                        sysinfo->ip=tmp_sysinfo.instruction_pointer;
                        sysinfo->rsp=tmp_sysinfo.stack_pointer;
                        fprintf(stdout,"event543：syscall ret :%d\n",sysinfo->ret_value);
                    }
                    ptrace(PTRACE_SETREGS,pid,0,&debug_regs);
                }
            }else{
                tmp_syscall(pid,cyc_num,sysinfo);
            }
        }
    }

    //#TODO 不是所有的nr都有entry和exit，还需要额外的出口给只有entry——kill、exit；只有exit——seccomp
    //单次提前return
}

int syscall_process(int pid_chkp,pidinfo* trap_thrd){
    int systype,record_verifynum;
    //syscall处理
    //分类修改/不修改
    //ptrace_ret=ptrace(PTRACE_GETSIGINFO,pid_chkp,sizeof(siginfo_t),&trace_stopsig);
    //syscall-entry-stop
    //##TODO 结果比较，出队
 

    systype=tmp_syscall(pid_chkp,0,&(trap_thrd->wr_entry->save_events));
    if(systype == 5){
        //若子程序退出则剥离跟踪状态
        ptrace(PTRACE_DETACH,pid_chkp,NULL,NULL);
        return 5;
    }
    //落后结果比较，出队
    if(__THRD_IS_AHEAD(trap_thrd)==0)
    {
        trace_compare(trap_thrd,systype);
        thrdstatus_set(trap_thrd,record_verifynum);
    }
    
    thrd_update_verifynum(&record_verifynum,trap_thrd);
    
    __THRD_UNSET_WRITEBLOCK(trap_thrd);
    ptrace(PTRACE_SYSCALL,trap_thrd->pidno,NULL,NULL);

}