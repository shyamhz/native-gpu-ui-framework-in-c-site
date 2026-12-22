#ifndef FIELD_LEDGER_APP_H
#define FIELD_LEDGER_APP_H

typedef enum {
    UI_START_NORMAL,
    UI_START_FAIL
} UiStartup;

typedef enum {
    UI_APP_OK,
    UI_APP_STARTUP_FAILED
} UiAppStatus;

UiAppStatus ui_app_main(UiStartup startup);

#endif
