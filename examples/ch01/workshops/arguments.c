#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc == 1) {
        puts("normal");
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--trace") == 0) {
        puts("trace");
        return 0;
    }
    fputs("usage: arguments [--trace]\n", stderr);
    return 2;
}
