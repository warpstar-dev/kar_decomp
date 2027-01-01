#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "msl/string.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "dolphin/os/OSThread.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "game/hvqm4playerdx.h"
#include "game/gcpmemcard.h"

extern char String__HVQM4_1_5[];

s32 HVQM4TickStart;
s32 HVQM4TickEnd;
s32 HVQM4PlayerShutdown;
HVQM4PlayerExNode* HVQM4PlayerList;

void HVQM4PlayerShutdownStart(void) {
    HVQM4PlayerShutdown = 1;
    HVQM4StreamSetAbort();
}

void HVQM4PlayerShutdownWait(void) {
    u8 spC[4];
    u8 val[4];
    HVQM4PlayerExNode* head = HVQM4PlayerList;
    while (head != NULL) {
        HVQM4PlayerEx* obj = head->hp;
        if (obj != NULL) {
            HVQM4PlayerExNode* node;
            OSJoinThread(&obj->thread, val);
            if ((node = HVQM4PlayerList) != NULL) {
            while (node != NULL) {
                if (obj == node->hp) {
                    if (node->prev != NULL) {
                        node->prev->next = node->next;
                    }
                    if (node->next != NULL) {
                        node->next->prev = node->prev;
                    }
                    if (node->prev == NULL) {
                        if (node->next == NULL) {
                            HVQM4PlayerList = NULL;
                        } else {
                            HVQM4PlayerList = node->next;
                        }
                    }
                    HSD_Free(node);
                    break;
                }
                node = node->next;
            }
            }
            HVQM4PlayerRelease(obj, (s32*)spC);
        }
        head = HVQM4PlayerList;
    }
    HVQM4PlayerShutdown = 2;
}

s32 HVQM4PlayerIsFrameDue(HVQM4PlayerEx* p) {
    u32 ret = 0;

    if (HVQM4PlayerShutdown != 0 ||
        ((volatile HVQM4PlayerEx*)p)->stop != 0 ||
        ((volatile HVQM4PlayerEx*)p)->buffering != 0) {
        return 0;
    }
    if (((volatile HVQM4PlayerEx*)p)->retraceUsec >= ((volatile HVQM4PlayerEx*)p)->frameUsec) {
        ((volatile HVQM4PlayerEx*)p)->retraceUsec = ((volatile HVQM4PlayerEx*)p)->retraceUsec - ((volatile HVQM4PlayerEx*)p)->frameUsec;
        ret = 1;
    }
    p->retraceUsec += p->usecPerRetrace;
    return ret;
}

static void initSlots(HVQM4PlayerEx* p) {
    p->buff[0].valid = 0;
    p->buff[0].state = -1;
    p->buff[1].valid = 0;
    p->buff[1].state = -1;
    p->buff[2].valid = 0;
    p->buff[2].state = -1;
    p->buff[0].data = p->buff[0].bufv->data;
    p->buff[1].data = p->buff[1].bufv->data;
    p->buff[2].data = p->buff[2].bufv->data;
    p->slot0 = &p->buff[0];
    p->slot1 = &p->buff[1];
    p->slot2 = &p->buff[2];
}

static s32 initVideo(HVQM4PlayerEx* hp) {
    s32 w;
    s32 h;
    s32 a;
    s32 b;
    if (HVQM4PlayerShutdown != 0) {
        return 0;
    }
    a = hp->seqObj.h_samp;
    w = hp->seqObj.frame_width;
    h = hp->seqObj.frame_height;
    b = hp->seqObj.v_samp;
    if (a != 2 || b != 2) {
        return 0;
    }
    hp->frameBufSize = w * h + (w >> 1) * (h >> 1) * 2;
    hp->hBufv = HVQM4BufvCreate(hp->frameBufSize, hp->bufCount);
    if (hp->hBufv == 0) {
        __assert("HVQM4PlayerDx.c", 0x1A9, "hp->hBufv");
    }
    if ((hp->buff[0].bufv = HVQM4BufvGetFree(hp->hBufv)) == NULL) {
        __assert("HVQM4PlayerDx.c", 0x1B1, "(hp->buff[0].bufv = HVQM4BufvGetFree(hp->hBufv)) != NULL");
    }
    if ((hp->buff[1].bufv = HVQM4BufvGetFree(hp->hBufv)) == NULL) {
        __assert("HVQM4PlayerDx.c", 0x1B2, "(hp->buff[1].bufv = HVQM4BufvGetFree(hp->hBufv)) != NULL");
    }
    if ((hp->buff[2].bufv = HVQM4BufvGetFree(hp->hBufv)) == NULL) {
        __assert("HVQM4PlayerDx.c", 0x1B3, "(hp->buff[2].bufv = HVQM4BufvGetFree(hp->hBufv)) != NULL");
    }
    initSlots(hp);
    return 1;
}

