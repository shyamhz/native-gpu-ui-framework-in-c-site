#include <stdio.h>

typedef struct Provider Provider;

typedef enum { IDLE, PACKET, DONE } PollResult;
typedef enum { READY, CLOSE_REQUEST } EventKind;
typedef enum {
    PUMP_RUNNING, PUMP_CLOSED, PUMP_BAD_SIZE, PUMP_BAD_KIND,
    PUMP_BAD_SEQUENCE, PUMP_EXHAUSTED
} PumpResult;

typedef struct {
    EventKind kind;
    unsigned size;
} Event;

typedef PollResult (*Poll)(Provider *provider, Event *event);

typedef struct {
    Poll poll;
} EventOps;

struct Provider {
    unsigned step;
};

static PollResult poll_fixture(Provider *provider, Event *event)
{
    switch (provider->step++) {
    case 0:
        return IDLE;
    case 1:
        *event = (Event){READY, 0};
        return PACKET;
    case 2:
    case 3:
        *event = (Event){CLOSE_REQUEST, 0};
        return PACKET;
    default:
        return DONE;
    }
}

static PollResult poll_bad_fixture(Provider *provider, Event *event)
{
    *event = (Event){READY, 1};
    (void)provider;
    return PACKET;
}

static PollResult poll_unknown_fixture(Provider *provider, Event *event)
{
    *event = (Event){(EventKind)99, 0};
    (void)provider;
    return PACKET;
}

static PumpResult pump(Provider *provider, const EventOps *ops)
{
    int vetoed = 0;
    int window_open = 0;
    PumpResult result = PUMP_RUNNING;
    while (result == PUMP_RUNNING) {
        Event event;
        switch (ops->poll(provider, &event)) {
        case IDLE:
            puts("idle");
            break;
        case PACKET:
            if (event.size != 0) {
                puts("invalid event size");
                result = PUMP_BAD_SIZE;
                break;
            }
            switch (event.kind) {
            case READY:
                window_open = 1;
                puts("ready");
                break;
            case CLOSE_REQUEST:
                if (!window_open) {
                    puts("close without a window");
                    result = PUMP_BAD_SEQUENCE;
                    break;
                }
                if (!vetoed) {
                    vetoed = 1;
                    puts("close vetoed; window still open");
                    break;
                }
                puts("close accepted");
                result = PUMP_CLOSED;
                break;
            default:
                puts("invalid event kind");
                result = PUMP_BAD_KIND;
                break;
            }
            break;
        case DONE:
            puts("provider ended before an accepted close");
            result = PUMP_EXHAUSTED;
            break;
        }
    }
    if (window_open) {
        puts("release window");
    }
    if (result == PUMP_CLOSED) {
        puts("quit");
    }
    return result;
}

int main(void)
{
    Provider provider = {0};
    const EventOps normal = {poll_fixture};
    const EventOps malformed = {poll_bad_fixture};
    const EventOps unknown = {poll_unknown_fixture};

    if (pump(&provider, &normal) != PUMP_CLOSED) {
        return 1;
    }
    if (pump(&provider, &malformed) != PUMP_BAD_SIZE) {
        return 1;
    }
    return pump(&provider, &unknown) == PUMP_BAD_KIND ? 0 : 1;
}
