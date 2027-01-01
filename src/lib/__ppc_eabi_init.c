#include "types.h"
#include "msl/__ppc_eabi_init.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/os.h"

static void __init_cpp(void);

__declspec(section ".init") asm void __init_hardware(void)
{
    nofralloc
    mfmsr r0
    ori r0, r0, 0x2000 /* MSR_FP */
    mtmsr r0
    mflr r31
    bl __OSPSInit
    bl __OSFPRInit
    bl __OSCacheInit
    mtlr r31
    blr
}

__declspec(section ".init") asm void __flush_cache(void* address, u32 size)
{
    nofralloc
    lis r5, 0xffff
    ori r5, r5, 0xfff1
    and r5, r5, r3
    subf r3, r5, r3
    add r4, r4, r3
@1  dcbst r0, r5
    sync
    icbi r0, r5
    addic r5, r5, 0x8
    subic. r4, r4, 0x8
    bge @1
    isync
    blr
}

void __init_user(void)
{
    __init_cpp();
}


__declspec(section ".ctors") extern void (*_ctors[])(void);

static void __init_cpp(void)
{
    void (**constructor)(void);

    for (constructor = _ctors; *constructor; constructor++) {
        (*constructor)();
    }
}


void _ExitProcess(void)
{
    PPCHalt();
}
