#ifndef DUPLICATE_SAVE_H
#define DUPLICATE_SAVE_H


#include <linux/ptrace.h>


#define BUFFSIZE 10

#define CHKP_ALL_STACK_FILE "./.tmp_all_stack"
#define CHKP_PART_STACK_FILE "./.tmp_part_stack"
#define CHKP_TMP_STACK_FILE "./.tmp_tmp_stack"


cfifo* create_chkpbuff(int buffsize);
int free_chkpbuff();

int cfifo_items();
cfifo* cfifo_r();
int new_verifynum(cfifo* newdata);
int check_verifynum(int ppid_verifynum,pidinfo* trap_thrd);
int thrd_update_verifynum(int *ppid_verifynum,pidinfo* trap_thrd);

int init_chkp();
int save_chkp();
int destory_chkp();

void rollback(int signum);
int unhealth_chk();
int thrdstatus_set(pidinfo *trap_thrd,int record_verifynum);


#endif
