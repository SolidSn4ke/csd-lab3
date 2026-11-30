#ifndef CLOCK_APP_H
#define CLOCK_APP_H
// All calls are made only from main, never from interrupt context.
void clock_app_init(void);
void clock_app_process(void);
#endif
