#include <stdio.h>

typedef struct {
    int session_open;
    int attaching;
    int first_notice_seen;
} Owner;

typedef void (*Notice)(void *context);

static void on_attach(void *context)
{
    Owner *owner = context;
    owner->first_notice_seen = owner->session_open && owner->attaching;
    puts(owner->first_notice_seen ? "callback saw attaching" : "callback saw incomplete state");
}

static int attach_window(Notice notice, void *context, int fail)
{
    notice(context);
    return !fail;
}

static int run_startup(int fail)
{
    Owner owner = {0};
    owner.session_open = 1;
    puts("acquire session");

    owner.attaching = 1;
    puts("before attach");
    int attached = attach_window(on_attach, &owner, fail);
    puts("after attach");
    owner.attaching = 0;
    if (attached) {
        puts("acquire window");
        puts("ready");
        puts("release window");
    } else {
        puts("attach failed");
    }
    owner.session_open = 0;
    puts("release session");
    return attached == !fail && owner.first_notice_seen;
}

int main(void)
{
    int success = run_startup(0);
    puts("---");
    int failure_checked = run_startup(1);
    return success && failure_checked ? 0 : 1;
}
