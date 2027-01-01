#ifndef _MSL___PPC_EABI_INIT_H_
#define _MSL___PPC_EABI_INIT_H_

/* Metrowerks runtime __ppc_eabi_init.c: what __start.c calls before main, and what exit ends in. */

#ifdef __cplusplus
extern "C" {
#endif

void __init_hardware(void);
void __flush_cache(void* address, u32 size);
void __init_user(void);
void _ExitProcess(void);

#ifdef __cplusplus
}
#endif

#endif
