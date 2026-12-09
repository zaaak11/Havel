#include "havel.h"



static int read_value(const char *id, const char *file, const char *key,unsigned long long *out)
{
    char path[PATH_MAX];
    int n = snprintf(path, sizeof path, "%s/%s/%s", HAVEL_CGROUP_DIR, id, file);
    if (check_len(n, sizeof path) == -1)
        return -1;

    FILE *f = fopen(path, "r");
    if (f == NULL)
        return -1;

    char line[128];
    while (fgets(line, sizeof line, f) != NULL) {
        char *v = line;
        if (key != NULL) {
            size_t k = strlen(key);
            if (strncmp(line, key, k) != 0 || line[k] != ' ')
                continue;
            v = line + k + 1;
        }
        if (strncmp(v, "max", 3) == 0) {
            *out = 0;
        } else {
            char *end;
            *out = strtoull(v, &end, 10);
            if (end == v)
                break;
        }
        fclose(f);
        return 0;
    }

    fclose(f);
    errno = EINVAL;
    return -1;
}

int inspect_stats(const char *id, container_stats *out)
{
    if (read_value(id, "memory.current", NULL, &out->mem_current) == -1 ||
        read_value(id, "memory.max", NULL, &out->mem_max) == -1 ||
        read_value(id, "pids.current", NULL, &out->pids_current) == -1 ||
        read_value(id, "pids.max", NULL, &out->pids_max) == -1 ||
        read_value(id, "cpu.stat", "usage_usec", &out->cpu_usec) == -1)
        return -1;
    return 0;
}