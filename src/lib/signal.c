#include "types.h"
#include "msl/critical_regions.h"
#include "msl/stdlib.h"
#include "msl/signal.h"

typedef void (*__signal_func_ptr)(int);

static __signal_func_ptr signal_funcs[6];

int raise(int sig)
{
    __signal_func_ptr handler;

    if (sig < 1 || sig > 6) {
        return -1;
    }
    __begin_critical_region(4);
    handler = signal_funcs[sig - 1];
    if ((u32)handler != 1) {
        signal_funcs[sig - 1] = 0;
    }
    __end_critical_region(4);
    if (handler == (__signal_func_ptr)1 || (handler == 0 && sig == 1)) {
        return 0;
    }
    if (handler == 0) {
        exit(0);
    }
    (*handler)(sig);
    return 0;
}
