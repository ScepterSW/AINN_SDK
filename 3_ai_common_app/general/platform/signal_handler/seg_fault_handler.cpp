#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef __USE_GNU
#define __USE_GNU
#endif

#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <time.h>
#include <dlfcn.h>

#include "misc/misc_func.h"

#define  RECORD_SEGV_LOG    0x01
#define  SEGV_LOG           "/tmp/main_seg_fault.txt"

int segv_get_file_sz(const char *fn)
{
    struct stat buf;
    if (stat(fn,&buf) != 0x00)
        return(-1);
    return(buf.st_size);
}

int seg_get_cmdline(char cmd[])
{
    char fn[0x20];
    int retlen;
    int fd;
    snprintf(fn,sizeof(fn),"/proc/%d/cmdline",getpid());
    fd = open(fn,O_RDONLY|O_CLOEXEC);
    if (fd < 0) return(-1);
    retlen = read(fd,cmd,0x20 -1);
    close(fd);
    cmd[retlen] = 0;
    return(retlen);
}

int seg_get_sys_bcd_time(unsigned char *out_dt_str)   
{
    time_t sys_timer;   
    struct tm *sys_tm;

    time(&sys_timer);
    sys_tm = localtime(&sys_timer);
    //printf("today is %d-%d-%d %d:%d:%d %d:%d \n", sys_tm->tm_year+1900, sys_tm->tm_mon+1, sys_tm->tm_mday, sys_tm->tm_hour, sys_tm->tm_min, sys_tm->tm_sec);
    out_dt_str [5] = sys_tm->tm_year + 1900 - 2000;
    out_dt_str [4] = sys_tm->tm_mon+1;
    out_dt_str [3] = sys_tm->tm_mday;
    out_dt_str [2] = sys_tm->tm_hour;
    out_dt_str [1] = sys_tm->tm_min;
    out_dt_str [0] = sys_tm->tm_sec;
    return 0;   
}

#if 1

/* 纯C环境下，不定义宏NO_CPP_DEMANGLE */
#if (!defined(__cplusplus)) && (!defined(NO_CPP_DEMANGLE))
#define NO_CPP_DEMANGLE
#endif
 
#ifndef NO_CPP_DEMANGLE
    #include <cxxabi.h>
    #ifdef __cplusplus
        using __cxxabiv1::__cxa_demangle;
    #endif
#endif
 
#ifdef HAS_ULSLIB
    #include <uls/logger.h>
    #define sigsegv_outp(x) sigsegv_outp(, gx)
#else
    #define sigsegv_outp(x, ...)    fprintf(stderr, x"\n", ##__VA_ARGS__)
#endif
 
#if (defined __x86_64__)
    #define REGFORMAT   "%016lx"    
#elif (defined __i386__)
    #define REGFORMAT   "%08x"
#elif (defined __arm__) 
    #define REGFORMAT   "%lx"
#elif (defined __aarch64__)
    #define REGFORMAT   "%llx"
#endif
 
static void print_reg(ucontext_t *uc, FILE *fd) 
{
#if (defined __x86_64__) || (defined __i386__)
    int i;
    for (i = 0; i < NGREG; i++) 
    {
        sigsegv_outp("reg[%02d]: 0x"REGFORMAT, i, uc->uc_mcontext.gregs[i]);
#if RECORD_SEGV_LOG
        if (NULL != fd)
        {
            fprintf(fd, "reg[%02d]: 0x"REGFORMAT "\n", i, uc->uc_mcontext.gregs[i]);
        }
#endif
    }
#elif (defined __arm__) 
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 0, uc->uc_mcontext.arm_r0);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 1, uc->uc_mcontext.arm_r1);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 2, uc->uc_mcontext.arm_r2);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 3, uc->uc_mcontext.arm_r3);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 4, uc->uc_mcontext.arm_r4);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 5, uc->uc_mcontext.arm_r5);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 6, uc->uc_mcontext.arm_r6);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 7, uc->uc_mcontext.arm_r7);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 8, uc->uc_mcontext.arm_r8);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 9, uc->uc_mcontext.arm_r9);
    sigsegv_outp("reg[%02d]     = 0x" REGFORMAT, 10, uc->uc_mcontext.arm_r10);
    sigsegv_outp("FP        = 0x" REGFORMAT, uc->uc_mcontext.arm_fp);
    sigsegv_outp("IP        = 0x" REGFORMAT, uc->uc_mcontext.arm_ip);
    sigsegv_outp("SP        = 0x" REGFORMAT, uc->uc_mcontext.arm_sp);
    sigsegv_outp("LR        = 0x" REGFORMAT, uc->uc_mcontext.arm_lr);
    sigsegv_outp("PC        = 0x" REGFORMAT, uc->uc_mcontext.arm_pc);
    sigsegv_outp("CPSR      = 0x" REGFORMAT, uc->uc_mcontext.arm_cpsr);
    sigsegv_outp("Fault Address = 0x" REGFORMAT, uc->uc_mcontext.fault_address);
    sigsegv_outp("Trap no       = 0x" REGFORMAT, uc->uc_mcontext.trap_no);
    sigsegv_outp("Err Code  = 0x" REGFORMAT, uc->uc_mcontext.error_code);
    sigsegv_outp("Old Mask  = 0x" REGFORMAT, uc->uc_mcontext.oldmask);
