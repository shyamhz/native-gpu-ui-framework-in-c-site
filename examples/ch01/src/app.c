#include "app.h"

#include <stdio.h>

UiAppStatus ui_app_main(UiStartup startup)
{
    if (startup == UI_START_FAIL) {
        puts("startup-failed");
        puts("quit");
        return UI_APP_STARTUP_FAILED;
    }

    puts("ready");
    puts("close");
    puts("quit");
    return UI_APP_OK;
}
