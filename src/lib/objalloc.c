/* HSD_ObjHeap is defined here with its initial value: HSD_ObjAllocInit addresses the assert strings from its base. */
#include "types.h"

#include "sysdolphin/baselib/debug.h"

#include "sysdolphin/baselib/objalloc.h"

#include "sysdolphin/baselib/objalloctypes.h"

#include "msl/string.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/util.h"

static HSD_ObjAllocData* HSD_ObjAllocDataList;

objheap HSD_ObjHeap = { 0, 0, -1, -1 };

void HSD_ObjSetHeap(u32 size, void* ptr)
{
    HSD_ObjHeap.curr = (u32) ptr;
    HSD_ObjHeap.top = (u32) ptr;
    HSD_ObjHeap.remain = size;
    HSD_ObjHeap.size = size;
}

s32 HSD_ObjAllocAddFree(HSD_ObjAllocData* data, u32 num)
{
    u32 total_size;
    u8* obj;
    u8* end;
    u32 remain;
    u32 mask;
    u32 size;
    u8* heap_end;
    int i;
    HSD_ObjAllocLink* link;

    HSD_ASSERT(0xEE, data);

    size = data->size;
    total_size = size * num;
    if (HSD_ObjHeap.top != 0) {
        mask = data->align - 1;

        heap_end = (u8*) HSD_ObjHeap.top + HSD_ObjHeap.size;
        obj = (u8*) ((HSD_ObjHeap.curr + mask) & ~mask);
        if (obj > heap_end) {
            return 0;
        }

        remain = heap_end - obj;
        if (remain < total_size) {
            total_size = remain - (remain % size);
        }

        num = total_size / size;
        if (num == 0) {
            return 0;
        }

        end = obj + total_size;
        HSD_ObjHeap.curr = (u32) end;
        HSD_ObjHeap.remain = heap_end - end;
    } else {
        obj = (u8*) _HSD_MemAlloc(total_size, data->align, 1);
        if (obj == NULL) {
            return 0;
        }
    }

    for (i = 0; (unsigned) i < num - 1; i++) {
        link = (HSD_ObjAllocLink*) (obj + data->size * i);
        link->next = (HSD_ObjAllocLink*) (obj + data->size * (i + 1));
    }
    link = (HSD_ObjAllocLink*) (obj + data->size * i);
    link->next = data->freehead;

    data->freehead = (HSD_ObjAllocLink*) obj;
    data->free += num;

    return num;
}

void* HSD_ObjAlloc(HSD_ObjAllocData* data)
{
    HSD_ObjAllocLink* cur;
    u32 size;

    if (data->num_limit_flag && data->used >= data->num_limit) {
        return NULL;
    }
    if (data->heap_limit_flag) {
        if (data->heap_limit_num == (unsigned) -1) {
            if (HSD_ObjHeap.top != 0) {
                size = HSD_ObjHeap.remain;
            } else {
                size = _HSD_MemGetRemain();
            }
            if (size <= data->heap_limit_size) {
                data->heap_limit_num = data->used + data->free;
            }
        } else {
            if (HSD_ObjHeap.top != 0) {
                size = HSD_ObjHeap.remain;
            } else {
                size = _HSD_MemGetRemain();
            }
            if (size > data->heap_limit_size) {
                data->heap_limit_num = -1;
            }
        }
        if (data->used >= data->heap_limit_num) {
            return NULL;
        }
    }
    if (data->free == 0) {
        HSD_ObjAllocAddFree(data, 1);
        if (data->free == 0) {
            return NULL;
        }
    }
    cur = data->freehead;
    data->freehead = cur->next;
    data->used += 1;
    data->free -= 1;
    if (data->used > data->peak) {
        data->peak = data->used;
    }
    return cur;
}

void HSD_ObjFree(HSD_ObjAllocData* data, void* obj)
{
    HSD_ObjAllocLink* link = obj;
    link->next = data->freehead;
    data->freehead = link;
    data->free += 1;
    data->used -= 1;
}

static inline void removeAll(HSD_ObjAllocData* data)
{
    HSD_ObjAllocData** cur = &HSD_ObjAllocDataList;
    while (*cur != NULL) {
        if (*cur == data) {
            *cur = (*cur)->next;
        } else {
            cur = &(*cur)->next;
        }
    }
}

void HSD_ObjAllocInit(HSD_ObjAllocData* data, u32 size, u32 align)
{
    HSD_ASSERT(0x182, data);
    if (data != NULL) {
        removeAll(data);
    } else {
        HSD_ObjAllocDataList = NULL;
    }
    memset(data, 0, sizeof(HSD_ObjAllocData));
    data->num_limit = -1;
    data->heap_limit_size = 0;
    data->heap_limit_num = -1;
    if (align > 0x20) {
        __assert(__FILE__, 0x18D, "align <= 32");
    }
    HSD_ASSERT(0x18E, HSD_GetNbBits(align) == 1);
    data->align = align;
    data->size = (size + data->align - 1) & ~(data->align - 1);
    data->next = HSD_ObjAllocDataList;
    HSD_ObjAllocDataList = data;
}

void _HSD_ObjAllocForgetMemory(void)
{
    HSD_ObjAllocDataList = NULL;
}
