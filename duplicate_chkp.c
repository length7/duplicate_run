#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "duplicate_common.h"
#include "duplicate_chkp.h"
#include "duplicate_save.h"


void recycle_pidno(pid_t pidno){
    if(pidno>0)
        kill(pidno,SIGKILL);
}

int collect_thrd(pid_t pid_chkp){
    unsigned long eventmsg;
    siginfo_t trace_stopsig;
    if(ptrace(PTRACE_GETSIGINFO, pid_chkp, sizeof(siginfo_t),&trace_stopsig) != 0){
        return 0;
    }else{
        if(trace_stopsig.si_signo!=5 | trace_stopsig.si_code!=261)
            return 0;
    }

    if (ptrace(PTRACE_GETEVENTMSG, pid_chkp, NULL, &eventmsg) == -1) {
        perror("ptrace GETEVENTMSG failed");
        return 0;
    }

    //si_code=261,是创建进程事件。
    pid_t child_pid = (pid_t)eventmsg;
    fprintf(stdout,"fork new thrd %d \n",child_pid);
    return child_pid;
}



// 压栈时加锁
/*
* top指向当前写入位置，读取找top前。
*/
static inline bool circ_stack_push(bakinfo* stack, pid_t* elem) {
    pthread_spin_lock(&stack->lock);
    
    unsigned short index=stack->top;
    pid_t tmppid=stack->pidno_bak[index];
    if(tmppid != 0){
        recycle_pidno(tmppid);
    }
    stack->pidno_bak[stack->top] = *elem;
    stack->top = (index + 1) % BAK_THRD_LAYER;

    if (stack->count < BAK_THRD_LAYER) {
        stack->count++;
    }
    pthread_spin_unlock(&stack->lock);
    return true;
}

/*
* 无法恢复返回false。
* else ture
*/
static inline bool circ_stack_pop(bakinfo* stack, pid_t* elem) {
    pthread_spin_lock(&stack->lock);
    stack->top = (stack->top+(BAK_THRD_LAYER -1)) %BAK_THRD_LAYER;
    *elem = stack->pidno_bak[stack->top];

    if (stack->count > 0) {
        stack->count --;
    }else{
        pthread_spin_unlock(&stack->lock);
        return false;
    }
    pthread_spin_unlock(&stack->lock);
    return true;
}

/*
* 把当前执行路径下的目录打包复制给下一执行路径，然后将执行路径的软连接指向新的路径中。
* 只管备份路径。进程信息、备份进程信息一起在其他函数处理
*/
int rsync_file(){
    char shellcode[80];

    pthread_spin_lock(&bak_pool.lock);
    bak_pool.used=bak_pool.next_path; //(1 << bak_pool.next_path ) | bak_pool.used ; 
    bak_pool.next_path=(bak_pool.next_path+1)%(BAK_THRD_LAYER+1);
    pthread_spin_unlock(&bak_pool.lock);

    sprintf(shellcode,"rsync -a -r /tmp/dup_run/bak_0/ /tmp/dup_run/bak_%c",bak_pool.suffix[bak_pool.next_path]);
    system(shellcode);
    sprintf(shellcode,"rm -rf /tmp/dup_run/bak_0;ln -sf /tmp/dup_run/bak_%c /tmp/dup_run/bak_0",bak_pool.suffix[bak_pool.next_path]);
    system(shellcode);
    return 0;
}
/*
*出错，要回退路径到上一级！
* 清空当前工作路径。
*如果有备份，链接转向上一层；无备份重启，重启在进程层级处理，此处应该不会遇到返回无备份处，若无备份报错。
*/
int restore_file(){
    short last_bak;
    char shellcode[80]="rm -rf /tmp/dup_run/bak_0/";
    system(shellcode);

    //MARK!

    //last_bak用于获得next_path-1
    last_bak=(bak_pool.next_path + BAK_THRD_LAYER) %(BAK_THRD_LAYER +1);
    if(bak_pool.used == last_bak ){
        //next-1是used证明存在备份工作区
    }else{
        perror("restore touch empty file\n");
        exit(1);
    }

    pthread_spin_lock(&bak_pool.lock);
    bak_pool.next_path=bak_pool.used;
    bak_pool.used= (last_bak + BAK_THRD_LAYER) %(BAK_THRD_LAYER +1);
    pthread_spin_unlock(&bak_pool.lock);

    sprintf(shellcode,"rm -rf /tmp/dup_run/bak_0; ln -sf /tmp/dup_run/bak_%c /tmp/dup_run/bak_0",bak_pool.suffix[bak_pool.next_path]);
    system(shellcode);
    return 0;
}
/*
* return 0:落后进程也到达chkp，需要做执行目录切换，然后唤醒两个进程。
* return 1:领先进程，不切换目录，且要暂时阻塞直到另一个进程也到达检查点。
* return -1：非fork事件，后续可正常执行。
*/
int bak_insert(pidinfo* trapthrd,pid_t collect){

    if(collect==0){
        return -1;//不是fork事件，提前返回。
    }
    fprintf(stdout,"####GET FORK %d####\n",collect);

    circ_stack_push(trapthrd->bak, &collect);

    return __THRD_IS_AHEAD(trapthrd);

}

/**
 * return:
 * parameter:
 * function: 
 * 恢复后的执行过程中，如果有的写入文件，都应该能在当前bak路径下找。
 * 清除执行进程
 * 路径切换
 * pid信息维护
 * 切换新进程
 */
void rollback(){
    fprintf(stdout,"thrd rollback\n");
    pidinfo *thrd_a,*thrd_b;
    pid_t new_a,new_b;
    thrd_a = &pid_infos[0];
    thrd_b = &pid_infos[1];
    
    recycle_pidno(thrd_a->pidno);
    recycle_pidno(thrd_b->pidno);

    if(thrd_a->bak->count == 0 | thrd_b->bak->count == 0){
        fprintf(stdout,"error occurred ,thrd bak empty\n");
        exit(1);
    }

    //平衡一下备份进程的进度，多的不成对的先丢弃，
    //备份进程的创建目前不是同步的，不同步的回退不用修改前面的对比流程，而且未来也许做单进程回退恢复?
    
    //丢弃不成对的备份进程
    if(thrd_a->bak->count != thrd_b->bak->count){
        if(thrd_a->bak->count > thrd_b->bak->count)
            circ_stack_pop(thrd_a->bak,&new_a);
        else
            circ_stack_pop(thrd_b->bak,&new_b);            
    }else if(thrd_a->bak->top != thrd_b->bak->top){
        switch (thrd_a->bak->top - thrd_b->bak->top)
        {
        case -1:
        case  2:    circ_stack_pop(thrd_b->bak,&new_b); break;
        case  1:
        case -2:    circ_stack_pop(thrd_a->bak,&new_a); break;
        default: fprintf(stdout,"check rollback code,it need update for more than 3 layers rollback\n");
            break;
        } 
    }

    //目前是全部回卷，还没对比的信息应该清空。
    clean_chkpbuff(10);//CFIFO_ITEMS

    //已准备好唤醒备份进程
    if(circ_stack_pop(thrd_a->bak,&new_a) & circ_stack_pop(thrd_b->bak,&new_b))
    {
        restore_file();
        thrd_a->pidno=new_a;
        thrd_b->pidno=new_b;
    
        ptrace(PTRACE_SYSCALL,new_a,0,0);
        ptrace(PTRACE_SYSCALL,new_b,0,0);

    }else{
        perror("bak empty, no chkp created \n");
    }
    
}
