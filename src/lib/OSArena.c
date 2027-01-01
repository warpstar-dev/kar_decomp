#include "types.h"
#include "dolphin/os.h"

static void* __OSArenaHi;
static void* __OSArenaLo = (void*)-1;

void* OSGetArenaHi(void) {
    return __OSArenaHi;
}

void* OSGetArenaLo(void) {
    return __OSArenaLo;
}

void OSSetArenaHi(void* newHi) {
    __OSArenaHi = newHi;
}

void OSSetArenaLo(void* newLo) {
    __OSArenaLo = newLo;
}

#define ROUND(n, a) (((u32)(n) + (a) - 1) & ~((a) - 1))

void* OSAllocFromArenaLo(u32 size, u32 align) {
    void* ptr;
    u8* arenaLo;
    ptr = __OSArenaLo;
    arenaLo = ptr = (void*)ROUND(ptr, align);
    arenaLo += size;
    arenaLo = (u8*)ROUND(arenaLo, align);
    __OSArenaLo = arenaLo;
    return ptr;
}

#define TRUNC(n, a) (((u32)(n)) & ~((a) - 1))

void* OSAllocFromArenaHi(u32 size, u32 align) {
    void* ptr;
    u8* arenaHi;
    arenaHi = __OSArenaHi;
    arenaHi = (u8*)TRUNC(arenaHi, align);
    arenaHi -= size;
    arenaHi = ptr = (void*)TRUNC(arenaHi, align);
    __OSArenaHi = arenaHi;
    return ptr;
}
