#include "types.h"
#include "msl/critical_regions.h"
#include "msl/__ppc_eabi_init.h"
#include "msl/signal.h"
#include "msl/ExceptionPPC.h"
#include "msl/stdlib.h"

extern void (*_dtors[])(void);
static void (*__atexit_funcs[64])(void);
static int __aborting = 0;
static int __atexit_curr_func = 0;
void (*__stdio_exit)(void) = NULL;
void (*__console_exit)(void) = NULL;

void exit(int code)
{
    void (**dtor)(void);

    if (__aborting == 0) {
        __begin_critical_region(0);
        __end_critical_region(0);
        __destroy_global_chain();
        dtor = _dtors;
        while (*dtor != NULL) {
            (*dtor)();
            dtor++;
        }
        if (__stdio_exit != NULL) {
            __stdio_exit();
            __stdio_exit = NULL;
        }
    }
    __begin_critical_region(0);
    while (__atexit_curr_func > 0) {
        __atexit_funcs[--__atexit_curr_func]();
    }
    __end_critical_region(0);
    __kill_critical_regions();
    if (__console_exit != NULL) {
        __console_exit();
        __console_exit = NULL;
    }
    _ExitProcess();
}

void abort(void)
{
    raise(1);
    __aborting = 1;
    __begin_critical_region(0);
    while (__atexit_curr_func > 0) {
        __atexit_funcs[--__atexit_curr_func]();
    }
    __end_critical_region(0);
    __kill_critical_regions();
    if (__console_exit != NULL) {
        __console_exit();
        __console_exit = NULL;
    }
    _ExitProcess();
}