static inline s32 decode(HVQM4PlayerEx* p, u32 kind, s32* buf)
{
    if (kind != 0x30) {
        HVQM4Buff* t = p->slot0;
        p->slot0 = p->slot2;
        p->slot2 = t;
        p->slot2->valid = 0;
    }
    if ((kind == 0x20 && p->slot0->valid == 0) ||
        (kind == 0x30 && p->slot0->valid == 0 && p->slot2->valid == 0)) {
        return 0;
    }
    switch (kind) {
    case 0x10:
        HVQM4DecodeIpic(&p->seqObj, buf + 1, p->slot1->data);
        p->slot1->valid = 1;
        p->slot1->state = 1;
        break;
    case 0x20:
        HVQM4DecodePpic(&p->seqObj, buf + 1, p->slot1->data, p->slot0->data);
        p->slot1->valid = 1;
        p->slot1->state = 1;
        break;
    case 0x30:
        HVQM4DecodeBpic(&p->seqObj, buf + 1, p->slot1->data, p->slot0->data, p->slot2->data);
        p->slot1->valid = 1;
        p->slot1->state = 1;
        break;
    default:
        return 0;
    }
    if (kind != 0x30) {
        HVQM4Buff* t = p->slot1;
        p->slot1 = p->slot2;
        p->slot2 = t;
    }
    return 1;
}

static inline void flush(HVQM4PlayerEx* p, HVQM4Buff** pf)
{
    (*pf)->state = 0;
    (*pf)->bufv->inUse = 1;
    DCFlushRangeNoSync((*pf)->bufv->data, (*pf)->bufv->size);
    HVQM4BufvSetDisp(p->hBufv, (*pf)->bufv);
}

