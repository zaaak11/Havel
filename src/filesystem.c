#include "havel.h"
#define MOUNT_DATA_MAX 4096

typedef struct {
    char container_dir[PATH_MAX];
    char lower_dir[PATH_MAX];
    char upper_dir[PATH_MAX];
    char work_dir[PATH_MAX];
    char merged_dir[PATH_MAX];
    char old_root_dir[PATH_MAX];
} fs_paths;

//host side



static int build_paths(const char *id, const char *image, fs_paths *p)
{
    if (check_len(snprintf(p->container_dir, sizeof(p->container_dir),
                           "%s/%s", HAVEL_CONTAINERS_DIR, id),
                  sizeof(p->container_dir)) == -1 ||
        check_len(snprintf(p->lower_dir, sizeof(p->lower_dir),
                           "%s/%s", HAVEL_IMAGE_DIR, image),
                  sizeof(p->lower_dir)) == -1 ||
        check_len(snprintf(p->upper_dir, sizeof(p->upper_dir),
                           "%s/upper", p->container_dir),
                  sizeof(p->upper_dir)) == -1 ||
        check_len(snprintf(p->work_dir, sizeof(p->work_dir),
                           "%s/work", p->container_dir),
                  sizeof(p->work_dir)) == -1 ||
        check_len(snprintf(p->merged_dir, sizeof(p->merged_dir),
                           "%s/merged", p->container_dir),
                  sizeof(p->merged_dir)) == -1 ||
        check_len(snprintf(p->old_root_dir, sizeof(p->old_root_dir),
                           "%s/old_root", p->merged_dir),
                  sizeof(p->old_root_dir)) == -1) {
        return -1;
    }
    return 0;
}

static int check_dir(const char *path)
{
    struct stat st;

    if (stat(path, &st) == -1)
        return -1;
    if (!S_ISDIR(st.st_mode)) {
        errno = ENOTDIR;
        return -1;
    }
    return 0;
}

static int ensure_dir(const char *path)
{
    if (mkdir(path, 0700) == -1 && errno != EEXIST)
        return -1;
    return check_dir(path);
}

int fs_prepare_host(const char *id, const char *image)
{
    fs_paths p;

    if (build_paths(id, image, &p) == -1 ||
        check_dir(p.lower_dir) == -1 ||
        ensure_dir(HAVEL_CONTAINERS_DIR) == -1 ||
        mkdir(p.container_dir, 0700) == -1 ||
        mkdir(p.upper_dir, 0755) == -1 ||
        mkdir(p.work_dir, 0700) == -1 ||
        mkdir(p.merged_dir, 0755) == -1) {
        return -1;
    }
    return 0;
}


//child process side

static int private_mounts(void)
{
    return mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL);
}

static int mount_overlayfs(const fs_paths *p)
{
    char opts[MOUNT_DATA_MAX];

    if (check_len(snprintf(opts, sizeof(opts),
                           "lowerdir=%s,upperdir=%s,workdir=%s",
                           p->lower_dir, p->upper_dir, p->work_dir),
                  sizeof(opts)) == -1)
        return -1;

    return mount("overlay", p->merged_dir, "overlay", 0, opts);
}

static int isolate_container(const fs_paths *p)
{
    if (mkdir(p->old_root_dir, 0700) == -1 ||
        syscall(SYS_pivot_root, p->merged_dir, p->old_root_dir) == -1 ||
        chdir("/") == -1 ||
        umount2("/old_root", MNT_DETACH) == -1 ||
        rmdir("/old_root") == -1)
        return -1;
    return 0;
}

static int mount_procfs(void)
{
    return mount("proc", "/proc", "proc",
                 MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
}

int fs_enter_container(const char *id, const char *image)
{
    fs_paths p;

    if (build_paths(id, image, &p) == -1 ||
        private_mounts() == -1 ||
        mount_overlayfs(&p) == -1 ||
        isolate_container(&p) == -1 ||
        mount_procfs() == -1)
        return -1;
    return 0;
}


static int remove_entry(const char *path, const struct stat *sb,
                        int type, struct FTW *ftw)
{
    (void)sb; (void)type; (void)ftw;
    return remove(path);                /* unlink for files, rmdir for dirs */
}

int fs_remove(const char *id)
{
    fs_paths p;

    if (build_paths(id, "x", &p) == -1)
        return -1;
    return nftw(p.container_dir, remove_entry, 16, FTW_DEPTH | FTW_PHYS);
}