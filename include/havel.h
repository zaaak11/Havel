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
#include <time.h>
#include <dirent.h>
#include <ftw.h>


//for verification
#define HAVEL_NAME_MAX 64
#define PS_MAX 128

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


typedef struct {
    char id[HAVEL_NAME_MAX];
    char image[HAVEL_NAME_MAX];
    char command[128];
    pid_t pid;
    time_t started;
    int exit_code;
    int running;
} container_info;


typedef struct {
    unsigned long long mem_current;
    unsigned long long mem_max;       
    unsigned long long pids_current;
    unsigned long long pids_max;      
    unsigned long long cpu_usec;      
} container_stats;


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
int fs_remove(const char *id);

//container
//int *exit_code is for the exit code that have been produced from inside the container
int container_run(const container *c, int *exit_code);
int container_stop(pid_t pid);


//cgroup:
int cgroup_setup(void);
int cgroup_create(const char *id, int ram_limit_mb, int max_pids);
int cgroup_add_pid(const char *id, pid_t pid);
int cgroup_destroy(const char *id);

//state:
int state_save(const container *c, pid_t pid);
int state_finish(const char *id, int exit_code);
int state_load(const char *id, container_info *out);
int state_list(container_info *out, size_t max, size_t *count);

//inspect
int inspect_stats(const char *id, container_stats *out);






#endif