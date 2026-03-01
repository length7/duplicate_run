#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/stat.h> 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <errno.h>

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

// 纯C快速创建递归目录（无系统命令依赖）
int mkdir_recursive_c(const char *path, mode_t mode) {
    struct stat st;

    // 先检查目录是否已存在，存在则直接返回成功
    if (stat(path, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 0 : -1; // 存在但不是目录则返回失败
    }

    // 复制路径，避免修改原字符串
    char *dir = strdup(path);
    if (dir == NULL) return -1;

    // 分割路径，递归创建父目录
    char *sep = strrchr(dir, '/'); // 找最后一个 '/'
    if (sep != NULL) {
        *sep = '\0'; // 截断为父目录路径
        // 递归创建父目录（终止条件：父目录已存在）
        if (mkdir_recursive_c(dir, mode) != 0 && errno != EEXIST) {
            free(dir);
            return -1;
        }
        *sep = '/'; // 恢复路径
    }

    // 创建当前级目录
    int ret = mkdir(dir, mode);
    free(dir);

    // 忽略“目录已存在”错误（并发创建时可能出现）
    return (ret == 0 || errno == EEXIST) ? 0 : -1;
}

FILE *fopen(const char *restrict pathname, const char *restrict mode)
{   
    char workpath[256]="/tmp/dup_run/bak_0";
    char shellcode[256];
    char buffer[1024];
    int status;
    FILE *origin_File,*emu_File;
    size_t bytesRead;
    char* userpath=NULL;
    

    fprintf(stdout,"fopen hooked flag\n");
   
    if( (strlen(mode) == 1) & (strcmp(mode ,"r")==0) )
    {
        fprintf(stdout,"mdoe %s \n",mode);
        return real_fopen( pathname, mode);
    }
    
    userpath=realpath(pathname,userpath);
    strcat(workpath,userpath);
    if(access(workpath,F_OK)==0)
    {
        fprintf(stdout,"workpath access file existd\n");
        free(userpath);
        return real_fopen(workpath,mode);
    }else{
        char *tmp=strrchr(workpath,'/');
        *tmp='\0';
        status=mkdir_recursive_c(workpath,S_IRWXU|S_IRWXG|S_IRWXO);
        *tmp='/';
        origin_File=real_fopen(userpath,"r");
        emu_File=real_fopen(workpath,"w");
        if ( (status <0 )| origin_File == NULL | emu_File == NULL) {
            perror("打开文件失败");
            exit(1);
        }
        while ((bytesRead = fread(buffer, 1, sizeof(buffer), origin_File)) > 0) {
            fwrite(buffer, 1, bytesRead, emu_File);
        }
        fclose(emu_File);
        fclose(origin_File);
        

        //sprintf(shellcode,"cp --parent %s %s",userpath,"/tmp/dup_run/bak_0");
        free(userpath);
        //int status=system(shellcode);
        fprintf(stdout,"workpath copy file %s\n",workpath);
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_fopen(workpath,mode);
    }
}


int open64( const char *pathname, int flags,...)
{
    char buffer[1024];
    FILE *origin_File,*emu_File;
    size_t bytesRead;
    int status;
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
        char *tmp=strrchr(workpath,'/');
        *tmp='\0';
        status=mkdir_recursive_c(workpath,S_IRWXU|S_IRWXG|S_IRWXO);
        *tmp='/';
        origin_File=real_fopen(userpath,"r");
        emu_File=real_fopen(workpath,"w");
        if ( (status <0 )| origin_File == NULL | emu_File == NULL) {
            perror("打开文件失败");
            exit(1);
        }
        while ((bytesRead = fread(buffer, 1, sizeof(buffer), origin_File)) > 0) {
            fwrite(buffer, 1, bytesRead, emu_File);
        }
        fclose(emu_File);
        fclose(origin_File);
        
        free(userpath);
        fprintf(stdout,"workpath copy file %s\n",workpath);
        
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_open64(workpath,flags,mode);
    }

}

int open( const char *pathname, int flags,...)
{   
    char buffer[1024];
    FILE *origin_File,*emu_File;
    size_t bytesRead;
    int status;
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
        char *tmp=strrchr(workpath,'/');
        *tmp='\0';
        status=mkdir_recursive_c(workpath,S_IRWXU|S_IRWXG|S_IRWXO);
        *tmp='/';
        origin_File=real_fopen(userpath,"r");
        emu_File=real_fopen(workpath,"w");
        if ( (status <0 )| origin_File == NULL | emu_File == NULL) {
            perror("打开文件失败");
            exit(1);
        }
        while ((bytesRead = fread(buffer, 1, sizeof(buffer), origin_File)) > 0) {
            fwrite(buffer, 1, bytesRead, emu_File);
        }
        fclose(emu_File);
        fclose(origin_File);
        
        free(userpath);
        fprintf(stdout,"workpath copy file %s\n",workpath);
     
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_open(workpath,flags,mode);
    }

}

int openat(int dirfd, const char *pathname, int flags, ...)
{
    char buffer[1024];
    FILE *origin_File,*emu_File;
    size_t bytesRead;
    int status;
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
        char *tmp=strrchr(workpath,'/');
        *tmp='\0';
        status=mkdir_recursive_c(workpath,S_IRWXU|S_IRWXG|S_IRWXO);
        *tmp='/';
        origin_File=real_fopen(userpath,"r");
        emu_File=real_fopen(workpath,"w");
        if ( (status <0 )| origin_File == NULL | emu_File == NULL) {
            perror("打开文件失败");
            exit(1);
        }
        while ((bytesRead = fread(buffer, 1, sizeof(buffer), origin_File)) > 0) {
            fwrite(buffer, 1, bytesRead, emu_File);
        }
        fclose(emu_File);
        fclose(origin_File);
        
        free(userpath);
        fprintf(stdout,"workpath copy file %s\n",workpath);
     
        //int dirfd, const char *path, struct file_handle *handle,int *mount_id, int flags
        //##TODO:一个没有想明白的点，冗余子进程之间是都要共享同一个文件句柄吗？还是文件描述符应该在系统中打开两份？
        //##若仅有一个，可以用open_to_handle_at保证是指向同一个的
        //##先做openat版本？
        return real_openat(dirfd,workpath,flags,mode);
    }

}