static s32 HVQM4PlayerDecodeGop(HVQM4PlayerEx* hp, FrameHdrB* info, s32 unused)
{
    s32* buf;
    u32 n;
    u32 i;
    u32 sz;
    u32 kind;
    HVQM4Bufv* e;
    AudioBuf_8045DAE4* ab;
    RecHeader h;

    if (hp->mode == 4) {
        hp->shortGop = 1;
    } else if (hp->mode == 3) {
        hp->shortGop = 1;
    } else if (hp->mode == 2) {
        hp->shortGop = 1;
    } else {
        hp->shortGop = 0;
    }
    i = 0;
    n = info->video_frames + info->audio_frames;
    while (i < n) {
        i++;
        if (HVQM4PlayerShutdown != 0 || hp->stop != 0) {
            return 0;
        }
        if (HVQM4StreamRead(&h, 8, hp->file) <= 0) {
            return 0;
        }
        sz = h.size;
        if (sz > hp->read_buff_size) {
            if (hp->read_buff != NULL) {
                void* old = hp->read_buff;
                hp->read_buff = NULL;
                HSD_Free(old);
                hp->read_buff_size = 0;
            }
            hp->read_buff_size = (sz + 0x7FFF) & ~0x7FFF;
            hp->read_buff = HSD_Alloc(hp->read_buff_size);
            if (hp->read_buff == NULL) {
                __assert("HVQM4PlayerDx.c", 0x2D2, "hp->read_buff");
            }
        }
        if (hp->measureTicks != 0) {
            HVQM4TickStart = (s32)OSGetTick();
        }
        buf = hp->read_buff;
        if (HVQM4StreamRead(buf, sz, hp->file) <= 0) {
            return 0;
        }
        if (hp->measureTicks != 0) {
            HVQM4TickEnd = (s32)OSGetTick();
            hp->readTicks = HVQM4TickEnd - HVQM4TickStart;
        }
        kind = h.kind;
        if (h.type == 1) {
            if (HVQM4PlayerShutdown == 0) {
                goto cond;
            }
            goto skip;
            do {
                if (HVQM4PlayerShutdown != 0 || hp->stop != 0) {
                    goto skip;
                }
                hp->buffering = 0;
                if (hp->running != 0 && hp->ready == 0) {
                    hp->ready = 1;
                    hp->playing = 1;
                    if (hp->readyCallback != NULL) {
                        hp->readyCallback(hp, hp->readyArg);
                    }
                }
            cond:;
            } while ((e = HVQM4BufvGetFree(hp->hBufv)) == NULL);
            HVQM4BufvSetFree(hp->hBufv, hp->slot1->bufv);
            hp->slot1->bufv = e;
            hp->slot1->data = e->data;
        skip:
            if (hp->measureTicks != 0) {
                HVQM4TickStart = (s32)OSGetTick();
            }
            if (decode(hp, kind, buf) == 0) {
                return 0;
            }
            if (hp->measureTicks != 0) {
                HVQM4TickEnd = (s32)OSGetTick();
                hp->decodeTicks = HVQM4TickEnd - HVQM4TickStart;
            }
            if (hp->slot1->state == 1) {
                flush(hp, &hp->slot1);
            } else if (hp->slot0->state == 1) {
                flush(hp, &hp->slot0);
            } else if (hp->slot0->state == 0 && hp->slot1->state == 0 && hp->slot2->state == 1) {
                flush(hp, &hp->slot2);
            }
        } else if (h.type == 0) {
            for (;;) {
                if ((ab = HVQM4BufaGetFree(hp->audioPool)) != NULL) {
                    break;
                }
                if (HVQM4PlayerShutdown != 0) {
                    goto next;
                }
                VIWaitForRetrace();
            }
            {
                s32 v = buf[0];
                void* out = ab->data;
                ab->size = v << 2;
                HVQM4DecSoundDecode(hp->decSound, &h, v, buf + 1, hp->audioTrack, out);
            }
            HVQM4BufaSetDisp(hp->audioPool, ab);
        } else {
            return 0;
        }
    next:
        if (i >= 4 && !(i & 1) && hp->shortGop != 0) {
            break;
        }
        if (!(i & 1)) {
            if (hp->var_skip_wait == 0 && hp->mode == 1) {
                s32 lv = (s32)OSDisableInterrupts();
                hp->stepWait++;
                OSRestoreInterrupts(lv);
                for (;;) {
                    if (hp->stepWait <= 0) {
                        break;
                    }
                    if (HVQM4PlayerShutdown != 0 || hp->stop != 0) {
                        hp->stepWait = 0;
                        break;
                    }
                    VIWaitForRetrace();
                }
            }
            hp->var_skip_wait = 0;
        }
    }
    return 1;
}

