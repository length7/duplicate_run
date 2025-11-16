#include <sched.h>
#include <signal.h>

int thrd_stop(){
    int ppid=getppid();
    int ret=kill(ppid,SIGUSR1);
}

int copy_thrd(int pid_chkp){

    int flag=CLONE_FS |CLONE VM | CLONE_FILES |CLONE_SIGHAND|CLONE_IO|CLONE_THREAD |CLONE_SYSVSEM| CLONE_SETTLS| CLONE_PTRACE |CLONE_STOPPED;
    //把fn压入用户栈中然后引发系统调用，返回用户模式后下一条指令就是fn
    //clone(,child_stack,flag,args);

    int thrd=fork();
    if(thrd<0){
        perror("chkp created failed\n");
    }else if(thrd==0){
        //子进程此处可暂停
        __raise(SIGTRAP);
    }else{
        __raise(SIGSTOP);
    }

    
}
