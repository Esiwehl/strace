
#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>

#include <sys/wait.h>
#include <sys/ptrace.h>
#include <signal.h>

#define CONF_CHAR 'A'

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

ssize_t safe_read(int fd, void *buf, size_t count)
{
    ssize_t ret;

    for (;;)
    {
        ret = read(fd, buf, count);
        if (ret != -1 || errno != EINTR)
            return ret;
    }
}

ssize_t safe_write(int fd, const void *buf, size_t count)
{
    ssize_t ret;

    for (;;)
    {
        ret = write(fd, buf, count);
        if (ret != -1 || errno != EINTR)
            return ret;
    }
}

void abort_child(pid_t pid, int write_fd)
{
    int status;
    pid_t ret;

    if (pid > 0)
    {
        if (kill(pid, SIGKILL) == -1 && errno != ESRCH)
            perror("kill");
    }

    if (write_fd >= 0)
        close(write_fd);

    for (;;)
    {
        ret = safe_waitpid(pid, &status, 0);

        if (ret == -1)
        {
            if (errno != ECHILD)
                perror("waitpid");
            break;
        }

        if (WIFEXITED(status) || WIFSIGNALED(status))
            break;
    }
}

void child(int fd[2], char **argv, char **envp)
{
    char c;
    ssize_t read_bytes;

    fprintf(stderr, "Child: PID %d\n", getpid());

    close(fd[1]);

    read_bytes = safe_read(fd[0], &c, 1);
    close(fd[0]);

    if (read_bytes == -1)
    {
        perror("read");
        _exit(EXIT_FAILURE);
    }

    if (read_bytes != 1 || c != CONF_CHAR)
    {
        fprintf(stderr, "Child: initialization aborted\n");
        _exit(EXIT_FAILURE);
    }

    fprintf(stderr, "Child: executing %s\n", argv[1]);

    execve(argv[1], &argv[1], envp);

    perror("execve");
    _exit(EXIT_FAILURE);
}

/*
 * Confirm that the child has stopped, release it from
 * the synchronization pipe and begin tracing.
 */

int parent(pid_t pid, int fd[2])
{
    int status;
    int sig = 0;
    char ready = CONF_CHAR;

    fprintf(stderr, "Parent: PID %d\n", getpid());

    if (safe_waitpid(pid, &status, 0) == -1)
    {
        int error = errno;

        perror("waitpid");
        abort_child(error == ECHILD ? -1 : pid, fd[1]);
        return EXIT_FAILURE;
    }

    if (!WIFSTOPPED(status))
    {
        fprintf(stderr, "Parent: child did not stop\n");

        if (WIFEXITED(status) || WIFSIGNALED(status))
            close(fd[1]);
        else
            abort_child(pid, fd[1]);

        return EXIT_FAILURE;
    }

    if (safe_write(fd[1], &ready, 1) != 1)
    {
        perror("write");
        abort_child(pid, fd[1]);
        return EXIT_FAILURE;
    }

    close(fd[1]);
    fd[1] = -1;

    while (1)
    {
        if (ptrace(PTRACE_SYSCALL, pid, NULL,
                   (void *)(long)sig) == -1)
        {
            perror("PTRACE_SYSCALL");
            abort_child(pid, fd[1]);
            return EXIT_FAILURE;
        }

        sig = 0;

        if (safe_waitpid(pid, &status, 0) == -1)
        {
            int error = errno;

            perror("waitpid");
            abort_child(error == ECHILD ? -1 : pid, fd[1]);
            return EXIT_FAILURE;
        }

        if (WIFEXITED(status))
        {
            fprintf(stderr, "Child exited with %d\n",
                    WEXITSTATUS(status));
            return WEXITSTATUS(status);
        }

        if (WIFSIGNALED(status))
        {
            fprintf(stderr, "Child was killed by signal %d\n",
                    WTERMSIG(status));
            return 128 + WTERMSIG(status);
        }

        if (WIFSTOPPED(status))
        {
            int stop_sig = WSTOPSIG(status);
            unsigned int event = (unsigned int)status >> 16;

            if (stop_sig == (SIGTRAP | 0x80)) // see footnotes
            {
                fprintf(stderr, "Parent: syscall detected\n");
            }
            else if (event == 0)
            {
                sig = stop_sig;
                fprintf(stderr, "Parent: signal stop: %d\n", sig);
            }
        }
    }
}

int main(int argc, char **argv, char **envp)
{
    int fd[2];
    pid_t pid;
    int ret;

    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s PROG [ARGS...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (pipe(fd) == -1)
    {
        perror("pipe");
        return EXIT_FAILURE;
    }

    pid = fork();

    if (pid == -1)
    {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        return EXIT_FAILURE;
    }

    if (pid == 0)
    {
        child(fd, argv, envp);
        _exit(EXIT_FAILURE);
    }

    close(fd[0]);

    /*
     * Ignore SIGPIPE in the tracer so a failed pipe write
     * returns EPIPE instead of terminating the tracer.
     */
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
    {
        perror("signal");
        abort_child(pid, fd[1]);
        return EXIT_FAILURE;
    }

    if (ptrace(PTRACE_SEIZE, pid, NULL, (void *)PTRACE_O_TRACESYSGOOD) == -1)
    {
        perror("PTRACE_SEIZE");
        abort_child(pid, fd[1]);
        return EXIT_FAILURE;
    }

    if (ptrace(PTRACE_INTERRUPT, pid, NULL, NULL) == -1)
    {
        perror("PTRACE_INTERRUPT");
        abort_child(pid, fd[1]);
        return EXIT_FAILURE;
    }

    ret = parent(pid, fd);

    return ret;
}

//                  FOOTNOTES
// the upper bits can contain a special tracing event, 
// such as PTRACE_EVENT_EXEC or PTRACE_EVENT_STOP.
// unsigned? Because right-shifting an unsigned integer 
// guarantees that the newly introduced bits are zero. 
// Right-shifting a negative signed integer can behave differently.