/* counter.h */
typedef struct Counter Counter;
Counter *counter_get(void);
int counter_increment(Counter *counter);
