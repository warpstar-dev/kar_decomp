#include "types.h"
#include "dolphin/os/OSContext.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "dolphin/ar.h"
#include "dolphin/os.h"
#include "game/lbmemory.h"

typedef void (*CopyCb)(s32, void*, s32, s32);

/* Names from Melee's lbmemory.c (refs/melee src/melee/lb/lbmemory.c: struct LBMgr / struct Allocator, the
 * _p(free_heap) / _p(free_mem) / _p(a_arenaLo) assert strings); KAR's free list holds 200 entries. */
struct LBMgr {
    OSAlarm alarm;
    u8* src;
    u8* dst;
    u32 size;
    u32 offset;
    void* cb_arg;
    CopyCb cb;
};

struct Allocator {
    u32 a_arenaLo;
    u32 a_arenaHi;
    HSD_AllocEntry mem[200];
    HSD_AllocEntry* free_mem;
    s32 num_allocs;
    s32 max_num_allocs;
    Handle heap[6];
    Handle* free_heap;
    Handle* aram_heap;
    u8 pad9DC[0x9E0 - 0x9DC];
    struct LBMgr mgr;
    s32 compact_arg;
    u32 compact_cursor;
    void (*compact_cb)(s32);
};

/* devcom.h: the callback argument is u32 there; the task pointer is passed as it is here */
extern void HSD_DevComRequest(s32 file, u32 src, u32 dest, u32 size, s32 type, s32 pri, void (*cb)(s32, void*, s32, s32), void* args);
struct Allocator lbmemory_arena_lo;

#define _p(x) (lbmemory_arena_lo.x)

static inline s32 inRange(u32 a, u32 b)
{
    s32 r = 0;
    if (a >= lbmemory_arena_lo.a_arenaLo && b <= lbmemory_arena_lo.a_arenaHi) {
        r = 1;
    }
    return r;
}

Handle* lbMemCreateHeap(u32 arenaLo, u32 arenaHi)
{
    struct Allocator* m = &lbmemory_arena_lo;
    Handle* n;

    if (m->free_heap == NULL) {
        __assert("lbmemory.c", 0x7E, "_p(free_heap)");
    }
    if (arenaLo < 0x80000000 && arenaHi < 0x80000000) {
        if (!inRange(arenaLo, arenaHi)) {
            __assert("lbmemory.c", 0x83, "(u32)arenaLo >= (u32)_p(a_arenaLo) && (u32)arenaHi <= (u32)_p(a_arenaHi)");
        }
    }
    n = m->free_heap;
    m->free_heap = n->next;
    n->next = NULL;
    n->lo = (void*)arenaLo;
    n->hi = (void*)arenaHi;
    n->blocks = NULL;
    return n;
}

void lbMemDestroyHeap(Handle* handle)
{
    HSD_AllocEntry* b;
    HSD_AllocEntry* next;

    if (handle == NULL) {
        __assert("lbmemory.c", 0x98, "handle");
    }
    b = handle->blocks;
    while (b != NULL) {
        next = b->next;
        b->next = lbmemory_arena_lo.free_mem;
        lbmemory_arena_lo.free_mem = b;
        b = next;
        lbmemory_arena_lo.num_allocs--;
    }
    handle->next = lbmemory_arena_lo.free_heap;
    lbmemory_arena_lo.free_heap = handle;
}

s32 lbMemGetFreeSize(Handle* n)
{
    u32 pos = (u32)n->lo;
    HSD_AllocEntry* b = (HSD_AllocEntry*)&n->blocks;
    s32 total = 0;
    u32 end;

    while (1) {
        b = b->next;
        if (b != NULL) {
            end = (u32)b->addr;
        } else {
            end = (u32)n->hi;
        }
        total += end - pos;
        if (b == NULL) {
            break;
        }
        pos = (u32)b->addr + b->size;
    }
    return total;
}

HSD_AllocEntry* lbMemAllocFromHeap(Handle* h, u32 size)
{
    HSD_AllocEntry** memp_kouho;
    u32 end;
    u32 start;
    u32 least_leftover;
    u32 lo;
    u32 leftover;
    u32 available_space;
    HSD_AllocEntry** link;

    least_leftover = 0x40000000;
    if (_p(free_mem) == NULL) {
        __assert("lbmemory.c", 0xCF, "_p(free_mem)");
    }
    size = (size + 0x1F) & ~0x1F;
    start = (u32)h->lo;
    link = &h->blocks;
    memp_kouho = NULL;

    for (;;) {
        end = (*link != NULL) ? (u32)(*link)->addr : (u32)h->hi;
        available_space = end - start;
        if (available_space >= size) {
            leftover = available_space;
            leftover -= size;
            if (leftover <= least_leftover) {
                least_leftover = leftover;
                lo = start;
                memp_kouho = link;
            }
        }
        if (*link == NULL) {
            break;
        }
        start = (u32)(*link)->addr + (*link)->size;
        link = &(*link)->next;
    }
    if (memp_kouho == NULL) {
        __assert("lbmemory.c", 0xEC, "memp_kouho");
    }
    {
        HSD_AllocEntry* result = _p(free_mem);
        _p(free_mem) = result->next;
        result->size = size;
        result->addr = (void*)lo;
        result->next = *memp_kouho;
        *memp_kouho = result;
        _p(num_allocs) += 1;
        if (_p(num_allocs) > _p(max_num_allocs)) {
            _p(max_num_allocs) = _p(num_allocs);
        }
        return result;
    }
}

