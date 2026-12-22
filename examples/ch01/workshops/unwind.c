#include <stdio.h>

static void run(int fail_at)
{
    if (fail_at == 1) {
        puts("session failed");
        return;
    }
    puts("acquire session");
    if (fail_at == 2) {
        puts("window failed");
    } else {
        puts("acquire window");
        puts("ready");
        puts("release window");
    }
    puts("release session");
}

int main(void)
{
    run(1);
    puts("---");
    run(2);
    puts("---");
    run(0);
}
