#include "platform.h"

#include <stdbool.h>
#include <stdio.h>

struct UiConsoleWindow {
    bool open;
    bool quitting;
};

static void open_window(UiConsoleWindow *window, const char *title)
{
    window->open = true;
    printf("open: %s\n", title);
}

static void close_window(UiConsoleWindow *window)
{
    if (!window->open) return;
    window->open = false;
    puts("release");
}

static void request_quit(UiConsoleWindow *window)
{
    window->quitting = true;
}

static const UiWindowOps window_ops = {
    .open_window = open_window, .close_window = close_window, .request_quit = request_quit,
};

UiAppStatus ui_console_run(UiStartup startup, const UiPlatformClient *client)
{
    if (startup == UI_START_FAIL) {
        puts("startup-failed");
        puts("quit");
        return UI_APP_STARTUP_FAILED;
    }

    UiConsoleWindow window = {0};
    puts("ready");
    client->on_event(client->context, UI_READY, &window, &window_ops);
    for (unsigned int attempt = 0; attempt < 2 && window.open && !window.quitting; ++attempt) {
        puts("close-request");
        UiCloseDecision decision =
            client->on_event(client->context, UI_WINDOW_CLOSE_REQUEST, &window, &window_ops);
        if (decision == UI_CLOSE_ACCEPT) {
            window_ops.close_window(&window);
            window_ops.request_quit(&window);
        } else {
            puts("kept-open");
        }
    }

    // The finite replay still owns teardown if every scripted request was vetoed.
    if (window.open) {
        puts("script ended; provider teardown");
        close_window(&window);
    }
    puts("quit");
    return UI_APP_OK;
}
