#include <stdio.h>

static void handle(int event)
{
    printf("handled %d\n", event);
}

int main(void)
{
    const int slots[] = {0, 4, 0, 8};
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            puts("idle");
            continue;
        }
        printf("received %d\n", slots[i]);
        handle(slots[i]);
        puts("returned from handler");
    }
    puts("end of script");
}
