#ifndef FIELD_LEDGER_PLATFORM_H
#define FIELD_LEDGER_PLATFORM_H

#include "app.h"

typedef enum {
    UI_CLOSE_KEEP_OPEN,
    UI_CLOSE_ACCEPT
} UiCloseDecision;

typedef enum {
    UI_READY,
    UI_WINDOW_CLOSE_REQUEST
} UiPlatformEvent;

typedef struct UiConsoleWindow UiConsoleWindow;

typedef struct {
    void (*open_window)(UiConsoleWindow *window, const char *title);
    void (*close_window)(UiConsoleWindow *window);
    void (*request_quit)(UiConsoleWindow *window);
} UiWindowOps;

typedef struct {
    void *context;
    UiCloseDecision (*on_event)(void *context, UiPlatformEvent event,
                                UiConsoleWindow *window, const UiWindowOps *ops);
} UiPlatformClient;

UiAppStatus ui_console_run(UiStartup startup, const UiPlatformClient *client);

#endif
