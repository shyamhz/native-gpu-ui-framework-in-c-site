#include <stdio.h>

typedef void (*Handler)(void *, int);

static void add(void *context, int amount)
{
    int *total = context;
    *total += amount;
}

int main(void)
{
    int first = 10;
    int second = 20;
    Handler handle = add;
    handle(&first, 2);
    handle(&second, 3);
    printf("%d %d\n", first, second);
}
