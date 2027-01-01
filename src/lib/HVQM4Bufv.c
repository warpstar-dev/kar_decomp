#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSInterrupt.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"

/*
 * The movie player's decoded-frame pool (HVQM4Bufv). Its "HVQM4 bufv alloc error" and the "HVQM4 bufa alloc error" of
 * the audio twin that follows each start at an 8-byte boundary: one .data section, one file each.
 */

void *HVQM4BufvCreate(u32 size, u32 count)
{
    HVQM4Bufv *e;
    HVQM4Bufv *last;
    HVQM4Bufv *entries;
    u32 chunk;
    u32 aligned1;
    u32 total;
    AList_8045D9B4 *base;
    s32 i;
    u32 aligned2;

    aligned1 = ((size + 0x3f) & ~0x3f) * count;
    total = aligned1 + 0x40;
    aligned2 = (count * 0x18 + 0x1f) & ~0x1f;
    total += aligned2;
    base = HVQM4Alloc((total + 0x3f) & ~0x1f);
    if (base == NULL) {
        OSReport("HVQM4 bufv alloc error !\n");
        return NULL;
    }
    entries = base->frames;
    chunk = ((u32)entries + aligned2 + 0x3f) & ~0x3f;
    e = entries;
    last = entries + (count - 1);
    for (i = 0; i < count; i++) {
        if (i == 0) {
            e->prev = last;
            e->next = entries + (i + 1);
        }
        else if (i == count - 1) {
            e->prev = entries + (i - 1);
            e->next = entries;
        }
        else {
            e->prev = entries + (i - 1);
            e->next = entries + (i + 1);
        }
        e->queueNext = 0;
        e->inUse = 0;
        e->size = size;
        e->data = (void*)chunk;
        chunk += size;
        chunk = (chunk + 0x3f) & ~0x3f;
        e++;
    }
    base->free = entries;
    base->head = NULL;
    base->tail = NULL;
    base->count = 0;
    return base;
}

/* called through a cast: a plain call lets mwcc inline HVQM4Free here */
s32 HVQM4BufvDestroy(AList_8045D9B4* p) {
    HVQM4Free(p);
    return 1;
}

void HVQM4BufvSetFree(AList_8045D9B4* l, HVQM4Bufv* n) {
    HVQM4Bufv* head;
    s32 intr = OSDisableInterrupts();

    head = l->free;
    if (head == NULL) {
        n->next = n;
        n->prev = n;
        l->free = n;
    } else {
        HVQM4Bufv* prev = head->prev;
        head->prev = n;
        n->next = head;
        n->prev = prev;
        prev->next = n;
    }
    OSRestoreInterrupts(intr);
}

HVQM4Bufv *HVQM4BufvGetFree(AList_8045D9B4 *pool)
{
    HVQM4Bufv *found = NULL;
    HVQM4Bufv *first;
    HVQM4Bufv *cur;
    s32 level;

    level = OSDisableInterrupts();
    first = pool->free;
    cur = first;
    if (first != NULL) {
        do {
            if (cur->inUse == 0) {
                found = cur;
                if (cur == first) {
                    if (cur->next == cur) {
                        pool->free = NULL;
                    } else {
                        pool->free = cur->next;
                        cur->prev->next = cur->next;
                        cur->next->prev = cur->prev;
                    }
                } else {
                    cur->prev->next = cur->next;
                    cur->next->prev = cur->prev;
                }
                cur->prev = NULL;
                cur->next = NULL;
                break;
            }
            cur = cur->next;
        } while (cur != first);
    }
    OSRestoreInterrupts(level);
    return found;
}

void HVQM4BufvSetDisp(AList_8045D9B4* l, HVQM4Bufv* n) {
    s32 intr = OSDisableInterrupts();

    if (l->head == NULL) {
        l->head = n;
        l->tail = n;
    } else {
        l->tail->queueNext = n;
        l->tail = n;
    }
    n->queueNext = NULL;
    l->count++;
    OSRestoreInterrupts(intr);
}

HVQM4Bufv* HVQM4BufvGetDisp(AList_8045D9B4* l) {
    HVQM4Bufv* n;
    s32 intr = OSDisableInterrupts();

    n = l->head;
    if (n != NULL) {
        if (n->queueNext == NULL) {
            l->head = NULL;
            l->tail = NULL;
        } else {
            l->head = n->queueNext;
        }
        n->queueNext = NULL;
        l->count--;
    }
    OSRestoreInterrupts(intr);
    return n;
}

u32 HVQM4BufvChkDisp(AList_8045D9B4* l) {
    s32 level = OSDisableInterrupts();
    u32 v = (u32)l->head;
    OSRestoreInterrupts(level);
    return v;
}

u32 HVQM4BufvGetCount(AList_8045D9B4* l) {
    return l->count;
}
