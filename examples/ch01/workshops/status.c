#include <stdio.h>

typedef enum {
    START_READY = 7,
    START_DENIED = 19
} StartupStatus;

static StartupStatus start(int permitted)
{
    puts("checked startup");
    return permitted ? START_READY : START_DENIED;
}

int main(int argc, char **argv)
{
    (void)argv;
    StartupStatus status = start(argc == 1);
    return status == START_READY ? 0 : 1;
}