#if RECORD_SEGV_LOG
    if (NULL != fd)
    {
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 0, uc->uc_mcontext.arm_r0);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 1, uc->uc_mcontext.arm_r1);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 2, uc->uc_mcontext.arm_r2);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 3, uc->uc_mcontext.arm_r3);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 4, uc->uc_mcontext.arm_r4);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 5, uc->uc_mcontext.arm_r5);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 6, uc->uc_mcontext.arm_r6);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 7, uc->uc_mcontext.arm_r7);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 8, uc->uc_mcontext.arm_r8);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 9, uc->uc_mcontext.arm_r9);
        fprintf(fd, "reg[%02d]      = 0x" REGFORMAT "\n", 10, uc->uc_mcontext.arm_r10);
        fprintf(fd, "FP     = 0x" REGFORMAT "\n", uc->uc_mcontext.arm_fp);
        fprintf(fd, "IP     = 0x" REGFORMAT "\n", uc->uc_mcontext.arm_ip);
        fprintf(fd, "SP     = 0x" REGFORMAT "\n", uc->uc_mcontext.arm_sp);
        fprintf(fd, "LR     = 0x" REGFORMAT "\n", uc->uc_mcontext.arm_lr);
        fprintf(fd, "PC     = 0x" REGFORMAT "\n", uc->uc_mcontext.arm_pc);
        fprintf(fd, "CPSR       = 0x" REGFORMAT "\n", uc->uc_mcontext.arm_cpsr);
        fprintf(fd, "Fault Address  = 0x" REGFORMAT "\n", uc->uc_mcontext.fault_address);
        fprintf(fd, "Trap no        = 0x" REGFORMAT "\n", uc->uc_mcontext.trap_no);
        fprintf(fd, "Err Code   = 0x" REGFORMAT "\n", uc->uc_mcontext.error_code);
        fprintf(fd, "Old Mask   = 0x" REGFORMAT "\n", uc->uc_mcontext.oldmask);
    }
#endif
#elif (defined __aarch64__)
#define NGREG              31
    int i;
    for (i = 0; i < NGREG; i++) 
    {
        sigsegv_outp("reg[%02d]: 0x" REGFORMAT, i, uc->uc_mcontext.regs[i]);
    }
    sigsegv_outp("SP        = 0x" REGFORMAT, uc->uc_mcontext.sp);
    sigsegv_outp("PC        = 0x" REGFORMAT, uc->uc_mcontext.pc);
    sigsegv_outp("pstate    = 0x" REGFORMAT, uc->uc_mcontext.pstate);
    sigsegv_outp("Fault Address = 0x" REGFORMAT, uc->uc_mcontext.fault_address);
#if RECORD_SEGV_LOG
    if (NULL != fd)
    {
        int i;
        for (i = 0; i < NGREG; i++) 
        {
            fprintf(fd, "reg[%02d]: 0x" REGFORMAT "\n", i, uc->uc_mcontext.regs[i]);
        }
        fprintf(fd, "SP        = 0x" REGFORMAT, uc->uc_mcontext.sp);
        fprintf(fd, "PC        = 0x" REGFORMAT, uc->uc_mcontext.pc);
        fprintf(fd, "pstate    = 0x" REGFORMAT, uc->uc_mcontext.pstate);
        fprintf(fd, "Fault Address = 0x" REGFORMAT, uc->uc_mcontext.fault_address);
    }
