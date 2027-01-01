#include "types.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/vi.h"
#include "dolphin/ax.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/arq.h"
#include "dolphin/ar.h"
#include "dolphin/mix.h"
#include "msl/string.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/synth.h"
#include "game/lbhvqm.h"
#include "game/hvqm4playerdx.h"
#include "game/lbaudio.h"
#include "game/lbarchive.h"
#include "game/gcpmemcard.h"
#include "game/lbdvd.h"

void lbhvqm_SetupPictureTev(void) {
    GXSetCullMode(0);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(1, 1, 4, 0x3C, 0, 0x7D);
    GXInvalidateTexAll();
    GXSetNumTexGens(2);
    GXSetNumChans(1);
    GXSetNumTevStages(6);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetTevKAlphaSel(0, 4);
    GXSetTevSwapMode(0, 0, 1);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevColorIn(0, 0xD, 8, 0xA, 8);
    GXSetTevColorOp(0, 0, 2, 0, 1, 2);
    GXSetTevAlphaIn(0, 6, 4, 5, 4);
    GXSetTevAlphaOp(0, 0, 2, 0, 1, 2);
    GXSetTevKAlphaSel(1, 4);
    GXSetTevSwapMode(1, 0, 2);
    GXSetTevOrder(1, 0, 0, 4);
    GXSetTevColorIn(1, 0xD, 8, 0xA, 8);
    GXSetTevColorOp(1, 0, 2, 0, 1, 3);
    GXSetTevAlphaIn(1, 6, 4, 5, 4);
    GXSetTevAlphaOp(1, 0, 2, 0, 1, 3);
    GXSetTevOrder(2, 0xFF, 0xFF, 0xFF);
    GXSetTevColorIn(2, 0xF, 4, 0xE, 2);
    GXSetTevColorOp(2, 0, 0, 0, 0, 0);
    GXSetTevAlphaIn(2, 7, 2, 6, 1);
    GXSetTevAlphaOp(2, 1, 0, 0, 0, 0);
    GXSetTevKColorSel(2, 0xC);
    GXSetTevKAlphaSel(2, 0x1C);
    GXSetTevOrder(3, 1, 1, 0xFF);
    GXSetTevColorIn(3, 0xF, 8, 0xE, 0);
    GXSetTevColorOp(3, 0, 0, 1, 0, 0);
    GXSetTevAlphaIn(3, 7, 4, 6, 0);
    GXSetTevAlphaOp(3, 0, 0, 1, 0, 0);
    GXSetTevKColorSel(3, 0xD);
    GXSetTevKAlphaSel(3, 0x1D);
    GXSetTevSwapMode(3, 0, 0);
    GXSetTevOrder(4, 0xFF, 0xFF, 0xFF);
    GXSetTevColorIn(4, 0xF, 6, 0xE, 0);
    GXSetTevColorOp(4, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(4, 7, 3, 6, 0);
    GXSetTevAlphaOp(4, 1, 0, 0, 1, 0);
    GXSetTevKColorSel(4, 0xE);
    GXSetTevKAlphaSel(4, 0x1E);
    GXSetTevOrder(5, 0xFF, 0xFF, 0xFF);
    GXSetTevColorIn(5, 0, 1, 0xE, 0xF);
    GXSetTevColorOp(5, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(5, 7, 7, 7, 7);
    GXSetTevAlphaOp(5, 0, 0, 0, 1, 0);
    GXSetTevSwapMode(5, 0, 0);
    GXSetTevKColorSel(5, 0xF);
    {
        GXColorS10 c = { -111, 0, -138, 68 };
        GXSetTevColorS10(1, c);
    }
    {
        GXColor k = { 0x66, 0x00, 0xFF, 0x32 };
        GXSetTevKColor(0, k);
    }
    {
        GXColor k = { 0x94, 0x00, 0x94, 0x94 };
        GXSetTevKColor(1, k);
    }
    {
        GXColor k = { 0xCB, 0x00, 0x05, 0xCF };
        GXSetTevKColor(2, k);
    }
    {
        GXColor k = { 0x00, 0xFF, 0x00, 0x00 };
        GXSetTevKColor(3, k);
    }
    GXSetTevSwapModeTable(0, 0, 1, 2, 3);
    GXSetTevSwapModeTable(1, 0, 3, 3, 3);
    GXSetTevSwapModeTable(2, 0, 0, 3, 0);
    GXSetAlphaCompare(7, 0, 1, 7, 0);
    GXSetBlendMode(0, 1, 0, 0);
}

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

static inline void vtx(f32 x, f32 y, u8 c, u16 s, u16 t) {
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.u8 = c;
    GXWGFifo.u8 = c;
    GXWGFifo.u8 = c;
    GXWGFifo.u8 = c;
    GXWGFifo.u16 = s;
    GXWGFifo.u16 = t;
}

void lbhvqm_DrawPicture(u8* image, u32 w, u32 h, u8 alpha, Mtx* mtx, f32 x0, f32 y0, f32 x1, f32 y1) {
    Mtx m;
    GXTexObj tex0;
    GXTexObj tex1;

    if (image == NULL) {
        return;
    }
    HSD_StateInvalidate(-1);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    if (mtx != NULL) {
        PSMTXConcat(m, *mtx, m);
    }
    GXLoadPosMtxImm(m, 0);
    lbhvqm_SetupPictureTev();
    GXInitTexObj((struct _GXTexObj*)&tex0, image, w, h, 1, 0, 0, 0);
    GXInitTexObjLOD((struct _GXTexObj*)&tex0, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    GXLoadTexObj((struct _GXTexObj*)&tex0, 1);
    GXInitTexObj((struct _GXTexObj*)&tex1, image + w * h, w / 2, h / 2, 3, 0, 0, 0);
    GXInitTexObjLOD((struct _GXTexObj*)&tex1, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    GXLoadTexObj((struct _GXTexObj*)&tex1, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(7, 9, 1, 4, 0);
    GXSetVtxAttrFmt(7, 11, 1, 5, 0);
    GXSetVtxAttrFmt(7, 13, 1, 2, 0);
    GXSetChanCtrl(4, 1, 1, 1, 1, 0, 2);
    GXInvalidateVtxCache();
    GXBegin(0x80, 7, 4);
    vtx(x0, y0, alpha, 0, 0);
    vtx(x1, y0, alpha, 1, 0);
    vtx(x1, y1, alpha, 1, 1);
    vtx(x0, y1, alpha, 0, 1);
    HSD_StateInvalidate(-1);
    HSD_StateInitTev();
    HSD_ClearVtxDesc();
    HSD_StateSetZMode(1, 3, 1);
    GXSetTevSwapMode(0, 0, 0);
    GXSetTevSwapMode(1, 0, 0);
    GXSetTevSwapMode(2, 0, 0);
    GXSetTevSwapMode(3, 0, 0);
    GXSetTevSwapModeTable(0, 0, 1, 2, 3);
    GXSetTevSwapModeTable(1, 0, 0, 0, 3);
    GXSetTevSwapModeTable(2, 1, 1, 1, 3);
    GXSetTevSwapModeTable(3, 2, 2, 2, 3);
}

static s32 lbhvqm_pauseRequest;
static s32 lbhvqm_paused;
static void* vDispStack; /* the display thread's stack */
static s32 lbhvqm_threadRunning;
static u16* lbhvqm_audioRecPtr;
static s32 lbhvqm_audioBufIdx;
static u32 lbhvqm_audioRecLeft;
static u8* asend_buff;
static AudioBuf_8045DAE4* lbhvqm_audioRec;
static struct HVQM4PlayerEx* lbhvqm_audioPlayer;
static LbMovieNode* lbhvqm_movieList;

void* lbhvqm_DispThread(void* arg) {
    LbMovieNode* n;
    struct HVQM4Bufv* buf;
    u32 width;
    void* picture;
    LbMovie* p;

    while (lbhvqm_threadRunning != 0) {
        for (n = lbhvqm_movieList; n != NULL; n = n->next) {
            p = n->movie;
            if (p != NULL && p->player != NULL && lbhvqm_paused == 0 && HVQM4PlayerIsFrameDue(p->player)) {
                buf = fn_HVQM4PlayerExGetPicture(p->player);
                if (buf != NULL) {
                    p->picture_ready = 1;
                    picture = HVQM4BufvGetData(buf);
                    width = HVQM4PlayerExGetWidth(p->player);
                    HVQM4PictureToTexture(picture, p->picture_buff, width, HVQM4PlayerExGetHeight(p->player));
                    HVQM4BufvSetInUse(buf, 0);
                }
            }
        }
        VIWaitForRetrace();
    }
    return NULL;
}

void lbhvqm_RunMovieVoices(u32 request) {
    if (lbhvqm_voice[0] != NULL) {
        AXSetVoiceState(lbhvqm_voice[0], 1);
    }
    if (lbhvqm_voice[1] != NULL) {
        AXSetVoiceState(lbhvqm_voice[1], 1);
    }
}

static char String__lbhvqm_c[] = "lbhvqm.c";
static char String__vDispStack[] = "vDispStack";
static char String__movie_picture_buff[] = "movie->picture_buff";
static char String__asend_buff_alloc_error[] = "asend_buff alloc error !\n";

OSMutex lbhvqm_playerMutex;
OSThread lbhvqm_dispThread;
u32 lbhvqm_aramBuf[2][8];
static u16* var_lbhvqm_audioBuf[2][8];
static ARQRequest var_lbhvqm_arqRequest[2][8];

/* HVQM4PlayerDx.c takes buf_count as s32 (a u8 one there narrows it again); the call here narrows it, so this form stays local */
HVQM4PlayerEx* HVQM4PlayerExOpen(const char* path, u8 buf_count, s32 prio, u32 ssiz, s32 cpu, void* cb, void* a6, s32* err, void (*idle)(void));

/* Stands in for a dead-stripped function that touched the .bss objects first
 * (it fixes their layout order); the linker drops it. */
void lbhvqm_80077440_stripped(void) {
    memset(&lbhvqm_playerMutex, 0, sizeof(lbhvqm_playerMutex));
    memset(&lbhvqm_dispThread, 0, sizeof(lbhvqm_dispThread));
    memset(lbhvqm_aramBuf, 0, sizeof(lbhvqm_aramBuf));
    memset(var_lbhvqm_audioBuf, 0, sizeof(var_lbhvqm_audioBuf));
    memset(var_lbhvqm_arqRequest, 0, sizeof(var_lbhvqm_arqRequest));
}

/* plain static helpers: their literals take the .sdata slots where they are defined ("new" ahead of vDispStackSize,
 * "res" ahead of lbhvqm_voice); both are inlined into their callers and the copies stripped. */
static void addNode(LbMovie* movie) {
    LbMovieNode* new;

    new = HSD_Alloc(0xC);
    if (new == NULL) {
        __assert(String__lbhvqm_c, 0x2E, "new");
    }
    new->movie = movie;
    new->next = lbhvqm_movieList;
    new->prev = NULL;
    if (lbhvqm_movieList != NULL) {
        lbhvqm_movieList->prev = new;
    }
    lbhvqm_movieList = new;
}

s32 vDispStackSize = 0x1000;

static void startThread(s32 size) {
    BOOL intr = OSEnableInterrupts();

    vDispStack = HSD_Alloc(size);
    if (vDispStack == NULL) {
        __assert(String__lbhvqm_c, 0x1B7, String__vDispStack);
    }
    if (!OSCreateThread(&lbhvqm_dispThread, lbhvqm_DispThread, NULL, (u8*)vDispStack + size, size, 8, 0)) {
        __assert(String__lbhvqm_c, 0x1C1, "res");
    }
    lbhvqm_threadRunning = 1;
    OSResumeThread((struct OSThread*)&lbhvqm_dispThread);
    OSRestoreInterrupts(intr);
}

AXVPB* lbhvqm_voice[2] = { NULL, NULL };

static void lbhvqm_StreamAudioBlock(HVQM4PlayerEx* hp, s32 arg1) {
    void (*cb)(u32);
    u16** br;
    AudioBuf_8045DAE4* x;
    u16* l;
    u16* r;
    u16* end;

    l = var_lbhvqm_audioBuf[0][lbhvqm_audioBufIdx];
    br = var_lbhvqm_audioBuf[1];
    r = br[lbhvqm_audioBufIdx];
    end = l + 0xA0;
    if (lbhvqm_paused != 0) {
        while (l < end) {
            *l++ = 0;
            *r++ = 0;
        }
    }
    while (l < end) {
        if (lbhvqm_audioRecLeft == 0) {
            if (lbhvqm_audioRec != NULL) {
                HVQM4PlayerExReturnAudio(hp, lbhvqm_audioRec);
            }
            x = HVQM4PlayerExGetAudio(hp);
            if (x == NULL) {
                break;
            }
            lbhvqm_audioRec = x;
            lbhvqm_audioRecPtr = HVQM4BufaGetData(x);
            lbhvqm_audioRecLeft = HVQM4BufaGetSize(lbhvqm_audioRec);
        }
        *l++ = lbhvqm_audioRecPtr[0];
        *r++ = lbhvqm_audioRecPtr[1];
        lbhvqm_audioRecPtr += 2;
        lbhvqm_audioRecLeft -= 4;
    }
    while (l < end) {
        *l++ = 0;
        *r++ = 0;
    }
    DCFlushRange(var_lbhvqm_audioBuf[0][lbhvqm_audioBufIdx], 0x140);
    DCFlushRange(br[lbhvqm_audioBufIdx], 0x140);
    if (arg1 != 0) {
        cb = lbhvqm_RunMovieVoices;
    } else {
        cb = NULL;
    }
    ARQPostRequest(&var_lbhvqm_arqRequest[0][lbhvqm_audioBufIdx], 0, 0, 1, (u32)var_lbhvqm_audioBuf[0][lbhvqm_audioBufIdx], lbhvqm_aramBuf[0][lbhvqm_audioBufIdx], 0x140, NULL);
    ARQPostRequest(&var_lbhvqm_arqRequest[1][lbhvqm_audioBufIdx], 0, 0, 1, (u32)br[lbhvqm_audioBufIdx], lbhvqm_aramBuf[1][lbhvqm_audioBufIdx], 0x140, cb);
    lbhvqm_audioBufIdx++;
    lbhvqm_audioBufIdx &= 7;
}

static void lbhvqm_StartMovieAudio(HVQM4PlayerEx* hp, s32 arg) {
    s32 i;
    u32 r;
    AXPBADDR addrL;
    u32 end2;
    u32 start;
    u32 end;
    AXPBADDR addrR;
    u32 start2;

    r = HVQM4PlayerExGetSampleRate(hp);
    if (r == 0) {
        OSReport("no sound data !\n");
        return;
    }
    if (r != 0x7D1C) {
        OSReport("audio samples/sec error ! %d\n", r);
        OSPanic(String__lbhvqm_c, 0x2DF, "stop\n");
    }
    lbhvqm_voice[0] = AXAcquireVoice(0xF, NULL, 0);
    lbhvqm_voice[1] = AXAcquireVoice(0xF, NULL, 0);
    if (lbhvqm_voice[0] != NULL) {
        start = lbhvqm_aramBuf[0][0] >> 1;
        end = start + 0x4FF;
        MIXInitChannel(lbhvqm_voice[0], 0, 0, -0x388, -0x388, 0x7F, 0x7F, 0);
        addrL.loopFlag = 1;
        addrL.format = 10;
        addrL.loopAddressHi = start >> 16;
        addrL.loopAddressLo = start;
        addrL.endAddressHi = end >> 16;
        addrL.endAddressLo = end;
        addrL.currentAddressHi = start >> 16;
        addrL.currentAddressLo = start;
        AXSetVoiceAddr(lbhvqm_voice[0], &addrL);
        AXSetVoiceSrcType(lbhvqm_voice[0], 0);
    }
    if (lbhvqm_voice[1] != NULL) {
        start2 = lbhvqm_aramBuf[1][0] >> 1;
        end2 = start2 + 0x4FF;
        MIXInitChannel(lbhvqm_voice[1], 0, 0, -0x388, -0x388, 0, 0x7F, 0);
        addrR.loopFlag = 1;
        addrR.format = 10;
        addrR.loopAddressHi = start2 >> 16;
        addrR.loopAddressLo = start2;
        addrR.endAddressHi = end2 >> 16;
        addrR.endAddressLo = end2;
        addrR.currentAddressHi = start2 >> 16;
        addrR.currentAddressLo = start2;
        AXSetVoiceAddr(lbhvqm_voice[1], &addrR);
        AXSetVoiceSrcType(lbhvqm_voice[1], 0);
    }
    lbhvqm_audioRec = NULL;
    lbhvqm_audioRecLeft = 0;
    lbhvqm_audioBufIdx = 0;
    for (i = 0; i < 4; i++) {
        lbhvqm_StreamAudioBlock(hp, 0);
    }
    lbhvqm_StreamAudioBlock(hp, 1);
    lbhvqm_audioPlayer = hp;
}

static void lbhvqm_UpdateMovieAudio(void) {
    lbhvqm_paused = lbhvqm_pauseRequest != 0;
    MIXUpdateSettings();
    if (lbhvqm_audioPlayer != NULL) {
        lbhvqm_StreamAudioBlock(lbhvqm_audioPlayer, 0);
    }
}

void lbhvqm_InitMovieSystem(void) {
    HVQM4PlayerInitAll();
    startThread((vDispStackSize + 0x1F) & ~0x1F);
    lbhvqm_movieList = NULL;
}

static inline void removeNode(LbMovie* key) {
    LbMovieNode* n;

    if (key == NULL) {
        return;
    }
    if (lbhvqm_movieList == NULL) {
        return;
    }
    for (n = lbhvqm_movieList; n != NULL; n = n->next) {
        if (key == n->movie) {
            if (n->prev != NULL) {
                n->prev->next = n->next;
            }
            if (n->next != NULL) {
                n->next->prev = n->prev;
            }
            if (n->prev == NULL) {
                if (n->next == NULL) {
                    lbhvqm_movieList = NULL;
                } else {
                    lbhvqm_movieList = n->next;
                }
            }
            HSD_Free(n);
            return;
        }
    }
}

void lbhvqm_ExitMovieSystem(void) {
    void* val;

    HVQM4PlayerClearList();
    if (lbhvqm_threadRunning != 0) {
        lbhvqm_threadRunning = 0;
        (s32)OSJoinThread((struct OSThread*)&lbhvqm_dispThread, &val);
        if (vDispStack != NULL) {
            HSD_Free(vDispStack);
            vDispStack = NULL;
        }
    }
    while (lbhvqm_movieList != NULL) {
        removeNode(lbhvqm_movieList->movie);
    }
}

static inline void allocFrame(LbMovie* movie) {
    u32 size;

    if (movie == NULL) {
        return;
    }
    size = movie->width * movie->height; size = (size + (movie->width / 2) * (movie->height / 2) * 2 + 0x3F) & ~0x3F;
    movie->picture_buff = HSD_Alloc(size);
    if (movie->picture_buff == NULL) {
        __assert(String__lbhvqm_c, 0x1FB, String__movie_picture_buff);
    }
    memset(movie->picture_buff, 0x80, size);
    DCFlushRangeNoSync(movie->picture_buff, size);
    movie->picture_ready = 0;
}

LbMovie* lbhvqm_OpenMovie(const char* path, s32 sound, s32 loop, s32 buf_count, void (*on_pause)(LbMovie* movie), void (*on_resume)(LbMovie* movie)) {
    LbMovie* p;
    LbMovieNode* n;
    HVQM4PlayerEx* h;
    s32 i;
    u32 ar;
    u8* mem;
    s32 err;
    u32 len;

    p = HSD_Alloc(0x28);
    if (p == NULL) {
        __assert(String__lbhvqm_c, 0x375, "movie");
    }
    p->on_pause = on_pause;
    p->on_resume = on_resume;
    h = HVQM4PlayerExOpen(path, buf_count, 0x18, 0x2000, -1, 0, 0, &err, lbDvdCheckDiskError);
    if (h == NULL) {
        if (p != NULL) {
            HSD_Free(p);
        }
        return NULL;
    }
    p->path = path;
    OSLockMutex(&lbhvqm_playerMutex);
    p->player = h;
    OSUnlockMutex(&lbhvqm_playerMutex);
    HVQM4PlayerExSetLoop(p->player, loop);
    p->width = HVQM4PlayerExGetWidth(h);
    p->height = HVQM4PlayerExGetHeight(h);
    allocFrame(p);
    p->sound = sound;
    if (sound != 0) {
        lbaudio_StopBGM();
        lbaudio_StopAllFGM();
        for (i = 0; i < 8; i++) {
            VIWaitForRetrace();
        }
        ar = ARAlloc(0x1400);
        ARFree(&len);
        lbhvqm_aramBuf[0][0] = ar;
        lbhvqm_aramBuf[0][1] = ar + 0x140;
        lbhvqm_aramBuf[0][2] = ar + 0x280;
        lbhvqm_aramBuf[0][3] = ar + 0x3C0;
        lbhvqm_aramBuf[0][4] = ar + 0x500;
        lbhvqm_aramBuf[0][5] = ar + 0x640;
        lbhvqm_aramBuf[0][6] = ar + 0x780;
        lbhvqm_aramBuf[0][7] = ar + 0x8C0;
        lbhvqm_aramBuf[1][0] = ar + 0xA00;
        lbhvqm_aramBuf[1][1] = ar + 0xB40;
        lbhvqm_aramBuf[1][2] = ar + 0xC80;
        lbhvqm_aramBuf[1][3] = ar + 0xDC0;
        lbhvqm_aramBuf[1][4] = ar + 0xF00;
        lbhvqm_aramBuf[1][5] = ar + 0x1040;
        lbhvqm_aramBuf[1][6] = ar + 0x1180;
        lbhvqm_aramBuf[1][7] = ar + 0x12C0;
        asend_buff = HSD_Alloc(0x1400);
        if (asend_buff == NULL) {
            OSPanic(String__lbhvqm_c, 0x24E, String__asend_buff_alloc_error);
        }
        mem = asend_buff;
        var_lbhvqm_audioBuf[0][0] = (u16*)(mem);
        var_lbhvqm_audioBuf[1][0] = (u16*)(mem + 0x140);
        var_lbhvqm_audioBuf[0][1] = (u16*)(mem + 0x280);
        var_lbhvqm_audioBuf[1][1] = (u16*)(mem + 0x3C0);
        var_lbhvqm_audioBuf[0][2] = (u16*)(mem + 0x500);
        var_lbhvqm_audioBuf[1][2] = (u16*)(mem + 0x640);
        var_lbhvqm_audioBuf[0][3] = (u16*)(mem + 0x780);
        var_lbhvqm_audioBuf[1][3] = (u16*)(mem + 0x8C0);
        var_lbhvqm_audioBuf[0][4] = (u16*)(mem + 0xA00);
        var_lbhvqm_audioBuf[1][4] = (u16*)(mem + 0xB40);
        var_lbhvqm_audioBuf[0][5] = (u16*)(mem + 0xC80);
        var_lbhvqm_audioBuf[1][5] = (u16*)(mem + 0xDC0);
        var_lbhvqm_audioBuf[0][6] = (u16*)(mem + 0xF00);
        var_lbhvqm_audioBuf[1][6] = (u16*)(mem + 0x1040);
        var_lbhvqm_audioBuf[0][7] = (u16*)(mem + 0x1180);
        var_lbhvqm_audioBuf[1][7] = (u16*)(mem + 0x12C0);
        MIXInit();
        AXRegisterCallback(lbhvqm_UpdateMovieAudio);
    }
    if (sound != 0) {
        fn_HVQM4PlayerExSetReadyCallback(p->player, lbhvqm_StartMovieAudio, 0);
    } else {
        fn_HVQM4PlayerExSetReadyCallback(p->player, NULL, 0);
    }
    lbhvqm_pauseRequest = 0;
    lbhvqm_paused = 0;
    addNode(p);
    return p;
}

s32 lbhvqm_StartMovie(LbMovie* p) {
    if (p == NULL || p->player == NULL) {
        return 0;
    }
    HVQM4PlayerExStart(p->player);
    return 1;
}

s32 lbhvqm_IsMovieRunning(LbMovie* p) {
    if (p == NULL || p->player == NULL) {
        return 0;
    }
    return HVQM4PlayerExIsRunning(p->player);
}

void lbhvqm_PausePlayer(LbMovie* p) {
    if (p == NULL || p->player == NULL) {
        return;
    }
    HVQM4PlayerExControlStep(p->player);
}

void lbhvqm_ResumePlayer(LbMovie* p) {
    if (p == NULL || p->player == NULL) {
        return;
    }
    HVQM4PlayerExControlNormal(p->player);
}

s32 lbhvqm_GetMovieWidth(LbMovie* p) {
    if (p->player != NULL) {
        return HVQM4PlayerExGetWidth(p->player);
    }
    return 0;
}

s32 lbhvqm_GetMovieHeight(LbMovie* p) {
    if (p->player != NULL) {
        return HVQM4PlayerExGetHeight(p->player);
    }
    return 0;
}

void lbhvqm_GetPicture(LbMovie* p, u8** a, s32* b, s32* c) {
    if (p == NULL || p->player == NULL || HVQM4PlayerExIsReady(p->player) == 0 || p->picture_ready == 0) {
        *a = 0;
        *b = 0;
        *c = 0;
        return;
    }
    *a = p->picture_buff;
    *b = HVQM4PlayerExGetWidth(p->player);
    *c = HVQM4PlayerExGetHeight(p->player);
}

static inline void unlinkObj(LbMovie* obj) {
    LbMovieNode* n;
    if (obj != NULL) {
        n = lbhvqm_movieList;
        if (n != NULL) {
        for (; n != NULL; n = n->next) {
            if (obj == n->movie) {
                if (n->prev != NULL) {
                    n->prev->next = n->next;
                }
                if (n->next != NULL) {
                    n->next->prev = n->prev;
                }
                if (n->prev == NULL) {
                    if (n->next == NULL) {
                        lbhvqm_movieList = NULL;
                    } else {
                        lbhvqm_movieList = n->next;
                    }
                }
                HSD_Free(n);
                break;
            }
        }
        }
    }
}

static inline void clearObj(LbMovie* obj) {
    if (obj != NULL) {
        void* p = obj->picture_buff;
        if (p != NULL) {
            obj->picture_buff = NULL;
            HSD_Free(p);
        }
        obj->width = 0;
        obj->height = 0;
    }
}

static inline void stopAll(void) {
    s32 intr;
    intr = (s32)OSDisableInterrupts();
    lbhvqm_audioPlayer = NULL;
    if (lbhvqm_voice[0] != NULL) {
        MIXReleaseChannel(lbhvqm_voice[0]);
        AXFreeVoice(lbhvqm_voice[0]);
        lbhvqm_voice[0] = NULL;
    }
    if (lbhvqm_voice[1] != NULL) {
        MIXReleaseChannel(lbhvqm_voice[1]);
        AXFreeVoice(lbhvqm_voice[1]);
        lbhvqm_voice[1] = NULL;
    }
    OSRestoreInterrupts(intr);
}

s32 lbhvqm_CloseMovie(LbMovie* obj) {
    s32 ret = 1;
    u32 err;

    if (obj == NULL) {
        return 0;
    }
    unlinkObj(obj);
    clearObj(obj);
    if (obj->sound != 0) {
        obj->sound = 0;
        stopAll();
        HSD_Free(asend_buff);
        asend_buff = NULL;
        AXRegisterCallback(HSD_SynthCallback);
    }
    if (obj->player != NULL) {
        HVQM4PlayerExClose(obj->player, &err);
        ret = 0;
    }
    HSD_Free(obj);
    return ret;
}

s32 lbhvqm_ExitMovie(LbMovie* movie) {
    if (movie != NULL && movie->player != NULL && HVQM4PlayerExControlExit(movie->player) != 0) {
        return 1;
    }
    return 0;
}

extern OSThread lbhvqm_dispThread;

static inline void destroyObj(LbMovie* obj) {
    unlinkObj(obj);
    if (obj != NULL) {
        clearObj(obj);
        if (obj->sound != 0) {
            obj->sound = 0;
            stopAll();
            HSD_Free(asend_buff);
            asend_buff = NULL;
            AXRegisterCallback(HSD_SynthCallback);
        }
        HSD_Free(obj);
    }
}

s32 lbhvqm_Shutdown(void) {
    LbMovie* o;
    u8 val[8];
    LbMovieNode* n;

    for (n = lbhvqm_movieList; n != NULL; n = lbhvqm_movieList) {
        o = n->movie;
        destroyObj(o);
    }
    HVQM4PlayerShutdownStart();
    HVQM4PlayerShutdownWait();
    HVQM4PlayerClearList();
    if (lbhvqm_threadRunning != 0) {
        lbhvqm_threadRunning = 0;
        OSJoinThread(&lbhvqm_dispThread, val);
        if (vDispStack != NULL) {
            HSD_Free(vDispStack);
            vDispStack = NULL;
        }
    }
    while (lbhvqm_movieList != NULL) {
        unlinkObj(lbhvqm_movieList->movie);
    }
    return 1;
}

void lbhvqm_PauseAllMovies(s32 disk_error) {
    LbMovieNode* n;
    for (n = lbhvqm_movieList; n != NULL; n = n->next) {
        if (n->movie->on_pause != NULL) {
            n->movie->on_pause(n->movie);
        }
    }
}

s32 lbhvqm_CheckDiskError(void) {
    LbMovieNode* n;
    if (fn_lbDvd_HasDiskError() != 0) {
        for (n = lbhvqm_movieList; n != NULL; n = n->next) {
            if (n->movie->on_resume != NULL) {
                n->movie->on_resume(n->movie);
            }
        }
        return 1;
    }
    return 0;
}

void lbhvqm_PauseMovie(LbMovie* movie) {
    lbhvqm_pauseRequest = 1;
    if (movie->sound == 0) {
        lbhvqm_paused = 1;
    }
}

void lbhvqm_ResumeMovie(LbMovie* movie) {
    lbhvqm_pauseRequest = 0;
    if (movie->sound == 0) {
        lbhvqm_paused = 0;
    }
}
