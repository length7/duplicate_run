#include "duplicate_common.h"
#include "duplicate_event.h"
#include "duplicate_save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//dir相关
#include <sys/types.h>
#include <sys/stat.h>

chkp_buff *thrdbuff;
cfifo *release_cptr;

cfifo* cfifo_alloc();
int cfifo_wr_valid();
int cfifo_pop_valid();


/**
 * return:返回缓存释放时使用的首地址
 * parameter: buffsize缓存队列的队列项数量
 * function: 分配循环队列的内存，并初始化队列项。
 * 
 * 
 * 
 */
cfifo* create_chkpbuff(int buffcap){
    cfifo *cptr,*headptr;
    if(buffcap<=0){
        fprintf(stdout,"chkpbuff size error\n");
        exit(1);
    }

    thrdbuff=malloc(sizeof(chkp_buff));
    
    thrdbuff->buffcapacity=buffcap;
    thrdbuff->buffsize=buffcap;
    thrdbuff->chkp_head=calloc(buffcap,sizeof(cfifo));
    thrdbuff->chkp_rear=thrdbuff->chkp_head;

    headptr=thrdbuff->chkp_head;
    cptr=headptr;
    //for debug
    //memset(thrdbuff->chkp_rear, 0xCCCCCCCC, buffcap * sizeof(cfifo));
    for(int i=0; i<buffcap; i++){
        memset(cptr,0,sizeof(cfifo));
        cptr->pre_chkp_point=headptr+((buffcap-1+i)%buffcap);
        cptr->next_chkp_point=headptr+((i+1)%buffcap);
        cptr=cptr->next_chkp_point;        
    }

    cptr->save_status.chkp_num = 0; //虽然calloc分配应该是0，但是还是写出来以防万一。
    //cptr->chkp_num=pid_a; //init cfifo verifynum
    //!!!#TODO:边界情况，如果在初始化之后，第一个检查点建成之前出现错误，领先进程切换后会导致新的进程old_verifynum校验失败。
    //此处不应该用进程pid做最初的校验，第一个verifynum就应该是0. 
    release_cptr=headptr;
    return headptr;
}

/**
 * 清空thrdbuff内容，主要用于同步进程回退时清空缓存信息
 */
void clean_chkpbuff(int buffcap){
    cfifo *cptr,*headptr;
    headptr=release_cptr;
    memset(release_cptr,0,sizeof(cfifo));

    thrdbuff->buffcapacity=buffcap;
    thrdbuff->buffsize=buffcap;
    thrdbuff->chkp_head=headptr;
    thrdbuff->chkp_rear=headptr;
    
    cptr=headptr;
    for(int i=0; i<buffcap; i++){
        memset(cptr,0,sizeof(cfifo));
        cptr->pre_chkp_point=headptr+((buffcap-1+i)%buffcap);
        cptr->next_chkp_point=headptr+((i+1)%buffcap);
        cptr=cptr->next_chkp_point;        
    }
    cptr->save_status.chkp_num = 0;
    headptr->save_status.chkp_num=0;

}

/**
 * function:如果释放，应该都需要释放。
 */
int free_chkpbuff(){
    if(release_cptr){
        free(release_cptr);
    }
    if(thrdbuff){
        free(thrdbuff);
    }
    return 0;
}

//#TODO  以下的读写是否应该有锁！！

/**
 * return: 返回要写入的队列项的地址,并不修改缓存数据结构的信息，直到写入完成、确定成功后才能修改。
 * parameter: verifynum==上次写入时的校验值。
 * function: 返回当前应该写入的尾指针。当结果缓存处两个程序的执行进度相差较大时，阻塞进度快的进程。
 * 正确地分配写缓存，维护链表队列的正确性。不需要考虑进程的进度。
 * 如果队列没有写满才能分配，只维护分配的缓存空间是：可写入的、且写入空间没有被重复分配、写是原子的。
 * 
 * 最后的检查列表：
 * 1 可写入（可覆盖数据）
 * 2 只被分配了一次 （不能同时被两个线程持有）
 * 3 如果写入失败是需要被撤回的
 * 
 * 1 size+valid判断
 * 2 根据写入的顺序与上次连续填入有效位
 * 3 #TODO，后续加锁，锁开始的位置待确认
 */