#endif
#endif
}
 
static void print_call_link(ucontext_t *uc, FILE *fd) 
{
    int i = 0;
    void **frame_pointer = (void **)NULL;
    void *return_address = NULL;
    Dl_info dl_info = { 0 };
    const char *sname;
 
#if (defined __i386__)
    frame_pointer = (void **)uc->uc_mcontext.gregs[REG_EBP];
    return_address = (void *)uc->uc_mcontext.gregs[REG_EIP];
#elif (defined __x86_64__)
    frame_pointer = (void **)uc->uc_mcontext.gregs[REG_RBP];
    return_address = (void *)uc->uc_mcontext.gregs[REG_RIP];
#elif (defined __arm__) 
/* sigcontext_t on ARM:
        unsigned long trap_no;
        unsigned long error_code;
        unsigned long oldmask;
        unsigned long arm_r0;
        ...
        unsigned long arm_r10;
        unsigned long arm_fp;
        unsigned long arm_ip;
        unsigned long arm_sp;
        unsigned long arm_lr;
        unsigned long arm_pc;
        unsigned long arm_cpsr;
        unsigned long fault_address;
*/
    frame_pointer = (void **)uc->uc_mcontext.arm_fp;
    return_address = (void *)uc->uc_mcontext.arm_pc;
#elif (defined __aarch64__)

    frame_pointer = (void **)uc->uc_mcontext.sp;
    return_address = (void *)uc->uc_mcontext.pc;
#endif
 
    sigsegv_outp("\nStack trace:");
#if RECORD_SEGV_LOG
    if (NULL != fd)
    {
        fprintf(fd, "\nStack trace:\n");
    }
#endif
    while (frame_pointer && return_address) {
        if (!dladdr(return_address, &dl_info))  break;
        sname = dl_info.dli_sname;  
#ifndef NO_CPP_DEMANGLE
        int status;
        char *tmp = __cxa_demangle(sname, NULL, 0, &status);
        if (status == 0 && tmp) {
            sname = tmp;
        }
#endif
        /* No: return address <sym-name + offset> (filename) */
        sigsegv_outp("%02d: %p <%s + %lu> (%s)", ++i, return_address, sname, 
            (unsigned long)return_address - (unsigned long)dl_info.dli_saddr, dl_info.dli_fname);
#if RECORD_SEGV_LOG
    if (NULL != fd)
    {
        fprintf(fd, "%02d: %p <%s + %lu> (%s)\n", ++i, return_address, sname, (unsigned long)return_address - (unsigned long)dl_info.dli_saddr, dl_info.dli_fname);
    }
#endif
#ifndef NO_CPP_DEMANGLE
        if (tmp)    free(tmp);
#endif
        if (dl_info.dli_sname && !strcmp(dl_info.dli_sname, "main")) {
            break;
        }
 
#if (defined __x86_64__) || (defined __i386__)
        return_address = frame_pointer[1];
        frame_pointer = (void**)frame_pointer[0];
#elif (defined __arm__) || (defined __aarch64__)
        return_address = frame_pointer[-1]; 
        frame_pointer = (void **)frame_pointer[-3];
#endif
    }
    sigsegv_outp("Stack trace end.");
#if RECORD_SEGV_LOG
    if (NULL != fd)
    {
        fprintf(fd, "\nStack trace end.\n");
    }
#endif
}
 
