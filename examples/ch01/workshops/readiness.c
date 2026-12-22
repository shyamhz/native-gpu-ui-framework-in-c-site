#include <stdio.h>

int main(void)
{
    int permitted = 1;
    puts("entered");
    if (!permitted) {
        puts("startup-failed");
        return 1;
    }
    puts("ready");
    puts("shutdown");
    return 0;
}