static inline HVQM4PlayerEx* idpB(HVQM4PlayerEx* x){return x;}
static void* HVQM4PlayerThread(void* arg)
{
    HVQM4PlayerEx* p = idpB(arg);
    u32 n;
    s32 pos;
    s32 next;
    s32 prev;
    FrameHdrB hdr;
    u32 i;
    u32 start;

    n = p->total_gops;
    p->frameUsec = p->usec_per_frame;
    p->retraceUsec = 0;
    start = HVQM4StreamTell(p->file);
    do {
        HVQM4StreamSeek(p->file, start);
        for (i = 0; i < n;) {
            if (p->stop != 0 || HVQM4PlayerShutdown != 0) {
                break;
            }
            pos = HVQM4StreamTell(p->file);
            if (0 >= HVQM4StreamRead(&hdr, 0x14, p->file)) {
                break;
            }
            prev = pos - hdr.prev;
            next = pos + hdr.size + 0x14;
            if (HVQM4PlayerDecodeGop(p, &hdr, hdr.size) == 0) {
                break;
            }
            switch ((s32)p->mode) {
            case 4:
                if (i == 0) {
                    p->mode = 2;
                    HVQM4StreamSeek(p->file, pos);
                } else {
                    HVQM4StreamSeek(p->file, prev);
                    i--;
                }
                break;
            case 3:
                if (i + 1 == n) {
                    p->mode = 2;
                    HVQM4StreamSeek(p->file, pos);
                } else {
                    HVQM4StreamSeek(p->file, next);
                    i++;
                }
                break;
            case 2:
                HVQM4StreamSeek(p->file, pos);
                {
                    s32 e = (s32)OSDisableInterrupts();
                    p->stepWait++;
                    OSRestoreInterrupts(e);
                }
                for (;;) {
                    if (p->stepWait <= 0) {
                        break;
                    }
                    if (HVQM4PlayerShutdown != 0 || p->stop != 0) {
                        p->stepWait = 0;
                        break;
                    }
                    VIWaitForRetrace();
                }
                break;
            default:
                HVQM4StreamSeek(p->file, next);
                i++;
                break;
            }
        }
    } while (p->loop != 0 && p->stop == 0 && HVQM4PlayerShutdown == 0);

    if (p->slot1->state == 1) {
        p->slot1->state = 0;
        p->slot1->bufv->inUse = 1;
        DCFlushRangeNoSync(p->slot1->bufv->data, p->slot1->bufv->size);
        HVQM4BufvSetDisp(p->hBufv, p->slot1->bufv);
    } else if (p->slot0->state == 1) {
        p->slot0->state = 0;
        p->slot0->bufv->inUse = 1;
        DCFlushRangeNoSync(p->slot0->bufv->data, p->slot0->bufv->size);
        HVQM4BufvSetDisp(p->hBufv, p->slot0->bufv);
    } else if (p->slot0->state == 0 && p->slot1->state == 0) {
        if (p->slot2->state == 1) {
            p->slot2->state = 0;
            p->slot2->bufv->inUse = 1;
            DCFlushRangeNoSync(p->slot2->bufv->data, p->slot2->bufv->size);
            HVQM4BufvSetDisp(p->hBufv, p->slot2->bufv);
        }
    }
    p->videoLeft = HVQM4BufvGetCount(p->hBufv);
    if (p->audioPool == 0 || HVQM4PlayerShutdown != 0 || p->stop != 0) {
        p->audioLeft = 0;
    } else {
        p->audioLeft = HVQM4BufaGetCount(p->audioPool);
    }
    p->buffering = 0;
    if (HVQM4PlayerShutdown == 0 && p->stop == 0 && p->playing != 0) {
        while (HVQM4BufvChkDisp(p->hBufv) != 0 && HVQM4PlayerShutdown == 0 && p->stop == 0) {
        }
        if (p->audioPool) {
            while (0 != HVQM4BufaChkDisp(p->audioPool) && HVQM4PlayerShutdown == 0 && p->stop == 0) {
            }
        }
    }
    p->playing = 0;
    while (HVQM4StreamIsReading(p->file) != 0 && HVQM4PlayerShutdown == 0 && p->stop == 0) {
    }
    p->running = 0;
    return 0;
}

void HVQM4PlayerInitAll(void) {
    HVQM4PlayerList = 0;
    HVQM4PlayerShutdown = 0;
    HVQM4StreamClearAbort();
}

void HVQM4PlayerClearList(void) {
    HVQM4PlayerExNode* node;
    HVQM4PlayerEx* key;

    while (HVQM4PlayerList != NULL) {
        node = HVQM4PlayerList;
        key = node->hp;
        if (node != NULL) {
        while (node != NULL) {
            if (key == node->hp) {
                if (node->prev != NULL) {
                    node->prev->next = node->next;
                }
                if (node->next != NULL) {
                    node->next->prev = node->prev;
                }
                if (node->prev == NULL) {
                    if (node->next == NULL) {
                        HVQM4PlayerList = NULL;
                    } else {
                        HVQM4PlayerList = node->next;
                    }
                }
                HSD_Free(node);
                break;
            }
            node = node->next;
        }
        }
    }
}

s32 HVQM4PlayerRelease(HVQM4PlayerEx* p, s32* err) {
    s32 ret = 1;

    if (p->file != NULL) {
        if (HVQM4StreamGetDvdStatus(p->file) == -1) {
            if (err != NULL) {
                *err = 0xC;
            }
            ret = 0;
        }
        HVQM4StreamClose(p->file);
        p->file = NULL;
    }
    if (p->read_buff != NULL) {
        HSD_Free(p->read_buff);
        p->read_buff = NULL;
        p->read_buff_size = 0;
    }
    if (p->workbuff != NULL) {
        HVQM4Free(p->workbuff);
        p->workbuff = NULL;
    }
    if (p->hBufv != NULL) {
        HVQM4BufvDestroy(p->hBufv);
        p->hBufv = NULL;
    }
    if (p->audioPool != NULL) {
        HVQM4BufaDestroy(p->audioPool);
        p->audioPool = NULL;
    }
    if (p->decSound != NULL) {
        HVQM4DecSoundClose(p->decSound);
        p->decSound = NULL;
    }
    if (p->playerThreadStack != NULL) {
        HVQM4Free(p->playerThreadStack);
        p->playerThreadStack = NULL;
    }
    HVQM4Free(p);
    return ret;
}

