/* opaque.c */
#include <stdio.h>
#include "counter.h"
int main(void)
{
    Counter *first = counter_get();
    Counter *alias = first;
    printf("%d\n", counter_increment(first));
    printf("%d\n", counter_increment(alias));
}
