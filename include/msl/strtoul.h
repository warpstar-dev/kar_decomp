#ifndef _MSL_STRTOUL_H_
#define _MSL_STRTOUL_H_

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MSL_C strtoul.c: the scanners behind scanf; ReadProc delivers or takes back one character */
u32 __strtoul(int base, int max_width, int (*ReadProc)(void*, int, int), void* ReadProcArg, int* chars_scanned, int* negative, int* overflow);
u64 __strtoull(int base, int max_width, int (*ReadProc)(void*, int, int), void* ReadProcArg, int* chars_scanned, int* negative, int* overflow);

#ifdef __cplusplus
}
#endif

#endif
