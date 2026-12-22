#include <stdio.h>

typedef struct {
    int (*read)(const int *);
} Operations;

static int direct(const int *value) { return *value; }
static int doubled(const int *value) { return 2 * *value; }

static void consume(const Operations *ops, const int *context)
{
    printf("%d\n", ops->read(context));
}

int main(void)
{
    const int sample = 7;
    const Operations normal = {direct};
    const Operations scaled = {doubled};
    consume(&normal, &sample);
    consume(&scaled, &sample);
}
