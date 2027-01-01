#ifndef _MSL_STDLIB_H_
#define _MSL_STDLIB_H_

/* MSL_C stdlib (abort_exit.c, alloc.c). */

#include "types.h"
#include "msl/stddef.h"

#ifdef __cplusplus
extern "C" {
#endif

void abort(void);
void free(void* ptr);

void exit(int code);
int abs(int n);

/* mbstring.c (mbtowc), the definition's form */
int mbtowc(wchar_t* pwc, const char* s, size_t n);
/* GCN_mem_alloc.c: the pool allocator's OS hook (alloc.c's free_all / deallocate) */
void __sys_free(void* ptr);

/* bsearch.c (bsearch), the definition's form (size_t = unsigned long). */
size_t wcstombs(char* s, const wchar_t* pwcs, size_t n);
void* bsearch(const void* key, const void* base, unsigned long num, unsigned long size, int (*compare)(const void*, const void*));

#ifdef __cplusplus
}
#endif

#endif
