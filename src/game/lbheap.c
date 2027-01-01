#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/memory.h"
#include "dolphin/os.h"
#include "game/lbmemory.h"
#include "game/lbheap.h"
#include "sysdolphin/baselib/initialize.h"

/* handle = lbmemory.c's "handle" (lbMemDestroyHeap's assert on the argument this field is passed as); req_disable =
 * hoshi Heap_GetReqDisable / Heap_SetReqDisable (lbheap_GetReqDisable / lbheap_SetReqDisable) and
 * PreloadHeap.req_disable */
typedef struct Slot {
    s32 heap;
    void* handle;
    u32 start;
    u32 size;
    s32 type;
    s32 req_disable;
    s32 status; /* LbHeapStatus (lbheap_Free's assert "p->status == LbHeapStatus_Create") */
} Slot;

typedef struct SlotTbl {
    u32 lo;
    u32 hi;
    u32 auxLo;
    u32 auxHi;
    Slot slots[10];
} SlotTbl;

typedef struct SlotDesc {
    s32 slot;
    s32 type;
    s32 rel;
    u32 size;
} SlotDesc;

/* initialize.c takes pointers; the heap table keeps the arena bounds as u32 */
extern void HSD_SetNextArena(u32 lo, u32 hi);

SlotDesc lbheap_SlotDescTable[9] = {
    { LbHeapKind_Init, 1, LbHeapKind_Count, 0x7800 },
    { LbHeapKind_Stay, 1, LbHeapKind_Init, 0x235000 },
    { LbHeapKind_AllM, 1, LbHeapKind_Stay, 0x85C000 },
    { LbHeapKind_Net, 1, LbHeapKind_AllM, 0x20000 },
    { LbHeapKind_Stay2d, 2, LbHeapKind_Count, 0x36B000 },
    { LbHeapKind_All2d, 2, LbHeapKind_Stay2d, 0xFA000 },
    { LbHeapKind_AllA, 4, LbHeapKind_Count, 0x3A9800 },
    { LbHeapKind_Dat, 1, LbHeapKind_Count, 0x1400000 },
    { LbHeapKind_Count, 0, 0, 0 },
};
SlotTbl lbheap_state;

void lbheap_SetReqDisable(LbHeapKind i, s32 req_disable)
{
    lbheap_state.slots[i].req_disable = req_disable;
}

s32 lbheap_GetReqDisable(LbHeapKind i)
{
    return lbheap_state.slots[i].req_disable;
}

static inline void destroyHeap(LbHeapKind kind)
{
    Slot* heap = &lbheap_state.slots[kind];
    if (heap->status == LbHeapStatus_Create) {
        if (heap->type == 0) {
            OSDestroyHeap(heap->heap);
            heap->heap = -1;
        } else {
            lbMemDestroyHeap(heap->handle);
            heap->handle = (void*)-1;
        }
        heap->status = LbHeapStatus_Destroy;
    }
}

static inline void createHeap(LbHeapKind kind)
{
    Slot* heap = &lbheap_state.slots[kind];
    if (heap->status == LbHeapStatus_Destroy) {
        if (heap->type == 0) {
            heap->heap = OSCreateHeap((void*)heap->start, (void*)(heap->start + heap->size));
        } else {
            heap->handle = lbMemCreateHeap(heap->start, heap->start + heap->size);
        }
        heap->status = LbHeapStatus_Create;
    }
}

void lbheap_RecreateHeaps(void)
{
    u32 arena_lo;
    int bounds_i;
    u32 arena_hi;
    u32 aram_lo;
    int create_i;
    Slot* aram_heap;
    int destroy_i;
    Slot* main_heap;
    u32 end;
    Slot* bounds_heap;
    u32 aram_hi;

    for (destroy_i = LbHeapKind_Init; destroy_i < LbHeapKind_Count; destroy_i++) {
        if (lbheap_state.slots[destroy_i].req_disable == 1) {
            destroyHeap(destroy_i);
        }
    }

    arena_lo = lbheap_state.lo;
    arena_hi = lbheap_state.hi;
    aram_lo = lbheap_state.auxLo;
    aram_hi = lbheap_state.auxHi;

    for (bounds_i = LbHeapKind_Init; bounds_i < LbHeapKind_Count; bounds_i++) {
        bounds_heap = &lbheap_state.slots[bounds_i];
        if (bounds_heap->req_disable == 0) {
            switch (bounds_heap->type) {
            case 3:
                break;
            case 1:
                end = bounds_heap->start + bounds_heap->size;
                if (arena_lo < end) {
                    arena_lo = end;
                }
                break;
            case 2:
                if (arena_hi > bounds_heap->start) {
                    arena_hi = bounds_heap->start;
                }
                break;
            case 4:
                end = bounds_heap->start + bounds_heap->size;
                if (aram_lo < end) {
                    aram_lo = end;
                }
                break;
            }
        }
    }

    main_heap = &lbheap_state.slots[LbHeapKind_Hsd];
    HSD_SetNextArena(arena_lo, arena_hi);
    HSD_ClearHeap();
    main_heap->heap = HSD_GetHeap();
    main_heap->start = arena_lo;
    main_heap->size = arena_hi - arena_lo;
    aram_heap = &lbheap_state.slots[LbHeapKind_ARAM];
    main_heap->status = LbHeapStatus_Create;
    main_heap->type = 0;

    lbmemory_DestroyAramHeap();

    aram_heap->handle = lbmemory_CreateAramHeap(aram_lo, aram_hi);
    aram_heap->start = aram_lo;
    aram_heap->size = aram_hi - aram_lo;
    aram_heap->status = LbHeapStatus_Create;
    aram_heap->type = 3;

    for (create_i = LbHeapKind_Init; create_i < LbHeapKind_Count; create_i++) {
        if (lbheap_state.slots[create_i].req_disable == 0) {
            createHeap(create_i);
        }
    }
}

