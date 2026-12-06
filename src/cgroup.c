#include "havel.h"


static int write_file(const char *path, const char *value)
{
    size_t len = strlen(value);
    ssize_t n;
    int fd, saved;

    fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd == -1)
        return -1;

    n = write(fd, value, len);
    saved = errno;
    close(fd);

    if (n != (ssize_t)len) {
        errno = (n < 0) ? saved : EIO;
        return -1;
    }
    return 0;
}


static int cg_path(char *buf, size_t size, const char *id, const char *file){
    int n;

    if (file)
        n = snprintf(buf, size, "%s/%s/%s", HAVEL_CGROUP_DIR, id, file);
    else
        n = snprintf(buf, size, "%s/%s", HAVEL_CGROUP_DIR, id);
    return check_len(n, size);
}


static int cg_write(const char *id, const char *file, const char *value)
{
    char path[PATH_MAX];

    if (cg_path(path, sizeof(path), id, file) == -1)
        return -1;
    return write_file(path, value);
}


int cgroup_setup(void)
{
    if (mkdir(HAVEL_CGROUP_DIR, 0755) == -1 && errno != EEXIST)
        return -1;
    if (write_file(HAVEL_CGROUP_ROOT "/cgroup.subtree_control", CONTROLLERS) == -1 ||
        write_file(HAVEL_CGROUP_DIR "/cgroup.subtree_control", CONTROLLERS) == -1)
        return -1;
    return 0;
}


int cgroup_create(const char *id, int ram_limit_mb, int max_pids)
{
    char dir[PATH_MAX];
    char val[32];

    if (cg_path(dir, sizeof(dir), id, NULL) == -1 || mkdir(dir, 0755) == -1)
        return -1;

    if (ram_limit_mb > 0) {
        snprintf(val, sizeof(val), "%llu",
                 (unsigned long long)ram_limit_mb * 1024 * 1024);
        if (cg_write(id, "memory.max", val) == -1)
            goto fail;
        if (cg_write(id, "memory.swap.max", "0") == -1 && errno != ENOENT)
            goto fail;
    }
    if (max_pids > 0) {
        snprintf(val, sizeof(val), "%d", max_pids);
        if (cg_write(id, "pids.max", val) == -1)
            goto fail;
    }
    return 0;

fail:
    {
        int saved = errno;
        rmdir(dir);
        errno = saved;
    }
    return -1;
}

int cgroup_add_pid(const char *id, pid_t pid)
{
    char val[32];

    snprintf(val, sizeof(val), "%d", (int)pid);
    return cg_write(id, "cgroup.procs", val);
}

int cgroup_destroy(const char *id)
{
    char dir[PATH_MAX];

    if (cg_path(dir, sizeof(dir), id, NULL) == -1)
        return -1;

    for (int i = 0; i < DESTROY_RETRIES; i++) {
        if (rmdir(dir) == 0)
            return 0;
        if (errno != EBUSY)
            return -1;
        usleep(DESTROY_WAIT_US);
    }
    errno = EBUSY;
    return -1;
}