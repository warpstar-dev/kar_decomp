#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/dvd.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"

/*
 * The movie player's file reader (DVD reads into a ring buffer) and its allocation hooks. .sbss and .sdata start at 8-byte
 * boundaries after shorter objects of the memory card library (0x805DE580, 0x805DD1C8).
 */

static s32 STRUCT_BYTE4_COUNT_1805DE584;
static s32 HVQM4StreamAbort;

void HVQM4StreamSetIdleCallback(Stream_8045C970* p, void (*idle)(void)) {
    p->idle = idle;
}

void HVQM4StreamSetAbort(void) {
    HVQM4StreamAbort = 1;
}

void HVQM4StreamClearAbort(void) {
    HVQM4StreamAbort = 0;
}

static void HVQM4StreamReadCallback(s32 result, Stream_8045C970* s) {
    u32 len;
    u32 r;

    HVQM4StreamUpdateStatus(s);
    if (s->state != 0) {
        return;
    }
    if (result < 0) {
        s->state = -1;
        return;
    }
    if (result != s->end - s->off) {
        return;
    }
    if (HVQM4StreamAbort != 0 || STRUCT_BYTE4_COUNT_1805DE584 != 0) {
        s->state = -1;
        return;
    }
    s->off = s->end;
    if (s->stop != 0) {
        s->state = 1;
        return;
    }
    if (s->off >= s->size) {
        s->state = 2;
        return;
    }
    len = s->pos;
    if (s->off >= len / 0x18000 * 0x18000 + 0x210000) {
        s->state = 1;
        return;
    }
    len = s->size - s->off;
    if (len > 0x18000) {
        len = 0x18000;
    } else {
        len += 0x1f;
        len &= ~0x1f;
    }
    r = s->off;
    r %= 0x210000;
    s->addr = s->buf + r;
    s->end = s->off + len;
    s->state = 0;
    if (DVDReadAsyncPrio(&s->fileInfo, s->addr, len, s->off, (DVDCallback)HVQM4StreamReadCallback, 2) == 0) {
        s->state = -1;
    }
}

void HVQM4StreamUpdateStatus(Stream_8045C970* p) {
    s32 status;
    s32 level;
    level = OSDisableInterrupts();
    status = DVDGetCommandBlockStatus(&p->fileInfo.cb);

    if (status == p->status) {
        OSRestoreInterrupts(level);
    } else {
        void (*cb)(void*, void*, s32);
        p->status = status;
        OSRestoreInterrupts(level);
        cb = p->cb;
        if (cb != NULL) {
            cb(p->cbArg0, p->cbArg1, status);
        }
    }
}

static inline s32 startRead(Stream_8045C970* p) {
    s32 ret = 0;
    u32 rem;
    u32 len;

    if (p->stop != 0) {
        p->state = 1;
    } else if (p->off >= p->size) {
        p->state = 2;
    } else if (len = p->pos, p->off >= (len / 0x18000) * 0x18000 + 0x210000) {
        p->state = 1;
    } else {
        len = p->size - p->off;
        if (len > 0x18000) {
            len = 0x18000;
        } else {
            len += 0x1F;
            len &= ~0x1F;
        }
        rem = p->off; rem = rem % 0x210000;
        p->addr = p->buf + rem;
        p->end = p->off + len;
        p->state = 0;
        if (DVDReadAsyncPrio(&p->fileInfo, p->addr, len, p->off, (DVDCallback)HVQM4StreamReadCallback, 2) == 0) {
            p->state = -1;
            ret = 0;
        } else {
            ret = 1;
        }
    }
    return ret;
}
Stream_8045C970* HVQM4StreamOpen(const char* path, void* cb, void* a, void* b) {
    Stream_8045C970* p;
    u32* q;
    u32* end;

    if (HVQM4StreamAbort != 0 || STRUCT_BYTE4_COUNT_1805DE584 != 0) {
        return NULL;
    }
    p = HVQM4Alloc(0x80);
    if (p == NULL) {
        return NULL;
    }
    if ((p->alloc = HVQM4Alloc(0x210080)) == NULL) {
        HVQM4Free(p);
        return NULL;
    }
    p->buf = (u8*)(((u32)p->alloc + 0x40) & ~0x3F);
    q = (u32*)p->buf;
    end = q + 0x210000 / sizeof(u32);
    while (q < end) {
        *q++ = 0;
    }
    DCFlushRange(p->buf, 0x210000);
    if (DVDOpen((char*)path, &p->fileInfo) == 0) {
        HVQM4Free(p->alloc);
        HVQM4Free(p);
        return NULL;
    }
    p->rd = p->buf;
    p->bufEnd = p->buf + 0x210000;
    p->status = 0;
    p->size = p->fileInfo.length;
    p->pos = 0;
    p->end = 0;
    p->off = 0;
    p->state = 1;
    p->stop = 0;
    p->size = p->fileInfo.length;
    p->cb = cb;
    p->cbArg0 = a;
    p->cbArg1 = b;
    if (!startRead(p)) {
        HVQM4Free(p->alloc);
        HVQM4Free(p);
        return NULL;
    }
    HVQM4StreamUpdateStatus(p);
    return p;
}

