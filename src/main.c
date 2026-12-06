#include "havel.h"

//for getopt_long(), optind is a global variable and should have the first non option index
#include <getopt.h>

#define MEM_MAX_MB   1048576      
#define PIDS_MAX     4194304     

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s run [--mem MB] [--pids N] [-d] <id> <image> <cmd> [args...]\n"
            "       %s ps\n"
            "       %s stop <id>\n"
            "       %s rm <id>\n",
            prog, prog, prog, prog);
}

static int valid_name(const char *s)
{
    size_t len = strlen(s);

    if (len == 0 || len >= HAVEL_NAME_MAX)
        return 0;
    if (!isalnum((unsigned char)s[0]))
        return 0;
    for (size_t i = 1; i < len; i++) {
        unsigned char ch = (unsigned char)s[i];
        if (!isalnum(ch) && ch != '_' && ch != '-')
            return 0;
    }
    return 1;
}

static int parse_int(const char *s, int min, int max, int *out)
{
    char *end;
    long v;

    errno = 0;
    
    v = strtol(s, &end, 10);

    if (end == s || *end != '\0' || errno != 0 || v < min || v > max)
        return -1;

    *out = (int)v;

    return 0;
}

static int cmd_run(int argc, char **argv)
{
    static const struct option long_opts[] = {
        { "mem",    required_argument, NULL, 'm' },
        { "pids",   required_argument, NULL, 'p' },
        { "detach", no_argument,       NULL, 'd' },
        { NULL, 0, NULL, 0 }
    };
    container c = {0};
    int opt, code;
    optind = 2;

    while ((opt = getopt_long(argc, argv, "+d", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'm':
            if (parse_int(optarg, 1, MEM_MAX_MB, &c.ram_limit_mb) == -1) {
                fprintf(stderr, "havel: invalid --mem value '%s'\n", optarg);
                return 2;
            }
            break;
        case 'p':
            if (parse_int(optarg, 1, PIDS_MAX, &c.max_pids) == -1) {
                fprintf(stderr, "havel: invalid --pids value '%s'\n", optarg);
                return 2;
            }
            break;
        case 'd':
            c.detach = 1;
            break;
        default:                                 
            usage(argv[0]);
            return 2;
        }
    }


    if (optind + 2 >= argc) {
        usage(argv[0]);
        return 2;
    }
    if (!valid_name(argv[optind])) {
        fprintf(stderr, "havel: invalid container id '%s'\n", argv[optind]);
        return 2;
    }
    if (!valid_name(argv[optind + 1])) {
        fprintf(stderr, "havel: invalid image name '%s'\n", argv[optind + 1]);
        return 2;
    }

    snprintf(c.id, sizeof(c.id), "%s", argv[optind]);
    snprintf(c.image, sizeof(c.image), "%s", argv[optind + 1]);
    c.argv = &argv[optind + 2];

    if (container_run(&c, &code) == -1) {
        fprintf(stderr, "havel: %s\n", strerror(errno));
        return 1;
    }
    return code;
}



static int cmd_ps(void)
{
    container_info list[PS_MAX];
    size_t n;

    if (state_list(list, PS_MAX, &n) == -1) {
        fprintf(stderr, "havel: %s\n", strerror(errno));
        return 1;
    }
    printf("%-16s %-10s %-8s %-14s %s\n", "ID", "IMAGE", "PID", "STATUS", "COMMAND");
    for (size_t i = 0; i < n; i++) {
        char status[24];

        if (list[i].running)
            snprintf(status, sizeof(status), "running");
        else
            snprintf(status, sizeof(status), "exited (%d)", list[i].exit_code);
        printf("%-16s %-10s %-8d %-14s %s\n", list[i].id, list[i].image,
               (int)list[i].pid, status, list[i].command);
    }
    return 0;
}

static int cmd_inspect(int argc, char **argv)
{
    if (argc != 3 || !valid_name(argv[2])) {
        usage(argv[0]);
        return 2;
    }

    container_info info;
    if (state_load(argv[2], &info) == -1) {
        fprintf(stderr, "havel: no such container: %s\n", argv[2]);
        return 1;
    }
    if (!info.running) {
        fprintf(stderr, "havel: container is not running: %s\n", argv[2]);
        return 1;
    }

    container_stats st;
    if (inspect_stats(info.id, &st) == -1) {
        perror("havel: inspect");
        return 1;
    }

    printf("container %s (host pid %d)\n", info.id, (int)info.pid);

    printf("memory: %.1f MiB", st.mem_current / 1048576.0);
    if (st.mem_max)
        printf(" / %llu MiB\n", st.mem_max >> 20);
    else
        printf(" / unlimited\n");

    printf("pids:   %llu", st.pids_current);
    if (st.pids_max)
        printf(" / %llu\n", st.pids_max);
    else
        printf(" / unlimited\n");

    printf("cpu:    %.2f s total\n", st.cpu_usec / 1e6);
    return 0;
}

static int cmd_stop(int argc, char **argv)
{
    container_info info;

    if (argc != 3 || !valid_name(argv[2])) {
        usage(argv[0]);
        return 2;
    }
    if (state_load(argv[2], &info) == -1) {
        fprintf(stderr, "havel: no such container '%s'\n", argv[2]);
        return 1;
    }
    if (!info.running) {
        fprintf(stderr, "havel: '%s' is not running\n", argv[2]);
        return 1;
    }
    if (container_stop(info.pid) == -1) {
        fprintf(stderr, "havel: stop: %s\n", strerror(errno));
        return 1;
    }
    return 0;
}

static int cmd_rm(int argc, char **argv)
{
    container_info info;

    if (argc != 3 || !valid_name(argv[2])) {
        usage(argv[0]);
        return 2;
    }
    if (state_load(argv[2], &info) == 0 && info.running) {
        fprintf(stderr, "havel: '%s' is running, stop it first\n", argv[2]);
        return 1;
    }
    if (fs_remove(argv[2]) == -1) {
        fprintf(stderr, "havel: rm '%s': %s\n", argv[2], strerror(errno));
        return 1;
    }
    return 0;
}


int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "run") == 0) return cmd_run(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "ps") == 0) return cmd_ps();
    if (argc >= 2 && strcmp(argv[1], "inspect") == 0) return cmd_inspect(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "stop") == 0) return cmd_stop(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "rm") == 0) return cmd_rm(argc, argv);


    usage(argv[0]);
    return 2;
}