cfifo* cfifo_alloc(){
    cfifo* wr_ptr=NULL;

    if(thrdbuff->buffsize > 0)
    {       
        if(__glibc_likely(thrdbuff->chkp_rear->save_status.valid==0))
        {
            wr_ptr=thrdbuff->chkp_rear;
            return wr_ptr;
            
        }else{
            fprintf(stdout,"cfifo buffsize count error\n");
            exit(1);
        }
    }else{
        //队列已满，需要暂时挂起此进程，直到新的chkp创建
        return wr_ptr;
    }
}

/**
 * @function:缓存项写入有效位拉高，用于维护数据写入是否连续，不在意当前是哪个进程在写入。维护队列信息正确。
 * #TODO: 此函数应该是内部的。
 * #TODO：此函数应该是原子的！！
 */
int cfifo_wr_valid(){

    thrdbuff->chkp_rear->save_status.valid=-1;

    unsigned int i=0;
    cfifo* countptr=thrdbuff->chkp_rear;
    cfifo* countptr_terminate=countptr;
    while ((countptr->next_chkp_point->save_status.valid==0 )& (countptr->next_chkp_point !=countptr_terminate))
    {
        i++;
        countptr=countptr->next_chkp_point;
    }

    thrdbuff->chkp_rear=thrdbuff->chkp_rear->next_chkp_point;
    thrdbuff->buffsize=i;
    
    return 0;
}

/**
 * @function:缓存项读有效位拉低，只有检查点存了这个点才能出队。维护队列信息正确。
 * #TODO: 此函数应该是内部的。
 * #TODO：此函数应该是原子的！！
 */
int cfifo_pop_valid(){
    if(memcmp(&(global_compare->tmp_slice.save_events),&(thrdbuff->chkp_head->save_events),8))
    {    
        fprintf(stdout,"error in cfifo_pop,not saved in global_compare\n");
        return -1;
    }
    thrdbuff->chkp_head->save_status.valid=0x00000000;

    unsigned int i=0;
    cfifo* countptr=thrdbuff->chkp_rear;
    cfifo* countptr_terminate=countptr;
    while ((countptr->next_chkp_point->save_status.valid==0 )& (countptr->next_chkp_point !=countptr_terminate))
    {
        i++;
        countptr=countptr->next_chkp_point;
    }
    i=i+1; 
    thrdbuff->chkp_head=thrdbuff->chkp_head->next_chkp_point;
    thrdbuff->buffsize=i;
    
    return 0;
}


/**
 * return:队列空闲项的数量
 */
int cfifo_items(){
    return thrdbuff->buffsize;
}

/**
 * return:0=还有空,else=满啦
 * function：队列项满状态判断
 */
 int cfifo_unfull(){
    if(thrdbuff->chkp_rear == thrdbuff->chkp_head)
    {
        return thrdbuff->buffsize;
    }
    return 0;
 }

/**
 * return: 
 * parameter: 
 * function: 只判断现在能不能读。维护队列的读指针不能出错。若无可读项，判断是否要转变此进程未进度领先项。
 * valid==0的项不能读。
 * valid!=0的项就只能读。清除标志位需要严格的检查。
 */
