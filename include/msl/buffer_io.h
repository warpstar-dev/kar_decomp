#ifndef _MSL_BUFFER_IO_H_
#define _MSL_BUFFER_IO_H_

/* MSL_C buffer_io.c (src/lib/buffer_io.c; Melee src/MSL/buffer_io.h). */

#include "types.h"
#include "msl/ansi_files.h"

#ifdef __cplusplus
extern "C" {
#endif

int __flush_buffer(FILE* file, size_t* bytes_flushed);
void __prep_buffer(FILE* file);

#ifdef __cplusplus
}
#endif

#endif
