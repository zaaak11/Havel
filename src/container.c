#include "havel.h"


#define STACK_SIZE (1024 * 1024)

struct child_args {
    const char *id;
    const char *image;
    char *const *argv;
};

static int child_main(void *arg)
{
    const struct child_args *a = arg;

    //close all file descriptors from 3 and up, keeping stdin stdout and stderr
    if (close_range(3, ~0U, 0) == -1) {
        fprintf(stderr, "havel: close file descriptors: %s\n", strerror(errno));
        _exit(1);
    }
    if (sethostname(a->id, strlen(a->id)) == -1) {
        fprintf(stderr, "havel: set host name: %s\n", strerror(errno));
        _exit(1);
    }
    if (fs_enter_container(a->id, a->image) == -1) {
        fprintf(stderr, "havel: enter container: %s\n", strerror(errno));
        _exit(1);
    }

    execvp(a->argv[0], a->argv);
    fprintf(stderr, "havel: exec %s: %s\n", a->argv[0], strerror(errno));
    _exit(127);
}

static int wait_child(pid_t pid, int *exit_code)
{
    int status;

    while (waitpid(pid, &status, 0) == -1)
        if (errno != EINTR)
            return -1;

    if (WIFEXITED(status))
        *exit_code = WEXITSTATUS(status);
    else
        *exit_code = 128 + WTERMSIG(status);
    return 0;
}

int container_run(const container *c, int *exit_code)
{
    struct child_args args = { c->id, c->image, c->argv };
    void *stack;
    pid_t pid;
    int saved;

    if (fs_prepare_host(c->id, c->image) == -1)
        return -1;

    stack = mmap(NULL, STACK_SIZE, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
    if (stack == MAP_FAILED)
        return -1;

    pid = clone(child_main, (char *)stack + STACK_SIZE,
                CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWUTS | SIGCHLD, &args);
    saved = errno;
    munmap(stack, CHILD_STACK_SIZE);
    if (pid == -1) {
        errno = saved;
        return -1;
    }

    return wait_child(pid, exit_code);
}