cfifo* cfifo_r(){
    cfifo* rd_ptr=NULL;

    if(thrdbuff->buffsize != thrdbuff->buffcapacity)
    {
        rd_ptr=thrdbuff->chkp_head;
        if(rd_ptr->save_status.valid!=0)
        {
            return rd_ptr;
        }else{
            fprintf(stdout,"thrdbuff read entry validstatus error,size %d,rear %lp,head %lp\n",thrdbuff->buffsize,thrdbuff->chkp_rear,thrdbuff->chkp_head);
            exit(1);
            //valid == 0,也就是说写无效？
        }        
    }else{
        //队列是空，也即是当前进程可能处于领先状态。
        //但是在写的连续性上碰撞了
        if(__glibc_likely(thrdbuff->chkp_rear==thrdbuff->chkp_head))
        {
            //拿原子锁，然后把malloc区域的数据复制到队列中。
            //更新领先状态。
            //更新父进程的verifynum；
            
            //好像也不一定需要锁，只要写的进程发现写不连续就转变为读，读进程发现没有写就转为写进程
            //读阻塞的唯一情况是没抢到写资源，但是此时已经有数据了，应该是领先的。为什么会没

            return rd_ptr;
        }else{
            //队列不应该是空，返回异常？
            fprintf(stdout,"thrdbuff size count error \n");
            exit(1);
        }
    }
}



/**
 * return: 新的校验和基于写入的寄存器组生成。
 * function: x86_64架构的pt_regs是22个long，用CRC32或者哈希？#TODO找一下合适的校验算法
 * 奇偶校验R&L？ CRC32？
 * 
 * 校验和只与本次数据相关！！！不要在校验和与数据包顺序关联！！！！
 * 若使用栈中的数据CRC生成的校验码作为校验数据，这个verifynum并不是与进程正确执行相关，一定注意检查点之后的校验值才是可以用于校验执行状态的数值。
 * 
 */
int new_verifynum(cfifo* newdata){
    //#TODO:修改校验和生成。
    
    struct pt_regs *rawdata = &(newdata->save_status.curr_regs); //不应包含chkp_num，ESP。
    
    //清空校验位
    newdata->save_status.chkp_num=0;
    //newdata->chkp_num=newdata->chkp_num & 0 ;之前考虑有可能存在队列分配失误的情况，队列读出未完成的情况。写缓存区分配处判断边界情况，不在此处。
    
    unsigned long tmpdata=0;
    int* long2int=(int *) &tmpdata;
    int new_verifynum=0;

    if(newdata->save_status.traptype == 1)
    {
        tmpdata=1;
        //进入检查点，检查调用方寄存器
        //tmpdata=tmpdata^(rawdata->rdi);
        //tmpdata=tmpdata^(rawdata->rsi);
        //tmpdata=tmpdata^(rawdata->rdx);
        //tmpdata=tmpdata^(rawdata->rcx);
        //tmpdata=tmpdata^(rawdata->r8);
        //tmpdata=tmpdata^(rawdata->r9);
    }else if(newdata->save_status.traptype == 3){
        tmpdata=3;
        //返回前，检查被调用方保存寄存器
        //tmpdata=tmpdata^(rawdata->r13);
        //tmpdata=tmpdata^(rawdata->r14);
        //tmpdata=tmpdata^(rawdata->r15);
        //tmpdata=tmpdata^(rawdata->rbx);
    }else{
        //手动检查点，数据内容未知，检查栈指针相对栈底的偏移
        tmpdata=2;
        //tmpdata=rawdata->rsp - rawdata->rbp;
    }

    //new_verifynum=(*long2int)+(*(long2int+1));
    new_verifynum=*(long2int);
    fprintf(stdout,"verifynum %d\n",new_verifynum);

    newdata->save_status.chkp_num=new_verifynum;

    return new_verifynum;
}


/**
 * return: 0=工作正常，else就不要触发CONT，用于阻塞进程。
 * function:用于维护处理进程信息，标记领先、阻塞状态。给trap_thrd分配记录上下文信息的地址。
 * 若此处verifynum检验失败，说明当前不应该是领先状态，修改状态UNSET_AHEAD。
 * 
 * 对领先的进程给写缓存空间或写阻塞。 
 * 
 * 
 * 修正：
 * ！一个漏洞，verifynum有概率碰撞，碰撞概率目前未知。不能用ppid_verifynum==thrd_oldverifynum分配空间。
 * ！不领先的进程不分配空间，留到后面不领先进程的处理流程中。
 */