static s32 initAudio(HVQM4PlayerEx* p, s32* err) {
    u32 n;
    u32 size;
    if (p->audioInfo.samples_per_sec == 0 && p->audioInfo.channels == 0) {
        return 1;
    }
    if ((p->decSound = HVQM4DecSoundCreate(&p->audioInfo)) == 0) {
        *err = 0xB;
        return 0;
    }
    n = HVQM4DecSoundMaxDecodeSize(p->decSound, p->max_audio_record_size, HVQM4PlayerExGetMaxAudioTrack(p) + 1);
    if (n == 0) {
        size = p->audioInfo.samples_per_sec;
        size *= p->usec_per_frame;
        size = ((size / 1000000) + 0x40) * 4 & ~0x7F;
    } else {
        size = (n + 0x40) & ~0x1F;
    }
    p->audioPool = HVQM4BufaCreate(size, p->bufCount * 2);
    if (p->audioPool == 0) {
        *err = 0xA;
        return 0;
    }
    return 1;
}

static void reserve(HVQM4PlayerEx* p, u32 n) {
    if (n > p->read_buff_size) {
        if (p->read_buff != NULL) {
            void* t = p->read_buff;
            p->read_buff = NULL;
            HSD_Free(t);
            p->read_buff_size = 0;
        }
        p->read_buff_size = (n + 0x7FFF) & ~0x7FFF;
        p->read_buff = HSD_Alloc(p->read_buff_size);
        if (p->read_buff == NULL) {
            __assert("HVQM4PlayerDx.c", 0x2D2, "hp->read_buff");
        }
    }
}

static void* newNode(void) {
    void* new = HSD_Alloc(0xC);
    if (new == NULL) {
        __assert("HVQM4PlayerDx.c", 0xB3, "new");
    }
    return new;
}

HVQM4PlayerEx* HVQM4PlayerExOpen(const char* path, s32 buf_count, s32 prio, u32 ssiz, s32 cpu, void* cb, void* a6, s32* err, void (*idle)(void)) {
    s32 dummy;
    HVQM4PlayerEx* hp;
    HVQM4PlayerExNode* node;

    if (err == NULL) {
        err = &dummy;
    }
    if (HVQM4PlayerShutdown != 0) {
        *err = 0xD;
        return NULL;
    }
    hp = HVQM4Alloc(0x440);
    if (hp == NULL) {
        __assert("HVQM4PlayerDx.c", 0x4CD, "(hp = (hHVQM4PlayerEx)HVQM4Alloc(OSRoundUp32B(sizeof(HVQM4PlayerEx)))) != NULL");
    }
    hp->file = 0;
    hp->workbuff = NULL;
    hp->audioPool = 0;
    hp->hBufv = 0;
    hp->decSound = 0;
    hp->audioTrack = 0;
    hp->playerThreadStack = NULL;
    hp->read_buff = NULL;
    hp->read_buff_size = 0;
    hp->bufCount = buf_count;
    hp->readyCallback = 0;
    hp->readyArg = 0;
    hp->mode = 0;
    hp->var_skip_wait = 0;
    hp->shortGop = 0;
    hp->stepWait = 0;
    hp->newestOnly = 0;
    hp->emptyFetches = 0;
    hp->playing = 0;
    hp->ready = 0;
    hp->measureTicks = 0;
    hp->readTicks = 0;
    hp->decodeTicks = 0;
    hp->queuedFrames = 0;
    switch ((s32)VIGetTvFormat()) {
    case 0:
    case 2:
        hp->usecPerRetrace = 0x412B;
        break;
    case 1:
        hp->usecPerRetrace = 0x4E20;
        break;
    }
    if ((hp->file = HVQM4StreamOpen(path, cb, hp, a6)) == 0) {
        HVQM4PlayerRelease(hp, NULL);
        *err = 2;
        return NULL;
    }
    HVQM4StreamSetIdleCallback(hp->file, idle);
    if (HVQM4StreamRead(hp->hdr, 0x44, hp->file) <= 0) {
        HVQM4PlayerRelease(hp, NULL);
        *err = 3;
        return NULL;
    }
    HVQM4StreamSetIdleCallback(hp->file, 0);
    if ((s32)strncmp((char*)String__HVQM4_1_5, (char*)hp->hdr, (s32)strlen((char*)String__HVQM4_1_5)) != 0) {
        HVQM4PlayerRelease(hp, NULL);
        *err = 4;
        return NULL;
    }
    HVQM4InitDecoder();
    HVQM4InitSeqObj(&hp->seqObj, &hp->videoInfo);
    hp->frame_width = hp->seqObj.frame_width;
    hp->frame_height = hp->seqObj.frame_height;
    if ((hp->workbuff = HVQM4Alloc((HVQM4BuffSize(&hp->seqObj) + 0x1F) & ~0x1F)) == NULL) {
        __assert("HVQM4PlayerDx.c", 0x52A, "( hp->workbuff = (void *)HVQM4Alloc(OSRoundUp32B(worksize)) ) != NULL");
    }
    HVQM4SetBuffer(&hp->seqObj, hp->workbuff);
    if (!initVideo(hp)) {
        HVQM4PlayerRelease(hp, NULL);
        *err = 9;
        return NULL;
    }
    if (!initAudio(hp, err)) {
        HVQM4PlayerRelease(hp, NULL);
        *err = 0xA;
        return NULL;
    }
    reserve(hp, hp->max_frame_size);
    ssiz = (ssiz + 0x1F) & ~0x1F;
    if ((hp->playerThreadStack = HVQM4Alloc(ssiz)) == NULL) {
        __assert("HVQM4PlayerDx.c", 0x54A, "(hp->playerThreadStack = HVQM4Alloc(ssiz)) != NULL");
    }
    if (OSCreateThread(&hp->thread, HVQM4PlayerThread, hp, hp->playerThreadStack + ssiz, ssiz, prio, 0) == 0) {
        __assert("HVQM4PlayerDx.c", 0x558, "res");
    }
    hp->running = 1;
    hp->buffering = 1;
    hp->stop = 0;
    node = newNode();
    node->hp = hp;
    node->next = HVQM4PlayerList;
    node->prev = NULL;
    if (HVQM4PlayerList != NULL) {
        HVQM4PlayerList->prev = node;
    }
    HVQM4PlayerList = node;
    hp->measureTicks = 1;
    return hp;
}

