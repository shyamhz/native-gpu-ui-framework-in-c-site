#include <stdio.h>

typedef struct Provider Provider;

typedef enum { IDLE, PACKET, DONE } PollResult;
typedef enum { READY, CLOSE_REQUEST } EventKind;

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

static int pump(Provider *provider, const EventOps *ops)
{
    int vetoed = 0;
    int window_open = 0;
    for (;;) {
        Event event;
        switch (ops->poll(provider, &event)) {
        case IDLE:
            puts("idle");
            break;
        case PACKET:
            if (event.size != 0) {
                puts("invalid event size");
                return 1;
            }
            switch (event.kind) {
            case READY:
                window_open = 1;
                puts("ready");
                break;
            case CLOSE_REQUEST:
                if (!window_open) {
                    puts("close without a window");
                    return 1;
                }
                if (!vetoed) {
                    vetoed = 1;
                    puts("close vetoed; window still open");
                    break;
                }
                puts("close accepted");
                window_open = 0;
                puts("release window");
                puts("quit");
                return 0;
            default:
                puts("invalid event kind");
                return 1;
            }
            break;
        case DONE:
            puts("provider ended before an accepted close");
            return 1;
        }
    }
}

int main(void)
{
    Provider provider = {0};
    const EventOps normal = {poll_fixture};
    const EventOps malformed = {poll_bad_fixture};

    if (pump(&provider, &normal) != 0) {
        return 1;
    }
    return pump(&provider, &malformed) == 1 ? 0 : 1;
}
