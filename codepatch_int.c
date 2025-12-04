#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include  <execinfo.h>


static int flag_firstin=1;
/*
//before dlopen
__attribute__((constructor)) __attribute__((no_instrument_function)) void codepatch_init(){
    fprintf(stdout,"codepatch init \n");
    raise(SIGTRAP);
}
*/

/*
pre_handler需要根据传入指针计算出后续参数压栈的地址，传入参数值，并保留3条NOP给未来可能的其他操作
*/

extern int raise(int sig) __attribute__((no_instrument_function));


__attribute__((no_instrument_function)) void pre_handler(){

}

/*
post_handler需要拿到返回值，维护拼接线
*/
__attribute__((no_instrument_function)) void post_handler(){


}
//要将不插桩的函数注册一下
/*
    __attribute__((no_instrument_function))
*/
__attribute__((no_instrument_function)) void func_nohook(void (*callfunc)()){
    pre_handler();
    callfunc();
    post_handler();
}

/*
void __attribute__((constructor)) traceBegin(void) {
  fp_trace = fopen("func_trace.out", "w");
}

void __attribute__((destructor)) traceEnd(void) {
    if (fp_trace != NULL) {
        fclose(fp_trace);
    }
}
*/

// 必须禁用自身插桩
void __cyg_profile_func_enter(void* func_addr, void* call_site) __attribute__((no_instrument_function));

void __cyg_profile_func_exit(void* func_addr, void* call_site) __attribute__((no_instrument_function)) ;


/*
对于inline的也有效
func_enter 是在进入了func后，这里需要注意，读取传入参数是在寄存器里，寄存器与架构相关。同时，传入参数的放置约定又在ABI层，很难做到兼容。
决定先将所有的寄存器值记录下来，对于参数传引用的情况放后续补充。
1.记录当前栈指针
2.读取传入参数，（##TODO后续结合工程实例写汇编代码）
*/
void __cyg_profile_func_enter(void *func, void *caller) {
    if(flag_firstin){
        raise(SIGSTOP);
    };
    __asm__ __volatile__("int3");
    __asm__ __volatile__("nop");
    __asm__ __volatile__("nop");
    __asm__ __volatile__("nop");
/*
    void *pvTraceBuf[10];
    int dwTraceSize = backtrace(pvTraceBuf,10)
    backtrace_symbols_fd(pvTraceBuf,dwTraceSize,stdout);
*/
    unsigned long long rip;
    __asm__ volatile ("call 1f \t\n" "1: \t\n" "pop %0 \t\n"
        :"=r"(rip)
        :
        :"memory"
    );
    
    flag_firstin=0;
    fprintf(stdout,"rip now func_enter :%p\n",rip);
    fprintf(stdout,"enter func : %p\n",func);
    fprintf(stdout,"enter func : %p\n",caller);
}
/*
func_exit是退出前
1.记录返回值
*/
void __cyg_profile_func_exit(void *func, void *caller) {
    //raise(SIGSTOP);
    __asm__ __volatile__("int3");
    __asm__ __volatile__("nop");
    __asm__ __volatile__("nop");
    __asm__ __volatile__ ("nop");
    
    
    unsigned long long rip;
    __asm__ volatile ("call 1f \t\n" "1: \t\n" "pop %0 \t\n"
        :"=r"(rip)
        :
        :"memory"
    );
    fprintf(stdout,"rip now func_enter :%p\n",rip);
    fprintf(stdout,"func exit :%d\n",func);
}

