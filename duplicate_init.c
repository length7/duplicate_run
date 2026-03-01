#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200112L

#include "duplicate_init.h"
#include "codepatch_info.h"
#include "duplicate_common.h"

//dir相关
#include <sys/types.h>
#include <sys/stat.h>

static int cp_pfile(char *buff, FILE * fp);

static char* rline(const char *seek_str,char * buff,int sizebuff,FILE * fp);


/**
 * @function:把popen的缓冲区域全部读到文件里
 * 拷贝完成后会提前关闭popen的文件标识符号！
 */
static int cp_pfile(char *buff, FILE * fp){
    int rc;
    FILE *pfp;

    pfp=popen(buff,"r");
    if(fp ==NULL | pfp==NULL)
    {
        fprintf(stdout,"fopen or popen %s error \n",buff);
        exit(1);
    }
    
    do{
        rc=fgetc(pfp);
        if(feof(pfp))
        {
            break;
        }
        fprintf(fp,"%c",rc);
    }while(1);

    pclose(pfp);

    return 0;
}
/**
 * @function:在文件中找字符串，如果找到就返回此行，否则是空串。
 */
static char* rline(const char *seek_str,char * buff,int sizebuff,FILE * fp){   
    if(fp == NULL)
    {
        fprintf(stdout,"fopen seek error，fp==NULL \n");
        exit(1);
    }
    
    buff[0]='\0';
    rewind(fp);

    while(fgets(buff,sizebuff,fp))
    {
        //fprintf(stdout,"%s",buff);

        if(strstr(buff,seek_str)!=NULL)
        {
            break;
        }
        buff[0]='\0';
    }
    return buff;
}


/**
 * @return: -1 啥也没有， else 进程能在的CPU标号，16进制，是allowed。
 * @function:把进程的状态写在临时文件里，返回进程所在的处理标号。
 * @note: 执行路径下的隐藏.tmpfile就用于区分进程是归属于哪个处理器的，所以每次打开都是w属性。
 */
int get_taskstat(pid_t pid_chkp){
   
    FILE *tmpfp;
    char buff[128];
    char *endchar;
    const char *cputag="Cpus_allowed:";

    int cpu_allow=-1;

    getcwd(buff,128);
    strcat(buff,"/.tmpfile");
    tmpfp=fopen(buff,"w+"); //需要读写权限;

    //这里是用stat好还是用status？stat只有一行，数空格键定位，status有标签，先用status
    snprintf(buff,128,"cat /proc/%d/status",pid_chkp);
    cp_pfile(buff,tmpfp);
    rline(cputag,buff,sizeof(buff),tmpfp);
    fclose(tmpfp); 

    if(strlen(buff))
    {
        cpu_allow=strtol(&buff[strlen(cputag)],&endchar,16);
    }
    
    fprintf(stdout,"pid %d cpu_allow:%d\n",pid_chkp,cpu_allow);

    return cpu_allow;

}

/**
 * @return:默认返回0，
 * @func: 把进程加载动态链接库的信息放置在全局变量里
 * @para 
 * @ 在exec第一次暂停前so没有被放进proc，需要在第一次暂停后读取
 */
int get_so_vma(pid_t pid_chkp, int pretag){

    FILE *fp;
    char buff[512];
    unsigned long sobase,retenter,retexit;

    const char* preload_file="codepatch.so";
    char *cutchar;

    if(pretag==1) //#TODO,后续要根据CPU_NO区别。
    {
        fp=fopen(ENVFILEA_PATH,"w+");
    }else{
        fp=fopen(ENVFILEB_PATH,"w+");
    }

    snprintf(buff,255,"cat /proc/%d/maps",pid_chkp);

    //读取到内存映射信息初步放在目标文件里。
    cp_pfile(buff,fp);
    rline(preload_file,buff,sizeof(buff),fp);
    fclose(fp);

    if(strlen(buff)){
        cutchar=strtok(buff,"-");
        sscanf(cutchar,"%lx",&sobase); //修正，之前sobase的占位符写错了，%x会丢失高位7fff
        retenter = sobase + CODEPATCH_RETENTER;
        retexit = sobase + CODEPATCH_RETEXIT;        
    }else{
        fprintf(stdout,"codepatch.so is not loaded in usrthd\n");
        exit(1);
    }
    
    if(pretag==1){
        pid_a_codepatch_ret.retenter=retenter;
        pid_a_codepatch_ret.retexit=retexit;
    }else{
        pid_b_codepatch_ret.retenter=retenter;
        pid_b_codepatch_ret.retexit=retexit;
    }

    fprintf(stdout,"vma info:%s\n",buff);

    return 0;

}

/**
 * @function:将应用程序绑定到指定的CPU上
 */
//bonding的检查，运行后使用htop检查

