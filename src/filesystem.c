#include "havel.h"


static int make_dir(const char *path){
    if(mkdir(path, 0755) == -1 && errno != EEXIST){
        perror("mkdir");
        return -1;
    }
    return 0;
}


static int create_cdir(const char *id){
    char base[PATH_MAX];
    char upper[PATH_MAX];
    char work[PATH_MAX];
    char merged[PATH_MAX];

    snprintf(base, PATH_MAX , "%s/%s", HAVEL_CONTAINERS_DIR, id);
    snprintf(upper, PATH_MAX , "%s/%s/upper", HAVEL_CONTAINERS_DIR, id);
    snprintf(work, PATH_MAX , "%s/%s/work", HAVEL_CONTAINERS_DIR, id);
    snprintf(merged, PATH_MAX , "%s/%s/merged", HAVEL_CONTAINERS_DIR, id);
    

    if(make_dir(base) != 0 || 
    make_dir(upper) != 0 || 
    make_dir(work) != 0 || 
    make_dir(merged) != 0) {return -1;}
    


    return 0;
}


static int mount_overlayfs(const char *id, const char *image){
    char lower[PATH_MAX];
    char upper[PATH_MAX];
    char work[PATH_MAX];
    char merged[PATH_MAX];
    char overlay_par[PATH_MAX];

    snprintf(lower, PATH_MAX , "%s/%s", HAVEL_IMAGE_DIR, image);
    snprintf(upper, PATH_MAX , "%s/%s/upper", HAVEL_CONTAINERS_DIR, id);
    snprintf(work, PATH_MAX , "%s/%s/work", HAVEL_CONTAINERS_DIR, id);
    snprintf(merged, PATH_MAX , "%s/%s/merged", HAVEL_CONTAINERS_DIR, id);
    snprintf(overlay_par, PATH_MAX, "lowerdir=%s,upperdir=%s,workdir=%s", lower, upper, work);

    if(mount("overlay", merged, "overlay", 0,overlay_par) != 0){
        perror("mount overlayfs");
        return -1;
    }
    return 0;
}


static int pivot_and_isolate(const char *id) {
    char merged[PATH_MAX];
    char old_root[PATH_MAX];

    snprintf(merged, sizeof(merged), "%s/%s/merged", HAVEL_CONTAINERS_DIR, id);
    snprintf(old_root, sizeof(old_root), "%s/%s/merged/old_root", HAVEL_CONTAINERS_DIR, id);

    if (make_dir(old_root) != 0) {
        return -1;
    }

    if (syscall(SYS_pivot_root, merged, old_root) == -1) {
        perror("pivot_root");
        return -1;
    }

    if (chdir("/") == -1) {
        perror("chdir");
        return -1;
    }

    if (umount2("/old_root", MNT_DETACH) == -1) {
        perror("umount2 old_root");
        return -1;
    }

    if (rmdir("/old_root") == -1) {
        perror("rmdir old_root");
        return -1;
    }

    return 0;
}



