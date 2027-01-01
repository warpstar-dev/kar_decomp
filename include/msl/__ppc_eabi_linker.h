#ifndef MSL_PPC_EABI_LINKER_H
#define MSL_PPC_EABI_LINKER_H

/* The symbols the linker generates for the startup code (Runtime __ppc_eabi_linker.h). */

#include "types.h"

/* one section to copy from its load address to its run address; a zero size ends the table */
typedef struct __rom_copy_info {
    char* rom;
    char* addr;
    u32 size;
} __rom_copy_info;

/* one section to clear; a zero size ends the table */
typedef struct __bss_init_info {
    char* addr;
    u32 size;
} __bss_init_info;

__declspec(section ".init") extern char _stack_addr[];
__declspec(section ".init") extern char _SDA_BASE_[];
__declspec(section ".init") extern char _SDA2_BASE_[];
__declspec(section ".init") extern __rom_copy_info _rom_copy_info[];
__declspec(section ".init") extern __bss_init_info _bss_init_info[];

#endif
