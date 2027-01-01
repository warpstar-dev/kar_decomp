#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSInterrupt.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"

/*
 * The movie player's audio buffer pool, the twin of the decoded-frame pool before it (see there for the file boundary).
 */

void *HVQM4BufaCreate(s32 size, u32 count)
{
    AudioBuf_8045DAE4 *e;
    AudioBuf_8045DAE4 *entries;
    u32 chunk;
    u32 aligned1;
    u32 total;
    AudioPool_8045DAE4 *base;
    s32 i;
    u32 aligned2;

    aligned1 = ((size + 0x3f) & ~0x3f) * count;
    total = aligned1 + 0x40;
    aligned2 = (count * 0x10 + 0x1f) & ~0x1f;
    total += aligned2;
    base = HVQM4Alloc((total + 0x3f) & ~0x1f);
    if (base == NULL) {
        OSReport("HVQM4 bufa alloc error !\n");
        return NULL;
    }
    entries = base->frames;
    chunk = ((u32)entries + aligned2 + 0x3f) & ~0x3f;
    e = entries;
    for (i = 0; i < count; i++) {
        if (i == count - 1) {
            e->freeNext = NULL;
        } else {
            e->freeNext = entries + (i + 1);
        }
        e->next = NULL;
        e->size = 0;
        e->data = (void*)chunk;
        chunk += size;
        chunk = (chunk + 0x3f) & ~0x3f;
        e++;
    }
    base->freeHead = entries;
    base->freeTail = entries + (count - 1);
    base->head = NULL;
    base->tail = NULL;
    base->count = 0;
    return base;
}

/* called through a cast: a plain call lets mwcc inline HVQM4Free here */
s32 HVQM4BufaDestroy(AudioPool_8045DAE4* p) {
    HVQM4Free(p);
    return 1;
}

void HVQM4BufaSetFree(AudioPool_8045DAE4* l, AudioBuf_8045DAE4* n) {
    s32 intr = OSDisableInterrupts();

    if (l->freeHead == NULL) {
        l->freeHead = n;
        l->freeTail = n;
    } else {
        l->freeTail->freeNext = n;
        l->freeTail = n;
    }
    n->freeNext = NULL;
    OSRestoreInterrupts(intr);
}

AudioBuf_8045DAE4* HVQM4BufaGetFree(AudioPool_8045DAE4* l) {
    AudioBuf_8045DAE4* n;
    s32 intr = OSDisableInterrupts();

    n = l->freeHead;
    if (n != NULL) {
        if (n->freeNext == NULL) {
            l->freeHead = NULL;
            l->freeTail = NULL;
        } else {
            l->freeHead = n->freeNext;
        }
        n->freeNext = NULL;
    }
    OSRestoreInterrupts(intr);
    return n;
}

void HVQM4BufaSetDisp(AudioPool_8045DAE4* l, AudioBuf_8045DAE4* n) {
    s32 intr = OSDisableInterrupts();

    if (l->head == NULL) {
        l->head = n;
        l->tail = n;
    } else {
        l->tail->next = n;
        l->tail = n;
    }
    n->next = NULL;
    l->count++;
    OSRestoreInterrupts(intr);
}

AudioBuf_8045DAE4* HVQM4BufaGetDisp(AudioPool_8045DAE4* l) {
    AudioBuf_8045DAE4* n;
    s32 intr = OSDisableInterrupts();

    n = l->head;
    if (n != NULL) {
        if (n->next == NULL) {
            l->head = NULL;
            l->tail = NULL;
        } else {
            l->head = n->next;
        }
        n->next = NULL;
        l->count--;
    }
    OSRestoreInterrupts(intr);
    return n;
}

u32 HVQM4BufaChkDisp(AudioPool_8045DAE4* l) {
    s32 level = OSDisableInterrupts();
    u32 v = (u32)l->head;
    OSRestoreInterrupts(level);
    return v;
}

u32 HVQM4BufaGetCount(AudioPool_8045DAE4* l) {
    return l->count;
}
