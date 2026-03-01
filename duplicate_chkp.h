#include <stdbool.h>


void recycle_pidno(pid_t pidno);
int collect_thrd(pid_t pid_chkp);
static inline bool circ_stack_push(bakinfo* stack, pid_t* elem);
static inline bool circ_stack_pop(bakinfo* stack, pid_t* elem);
int rsync_file();
int restore_file();
int bak_insert(pidinfo* trapthrd,pid_t collect);
void rollback();