s32 lbheap_GetStatus(LbHeapKind i)
{
    return lbheap_state.slots[i].status;
}

void* lbheap_Alloc(LbHeapKind i, u32 size)
{
    Slot* s;
    s32 intr;
    HSD_AllocEntry* p;
    s32 old;

    intr = (s32)OSDisableInterrupts();
    s = &lbheap_state.slots[i];
    if (lbheap_state.slots[i].status == LbHeapStatus_Create) {
        if (s->type == 0) {
            old = HSD_GetHeap();
            HSD_SetHeap(s->heap);
            p = HSD_Alloc(size);
            HSD_SetHeap(old);
        } else {
            p = lbMemAllocFromHeap(s->handle, size);
            if (s->type == 3) {
                p = ((HSD_AllocEntry*)p)->addr;
            }
        }
    } else {
        p = NULL;
    }
    (s32)OSRestoreInterrupts(intr);
    return p;
}

void lbheap_Free(LbHeapKind i, void* p)
{
    Slot* s;
    s32 intr;
    s32 old;

    intr = (s32)OSDisableInterrupts();
    s = &lbheap_state.slots[i];
    if (lbheap_state.slots[i].status != LbHeapStatus_Create) {
        __assert("lbheap.c", 0x16A, "p->status == LbHeapStatus_Create");
    }
    if (s->type == 0) {
        old = HSD_GetHeap();
        HSD_SetHeap(s->heap);
        HSD_Free(p);
        HSD_SetHeap(old);
    } else {
        lbMemFreeToHeap(s->handle, p);
    }
    (s32)OSRestoreInterrupts(intr);
}

s32 lbheap_Compact(s32 i, void (*cb)(s32), s32 arg)
{
    Slot* s;
    s32 intr;
    s32 r;

    intr = (s32)OSDisableInterrupts();
    s = &lbheap_state.slots[i];
    if (i == LbHeapKind_Hsd || i == LbHeapKind_ARAM) {
        r = 0;
    } else {
        r = lbMemCompactHeap(s->handle, cb, arg);
    }
    (s32)OSRestoreInterrupts(intr);
    return r;
}

char* var_lbHeap_names[10] = {
    "     Hsd", "    ARAM", "    Init", "    Stay", "    AllM",
    "     Net", "    AllA", "  Stay2d", "   All2d", "     Dat",
};

void lbheap_Report(void)
{
    Slot* s;
    s32 i;
    s32 free;
    s32 d;

    OSReport("[lbHeap] -- Report --\n");
    for (i = 0; i < LbHeapKind_Count; i++) {
        OSReport("%s :", var_lbHeap_names[i]);
        s = &lbheap_state.slots[i];
        if (s->status == LbHeapStatus_Create) {
            if (s->type == 0) {
                free = OSCheckHeap(s->heap);
            } else {
                free = lbMemGetFreeSize(s->handle);
            }
            OSReport(" %5d KB + ", (s->size - free) / 1024);
            OSReport(" %5d KB( %8d)", free / 1024, free);
        } else {
            OSReport("                         destroy");
        }
        OSReport(" / %5d KB ", s->size / 1024, s->size);
        OSReport(" [%p:%p]\n", s->start, s->start + s->size);
    }
    d = lbheap_state.hi - lbheap_state.lo;
    OSReport("MainRAM Total : %5d KB( %8d)\n", d / 1024, d);
    d = lbheap_state.auxHi - lbheap_state.auxLo;
    OSReport("   ARAM Total : %5d KB( %8d)\n", d / 1024, d);
}

char String__LbHeap_heap_kind_d_is_not_exist[0x28] = "[LbHeap] heap_kind %d is not exist!\n";

void lbheap_Init(void)
{
    u32 i;
    s32 idx;
    s32 rel;
    SlotDesc* d;
    Slot* s;
    Slot* r;

    HSD_GetNextArena(&lbheap_state.lo, &lbheap_state.hi);
    lbmemory_GetARAMBounds(&lbheap_state.auxLo, &lbheap_state.auxHi);
    s = lbheap_state.slots;
    for (i = 0; i < LbHeapKind_Count; i++, s++) {
        s->heap = -1;
        s->handle = (void*)-1;
        s->start = 0;
        s->size = 0;
        s->type = 1;
        s->req_disable = 1;
        s->status = LbHeapStatus_Destroy;
    }
    for (d = lbheap_SlotDescTable; (idx = d->slot) != LbHeapKind_Count; d++) {
        s = &lbheap_state.slots[idx];
        rel = d->rel;
        s->type = d->type;
        s->size = d->size;
        if (rel == LbHeapKind_Count) {
            switch (s->type) {
            case 3:
                break;
            case 1:
                s->start = lbheap_state.lo;
                break;
            case 2:
                s->start = lbheap_state.hi - s->size;
                break;
            case 4:
                s->start = lbheap_state.auxLo;
                break;
            }
        } else {
            r = &lbheap_state.slots[rel];
            switch (s->type) {
            case 3:
                break;
            case 1:
                s->start = r->start + r->size;
                break;
            case 2:
                s->start = r->start - s->size;
                break;
            case 4:
                s->start = r->start + r->size;
                break;
            }
        }
    }
}