static void crit_err_hdlr(int signo, siginfo_t *info, void *context)
{
#if RECORD_SEGV_LOG
    FILE *fd = NULL;
    unsigned char bcdtime[6];
    char cmdline[0x20];
    fd = fopen (SEGV_LOG,"a+");
    if (segv_get_file_sz(SEGV_LOG) > 0x4000)
    {
        fclose(fd);
        printf("log file too big, truncated!\n");
        fd = fopen (SEGV_LOG,"w+");
    }
    if (fd == NULL)
    {
        printf("seg fault log file open failed!\n");
    }
#endif
    if (context) 
    {
        ucontext_t *uc = (ucontext_t *)context;
        if (seg_get_cmdline(cmdline) > 0x00)
        {
            printf("cmdline = %s\n",cmdline);
        }
        sigsegv_outp("Segmentation Fault!");
        sigsegv_outp("info.si_signo = %d", signo);
        sigsegv_outp("info.si_errno = %d", info->si_errno);
        sigsegv_outp("info.si_code  = %d (%s)", info->si_code, (info->si_code == SEGV_MAPERR) ? "SEGV_MAPERR" : "SEGV_ACCERR");
        sigsegv_outp("info.si_addr  = %p\n", info->si_addr);
#if RECORD_SEGV_LOG
        if (NULL != fd )
        {
            memset(bcdtime, 0x00, sizeof(bcdtime));
            seg_get_sys_bcd_time(bcdtime);
            fprintf(fd,"\n------segv evnet occur at:%02d-%02d-%02d %02d:%02d:%02d------\n",
                    bcdtime[5],bcdtime[4],bcdtime[3],bcdtime[2],bcdtime[1],bcdtime[0]);
            fprintf(fd, "Segmentation Fault!");
            fprintf(fd,"cmdline = %s\n", cmdline);
            fprintf(fd, "info.si_signo = %d\n", signo);
            fprintf(fd, "info.si_errno = %d\n", info->si_errno);
            fprintf(fd, "info.si_code  = %d (%s)", info->si_code, (info->si_code == SEGV_MAPERR) ? "SEGV_MAPERR" : "SEGV_ACCERR");
            fprintf(fd, "info.si_addr  = %p\n", info->si_addr);
        }
#endif
        print_reg(uc, fd);
        print_call_link(uc, fd);
    }
#if RECORD_SEGV_LOG
    if(NULL != fd) fclose(fd);
#endif
    _exit(0);
}
 
#define REG_SIG(sa, sig, fun, flags)    \
        do {                            \
            sa.sa_sigaction = fun;      \
            sa.sa_flags = flags;        \
            sigemptyset(&sa.sa_mask);   \
            sigaction(sig, &sa, NULL);  \
        } while(0)
 
void __attribute((constructor)) reg_seg_fault_signal(void) 
{
    struct sigaction sa;
 
    REG_SIG(sa, SIGSEGV, crit_err_hdlr, SA_SIGINFO); 
}

#else

#define TEXT_REC_LEN  0x8
/* This structure mirrors the one found in /usr/include/asm/ucontext.h */
typedef struct _sig_ucontext
{
    unsigned long     uc_flags;
    struct ucontext   *uc_link;
    stack_t           uc_stack;
    struct sigcontext uc_mcontext;
    sigset_t          uc_sigmask;
} sig_ucontext_t;

