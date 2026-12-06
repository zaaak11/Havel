#include "havel.h"

//for getopt_long(), optind is a global variable and should have the first non option index
#include <getopt.h>

#define MEM_MAX_MB   1048576      
#define PIDS_MAX     4194304     

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s run [--mem MB] [--pids N] [-d] <id> <image> <cmd> [args...]\n",
            prog);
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


int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "run") == 0)
        return cmd_run(argc, argv);

    usage(argv[0]);
    return 2;
}







