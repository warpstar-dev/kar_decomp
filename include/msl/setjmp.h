#ifndef MSL_SETJMP_H
#define MSL_SETJMP_H

/* Runtime/Gecko_setjmp.c (src/lib/Gecko_setjmp.c). mwcc recognises calls by the name __setjmp (refs/mwcc TOC.c
 * TOC_IsSetjmp) and generates the calling function differently around them, so callers use this name. */
typedef int jmp_buf[100]; /* 0x190 bytes */

int __setjmp(void* env);
void __longjmp(void* env, int val);

#endif