void HVQM4PlayerExSetLoop(HVQM4PlayerEx* hp, u32 loop) {
    hp->loop = loop;
}

s32 HVQM4PlayerExClose(HVQM4PlayerEx* p, u32* out)
{
    HVQM4PlayerExNode* cur;
    s32 result;
    s32 flag;
    u8 auStack[8];

    result = 1;
    OSJoinThread(&p->thread, auStack);
    if ((cur = HVQM4PlayerList) != NULL) {
        while (cur != NULL) {
            if (p == cur->hp) {
                if (cur->prev != NULL) {
                    cur->prev->next = cur->next;
                }
                if (cur->next != NULL) {
                    cur->next->prev = cur->prev;
                }
                if (cur->prev == NULL) {
                    if (cur->next == NULL) {
                        HVQM4PlayerList = NULL;
                    } else {
                        HVQM4PlayerList = cur->next;
                    }
                }
                HSD_Free(cur);
                break;
            }
            cur = cur->next;
        }
    }
    flag = 1;
    if (p->file != 0) {
        if (HVQM4StreamGetDvdStatus(p->file) == -1) {
            if (out != NULL) {
                *out = 0xc;
            }
            flag = 0;
        }
        HVQM4StreamClose(p->file);
        p->file = 0;
    }
    if (p->read_buff != NULL) {
        HSD_Free(p->read_buff);
        p->read_buff = NULL;
        p->read_buff_size = 0;
    }
    if (p->workbuff != NULL) {
        HVQM4Free(p->workbuff);
        p->workbuff = NULL;
    }
    if (p->hBufv != 0) {
        HVQM4BufvDestroy(p->hBufv);
        p->hBufv = 0;
    }
    if (p->audioPool != 0) {
        HVQM4BufaDestroy(p->audioPool);
        p->audioPool = 0;
    }
    if (p->decSound != 0) {
        HVQM4DecSoundClose(p->decSound);
        p->decSound = 0;
    }
    if (p->playerThreadStack != NULL) {
        HVQM4Free(p->playerThreadStack);
        p->playerThreadStack = NULL;
    }
    HVQM4Free(p);
    if (flag == 0) {
        result = 0;
    }
    if (HVQM4PlayerShutdown == 1) {
        if (out != NULL) {
            *out = 0xd;
        }
        result = 0;
    }
    return result;
}