int cpu_bonding(pid_t thd_id,int childCPU){
    cpu_set_t cpu_set;
    CPU_ZERO(&cpu_set);
    CPU_SET(childCPU, &cpu_set);

    if(sched_setaffinity(thd_id,sizeof(cpu_set),&cpu_set)==-1)
        fprintf(stderr,"sched_setafffinity failure\n");
    else
        fprintf(stdout,"task bonding to CPU %d\n",childCPU);
    
    return 0;
}

/**
 * @function:加载用户的应用程序
 */
pid_t create_usrthd(char* usrelf, char **usrargv, int env_cpu){
    int cpu_num = sysconf (_SC_NPROCESSORS_ONLN);//获取CPU核数量，参数_SC_NPROCESSORS_CONF含有被禁用处理器核，需要用系统实际可用核的参数
    if(cpu_num<2){
        fprintf(stdout,"This system is without MultiProcessors support /n");
    }

    pid_t pid_usr;
    // 创建子进程A
    pid_usr = vfork();
    //为了避免创建进程的等待期间错过第一进程的信号，attach需要提前到exec之前。
    
    //ptrace(PTRACE_ATTACH,pid_usr,NULL,NULL); 

    
    if (pid_usr == -1) {
        perror("fork for child thd");
        return 1;
    } else if (pid_usr == 0) {  
        //exec后进入trace+状态
        ptrace(PTRACE_TRACEME,0,NULL,NULL);
        // 子进程执行指定的可执行文件，exec执行后，会发送信号SIGTRAP
        execv(usrelf, usrargv);

        // 如果execvp返回，说明执行失败
        perror("execv for child thd");
        _exit(1);
    } else if(pid_usr > 0 ){
        pid_t tmp = wait(NULL);//#TODO，等的是子进程的SIGTRAP，同样地也会因子进程退出而恢复执行
        fprintf(stdout,"print wait pid %d\n",tmp);
        //绑定cpu,
        if( cpu_num > 1)
		cpu_bonding(pid_usr, env_cpu); //1=0x01
	//#TODO,后续需要完善设置位是否合理的判断，env_cpu数值需要在有效范围内，此处可先粗略的用const 1、2
	//ptrace(PTRACE_CONT,pid_usr,NULL,NULL);
	return pid_usr;
    }
}

void childinfo(pid_t pid_a, pid_t pid_b){
    pid_infos[0].pidno=pid_a;
    pid_infos[0].cpuallowed=get_taskstat(pid_a);
    pid_infos[0].so_vma=&pid_a_codepatch_ret;
    pid_infos[0].layer=0x00000000;
    pid_infos[0].bak=&bak_infos[0];
    pid_infos[1].pidno=pid_b;
    pid_infos[1].cpuallowed=get_taskstat(pid_b);
    pid_infos[1].so_vma=&pid_b_codepatch_ret;
    pid_infos[1].layer=0x00000000;
    pid_infos[1].bak=&bak_infos[1];
}

/**
 * function: 检查fifo,
 * 创建文件备份路径，设置文件所有权给组用户
 * 链接第一个执行路径
 */
int init_chkp(){
    system("rm -rf /tmp/dup_run");
    system("mkdir /tmp/dup_run");
    global_compare=calloc(1,sizeof(comparepoint));
    bakinfo *tmpbak=&bak_infos[0];
    tmpbak->count=0;
    tmpbak->top=0;
    for(int i=0;i<BAK_THRD_LAYER;i++){
        tmpbak->pidno_bak[i]= 0;
    }
    pthread_spin_init(&tmpbak->lock, PTHREAD_PROCESS_PRIVATE);
    tmpbak=&bak_infos[1];
    tmpbak->count=0;
    tmpbak->top=0;
    for(int i=0;i<BAK_THRD_LAYER;i++){
        tmpbak->pidno_bak[i]=0;
    }
    pthread_spin_init(&tmpbak->lock, PTHREAD_PROCESS_PRIVATE);

    bakpool *pool=&bak_pool;
    pool->next_path=1;
    pool->used=0;
    pthread_spin_init(&(pool->lock), PTHREAD_PROCESS_PRIVATE);

    char tmp_mkdir[]="/tmp/dup_run/bak_ ";
    int subchar=strlen(tmp_mkdir);
    for(int i=BAK_THRD_LAYER;i>=0;i--){
        pool->suffix[i]=0x41+i;
        tmp_mkdir[subchar-1]=0x41+i;
        mkdir(tmp_mkdir,S_IRWXO); //S_IRWXG
    }
    
    char tmp_ln[60]="ln -sf ";
    strcat(tmp_ln,tmp_mkdir);
    strcat(tmp_ln," /tmp/dup_run/bak_0");
    system("rm -rf /tmp/dup_run/bak_0");
    system("chmod u+rwx /tmp/dup_run/bak*");
    system(tmp_ln);

}