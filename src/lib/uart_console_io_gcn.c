#include "types.h"
#include "dolphin/os.h"
#include "dolphin/trk.h"
#include "msl/console_io.h"

int __close_console(__file_handle handle) {
    return 0;
}

static BOOL initialized;

int __write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idle_proc) {
    s32 uart_status;
    if ((OSGetConsoleType() & 0x20000000) == 0) {
        uart_status = 0;
        if (initialized == 0) {
            uart_status = InitializeUART(0xE100);
            if (uart_status == 0) {
                initialized = 1;
            }
        }
        if (uart_status != 0) {
            return 1;
        }
        if (WriteUARTN(buffer, *count)) {
            *count = 0;
            return 1;
        }
    }
    __TRK_write_console(handle, buffer, count, idle_proc);
    return 0;
}
