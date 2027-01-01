#ifndef _MSL_MEM_FUNCS_H_
#define _MSL_MEM_FUNCS_H_

/* MSL C mem_funcs.h: the word-copy helpers of mem_funcs.c that memmove (mem.c) calls. */

#ifdef __cplusplus
extern "C" {
#endif

void __copy_longs_aligned(void* dst, const void* src, unsigned long n);
void __copy_longs_rev_aligned(void* dst, const void* src, unsigned long n);
void __copy_longs_unaligned(void* dst, const void* src, unsigned long n);
void __copy_longs_rev_unaligned(void* dst, const void* src, unsigned long n);

#ifdef __cplusplus
}
#endif

#endif