void fn_HVQM4PlayerExSetReadyCallback(
    HVQM4PlayerEx* hp, void (*fn)(HVQM4PlayerEx* hp, s32 arg), s32 arg) {
    hp->readyCallback = fn;
    hp->readyArg = arg;
}

s32 HVQM4PlayerExStart(HVQM4PlayerEx* hp) {
    OSResumeThread(&hp->thread);
    return 1;
}

s32 HVQM4PlayerExIsReady(HVQM4PlayerEx* hp) {
    if (hp != NULL) {
        return hp->ready;
    }
    return 0;
}

u32 HVQM4PlayerExIsRunning(HVQM4PlayerEx* hp) {
    return hp->running;
}

u32 HVQM4PlayerExGetWidth(HVQM4PlayerEx* hp) {
    return hp->frame_width;
}

u32 HVQM4PlayerExGetHeight(HVQM4PlayerEx* hp) {
    return hp->frame_height;
}

u32 HVQM4PlayerExGetSampleRate(HVQM4PlayerEx* hp) {
    return hp->audioInfo.samples_per_sec;
}

/* The frame's picture (HVQM4Bufv.data; lbhvqm_DispThread copies it out). */
void* HVQM4BufvGetData(HVQM4Bufv* b) {
    return b->data;
}

/* Sets the frame buffer's inUse word (0 from lbhvqm_DispThread: the frame is dropped). */
void HVQM4BufvSetInUse(HVQM4Bufv* b, u32 inUse) {
    b->inUse = inUse;
}

HVQM4Bufv* fn_HVQM4PlayerExGetPicture(HVQM4PlayerEx* p) {
    HVQM4Bufv* n;
    HVQM4Bufv* next;

    if (p == NULL || p->buffering != 0) {
        return NULL;
    }
    if (HVQM4PlayerShutdown != 0 || p->stop != 0) {
        while ((n = HVQM4BufvGetDisp(p->hBufv)) != NULL) {
            n->inUse = 0;
        }
    } else {
        n = HVQM4BufvGetDisp(p->hBufv);
        if (n != NULL && p->newestOnly != 0) {
            while ((next = HVQM4BufvGetDisp(p->hBufv)) != NULL) {
                n->inUse = 0;
                n = next;
            }
        }
        if (n == NULL) {
            p->emptyFetches = p->emptyFetches + 1;
        }
        if (p->measureTicks != 0) {
            p->queuedFrames = HVQM4BufvGetCount(p->hBufv);
        }
    }
    return n;
}

u16* HVQM4BufaGetData(AudioBuf_8045DAE4* a) {
    return a->data;
}

u32 HVQM4BufaGetSize(AudioBuf_8045DAE4* a) {
    return a->size;
}

/* Returns an audio frame to the pool (lbhvqm's audio callback, once the record is played). */
void HVQM4PlayerExReturnAudio(HVQM4PlayerEx* hp, AudioBuf_8045DAE4* a) {
    HVQM4BufaSetFree(hp->audioPool, a);
}

AudioBuf_8045DAE4* HVQM4PlayerExGetAudio(HVQM4PlayerEx* p) {
    AudioBuf_8045DAE4* r;
    AudioBuf_8045DAE4* next;

    if (p->buffering != 0 || p->playing == 0) {
        return NULL;
    }
    if (p->audioPool == NULL) {
        return NULL;
    }
    if (HVQM4PlayerShutdown != 0) {
        while ((r = HVQM4BufaGetDisp(p->audioPool)) != NULL) {
            HVQM4BufaSetFree(p->audioPool, r);
        }
    } else {
        r = HVQM4BufaGetDisp(p->audioPool);
        if (r != NULL && p->newestOnly != 0) {
            while ((next = HVQM4BufaGetDisp(p->audioPool)) != NULL) {
                HVQM4BufaSetFree(p->audioPool, r);
                r = next;
            }
        }
    }
    return r;
}

u32 HVQM4PlayerExGetMaxAudioTrack(HVQM4PlayerEx* hp) {
    return hp->audioInfo.var_track_num & 0xF;
}

