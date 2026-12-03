
#define _GNU_SOURCE // IS this allowed??

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include <sys/wait.h>
#include <sys/ptrace.h>
#include <signal.h>

void child(void)
{
    sleep(3);
    printf("Executing child function\n");
    printf("Still executing child function\n");
    printf("Child: My PID is %d\n", getpid());
}

pid_t safe_waitpid(pid_t pid, int *status, int options)
{
    pid_t ret;

    for (;;)
    {
        ret = waitpid(pid, status, options);
        if (ret != -1 || errno != EINTR)
            return ret;
    }
}

void parent(int pid){
    int status;
    int sig = 0;
    
    printf("Hi from parentfunc %d\n", getpid());
    
    if (safe_waitpid(pid, &status, 0 ) == -1)
    {
        perror("waitpid");
        return ;
    }
     if (!WIFSTOPPED(status))
        {printf("Parent: Child has _not_ stopped!\n");return ;}

    printf("Parent: Child has stopped!\n");

    while (1){
        if (ptrace(PTRACE_SYSCALL, pid, NULL, (void *)(long)sig) == -1){
            perror("PTRACE_SYSCALL");
            return;
        }

        sig = 0;

        if (safe_waitpid(pid, &status, 0) == -1)
        {
            perror("waitpid");
            return ;
        }

        if (WIFEXITED(status))
        {
            printf("Child exited with %d\n", WEXITSTATUS(status));
            break;
        }
        if (WIFSIGNALED(status))
        {
            printf("Child was killed\n");
            break;
        }
        if (WIFSTOPPED(status))
        {
            // this is the interrupt signal in the kernal (see when a systamcall is put in rax)
            if (WSTOPSIG(status) == (SIGTRAP | 0x80))
            {
                printf("in parent: syscall detected\n");
            }
            else if ((unsigned int)status >> 16 == 0) // see footnotes
            {
                sig = WSTOPSIG(status);
                printf("parent: signal stop: %d\n", sig);
            }
        }
    }
    return ;
}

int main()
{
    pid_t pid = fork();

    if (pid == 0)
    {
        printf("Hi, I am child my id is %d\n", getpid());
        child();
        strerror(errno);
        return (42);
    }

    if (ptrace(PTRACE_SEIZE, pid, NULL, (void *)PTRACE_O_TRACESYSGOOD) == -1)
    {
        perror("PTRACE_SEIZE");
        return 1;
    }
    if (ptrace(PTRACE_INTERRUPT, pid, NULL, NULL) == -1)
    {
        perror("PTRACE_INTERRUPT");
        return 1;
    }

    parent(pid);
    return (0);
}


//                  FOOTNOTES
// the upper bits can contain a special tracing event, 
// such as PTRACE_EVENT_EXEC or PTRACE_EVENT_STOP.
// unsigned? Because right-shifting an unsigned integer 
// guarantees that the newly introduced bits are zero. 
// Right-shifting a negative signed integer can behave differently.