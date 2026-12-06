#include "havel.h"


#define STACK_SIZE (1024 * 1024)
#define STOP_POLLS 30
#define STOP_POLL_US 100000

struct child_args {
    const char *id;
    const char *image;
    char *const *argv;
    int sync_r;
    int sync_w;
};

static int wait_parent(int fd)
{
    char b;
    ssize_t n;

    do
        n = read(fd, &b, 1);
    while (n == -1 && errno == EINTR);

    return n == 1 ? 0 : -1;
}

static int child_main(void *arg)
{
    const struct child_args *a = arg;
    close(a->sync_w);

    if (wait_parent(a->sync_r) == -1)
        _exit(1);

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
    struct child_args args = { c->id, c->image, c->argv, -1, -1 };
    int fds[2];
    void *stack;
    pid_t pid;
    int ret = -1;
    int saved;

    if (fs_prepare_host(c->id, c->image) == -1 ||
        cgroup_setup() == -1 ||
        cgroup_create(c->id, c->ram_limit_mb, c->max_pids) == -1)
        return -1;

    stack = mmap(NULL, STACK_SIZE, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
    if (stack == MAP_FAILED)
        goto out;

    if (pipe2(fds, O_CLOEXEC) == -1) {
        munmap(stack, STACK_SIZE);
        goto out;
    }

    args.sync_r = fds[0];
    args.sync_w = fds[1];
    

    pid = clone(child_main, (char *)stack + STACK_SIZE,
                CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWUTS | SIGCHLD, &args);
    saved = errno;
    munmap(stack,STACK_SIZE);
    close(fds[0]);
    if (pid == -1) {
        close(fds[1]);
        errno = saved;
        goto out;
    }

    if (cgroup_add_pid(c->id, pid) == -1 ||
        state_save(c, pid) == -1 ||
        write(fds[1], "1", 1) != 1) {
        saved = errno;
        close(fds[1]);                 
        waitpid(pid, NULL, 0);          
        errno = saved;
        goto out;
    }
    close(fds[1]);

    ret = wait_child(pid, exit_code);
    if (ret == 0)
        state_finish(c->id, *exit_code);

out:
    saved = errno;
    cgroup_destroy(c->id);
    errno = saved;
    return ret;
}

int container_stop(pid_t pid)
{
    if (kill(pid, SIGTERM) == -1)
        return errno == ESRCH ? 0 : -1;

    for (int i = 0; i < STOP_POLLS; i++) {
        if (kill(pid, 0) == -1 && errno == ESRCH)
            return 0;
        usleep(STOP_POLL_US);
    }
    return (kill(pid, SIGKILL) == -1 && errno != ESRCH) ? -1 : 0;
}
