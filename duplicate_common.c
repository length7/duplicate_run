#include "duplicate_common.h"

retaddr pid_a_codepatch_ret,pid_b_codepatch_ret;
pidinfo pid_infos[2];


chkp_buff *chkp_pid_a,*chkp_pid_b;
savepoint *global_chkp;
