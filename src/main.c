#include "havel.h"

int main(int argc, char **argv)
{
    container c = {0};
    int code;

    if (argc < 3) {
        fprintf(stderr, "usage: %s <id> <cmd> [args...]\n", argv[0]);
        return 2;
    }

    snprintf(c.id, sizeof(c.id), "%s", argv[1]);
    snprintf(c.image, sizeof(c.image), "alpine");
    c.argv = &argv[2];

    if (container_run(&c, &code) == -1) {
        fprintf(stderr, "havel: %s\n", strerror(errno));
        return 1;
    }
    return code;
}