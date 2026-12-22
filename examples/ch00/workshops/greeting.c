#include "greeting.h"

static const char greeting_text[] = "Ledger: separate objects";

const char *ledger_greeting(void)
{
    return greeting_text;
}
