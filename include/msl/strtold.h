#ifndef _MSL_STRTOLD_H_
#define _MSL_STRTOLD_H_

#ifdef __cplusplus
extern "C" {
#endif

/* MSL_C strtold.c: the scanner behind scanf; ReadProc delivers or takes back one character */
long double __strtold(int max_width, int (*ReadProc)(void*, int, int), void* ReadProcArg, int* chars_scanned, int* overflow);

#ifdef __cplusplus
}
#endif

#endif