s32 HVQM4PlayerExControlNormal(HVQM4PlayerEx* p) {
    BOOL enabled;
    HVQM4Bufv* q;
    u32 z;
    AudioBuf_8045DAE4* v;

    enabled = OSDisableInterrupts();
    if (p->mode != 0) {
        if (p->audioPool != 0) {
            while ((v = HVQM4BufaGetDisp(p->audioPool)) != 0) {
                HVQM4BufaSetFree(p->audioPool, v);
            }
        }
        z = 0;
        while ((q = HVQM4BufvGetDisp(p->hBufv)) != NULL) {
            q->inUse = z;
        }
        p->buffering = 1;
    }
    p->mode = 0;
    OSRestoreInterrupts(enabled);
    p->newestOnly = 0;
    enabled = OSDisableInterrupts();
    if (p->stepWait > 0) {
        p->stepWait -= 1;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

s32 HVQM4PlayerExControlStep(HVQM4PlayerEx* hp) {
    BOOL enabled;

    hp->mode = 1;
    hp->var_skip_wait = 1;
    hp->newestOnly = 0;
    enabled = OSDisableInterrupts();
    if (hp->stepWait > 0) {
        hp->stepWait -= 1;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

s32 HVQM4PlayerExControlExit(HVQM4PlayerEx* hp) {
    hp->stop = 1;
    hp->shortGop = 1;
    return 1;
}

void HVQM4PictureToTexture(u8* src, u8* dst, u32 w, u32 h) {
    u32* d;
    s32 x;
    s32 y;
    u32* s0;
    u32* s1;
    u32* s2;
    u32* s3;
    u32* dd;
    u8* u0;
    u8* u1;
    u8* u2;
    u8* u3;
    u8* v0;
    u8* v1;
    u8* v2;
    u8* v3;

    s0 = (u32*)src;
    d = (u32*)dst;
    s1 = s0 + (w >> 2);
    s2 = s1 + (w >> 2);
    s3 = s2 + (w >> 2);
    for (y = h; y > 0; y -= 4) {
        for (x = w; x > 0; x -= 8) {
            d[0] = s0[0];
            d[1] = s0[1];
            s0 += 2;
            d[2] = s1[0];
            d[3] = s1[1];
            s1 += 2;
            d[4] = s2[0];
            d[5] = s2[1];
            s2 += 2;
            d[6] = s3[0];
            d[7] = s3[1];
            s3 += 2;
            d += 8;
        }
        s0 = s3;
        s1 = s0 + (w >> 2);
        s2 = s1 + (w >> 2);
        s3 = s2 + (w >> 2);
    }

    u0 = src + w * h;
    dd = (u32*)(dst + w * h);
    u1 = u0 + (w >> 1);
    u2 = u1 + (w >> 1);
    v0 = u0 + (w >> 1) * (h >> 1);
    u3 = u2 + (w >> 1);
    v1 = v0 + (w >> 1);
    v2 = v1 + (w >> 1);
    v3 = v2 + (w >> 1);
    for (y = h >> 1; y > 0; y -= 4) {
        for (x = (w >> 1); x > 0; x -= 4) {
            dd[0] = (u0[0] << 24) | (v0[0] << 16) | (u0[1] << 8) | v0[1];
            dd[1] = (u0[2] << 24) | (v0[2] << 16) | (u0[3] << 8) | v0[3];
            u0 += 4;
            v0 += 4;
            dd[2] = (u1[0] << 24) | (v1[0] << 16) | (u1[1] << 8) | v1[1];
            dd[3] = (u1[2] << 24) | (v1[2] << 16) | (u1[3] << 8) | v1[3];
            u1 += 4;
            v1 += 4;
            dd[4] = (u2[0] << 24) | (v2[0] << 16) | (u2[1] << 8) | v2[1];
            dd[5] = (u2[2] << 24) | (v2[2] << 16) | (u2[3] << 8) | v2[3];
            u2 += 4;
            v2 += 4;
            dd[6] = (u3[0] << 24) | (v3[0] << 16) | (u3[1] << 8) | v3[1];
            dd[7] = (u3[2] << 24) | (v3[2] << 16) | (u3[3] << 8) | v3[3];
            u3 += 4;
            v3 += 4;
            dd += 8;
        }
        u0 = u3;
        v0 = v3;
        u1 = u0 + (w >> 1);
        v1 = v0 + (w >> 1);
        u2 = u1 + (w >> 1);
        v2 = v1 + (w >> 1);
        u3 = u2 + (w >> 1);
        v3 = v2 + (w >> 1);
    }
    DCFlushRange(dst, w * h + (w >> 1) * (h >> 1) * 2);
}