void lbMemFreeToHeap(Handle* n, void* addr)
{
    HSD_AllocEntry* b;
    HSD_AllocEntry** pp;

    pp = &n->blocks;
    for (b = n->blocks; b != NULL; b = b->next) {
        if (b->addr == addr) {
            *pp = b->next;
            b->next = lbmemory_arena_lo.free_mem;
            lbmemory_arena_lo.free_mem = b;
            lbmemory_arena_lo.num_allocs--;
            return;
        }
        pp = &b->next;
    }
    OSReport("[LbMem] Error: lbMemFreeToHeap %x.\n");
    __assert("lbmemory.c", 0x11E, "0");
}

static void lbmemory_AsyncCopyTick(OSAlarm* alarm, OSContext* ctx)
{
    struct LBMgr* job = &lbmemory_arena_lo.mgr;
    u32 n;

    if (lbmemory_arena_lo.mgr.size == 0) {
        __assert("lbmemory.c", 0x12A, "p->size");
    }
    n = job->size - job->offset;
    if (n > 0x19000) {
        n = 0x19000;
    }
    memcpy(job->dst + job->offset, job->src + job->offset, n);
    job->offset += n;
    if (job->offset == job->size) {
        job->size = 0;
        job->cb(0, job->cb_arg, 0, 0);
    } else {
        OSCreateAlarm(&job->alarm);
        OSSetAlarm(&job->alarm, (*(u32*)0x800000F8 / 4 / 1000) * 3, lbmemory_AsyncCopyTick);
    }
}

#define COPY_START_BODY \
    struct LBMgr* p = &lbmemory_arena_lo.mgr; \
    s32 intr = (s32)OSDisableInterrupts(); \
    \
    if (p->size != 0) { \
        __assert("lbmemory.c", 0x152, "!p->size"); \
    } \
    p->src = src; \
    p->dst = dst; \
    p->size = size; \
    p->offset = 0; \
    p->cb_arg = arg; \
    p->cb = cb; \
    (s32)OSRestoreInterrupts(intr); \
    OSCreateAlarm(&p->alarm); \
    OSSetAlarm(&p->alarm, (*(u32*)0x800000F8 / 4 / 1000) * 3, lbmemory_AsyncCopyTick);

static void lbmemory_StartAsyncCopy(u8* src, u8* dst, u32 size, CopyCb cb, void* arg)
{
    COPY_START_BODY
}

s32 lbMemCompactHeap(Handle* n, void (*cb)(s32), s32 arg)
{
    struct Allocator* m = &lbmemory_arena_lo;
    HSD_AllocEntry* b;

    m->compact_cb = cb;
    m->compact_arg = arg;
    m->compact_cursor = (u32)n->lo;
    for (b = n->blocks; b != NULL; b = b->next) {
        if ((u32)b->addr != m->compact_cursor) {
            lbmemory_CompactHeapStepCallback(0, b, 0, 0);
            return 1;
        }
        m->compact_cursor = (u32)b->addr + b->size;
    }
    return 0;
}

void lbmemory_CompactHeapStepCallback(s32 a, void* p, s32 c, s32 cancelflag)
{
    HSD_AllocEntry* block = p;
    u32 current = lbmemory_arena_lo.compact_cursor;
    u32 src;

    if (cancelflag != 0) {
        __assert("lbmemory.c", 0x18B, "!cancelflag");
    }
    if (block != NULL) {
        if ((u32)block->addr != current) {
            src = (u32)block->addr;
            block->addr = (void*)current;
            lbmemory_arena_lo.compact_cursor = (u32)block->addr + block->size;
            if ((u32)block->addr < 0x80000000) {
                HSD_DevComRequest(0, src, current, (block->size + 0x1F) & ~0x1F, 0x1B, 1, lbmemory_CompactHeapStepCallback, block->next);
            } else {
                lbmemory_StartAsyncCopy((u8*)src, (u8*)current, (block->size + 0x1F) & ~0x1F, (CopyCb)lbmemory_CompactHeapStepCallback, block->next);
            }
            return;
        }
        lbmemory_arena_lo.compact_cursor = (u32)block->addr + block->size;
        lbmemory_CompactHeapStepCallback(0, block->next, 0, 0);
        return;
    }
    lbmemory_arena_lo.compact_cb(lbmemory_arena_lo.compact_arg);
}

void lbmemory_GetARAMBounds(u32* start, u32* end)
{
    *start = lbmemory_arena_lo.a_arenaLo;
    *end = lbmemory_arena_lo.a_arenaHi;
}

Handle* lbmemory_CreateAramHeap(u32 start, u32 end)
{
    Handle* n = lbMemCreateHeap(start, end);
    lbmemory_arena_lo.aram_heap = n;
    return n;
}

void lbmemory_DestroyAramHeap(void)
{
    struct Allocator* m = &lbmemory_arena_lo;
    lbMemDestroyHeap(m->aram_heap);
    m->aram_heap = NULL;
}

void lbmemory_InitARAMHeaps(void)
{
    u32 len;
    int i;

    _p(a_arenaLo) = ARAlloc(0x20);
    ARFree(&len);
    _p(a_arenaHi) = (ARGetSize() > 0x1000000) ? 0x1000000 : ARGetSize();
    _p(free_mem) = &_p(mem)[0];
    for (i = 0; i < 199; i++) {
        _p(mem)[i].next = &_p(mem)[i + 1];
    }
    _p(mem)[i].next = NULL;
    _p(max_num_allocs) = 0;
    _p(num_allocs) = 0;
    _p(free_heap) = &_p(heap)[0];
    for (i = 0; i < 5; i++) {
        _p(heap)[i].next = &_p(heap)[i + 1];
    }
    _p(heap)[i].next = NULL;
    _p(aram_heap) = NULL;
    lbmemory_CreateAramHeap(_p(a_arenaLo), _p(a_arenaHi));
    _p(mgr).size = 0;
}
