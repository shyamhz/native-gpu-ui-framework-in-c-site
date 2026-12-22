#include <stdio.h>

typedef void (*Notification)(void *context, const int *value);

typedef struct {
    const int *borrowed;
    int copy;
} Record;

static void record_notification(void *context, const int *value)
{
    Record *record = context;
    record->borrowed = value;  /* Deliberate mistake for the comparison. */
    record->copy = *value;
}

static void dispatch(Notification notify, void *context, const int *value)
{
    notify(context, value);
}

int main(void)
{
    Record record = {0};
    int slot = 7;

    dispatch(record_notification, &record, &slot);
    slot = 9;

    /* The slot still exists. The saved address no longer identifies value 7. */
    printf("borrowed slot: %d\n", *record.borrowed);
    printf("copied value: %d\n", record.copy);
    return 0;
}
