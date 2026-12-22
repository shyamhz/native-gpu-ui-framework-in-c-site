#include "app.h"
#include "platform.h"

#include <stdbool.h>

typedef struct {
    bool warned_before_discard;
} LedgerState;

static UiCloseDecision handle_event(void *context, UiPlatformEvent event,
                                    UiConsoleWindow *window, const UiWindowOps *ops)
{
    LedgerState *state = context;
    if (event == UI_READY) {
        ops->open_window(window, "Field Ledger");
        return UI_CLOSE_KEEP_OPEN;
    }
    if (state->warned_before_discard) {
        return UI_CLOSE_ACCEPT;
    }

    state->warned_before_discard = true;
    return UI_CLOSE_KEEP_OPEN;
}

UiAppStatus ui_app_main(UiStartup startup)
{
    LedgerState state = { .warned_before_discard = false };
    const UiPlatformClient client = {
        .context = &state,
        .on_event = handle_event,
    };
    return ui_console_run(startup, &client);
}
