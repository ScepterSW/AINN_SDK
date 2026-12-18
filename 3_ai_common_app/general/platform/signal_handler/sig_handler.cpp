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

void sig_handle(int sig)
{
    // printf("\n\n Handling SIGPIPE exceptions \n\n");
}

void sig_handler_init(void)
{
    struct sigaction action;
    action.sa_handler = sig_handle;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigaction(SIGPIPE, &action, NULL);
}

