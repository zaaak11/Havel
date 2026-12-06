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

#define HAVEL_NAME_MAX 64


#define HAVEL_ROOT_DIR "/var/lib/havel"
#define HAVEL_IMAGE_DIR "/var/lib/havel/images"
#define HAVEL_CONTAINERS_DIR "/var/lib/havel/containers"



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






#endif