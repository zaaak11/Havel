#include "havel.h"

typedef struct {
    char container_dir[PATH_MAX];
    char lower_dir[PATH_MAX];
    char upper_dir[PATH_MAX];
    char work_dir[PATH_MAX];
    char merged_dir[PATH_MAX];
    char old_root_dir[PATH_MAX];
} fs_paths;

static int check_len(int written, size_t size)
{
    if (written < 0 || (size_t)written >= size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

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
        mkdir(p.upper_dir, 0700) == -1 ||
        mkdir(p.work_dir, 0700) == -1 ||
        mkdir(p.merged_dir, 0700) == -1) {
        return -1;
    }
    return 0;
}