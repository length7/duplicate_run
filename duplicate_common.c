#include "duplicate_common.h"


retaddr pid_a_codepatch_ret,pid_b_codepatch_ret;
pidinfo pid_infos[2];
bakinfo bak_infos[2];
bakpool bak_pool;

chkp_buff *chkp_pid_a,*chkp_pid_b;
comparepoint *global_compare;


int ptrace_readcntg(int pid, unsigned long src, char *buf, size_t size){
    unsigned int i, j, remain;
    unsigned long *laddr;

    union u{
        long val;
        char chars[sizeof(long)];
    } bwdata;

    j = size / sizeof(long);
    remain = size % sizeof(long);
    laddr = (unsigned long *) buf;
/*
//#if    ARCH == ARM
//    for (i=0; i<j; i++){
//        ptrace(PTRACE_PEEKDATA, pid, src, laddr);//data位置应放一个写入地址的指针，根据代码
//        src += sizeof(long);
//        laddr += sizeof(long); //应该是指针地址+8，但与指针类型相关，对于long型的+8=+8*8
//    }
//    if(remain > 0){
//        ptrace(PTRACE_PEEKDATA, pid, src, &bwdata);//根据代码，此处data应当是数据的写入地址，addr的低2位必须是0
//        memcpy(laddr, bwdata.chars, remain);
//    }

*/
#ifdef DEBUG1
      fprintf(stdout,"traptype %lx\n",src);
      unsigned long tmp_src=src;
#endif    
    //x86
    for (i=0; i<j; i++){
        *laddr=ptrace(PTRACE_PEEKDATA, pid, src,NULL);//rockylinux是使用返回值的
        src += sizeof(long);
        laddr ++;
    }
    if(remain > 0){
        //bwdata.val=(PTRACE_PEEKDATA, pid, src, 0);//rockylinux是使用返回值的
        bwdata.val=ptrace(PTRACE_PEEKDATA, pid, src, NULL);//rockylinux是使用返回值的
        memcpy(laddr, bwdata.chars, remain);
    }

//#endif

#ifdef DEBUG1
    laddr = (unsigned long *) buf;
    for(i=0;i<(j/4);i++)
    {
        fprintf(stdout,"info %lx : %20lx\t%20lx\t%20lx\t%20lx\n",tmp_src, *laddr,*(laddr+1),*(laddr+2),*(laddr+3));
        laddr=laddr+4;
        tmp_src=tmp_src+32;

    }
#endif

    return 0;
}

/*
根据ptrace的要求，ptrace(PTRACE_POKEDATA, pid_t, addr, data)
addr写地址的建议与字边界对齐，也就是说此参数的最低两位必须是0，在调用此函数前检查参数的传入是否符合约定，cntg外处理例外情况。
data是要写入的数据，要求内存空间的初始化需要是在用户空间进行的。
*/
int ptrace_writecntg(pid_t pid, unsigned long dst, char *buf, size_t size){
    unsigned int i, j, remain;
    char *laddr;

    union u{
        long val;
        char chars[sizeof(long)];
    } bwdata;
    
    j= size / sizeof(long);
    remain =size % sizeof(long);
    laddr = buf;

    for (i=0; i<j; i++){
        memcpy(bwdata.chars, laddr, sizeof(long));
        ptrace(PTRACE_POKEDATA, pid, dst, bwdata.val);
        dst += sizeof(long);
        laddr += sizeof(long);
    }
/*
// #if    ARCH == ARM
//     if(remain > 0){
//         ptrace(PTRACE_PEEKDATA, pid, dst, &bwdata);
//         memcpy(bwdata.chars, laddr, remain);
//         ptrace(PTRACE_POKEDATA, pid, dst, bwdata.val);
//     }
*/
    if(remain > 0){
        bwdata.val = ptrace(PTRACE_PEEKDATA, pid, dst, 0);
        memcpy(bwdata.chars, laddr, remain);
        ptrace(PTRACE_POKEDATA, pid, dst, bwdata.val);
    }
//#endif

    return 0;
}


