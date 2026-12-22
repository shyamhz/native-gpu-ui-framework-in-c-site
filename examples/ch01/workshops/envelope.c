#include <stddef.h>
#include <stdio.h>

enum { VALUE = 1 };

typedef struct {
    int kind;
    size_t size;
    int value;
} Event;

static void inspect(const Event *event)
{
    if (event->kind != VALUE) {
        puts("unknown tag");
    } else if (event->size != sizeof(int)) {
        puts("wrong payload size");
    } else {
        printf("value %d\n", event->value);
    }
}

int main(void)
{
    const Event valid = {VALUE, sizeof(int), 7};
    const Event short_claim = {VALUE, sizeof(int) - 1, 7};
    const Event unknown = {99, sizeof(int), 7};
    inspect(&valid);
    inspect(&short_claim);
    inspect(&unknown);
}
