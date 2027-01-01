/* mslsupp.c: TRK_MINNOW_DOLPHIN/mslsupp.c (__TRK_write_console, __read_console) */
#include "types.h"
#include "dolphin/trk.h"
#include "msl/console_io.h"

int __read_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idle_proc) {
    u32 r;
    u8 result;

    if (GetUseSerialIO() == 0) {
        return 1;
    }
    if (GetTRKConnected() == 0) {
        return 1;
    }
    r = *count;
    result = TRKAccessFile(0xD1, 0, &r, buffer);
    *count = r;
    switch (result) {
    case 0:
        return 0;
    case 1:
        break;
    case 2:
        return 2;
    }
    return 1;
}

int __TRK_write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idle_proc) {
    u32 r;
    u8 result;

    if (GetUseSerialIO() == 0) {
        return 1;
    }
    if (GetTRKConnected() == 0) {
        return 1;
    }
    r = *count;
    result = TRKAccessFile(0xD0, 1, &r, buffer);
    *count = r;
    switch (result) {
    case 0:
        return 0;
    case 1:
        break;
    case 2:
        return 2;
    }
    return 1;
}
