#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <dlfcn.h>
#include <fcntl.h>

static int (*real_open)( const char *pathname, int flags,... /*mode_t mode*/);
static int  (*real_openat)(int dirfd, const char *pathname, int flags, ... /*mode_t mode*/);
static int (*real_open64)( const char *pathname, int flags,... /*mode_t mode*/);
static FILE* (*real_fopen)(const char *restrict path, const char *restrict mode);

__attribute__((constructor))
static void init()
{
    real_open = dlsym(RTLD_NEXT, "open");
    real_openat = dlsym(RTLD_NEXT, "openat");
    real_open64 = dlsym(RTLD_NEXT,"open64");
    real_fopen= dlsym(RTLD_NEXT,"fopen");

    fprintf(stdout,"wrapped_workpath inited\n");
}

FILE *fopen(const char *restrict pathname, const char *restrict mode)
{

    fprintf(stdout,"open hooked flag\n");
   
    if(strcmp(mode ,"r")==0)
    {
        return real_fopen( pathname, mode);
    }
    char* userpath=NULL;
    char workpath[256]="/tmp/dup_run/bak_0";
    char shellcode[256];

    userpath=realpath(pathname,userpath);
    strcat(workpath,userpath);
    if(access(workpath,F_OK)==0)
    {
        free(userpath);
        return real_fopen(workpath,mode);
    }else{
        sprintf(shellcode,"cp --parent %s %s",userpath,"/tmp/dup_run/bak_0");
        free(userpath);
        int status=system(shellcode);
        if(status<0){
            perror("system bak file error\n");
            exit(1);
        }
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_fopen(workpath,mode);
    }
}

int open64( const char *pathname, int flags,...)
{

    fprintf(stdout,"open hooked flag\n");
    va_list args;
    mode_t mode=0;
    
    if(flags & O_CREAT){
        va_start(args,flags);
        mode = va_arg(args, mode_t);
        va_end(args);
    }

    mode= mode |  O_LARGEFILE;

    if(flags == O_RDONLY)
    {
        return real_open( pathname, flags, mode);
    }
    char* userpath=NULL;
    char workpath[256]="/tmp/dup_run/bak_0";
    char shellcode[512];

    userpath=realpath(pathname,userpath);
    strcat(workpath,userpath);
    if(access(workpath,F_OK)==0)
    {
        free(userpath);
        return real_open64(workpath,flags,mode);
    }else{
        sprintf(shellcode,"cp --parent %s %s",userpath,"/tmp/dup_run/bak_0");
        free(userpath);
        int status=system(shellcode);
        if(status<0){
            perror("system bak file error\n");
            exit(1);
        }
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_open64(workpath,flags,mode);
    }

}

int open( const char *pathname, int flags,...)
{
    fprintf(stdout,"open hooked flag\n");
    va_list args;
    mode_t mode=0;
    
    if(flags & O_CREAT){
        va_start(args,flags);
        mode = va_arg(args, mode_t);
        va_end(args);
    }

    if(flags == O_RDONLY)
    {
        return real_open( pathname, flags, mode);
    }
    char* userpath=NULL;
    char workpath[256]="/tmp/dup_run/bak_0";
    char shellcode[512];

    userpath=realpath(pathname,userpath);
    strcat(workpath,userpath);
    if(access(workpath,F_OK)==0)
    {
        free(userpath);
        return real_open(workpath,flags,mode);
    }else{
        sprintf(shellcode,"cp --parent %s %s",userpath,"/tmp/dup_run/bak_0");
        free(userpath);
        free(userpath);
        int status=system(shellcode);
        if(status<0){
            perror("system bak file error\n");
            exit(1);
        }
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_open(workpath,flags,mode);
    }

}

int openat(int dirfd, const char *pathname, int flags, ...)
{
    fprintf(stdout,"open hooked flag\n");
    va_list args;
    mode_t mode=0;
    
    if(flags & O_CREAT){
        va_start(args,flags);
        mode = va_arg(args, mode_t);
        va_end(args);
    }

    if(flags == O_RDONLY)
    {
        return real_openat(dirfd, pathname, flags,mode);
    }
    char* userpath=NULL;
    char workpath[256]="/tmp/dup_run/bak_0";
    char shellcode[512];

    userpath=realpath(pathname,userpath);
    strcat(workpath,userpath);
    if(access(workpath,F_OK)==0)
    {
        free(userpath);
        return real_openat(dirfd,workpath,flags);
    }else{
        sprintf(shellcode,"cp --parent %s %s",userpath,"/tmp/dup_run/bak_0");
        free(userpath);
        free(userpath);
        int status=system(shellcode);
        if(status<0){
            perror("system bak file error\n");
            exit(1);
        }
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_openat(dirfd,workpath,flags,mode);
    }

}

