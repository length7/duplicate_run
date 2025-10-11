#ifndef _CODEPATCH_INFO_H
#define _CODEPATCH_INFO_H

//codepath的相关信息，返回enter的偏移、返回exit的偏移，指向返回的NOP指令的地址
//offset cyg_exit + 0x1A
#define CODEPATCH_RETENTER  0x118F
//offset cyg_exit +0x1A
#define CODEPATCH_RETEXIT   0x121e

#endif