int check_verifynum(int ppid_verifynum,pidinfo* trap_thrd){
    cfifo * cptr;
    
    if( ppid_verifynum==0 | ppid_verifynum==trap_thrd->old_verifynum )
    {
        cptr=cfifo_alloc();
        if(cptr == NULL)
        {
            //父进程状态更新时已判断过，此处写阻塞后续可以删除
            __THRD_SET_WRITEBLOCK(trap_thrd);
            return THRD_WRITEBLOCK_FLAG;
        }else{
            trap_thrd->wr_entry=cptr;
        }
    }else{
        __THRD_UNSET_AHEAD(trap_thrd);
        fprintf(stdout,"thrd ahead unset because of check verifynum\n");
    }
    return 0;
}

/*
*@function:在buff项写入有效后，撤销另一个pidinfo记录中的AHEAD标签。
*也就是说，AHEAD在每次写入分配前set更新，在每次写入完成后unset更新。
*/
void ahead_flag_update(pidinfo* trap_thrd){
    pidinfo* unset;
    if(trap_thrd==&(pid_infos[0]))
        unset=&(pid_infos[1]);
    else
        unset=&(pid_infos[0]);
    __THRD_UNSET_AHEAD(unset);
}
/**
 * @return: 父进程最新的校验值
 * @parameter: ppid_verifynum 父进程中原本的校验值
 * @function: 校验值更新的原因有：
 * 0 最优先的情况，进程rollback，把检查点的verifynum更新给进程
 * 1 进程领先，写入缓存且本次的写入有效
 * 2 进程落后，读取缓存且本次检查校验正确（#TODO：移动到检查点建立处更新verifynum）
 *      由于检查进程，不持有写入缓存项。检查进程不会更新父进程的校验值！只更新进程信息内部维护的最近的校验值。
 * 3 进程落后，读取缓存，本次检查未通过，但本进程不是需要回退的进程。（（#TODO：移动到检查点建立处更新verifynum））
 * 
 * else 不更新校验值
 * 1 进程领先，写入缓存有效未完成
 * 2 进程落后，读缓存检查失败，且进程是需要被回退的进程。此时不更新校验值能与检查点处的校验值保持一致。
 */
int thrd_update_verifynum(int *ppid_verifynum,pidinfo* trap_thrd){
    if(__THRD_IS_AHEAD(trap_thrd))
    {
        //领先的进程才是真正会更改ppidd的verifynum的进程！
        cfifo_wr_valid();
        *ppid_verifynum = (*ppid_verifynum )+ trap_thrd->wr_entry->save_status.chkp_num;
        trap_thrd->old_verifynum =trap_thrd->old_verifynum + trap_thrd->wr_entry->save_status.chkp_num;
        ahead_flag_update(trap_thrd);
    }else{
        cfifo_pop_valid();
        trap_thrd->old_verifynum = trap_thrd->old_verifynum + trap_thrd->wr_entry->save_status.chkp_num;
    }
    trap_thrd->wr_entry=NULL;
    return *ppid_verifynum;
}



/**
 * return:
 * parameter:
 * function:把当前备份路径下的文件都复制一份，放入下一个路径里。
 * 考虑怎么做路径复用，能不能用懒拷贝 
 * 把执行进程的.用户打开文件表,fd_array指向转移到新的目录下。
 * 后续执行过程中，如果有的写入文件，在文件写之前拷贝一份给上一个路径。
 * 
 * rsync
 * 
 */

