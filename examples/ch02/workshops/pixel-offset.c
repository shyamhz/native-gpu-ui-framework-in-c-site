#include <stddef.h>
#include <stdio.h>

static void trace(size_t stride)
{
    const size_t x = 3;
    const size_t y = 2;
    const size_t pixel_bytes = 4;
    const size_t row_start = y * stride;
    const size_t within_row = x * pixel_bytes;

    printf("stride=%zu row=%zu column=%zu offset=%zu\n",
           stride, row_start, within_row, row_start + within_row);
}

int main(void)
{
    const size_t packed = 320 * 4;
    trace(packed);
    trace(packed + 32);
    trace(packed + 64);
    return 0;
}
