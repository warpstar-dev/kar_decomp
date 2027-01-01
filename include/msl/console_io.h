#ifndef _KAR_MSL_CONSOLE_IO_H_
#define _KAR_MSL_CONSOLE_IO_H_

/* MSL console_io.h: the device functions behind stdin, stdout and stderr (uart_console_io_gcn.c; the TRK pair is mslsupp.c) */

#include "msl/ansi_files.h"

int __read_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idle_proc);
int __write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idle_proc);
int __TRK_write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idle_proc);
int __close_console(__file_handle handle);

#endif