void crit_err_hdlr(int sig_num, siginfo_t * info, void * ucontext)
{
// void *             array[50];
    void *             caller_address;

    int                  i = 0,j ;
    sig_ucontext_t *   uc;
    unsigned int *             fp,*intp;
#if RECORD_SEGV_LOG
    FILE *fd = NULL;
    unsigned char bcdtime[6];
    char cmdline[0x20];
    fd = fopen (SEGV_LOG,"a+");
    if (segv_get_file_sz(SEGV_LOG) > 0x4000)
    {
        fclose(fd);
        printf( "log file too big!\n");
        fd = fopen (SEGV_LOG,"w+");
    }
    if (fd == NULL)
    {
        printf("seg fault log file open failed!\n");
    }
#endif
    uc = (sig_ucontext_t *)ucontext;

    /* Get the address at the time the signal was raised from the EIP (x86) */
    caller_address = (void *) uc->uc_mcontext.arm_pc;
    fp = (int *)uc->uc_mcontext.arm_fp;

    intp = caller_address;
   
#if RECORD_SEGV_LOG
    if (NULL != fd )
    {
        memset(bcdtime, 0x00, sizeof(bcdtime));
        seg_get_sys_bcd_time(bcdtime);
        fprintf(fd,"\n------segv evnet occur at:%02d-%02d-%02d %02d:%02d:%02d------\n",
                bcdtime[5],bcdtime[4],bcdtime[3],bcdtime[2],bcdtime[1],bcdtime[0]);
        if (seg_get_cmdline(cmdline) > 0x00)
        {
            printf( "cmdline = %s\n",cmdline);
            fprintf(fd,"cmdline = %s\n",cmdline);
        }
  
         for( j = -TEXT_REC_LEN ; j < TEXT_REC_LEN ; j+=4)
         {              
             fprintf(fd,"%p: %08x, %08x ,%08x ,%08x\n",&intp[j+0],
                        intp[j+0],intp[j+1],intp[j+2],intp[j+3]);
         }
          
 
        fprintf(fd,"signal %d (%s), address is %p from %p\n",
                sig_num, strsignal(sig_num), info->si_addr,
                (void *)caller_address);
        fprintf(fd,"reg r0-3 = %08x,%08x,%08x,%08x\n",
                (int)uc->uc_mcontext.arm_r0,(int)uc->uc_mcontext.arm_r1,
                (int)uc->uc_mcontext.arm_r2,(int)uc->uc_mcontext.arm_r3);

        fprintf(fd,"reg r4-7 = %08x,%08x,%08x,%08x\n",
                (int)uc->uc_mcontext.arm_r4,(int)uc->uc_mcontext.arm_r5,
                (int)uc->uc_mcontext.arm_r6,(int)uc->uc_mcontext.arm_r7);
    }
#endif
    for( j = -TEXT_REC_LEN ; j < TEXT_REC_LEN ; j+=4)
    {              
        fprintf(stderr,"%p: %08x, %08x ,%08x ,%08x\n",&intp[j+0],
                intp[j+0],intp[j+1],intp[j+2],intp[j+3]);
    }

    fprintf(stderr, "signal %d (%s), address is %p from %p\n",
            sig_num, strsignal(sig_num), info->si_addr,
            (void *)caller_address);
    printf( "reg r0-3 = %08x,%08x,%08x,%08x\n",(int)uc->uc_mcontext.arm_r0,(int)uc->uc_mcontext.arm_r1,
           (int)uc->uc_mcontext.arm_r2,(int)uc->uc_mcontext.arm_r3);
    while ((0 != (int)fp) && ( i < 0x10))
    {
        printf( "fp = %08x,sp = %08x ,lr = %08x ,pc = %08x\n",fp[-3],fp[-2],fp[-1],fp[0]-12);

        printf( "call[%d] by %x ",i,*(unsigned int *)(fp - 1) - 4);
        printf( "with sp[-3,-2,-1,0 ] = %08x, %08x ,%08x ,%08x\n",fp[-7],fp[-6],fp[-5],fp[-4]);
#if RECORD_SEGV_LOG
        if (NULL != fd )
        {
            fprintf(fd,"fp = %08x,sp = %08x ,lr = %08x ,pc = %08x\n",
                    fp[-3],fp[-2],fp[-1],fp[0]-12);
            fprintf(fd,"call[%d] by %x ",i,*(unsigned int *)(fp - 1) - 4);
            fprintf(fd,"with sp[-3,-2,-1,0 ] = %08x, %08x ,%08x ,%08x\n",
                    fp[-7],fp[-6],fp[-5],fp[-4]);

        }
#endif

        i++;
        fp =(unsigned int*)( *(unsigned int *)(fp -3 ));


    }
#if RECORD_SEGV_LOG
    if (NULL != fd )
    {
        printf( "write segv log file ok!\n");
        fclose(fd);
    }
#endif
    exit(EXIT_FAILURE);
}


void reg_seg_fault_signal(void)
{
    struct sigaction sigact;

    sigact.sa_sigaction = crit_err_hdlr;
    sigact.sa_flags = SA_RESTART | SA_SIGINFO;

    if (sigaction(SIGSEGV, &sigact, (struct sigaction *)NULL) != 0)
    {
        printf("error setting signal handler for %d (%s)\n",
               SIGSEGV, strsignal(SIGSEGV));
    }
}
#endif

int test_segv_main(int argc, char *args[])
{
    char *null_ = NULL;
    reg_seg_fault_signal();

    *null_ = 'a';
    return(1);
}