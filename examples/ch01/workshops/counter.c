/* counter.c */
#include "counter.h"
struct Counter { int value; };
static Counter singleton;
Counter *counter_get(void) { return &singleton; }
int counter_increment(Counter *counter) { return ++counter->value; }