s32 HVQM4StreamClose(Stream_8045C970* p) {
    HVQM4StreamUpdateStatus(p);
    while (p->state == 0) {
        DVDCancel(&p->fileInfo.cb);
        HVQM4StreamUpdateStatus(p);
    }
    DVDClose(&p->fileInfo);
    HVQM4Free(p->alloc);
    HVQM4Free(p);
    return !HVQM4StreamAbort;
}

static inline s32 pollReading(Stream_8045C970* p) {
    s32 status;
    s32 level;

    level = OSDisableInterrupts();
    status = DVDGetCommandBlockStatus(&p->fileInfo.cb);
    if (status == p->status) {
        OSRestoreInterrupts(level);
    } else {
        void (*cb)(void*, void*, s32);
        p->status = status;
        OSRestoreInterrupts(level);
        cb = p->cb;
        if (cb != NULL) {
            cb(p->cbArg0, p->cbArg1, status);
        }
    }
    return !p->state;
}
s32 HVQM4StreamIsReading(Stream_8045C970* p) {
    return pollReading(p);
}

s32 HVQM4StreamRead(void* dst, s32 size, Stream_8045C970* stream)
{
    u8* d;
    s32 total;
    s32 n;

    total = 0;
    d = dst;

    while (total < size) {
        if (stream->idle != NULL) {
            (stream->idle)();
        }
        n = stream->off - stream->pos;
        if (n > size - total) {
            n = size - total;
        }
        HVQM4StreamUpdateStatus(stream);
        if (stream->state == 1) {
            startRead(stream);
        }
        if (stream->state == -1) {
            return -1;
        }
        if (HVQM4StreamAbort != 0 || STRUCT_BYTE4_COUNT_1805DE584 != 0) {
            DVDCancel(&stream->fileInfo.cb);
            n = 0;
        }
        if (n > 0) {
            if (d == NULL) {
                u8* q = stream->rd + n;
                u8* b;
                u8* e = stream->bufEnd;
                b = stream->buf;
                if (q >= e) {
                    q = b + (q - e);
                }
                stream->rd = q;
            } else {
                u8* q = stream->rd;
                u8* b = stream->buf;
                u8* e = stream->bufEnd;
                u8* stop = d + n;
                while (d < stop) {
                    *d++ = *q++;
                    if (q == e) {
                        q = b;
                    }
                }
                stream->rd = q;
            }
            total += n;
            stream->pos += n;
        }
    }
    if (stream->state == 1) {
        startRead(stream);
    }
    if (stream->state == -1) {
        return -1;
    }
    HVQM4StreamUpdateStatus(stream);
    return total;
}

s32 HVQM4StreamSeek(Stream_8045C970* p, u32 a)
{
    s32 d;
    s32 dd;
    u32 q;

    if (p->state == -1) {
        return 0;
    }
    if (a == p->pos) {
        return 1;
    }
    if (p->pos <= a && a < p->off) {
        d = a - p->pos;
        return HVQM4StreamRead(0, d, p) == d;
    }
    p->stop = 1;
    while (p->state == 0) {
        HVQM4StreamUpdateStatus(p);
    }
    p->stop = 0;
    q = (a / 0x18000) * 0x18000;
    p->rd = p->buf + q % 0x210000;
    p->pos = q;
    p->end = 0;
    p->off = q;
    if (p->state == 2) {
        p->state = 1;
    }
    dd = a - q;
    if (HVQM4StreamRead(0, dd, p) != dd) {
        return 0;
    }
    return 1;
}

u32 HVQM4StreamTell(Stream_8045C970* p) {
    return p->pos;
}

s32 HVQM4StreamGetDvdStatus(Stream_8045C970* p) {
    return DVDGetCommandBlockStatus(&p->fileInfo.cb);
}

void* HVQM4DefaultAlloc(u32 size) {
    return HSD_Alloc(size);
}

void HVQM4DefaultFree(void* ptr) {
    HSD_Free(ptr);
}

static void* (*HVQM4AllocFunc)(u32) = HVQM4DefaultAlloc;
static void (*HVQM4FreeFunc)(void*) = HVQM4DefaultFree;

void* HVQM4Alloc(u32 size) {
    return HVQM4AllocFunc(size);
}

void HVQM4Free(void* p) {
    HVQM4FreeFunc(p);
}
