#include "havel.h"

static int state_path(char *buf, size_t size, const char *id, const char *name)
{
    return check_len(snprintf(buf, size, "%s/%s/%s",
                              HAVEL_CONTAINERS_DIR, id, name), size);
}

static int write_state(const container_info *i)
{
    char tmp[PATH_MAX], final[PATH_MAX];
    FILE *f;

    if (state_path(tmp, sizeof(tmp), i->id, "state.tmp") == -1 ||
        state_path(final, sizeof(final), i->id, "state") == -1)
        return -1;

    f = fopen(tmp, "w");
    if (!f)
        return -1;
    fprintf(f, "pid=%d\nstatus=%s\nimage=%s\ncommand=%s\nstarted=%lld\nexit_code=%d\n",
            (int)i->pid, i->running ? "running" : "exited", i->image,
            i->command, (long long)i->started, i->exit_code);
    if (fclose(f) == EOF) {             
        unlink(tmp);
        return -1;
    }
    return rename(tmp, final);
}

static int read_state(const char *id, container_info *out)
{
    char path[PATH_MAX], line[256];
    FILE *f;

    memset(out, 0, sizeof(*out));
    snprintf(out->id, sizeof(out->id), "%s", id);
    if (state_path(path, sizeof(path), id, "state") == -1)
        return -1;
    f = fopen(path, "r");
    if (!f)
        return -1;

    while (fgets(line, sizeof(line), f)) {
        char *val = strchr(line, '=');

        if (!val)
            continue;
        *val++ = '\0';
        val[strcspn(val, "\n")] = '\0';

        if (strcmp(line, "pid") == 0)            out->pid = atoi(val);
        else if (strcmp(line, "status") == 0)    out->running = strcmp(val, "running") == 0;
        else if (strcmp(line, "image") == 0)     snprintf(out->image, sizeof(out->image), "%s", val);
        else if (strcmp(line, "command") == 0)   snprintf(out->command, sizeof(out->command), "%s", val);
        else if (strcmp(line, "started") == 0)   out->started = (time_t)atoll(val);
        else if (strcmp(line, "exit_code") == 0) out->exit_code = atoi(val);
    }
    fclose(f);
    return 0;
}

int state_save(const container *c, pid_t pid)
{
    container_info i = {0};

    snprintf(i.id, sizeof(i.id), "%s", c->id);
    snprintf(i.image, sizeof(i.image), "%s", c->image);
    snprintf(i.command, sizeof(i.command), "%s", c->argv[0]);
    i.pid = pid;
    i.started = time(NULL);
    i.running = 1;
    return write_state(&i);
}

int state_finish(const char *id, int exit_code)
{
    container_info i;

    if (read_state(id, &i) == -1)
        return -1;
    i.running = 0;
    i.exit_code = exit_code;
    return write_state(&i);
}

int state_load(const char *id, container_info *out)
{
    if (read_state(id, out) == -1)
        return -1;
    if (out->running && kill(out->pid, 0) == -1 && errno == ESRCH)
        out->running = 0;
    return 0;
}

int state_list(container_info *out, size_t max, size_t *count)
{
    DIR *d = opendir(HAVEL_CONTAINERS_DIR);
    struct dirent *e;

    *count = 0;
    if (!d)
        return errno == ENOENT ? 0 : -1;       

    while ((e = readdir(d)) && *count < max)
        if (e->d_name[0] != '.' && state_load(e->d_name, &out[*count]) == 0)
            (*count)++;
    closedir(d);
    return 0;
}