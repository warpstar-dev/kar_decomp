#include "msl/ansi_files.h"
extern void (*__stdio_exit)(void);

void __stdio_atexit__sinit_AILoader_cpp(void) {
    __stdio_exit = __close_all;
}
