#include "app.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    UiStartup startup = UI_START_NORMAL;

    if (argc == 2 && strcmp(argv[1], "--fail-startup") == 0) {
        startup = UI_START_FAIL;
    } else if (argc != 1) {
        fputs("usage: ledger [--fail-startup]\n", stderr);
        return 2;
    }

    UiAppStatus status = ui_app_main(startup);
    return status == UI_APP_OK ? 0 : 1;
}
