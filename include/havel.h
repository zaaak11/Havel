#ifndef HAVEL_H
#define HAVEL_H


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <fcntl.h>
#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <limits.h>
#include <signal.h>
#include <sys/mman.h>
#include <ctype.h>


//for verification
#define HAVEL_NAME_MAX 64

//for containers setup
#define HAVEL_ROOT_DIR "/var/lib/havel"
#define HAVEL_IMAGE_DIR "/var/lib/havel/images"
#define HAVEL_CONTAINERS_DIR "/var/lib/havel/containers"

//for cgroup setup
#define HAVEL_CGROUP_ROOT "/sys/fs/cgroup"
#define HAVEL_CGROUP_DIR  "/sys/fs/cgroup/havel"
#define CONTROLLERS "+cpu +memory +pids"
#define DESTROY_RETRIES  50
#define DESTROY_WAIT_US  10000



typedef struct {
    char id[HAVEL_NAME_MAX];
    char image[HAVEL_NAME_MAX];
    pid_t host_pid;
    int ram_limit_mb;
    int max_pids;
    int detach;
    char **argv;
}container;

//functions:

//shared: 
static inline int check_len(int written, size_t size)
{
    if (written < 0 || (size_t)written >= size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
} 

//filesystem 
int fs_prepare_host(const char *id, const char *image);
int fs_enter_container(const char *id, const char *image);

//container
//int *exit_code is for the exit code that have been produced from inside the container
int container_run(const container *c, int *exit_code);


//cgroup:
int cgroup_setup(void);
int cgroup_create(const char *id, int ram_limit_mb, int max_pids);
int cgroup_add_pid(const char *id, pid_t pid);
int cgroup_destroy(const char *id);





#endif