int save_chkp(){
    global_compare->save_status=thrdbuff->chkp_head->save_status;
    
    static int log=0;
    
    switch (global_compare->save_status.traptype){
        case 1:
            //
            fprintf(stdout,"func entr\n");
            log=log<<2|0x01;

            break;
        case 2:
            //
            fprintf(stdout,"manual\n");
            log= log <<2|0x02;

            break;
        case 3:
            //
            fprintf(stdout,"func exit\n");
            log=log <<2|0x03;
            break;
            
        default:
    }
    
    
}



int unhealth_chk(){

}

//
int thrdstatus_set(pidinfo *setthrd,int record_verifynum){
    //

    
    //临时恢复
    setthrd->old_verifynum=record_verifynum;


}
/*
*更新正确的标签，AHEAD;
*给thrd分配写项空间
*return ：返回状态用于后续的流程控制
* WRITE_BLOCK
* 
*/
int thrd_update_status(int pid_chkp, int record_verifynum, cfifo* tmp_slice){
    pidinfo *trap_thrd, *trap_other;
    trap_thrd=which_trapped(pid_chkp,&(trap_other));

    if(__glibc_unlikely(__THRD_IS_ROLLBACK(trap_thrd))){

        //UNHEALTH标识取消

        //rollback标志取消        
        __THRD_UNSET_ROLLBACK(trap_thrd);
        __THRD_UNSET_ROLLBACK(trap_other);
        //然后开始执行 CNT
    }

    int status=0;//0 = 状态正确，继续执行， else可以提前返回，不要触发cont pid
    int cfifo_available=cfifo_items();
    //应先修正AHEAD状态，再用状态分配空间
    if(cfifo_available==CHKP_ENTRY_MAX_ELEM)
    {
        if(__THRD_IS_AHEAD(trap_thrd)==0)
        {
            __THRD_UNSET_AHEAD(trap_other);
             //trap_other->wr_entry=tmp_slice;
            __THRD_SET_AHEAD(trap_thrd);
        }
        fprintf(stdout,"thrd set ahead\n");
    }else if (cfifo_available == 1)
    {
        //在仅剩一个可用缓存时就要开始阻塞
        if(__THRD_IS_AHEAD(trap_thrd)==1)
        {
            __THRD_SET_WRITEBLOCK(trap_thrd);
            status=check_verifynum(record_verifynum,trap_thrd);//更正：读缓存的槽不能被用于最后writeblock项的缓存，会被落后进程的读操作覆盖掉，丢失信息。
            fprintf(stdout,"save458:write block \n",status);
            return THRD_WRITEBLOCK_FLAG;
        }
    }
    

    //fprintf(stdout,"stdout 1 \n status %lx \t thrdinfo %lx\n",status, trap_thrd->thrd_info);
    if(__THRD_IS_AHEAD(trap_thrd) !=0 )
    {
        //check通过才给领先进程分配了写空间
        status=check_verifynum(record_verifynum,trap_thrd);
        //已经更正了AHEAD状态。到这里可以保证AHEAD标志都是对的，WBLOCK也对的。
        if(status == THRD_WRITEBLOCK_FLAG)
        {
            //写阻塞了，不需要后续的CONT，挂着
            fprintf(stdout,"save473:write block \n",status);
            return THRD_WRITEBLOCK_FLAG;
        }
        return THRD_AHEAD_FLAG;
    }else{
        //不阻塞、不领先，是读进程
        trap_thrd->wr_entry=tmp_slice;
        /*
        cfifo_ro=cfifo_r();
        if(cfifo_ro==NULL)
        {
            //读到数据是空，说明缓存中没有待检测的数据，当前wr_entr y拿到的是最新的数据
            //应将此进程设置成AHEAD
            //但此前的verify_num检测应该已经校正过AHEAD,也就是说写入是不连续。这里应报错
            fprintf(stdout,"THRD seq error，thrd oldverifynum:%llx,trap_oldvernum:%llx,cfifoItem:%d \n",record_verifynum,trap_thrd->old_verifynum,cfifo_items());
            //exit(1);
        }
        */
        return 0;
    }
}

