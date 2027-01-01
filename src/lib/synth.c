#include "types.h"
#include "msl/float.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/ax.h"
#include "dolphin/ai.h"
#include "dolphin/ar.h"
#include "dolphin/dvd.h"
#include "dolphin/os.h"
#include "msl/math.h"
#include "msl/runtime.h"
#include "sysdolphin/baselib/synth.h"
#include "sysdolphin/baselib/devcom.h"

#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
static u32 hsd_SynthSFXBankAREnd;
static struct SfxLoadStreamNode* hsd_SynthSFXLoadNode;
static u32* hsd_SynthSFXLoadHeader;
static u32 hsd_SynthZeroBufAR;
static int hsd_SynthPStreamBufNum;
static s32 hsd_SynthSoundMode;
static u32 hsd_SynthPStreamBufAR;
static s32 hsd_SynthStreamVolScale;
static s32 hsd_SynthMasterClock;
static s32 var_synthLastFreePStreamBuf;
static struct HSD_SynthPStream* hsd_SynthPStreamActive; /* active pstreams */
static struct HSD_SynthPStream* hsd_SynthPStreamFreeList; /* free pstreams */
static struct HSD_SynthPStreamReq* hsd_SynthPStreamReqQueue;
static struct HSD_SynthPStreamReq* hsd_SynthPStreamReqFreeList;
static struct HSD_SynthBmb* hsd_SynthBmbFreeList; /* free buffer chunks */
static s32 hsd_SynthSFXIDSerial;
static struct HSD_SynthSFXNode* hsd_SynthSFXPitchQueue;
static struct HSD_SynthSFXNode* hsd_SynthSFXMixQueue;
static struct HSD_SynthSFXNode* hsd_SynthSFXVolQueue;
static void (*driverPauseCallback)(s32);
static void (*driverMasterClockCallback)(s32);
static void (*driverInactivatedCallback)(s32);
static u32 hsd_SynthSFXLoadCanceled;
static volatile s32 hsd_SynthSFXLoadQueueNum;
static s32 hsd_SynthSFXBankNum;
static void (*hsd_AudioFreeFunc)(void*);
static void* (*hsd_AudioMallocFunc)(u32);
static s32 hsd_SynthVoiceListNum;
extern struct HSD_SynthSFXNode hsd_SynthSFXNodes[];
static u32 hsd_SynthChannelVolActive[2];
static f32 hsd_SynthStreamVolume;
/* A free-list chunk (hsd_SynthBmbFreeList); a stream buffer keeps the chunks it holds in bmb. */
typedef struct HSD_SynthBeatMark {
    s32 pos; /* sample position in the buffer (HSD_SynthPStreamMasterClockCallback compares it with the play position) */
    s32 id;  /* handed to the stream's beat callback */
} HSD_SynthBeatMark;

typedef struct HSD_SynthBmb {
    struct HSD_SynthBmb* next;
    s32 x4;
    HSD_SynthBeatMark e[3];
} HSD_SynthBmb;

typedef struct HSD_SynthPStreamBuf {
    u32 size;
    s32 endOffset;  /* the voice end address inside each channel's block (AXSetVoiceEndAddr) */
    s32 nextOffset; /* file offset of the next buffer's header; -1 = the stream's last buffer */
    s32 lp[2][2]; /* per channel: the ADPCM loop context */
    u8 nBeats;
    u8 pad1D[3];
    HSD_SynthBmb* bmb; /* the buffer's beat marks, 3 per chunk ("bmb" / "bmbnext" asserts) */
    s32 nextBeat; /* the next beat mark HSD_SynthPStreamMasterClockCallback has to pass (reset when the marks are read) */
    u8 pad28[0x40 - 0x28];
} HSD_SynthPStreamBuf;

static inline HSD_SynthSFXNode* getSFXNode(s32 id) {
    HSD_SynthSFXNode* node = &hsd_SynthSFXNodes[id & 63];
    if (id > 0 && node->sfxID == id) {
        return node;
    }
    return NULL;
}

/* A queued SFX bank load (HSD_SynthSFXLoad; up to 0x20 pending, the head is being read). */
typedef struct SfxLoadRequest {
    u32 entrynum;
    s32 bankID;
    void (*cb)(u32 entrynum, s32 mode); /* called when the bank is loaded */
    s32 mode;
} SfxLoadRequest;

/* mwcc lays .bss out in the order objects are first referenced after their definition; the unused synthBssOrder()
 (dead-stripped by the linker) references them in address order so the layout does not depend on the order of the functions
 below. The C users address these section-relative (one base + addi), which also keeps objects that no other code names
 (hsd_SynthPStreamBufNext, hsd_SynthPStreams) linked. */
u32 hsd_SynthSFXLoadBuf[8];
static struct SfxLoadStreamNode* synthBanks82CC[0x20];
SfxLoadRequest hsd_SynthSFXLoadQueue[0x20];
u32 hsd_SynthSFXBank[0x20];
typedef struct HSD_SynthSFXData {
    struct HSD_SynthSFXData* next;
    int id;
    int count;
    int base;
    struct {
        AXPBADDR addr;
        AXPBADPCM adpcm;
        AXPBADPCMLOOP loop;
        u8 pad[2];
    } smp[2];
} HSD_SynthSFXData;

HSD_SynthSFXData* hsd_SynthSFXDataHash[0x20];
s32 hsd_SynthSFXBankHead[0x21];
s32 hsd_SynthPStreamBufNext[0x17];
HSD_SynthPStreamBuf hsd_SynthPStreamBuf[17];
HSD_SynthSFXNode hsd_SynthSFXNodes[64];
u8 hsd_SynthPanTable[0x400];
AXVPB* voicelist[64]; /* voices to free in HSD_SynthCallback */
HSD_SynthVolFader hsd_SynthMasterVolume; /* the master volume */
HSD_SynthVolFader hsd_SynthChannelVolume[0x40];
HSD_SynthPStream hsd_SynthPStreams[4];

static void synthBssOrder(void) {
    *(u8*)hsd_SynthSFXLoadBuf = 0;
    synthBanks82CC[0] = 0;
    *(u8*)hsd_SynthSFXLoadQueue = 0;
    *(u8*)hsd_SynthSFXBank = 0;
    hsd_SynthSFXDataHash[0] = 0;
    hsd_SynthSFXBankHead[0] = 0;
    hsd_SynthPStreamBufNext[0] = 0;
    hsd_SynthPStreamBuf[0].nBeats = 0;
    hsd_SynthSFXNodes[0].sfxID = 0;
    hsd_SynthPanTable[0] = 0;
    *(u8*)voicelist = 0;
    *(u8*)&hsd_SynthMasterVolume = 0;
    hsd_SynthChannelVolume[0].raw = 0;
    hsd_SynthPStreams[0].next = 0;
}

/* the audio heap hooks behind HSD_AudioMalloc / HSD_AudioFree */
void HSD_AudioSetMallocFreeProc(void* (*alloc)(u32), void (*free)(void*)) {
    hsd_AudioMallocFunc = alloc;
    hsd_AudioFreeFunc = free;
}

void* HSD_AudioMalloc(u32 size) {
    void* p = hsd_AudioMallocFunc(size);
    if (p == NULL) {
        OSReport("audio heap overflow. size = %u\n", size);
        __assert("synth.c", 0xae, "p");
    }
    return p;
}

static u32 hsd_SynthSFXLoadRequests[2] = { 0, 0 }; /* the header / sample read requests */

void HSD_AudioFree(void* p) {
    hsd_AudioFreeFunc(p);
}

/* A loaded bank's node on synthBanks82CC[bankID] (followed by its SFX entries, which go on hsd_SynthSFXDataHash
 * through the same pointer: next / id are shared); HSD_SynthSFXUnloadBank walks both lists. */
typedef struct SfxLoadStreamNode {
    /* 0x00 */ struct SfxLoadStreamNode* next;
    /* 0x04 */ s32 id;
    /* 0x08 */ s32 base;  /* first SFX id of the bank */
    /* 0x0C */ s32 count; /* SFX entries that follow */
    /* 0x10 */ s32 arAddr; /* where the bank's samples went in ARAM (hsd_SynthSFXBank[bankID]) */
    /* 0x14 */ s32 arSize; /* their size (hsd_SynthSFXLoadBuf[1]) */
} SfxLoadStreamNode;

#define SFX_ROUNDUP32(x) (((u32)(x) + 31) & ~31)

static void HSD_SynthSFXSampleLoadCallback(int result, u32 args, void* addr, int cancelflag)
{
    BOOL intr;
    s32 i;

    if ((s32) hsd_SynthSFXLoadCanceled == 0) {
        s32 j;
        s32 header_size = hsd_SynthSFXLoadBuf[0];
        u32 alloc_size;
        u32 total;
        u32 dnw;
        s32 bankID;
        SfxLoadStreamNode** pp;
        s32 count;
        s32 base;
        SfxLoadStreamNode* node;

        alloc_size = hsd_SynthSFXLoadBuf[2] * 8 + sizeof(SfxLoadStreamNode);
        total = SFX_ROUNDUP32(alloc_size + header_size);
        for (j = ((u32) (header_size - 0x10) >> 2) - 1; j >= 0; j--) {
            ((u32*) hsd_SynthSFXLoadNode)[j + ((total - (header_size - 16U)) >> 2)] = ((u32*) hsd_SynthSFXLoadNode)[j];
        }
        dnw = total - header_size;
        for (i = 0; i < 4; i++) {
            ((u32*) hsd_SynthSFXLoadNode)[(dnw >> 2) + i] = hsd_SynthSFXLoadBuf[4U + i];
        }
        node = hsd_SynthSFXLoadNode;
        hsd_SynthSFXLoadHeader = (u32*) node + (dnw >> 2);

        bankID = hsd_SynthSFXLoadQueue[0].bankID;
        pp = &synthBanks82CC[bankID];
        while (*pp != NULL) {
            pp = &(*pp)->next;
        }
        *pp = node;

        hsd_SynthSFXLoadNode->next = NULL;
        hsd_SynthSFXLoadNode->id = hsd_SynthSFXLoadQueue[0].entrynum;
        hsd_SynthSFXLoadNode->arAddr = hsd_SynthSFXBank[bankID];
        hsd_SynthSFXLoadNode->arSize = hsd_SynthSFXLoadBuf[1];
        count = hsd_SynthSFXLoadBuf[2];
        base = hsd_SynthSFXLoadBuf[3];
        hsd_SynthSFXLoadNode->base = base;
        hsd_SynthSFXLoadNode->count = count;
        hsd_SynthSFXLoadNode = hsd_SynthSFXLoadNode + 1;
        for (j = 0; j < count; j++) {
            s32 n;
            s32 k;
            s32 id;

            n = *hsd_SynthSFXLoadHeader;
            memcpy(&((HSD_SynthSFXData*) hsd_SynthSFXLoadNode)->count, hsd_SynthSFXLoadHeader, (n << 6) + 8);
            for (k = 0; k < n; k++) {
                HSD_SynthSFXData* ent = (HSD_SynthSFXData*) hsd_SynthSFXLoadNode;
                if (&ent->smp[k] != NULL) {
                    *(u32*) &ent->smp[k].addr.loopAddressHi += hsd_SynthSFXBank[bankID] * 2;
                } else {
                    *(u32*) &ent->smp[k].addr.loopAddressHi = hsd_SynthZeroBufAR;
                }
                *(u32*) &((HSD_SynthSFXData*) hsd_SynthSFXLoadNode)->smp[k].addr.endAddressHi += hsd_SynthSFXBank[bankID] * 2;
                *(u32*) &((HSD_SynthSFXData*) hsd_SynthSFXLoadNode)->smp[k].addr.currentAddressHi += hsd_SynthSFXBank[bankID] * 2;
            }
            id = base + j;
            hsd_SynthSFXLoadNode->id = id;
            id &= 0x1F;
            hsd_SynthSFXLoadNode->next = (SfxLoadStreamNode*) hsd_SynthSFXDataHash[id];
            hsd_SynthSFXDataHash[id] = (HSD_SynthSFXData*) hsd_SynthSFXLoadNode;
            hsd_SynthSFXLoadHeader += (u32) ((n << 6) + 8) >> 2;
            hsd_SynthSFXLoadNode = (SfxLoadStreamNode*) ((u32*) hsd_SynthSFXLoadNode + ((u32) ((n << 6) + 0x10) >> 2));
        }
        if (hsd_SynthSFXLoadQueue[0].cb != NULL) {
            hsd_SynthSFXLoadQueue[0].cb(hsd_SynthSFXLoadQueue[0].entrynum, hsd_SynthSFXLoadQueue[0].mode);
        }
        hsd_SynthSFXBank[bankID] += hsd_SynthSFXLoadBuf[1];
    } else {
        if (hsd_SynthSFXLoadNode != NULL) {
            hsd_AudioFreeFunc(hsd_SynthSFXLoadNode);
        }
        hsd_SynthSFXLoadCanceled = 0;
    }
    intr = OSDisableInterrupts();
    hsd_SynthSFXLoadQueueNum -= 1;
    for (i = 0; i < hsd_SynthSFXLoadQueueNum; i++) {
        hsd_SynthSFXLoadQueue[i] = hsd_SynthSFXLoadQueue[i + 1];
    }
    HSD_SynthSFXLoadNewProc();
    OSRestoreInterrupts(intr);
}

#undef SFX_ROUNDUP32

static void HSD_SynthSFXHeaderLoadCallback(int result, u32 args, void* addr, int cancelflag)
{
    s32 header_size;
    void* p;
    u32 size;

    if ((s32)hsd_SynthSFXLoadCanceled == 0) {
        if ((u32)hsd_SynthSFXBankHead[hsd_SynthSFXLoadQueue[0].bankID + 1] - hsd_SynthSFXBank[hsd_SynthSFXLoadQueue[0].bankID] < hsd_SynthSFXLoadBuf[1]) {
            OSReport("Can't load SFX file; bank(id=%d) buffer overflow.\n", hsd_SynthSFXLoadQueue[0].bankID);
            __assert("synth.c", 0x14F, "hsd_SynthSFXBankHead[bankID + 1] - hsd_SynthSFXBank[bankID] >= hsd_SynthSFXLoadBuf[1]");
        }
        header_size = hsd_SynthSFXLoadBuf[0];
        size = (hsd_SynthSFXLoadBuf[2] * 8 + 0x18 + header_size + 31) & ~31;
        p = hsd_AudioMallocFunc(size);
        if (p == NULL) {
            OSReport("audio heap overflow. size = %u\n", size);
            __assert("synth.c", 0xAE, "p");
        }
        hsd_SynthSFXLoadNode = p;
        hsd_SynthSFXLoadRequests[1] = HSD_DevComRequest(hsd_SynthSFXLoadQueue[0].entrynum, 0x20, (u32)hsd_SynthSFXLoadNode,
                                            (header_size - 0x10 + 31) & ~31, 0x21, 1, NULL, 0);
        hsd_SynthSFXLoadRequests[0] = HSD_DevComRequest(hsd_SynthSFXLoadQueue[0].entrynum, (header_size + 0x10 + 31) & ~31,
                                      hsd_SynthSFXBank[hsd_SynthSFXLoadQueue[0].bankID], hsd_SynthSFXLoadBuf[1], 0x23, 1,
                                      HSD_SynthSFXSampleLoadCallback, 0);
        return;
    }
    hsd_SynthSFXLoadNode = NULL;
    HSD_SynthSFXSampleLoadCallback(0, 0, NULL, 0);
}

void HSD_SynthSFXLoadNewProc(void) {
    if (hsd_SynthSFXLoadQueueNum != 0) {
        s32 level = (s32)OSDisableInterrupts();
        hsd_SynthSFXLoadRequests[0] = HSD_DevComRequest(hsd_SynthSFXLoadQueue[0].entrynum, 0, (u32)hsd_SynthSFXLoadBuf, 0x20, 0x21, 1, HSD_SynthSFXHeaderLoadCallback, 0);
        OSRestoreInterrupts(level);
    }
}

s32 HSD_SynthSFXLoad(char* filename, s32 bankID, void* cb, s32 mode)
{
    s32 entrynum;
    s32 enabled;
    s32 result;

    result = 0;
    if (bankID >= 0 && bankID < hsd_SynthSFXBankNum) {
        result = 1;
    }
    if (result == 0) {
        OSReport("max=%d: invalid bankID = %d; filename = %s\n",
                 hsd_SynthSFXBankNum, bankID, filename);
        __assert("synth.c", 0x18f, "(bankID >= 0 && bankID < hsd_SynthSFXBankNum)");
    }

    entrynum = DVDConvertPathToEntrynum(filename);

    if (entrynum != -1) {
        while (hsd_SynthSFXLoadQueueNum >= 0x20) {
            __assert("synth.c", 0x193, "0");
        }

        enabled = (s32)OSDisableInterrupts();
        hsd_SynthSFXLoadQueue[hsd_SynthSFXLoadQueueNum].entrynum = entrynum;
        hsd_SynthSFXLoadQueue[hsd_SynthSFXLoadQueueNum].bankID = bankID;
        hsd_SynthSFXLoadQueue[hsd_SynthSFXLoadQueueNum].cb = (void (*)(u32, s32))cb;
        hsd_SynthSFXLoadQueue[hsd_SynthSFXLoadQueueNum].mode = mode;
        hsd_SynthSFXLoadQueueNum += 1;

        if (hsd_SynthSFXLoadQueueNum == 1) {
            HSD_SynthSFXLoadNewProc();
        }

        OSRestoreInterrupts(enabled);
    }
    return entrynum;
}

void HSD_SynthSFXWaitForLoadCompletion(void (*f)(void)) {
    while (hsd_SynthSFXLoadQueueNum != 0) {
        f();
    }
}

u32 HSD_SynthSFXGetPendingLoadCount(void) {
    return hsd_SynthSFXLoadQueueNum - hsd_SynthSFXLoadCanceled;
}

s32 HSD_SynthSFXAllocateBank(u32 size) {
    s32 i = hsd_SynthSFXBankNum;
    u32 end;
    if (0x20 <= i || (end = size + hsd_SynthSFXBankHead[i], end > hsd_SynthSFXBankAREnd)) {
        return -1;
    }
    hsd_SynthSFXBank[i] = hsd_SynthSFXBankHead[i];
    hsd_SynthSFXBankHead[i + 1] = end;
    hsd_SynthSFXBankNum = i + 1;
    return i;
}

s32 HSD_SynthSFXUnloadBank(s32 bankID)
{
  s32 i;
  HSD_SynthSFXData **bucket;
  SfxLoadStreamNode *e;
  s32 id;
  SfxLoadStreamNode *cur;
  HSD_SynthSFXData *p;
  s32 enabled = (s32)OSDisableInterrupts();
  if ((bankID < 0) || (bankID >= hsd_SynthSFXBankNum))
  {
    OSRestoreInterrupts(enabled);
    return -1;
  }
  HSD_SynthSFXStopRange(bankID);
  { SfxLoadStreamNode **bk = &synthBanks82CC[bankID];
  while ((cur = *bk) != ((void *) 0))
  {
    for (i = 0; i < cur->count; i++)
    {
      id = cur->base + i;
      bucket = &hsd_SynthSFXDataHash[id & 0x1F];
      while ((p = *bucket) != ((void *) 0))
      {
        if (p->id == id)
        {
          *bucket = p->next;
          break;
        }
        bucket = &p->next;
      }
    }
    e = *bk;
    *bk = e->next;
    hsd_AudioFreeFunc(e);
  }
  }
  hsd_SynthSFXBank[bankID] = hsd_SynthSFXBankHead[bankID];
  OSRestoreInterrupts(enabled);
  return 0;
}

/* melee synth.c's HSD_SynthSFXGroupDataReaddressCallback / HSD_SynthSFXGroupDataReaddress follow here; KAR does not link
 * them, but their texts kept this place in .data (melee's order_data_1 stub; the linker drops this function too). */
static void order_data_1(void) {
    __assert("synth.c", 0, "sfxGroupDataReaddressCounter > 0");
    OSReport("Can't relocate SFX group; bank = %d; sfxgroup = %d\n");
    __assert("synth.c", 0, "hsd_SynthSFXBank[bankID] + group->arsize <= hsd_SynthSFXBankHead[bankID + 1]");
}

char hsd_SynthSurroundTable[0x424] = {0x3F, 0x80, 0x00, 0x00, 0x3F, 0x7F, 0x15, 0xFC, 0x3F, 0x7E, 0x2B, 0xB4, 0x3F, 0x7D, 0x41, 0x28, 0x3F, 0x7C, 0x56, 0x58, 0x3F, 0x7B, 0x6B, 0x45, 0x3F, 0x7A, 0x7F, 0xEF, 0x3F, 0x79, 0x94, 0x55, 0x3F, 0x78, 0xA8, 0x7A, 0x3F, 0x77, 0xBC, 0x5B, 0x3F, 0x76, 0xCF, 0xFB, 0x3F, 0x75, 0xE3, 0x58, 0x3F, 0x74, 0xF6, 0x74, 0x3F, 0x74, 0x09, 0x4E, 0x3F, 0x73, 0x1B, 0xE8, 0x3F, 0x72, 0x2E, 0x40, 0x3F, 0x71, 0x40, 0x57, 0x3F, 0x70, 0x52, 0x2E, 0x3F, 0x6F, 0x63, 0xC5, 0x3F, 0x6E, 0x75, 0x1C, 0x3F, 0x6D, 0x86, 0x33, 0x3F, 0x6C, 0x97, 0x0B, 0x3F, 0x6B, 0xA7, 0xA3, 0x3F, 0x6A, 0xB7, 0xFD, 0x3F, 0x69, 0xC8, 0x18, 0x3F, 0x68, 0xD7, 0xF4, 0x3F, 0x67, 0xE7, 0x92, 0x3F, 0x66, 0xF6, 0xF3, 0x3F, 0x66, 0x06, 0x15, 0x3F, 0x65, 0x14, 0xFA, 0x3F, 0x64, 0x23, 0xA2, 0x3F, 0x63, 0x32, 0x0D, 0x3F, 0x62, 0x40, 0x3B, 0x3F, 0x61, 0x4E, 0x2D, 0x3F, 0x60, 0x5B, 0xE2, 0x3F, 0x5F, 0x69, 0x5C, 0x3F, 0x5E, 0x76, 0x9A, 0x3F, 0x5D, 0x83, 0x9C, 0x3F, 0x5C, 0x90, 0x64, 0x3F, 0x5B, 0x9C, 0xF0, 0x3F, 0x5A, 0xA9, 0x42, 0x3F, 0x59, 0xB5, 0x59, 0x3F, 0x58, 0xC1, 0x36, 0x3F, 0x57, 0xCC, 0xD9, 0x3F, 0x56, 0xD8, 0x43, 0x3F, 0x55, 0xE3, 0x73, 0x3F, 0x54, 0xEE, 0x6A, 0x3F, 0x53, 0xF9, 0x28, 0x3F, 0x53, 0x03, 0xAD, 0x3F, 0x52, 0x0D, 0xFA, 0x3F, 0x51, 0x18, 0x0F, 0x3F, 0x50, 0x21, 0xEC, 0x3F, 0x4F, 0x2B, 0x92, 0x3F, 0x4E, 0x35, 0x00, 0x3F, 0x4D, 0x3E, 0x37, 0x3F, 0x4C, 0x47, 0x37, 0x3F, 0x4B, 0x50, 0x01, 0x3F, 0x4A, 0x58, 0x94, 0x3F, 0x49, 0x60, 0xF1, 0x3F, 0x48, 0x69, 0x19, 0x3F, 0x47, 0x71, 0x0B, 0x3F, 0x46, 0x78, 0xC7, 0x3F, 0x45, 0x80, 0x4F, 0x3F, 0x44, 0x87, 0xA2, 0x3F, 0x43, 0x8E, 0xC0, 0x3F, 0x42, 0x95, 0xAA, 0x3F, 0x41, 0x9C, 0x60, 0x3F, 0x40, 0xA2, 0xE2, 0x3F, 0x3F, 0xA9, 0x31, 0x3F, 0x3E, 0xAF, 0x4D, 0x3F, 0x3D, 0xB5, 0x35, 0x3F, 0x3C, 0xBA, 0xEC, 0x3F, 0x3B, 0xC0, 0x6F, 0x3F, 0x3A, 0xC5, 0xC1, 0x3F, 0x39, 0xCA, 0xE0, 0x3F, 0x38, 0xCF, 0xCE, 0x3F, 0x37, 0xD4, 0x8A, 0x3F, 0x36, 0xD9, 0x16, 0x3F, 0x35, 0xDD, 0x70, 0x3F, 0x34, 0xE1, 0x9A, 0x3F, 0x33, 0xE5, 0x94, 0x3F, 0x32, 0xE9, 0x5E, 0x3F, 0x31, 0xEC, 0xF7, 0x3F, 0x30, 0xF0, 0x62, 0x3F, 0x2F, 0xF3, 0x9D, 0x3F, 0x2E, 0xF6, 0xA9, 0x3F, 0x2D, 0xF9, 0x86, 0x3F, 0x2C, 0xFC, 0x34, 0x3F, 0x2B, 0xFE, 0xB5, 0x3F, 0x2B, 0x01, 0x07, 0x3F, 0x2A, 0x03, 0x2C, 0x3F, 0x29, 0x05, 0x24, 0x3F, 0x28, 0x06, 0xEE, 0x3F, 0x27, 0x08, 0x8B, 0x3F, 0x26, 0x09, 0xFC, 0x3F, 0x25, 0x0B, 0x41, 0x3F, 0x24, 0x0C, 0x59, 0x3F, 0x23, 0x0D, 0x45, 0x3F, 0x22, 0x0E, 0x06, 0x3F, 0x21, 0x0E, 0x9C, 0x3F, 0x20, 0x0F, 0x06, 0x3F, 0x1F, 0x0F, 0x46, 0x3F, 0x1E, 0x0F, 0x5C, 0x3F, 0x1D, 0x0F, 0x47, 0x3F, 0x1C, 0x0F, 0x08, 0x3F, 0x1B, 0x0E, 0x9F, 0x3F, 0x1A, 0x0E, 0x0D, 0x3F, 0x19, 0x0D, 0x52, 0x3F, 0x18, 0x0C, 0x6E, 0x3F, 0x17, 0x0B, 0x61, 0x3F, 0x16, 0x0A, 0x2C, 0x3F, 0x15, 0x08, 0xCF, 0x3F, 0x14, 0x07, 0x4A, 0x3F, 0x13, 0x05, 0x9E, 0x3F, 0x12, 0x03, 0xCA, 0x3F, 0x11, 0x01, 0xCF, 0x3F, 0x0F, 0xFF, 0xAE, 0x3F, 0x0E, 0xFD, 0x66, 0x3F, 0x0D, 0xFA, 0xF8, 0x3F, 0x0C, 0xF8, 0x63, 0x3F, 0x0B, 0xF5, 0xAA, 0x3F, 0x0A, 0xF2, 0xCA, 0x3F, 0x09, 0xEF, 0xC6, 0x3F, 0x08, 0xEC, 0x9D, 0x3F, 0x07, 0xE9, 0x4F, 0x3F, 0x06, 0xE5, 0xDD, 0x3F, 0x05, 0xE2, 0x47, 0x3F, 0x04, 0xDE, 0x8D, 0x3F, 0x03, 0xDA, 0xB0, 0x3F, 0x02, 0xD6, 0xAF, 0x3F, 0x01, 0xD2, 0x8C, 0x3F, 0x00, 0xCE, 0x45, 0x3E, 0xFF, 0x93, 0xBA, 0x3E, 0xFD, 0x8A, 0xA4, 0x3E, 0xFB, 0x81, 0x4B, 0x3E, 0xF9, 0x77, 0xAE, 0x3E, 0xF7, 0x6D, 0xCF, 0x3E, 0xF5, 0x63, 0xAE, 0x3E, 0xF3, 0x59, 0x4B, 0x3E, 0xF1, 0x4E, 0xA7, 0x3E, 0xEF, 0x43, 0xC2, 0x3E, 0xED, 0x38, 0x9E, 0x3E, 0xEB, 0x2D, 0x3B, 0x3E, 0xE9, 0x21, 0x98, 0x3E, 0xE7, 0x15, 0xB7, 0x3E, 0xE5, 0x09, 0x99, 0x3E, 0xE2, 0xFD, 0x3D, 0x3E, 0xE0, 0xF0, 0xA5, 0x3E, 0xDE, 0xE3, 0xD0, 0x3E, 0xDC, 0xD6, 0xC0, 0x3E, 0xDA, 0xC9, 0x75, 0x3E, 0xD8, 0xBB, 0xF0, 0x3E, 0xD6, 0xAE, 0x30, 0x3E, 0xD4, 0xA0, 0x38, 0x3E, 0xD2, 0x92, 0x06, 0x3E, 0xD0, 0x83, 0x9C, 0x3E, 0xCE, 0x74, 0xFB, 0x3E, 0xCC, 0x66, 0x22, 0x3E, 0xCA, 0x57, 0x13, 0x3E, 0xC8, 0x47, 0xCE, 0x3E, 0xC6, 0x38, 0x53, 0x3E, 0xC4, 0x28, 0xA3, 0x3E, 0xC2, 0x18, 0xBF, 0x3E, 0xC0, 0x08, 0xA7, 0x3E, 0xBD, 0xF8, 0x5B, 0x3E, 0xBB, 0xE7, 0xDD, 0x3E, 0xB9, 0xD7, 0x2D, 0x3E, 0xB7, 0xC6, 0x4B, 0x3E, 0xB5, 0xB5, 0x38, 0x3E, 0xB3, 0xA3, 0xF4, 0x3E, 0xB1, 0x92, 0x81, 0x3E, 0xAF, 0x80, 0xDE, 0x3E, 0xAD, 0x6F, 0x0C, 0x3E, 0xAB, 0x5D, 0x0B, 0x3E, 0xA9, 0x4A, 0xDD, 0x3E, 0xA7, 0x38, 0x82, 0x3E, 0xA5, 0x25, 0xFA, 0x3E, 0xA3, 0x13, 0x46, 0x3E, 0xA1, 0x00, 0x66, 0x3E, 0x9E, 0xED, 0x5B, 0x3E, 0x9C, 0xDA, 0x26, 0x3E, 0x9A, 0xC6, 0xC7, 0x3E, 0x98, 0xB3, 0x3F, 0x3E, 0x96, 0x9F, 0x8D, 0x3E, 0x94, 0x8B, 0xB4, 0x3E, 0x92, 0x77, 0xB3, 0x3E, 0x90, 0x63, 0x8B, 0x3E, 0x8E, 0x4F, 0x3C, 0x3E, 0x8C, 0x3A, 0xC7, 0x3E, 0x8A, 0x26, 0x2C, 0x3E, 0x88, 0x11, 0x6D, 0x3E, 0x85, 0xFC, 0x8A, 0x3E, 0x83, 0xE7, 0x82, 0x3E, 0x81, 0xD2, 0x58, 0x3E, 0x7F, 0x7A, 0x14, 0x3E, 0x7B, 0x4F, 0x35, 0x3E, 0x77, 0x24, 0x13, 0x3E, 0x72, 0xF8, 0xAF, 0x3E, 0x6E, 0xCD, 0x0A, 0x3E, 0x6A, 0xA1, 0x25, 0x3E, 0x66, 0x75, 0x02, 0x3E, 0x62, 0x48, 0xA1, 0x3E, 0x5E, 0x1C, 0x03, 0x3E, 0x59, 0xEF, 0x2A, 0x3E, 0x55, 0xC2, 0x17, 0x3E, 0x51, 0x94, 0xCB, 0x3E, 0x4D, 0x67, 0x47, 0x3E, 0x49, 0x39, 0x8C, 0x3E, 0x45, 0x0B, 0x9B, 0x3E, 0x40, 0xDD, 0x75, 0x3E, 0x3C, 0xAF, 0x1C, 0x3E, 0x38, 0x80, 0x91, 0x3E, 0x34, 0x51, 0xD4, 0x3E, 0x30, 0x22, 0xE7, 0x3E, 0x2B, 0xF3, 0xCB, 0x3E, 0x27, 0xC4, 0x81, 0x3E, 0x23, 0x95, 0x0A, 0x3E, 0x1F, 0x65, 0x68, 0x3E, 0x1B, 0x35, 0x9B, 0x3E, 0x17, 0x05, 0xA4, 0x3E, 0x12, 0xD5, 0x86, 0x3E, 0x0E, 0xA5, 0x40, 0x3E, 0x0A, 0x74, 0xD3, 0x3E, 0x06, 0x44, 0x42, 0x3E, 0x02, 0x13, 0x8D, 0x3D, 0xFB, 0xC5, 0x6B, 0x3D, 0xF3, 0x63, 0x78, 0x3D, 0xEB, 0x01, 0x44, 0x3D, 0xE2, 0x9E, 0xD1, 0x3D, 0xDA, 0x3C, 0x22, 0x3D, 0xD1, 0xD9, 0x38, 0x3D, 0xC9, 0x76, 0x16, 0x3D, 0xC1, 0x12, 0xBF, 0x3D, 0xB8, 0xAF, 0x34, 0x3D, 0xB0, 0x4B, 0x78, 0x3D, 0xA7, 0xE7, 0x8C, 0x3D, 0x9F, 0x83, 0x74, 0x3D, 0x97, 0x1F, 0x31, 0x3D, 0x8E, 0xBA, 0xC5, 0x3D, 0x86, 0x56, 0x34, 0x3D, 0x7B, 0xE2, 0xFD, 0x3D, 0x6B, 0x19, 0x4F, 0x3D, 0x5A, 0x4F, 0x62, 0x3D, 0x49, 0x85, 0x3B, 0x3D, 0x38, 0xBA, 0xDE, 0x3D, 0x27, 0xF0, 0x4F, 0x3D, 0x17, 0x25, 0x94, 0x3D, 0x06, 0x5A, 0xB1, 0x3C, 0xEB, 0x1F, 0x52, 0x3C, 0xC9, 0x89, 0x04, 0x3C, 0xA7, 0xF2, 0x80, 0x3C, 0x86, 0x5B, 0xD0, 0x3C, 0x49, 0x89, 0xF6, 0x3C, 0x06, 0x5C, 0x17, 0x3B, 0x86, 0x5C, 0x29, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
char hsd_SynthVoiceSrc[0x10] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

s32 hsd_SynthDBxMin = -904 << 16; /* the lowest level of the decibel scale, 16.16 */

s32 HSD_SynthVolToDBx(f32 x) {
    s32 r;

    if (x < 3.0199517e-05f) return hsd_SynthDBxMin;
    if (x >= 1.0f) return 0;
    r = (s32)(5692384.633202305 * log(x));
    if (r < hsd_SynthDBxMin) r = hsd_SynthDBxMin;
    return r;
}

#include "types.h"

f32 HSD_SynthDBxToVol(s32 x) {
    if (x <= hsd_SynthDBxMin) {
        return 0.0f;
    }
    if (x >= 0) {
        return 1.0f;
    }
    return (f32)exp(1.75673301162265e-07 * (f64)x);
}

#include "types.h"

u32 HSD_SynthGetSoundMode(void) {
    return hsd_SynthSoundMode;
}

#include "types.h"

void HSD_SynthSetSoundMode(s32 mode) {
    s32 i;
    s32 level;

    hsd_SynthSoundMode = mode;
    if (mode == 2 || mode == 4) {
        AXSetMode(1);
    } else if (mode == 3) {
        AXSetMode(2);
    } else {
        AXSetMode(0);
    }
    OSSetSoundMode(mode != 0);
    level = (s32)OSDisableInterrupts();
    i = 0;
    while (i < 0x40) {
        if (hsd_SynthSFXNodes[i].sfxID > 0) {
            HSD_SynthSFXUpdateMix(&hsd_SynthSFXNodes[i], 1);
        }
        i++;
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

static inline f64 synth_sqrt(f64 x) {
    if (x > 0.0) {
        f64 guess = __frsqrte(x);
        guess = 0.5 * guess * (3.0 - x * (guess * guess));
        guess = 0.5 * guess * (3.0 - x * (guess * guess));
        guess = 0.5 * guess * (3.0 - x * (guess * guess));
        guess = 0.5 * guess * (3.0 - x * (guess * guess));
        return x * guess;
    } else if (0.0 == x) {
        return 0.0;
    } else if (x) {
        return NAN;
    }
    return INFINITY;
}

void HSD_SynthInitPantable(s32 mode) {
    int i;

    if (mode == 0) {
        for (i = 0; i < 0xFF; i++) {
            f32 x = 0.003937008f * (f32)i;
            ((f32*)hsd_SynthPanTable)[i] = synth_sqrt(x);
        }
    } else if (mode == 1) {
        f64 k = 0.006184237507066522;
        for (i = 0; i <= 0xFE; i++) {
            ((f32*)hsd_SynthPanTable)[i] = sin(k * (f64)i);
        }
    } else if (mode == 2) {
        for (i = 0; i <= 0xFE; i++) {
            ((f32*)hsd_SynthPanTable)[i] = (f32)i / 254.0f;
        }
    }
    ((f32*)hsd_SynthPanTable)[0xFF] = ((f32*)hsd_SynthPanTable)[0xFE];
}

#include "types.h"

/* the sfxID of the stream started from the request queue, -1: none */
static s32 hsd_SynthPStreamReqSFXID = -1;

/* A queued HSD_SynthPStreamStart (hsd_SynthPStreamReqQueue, free list hsd_SynthPStreamReqFreeList): started when
 * the playing pstream's entry stops; members after the HSD_SynthPStreamStart parameters (HSD_SynthSFXStart's names). */
typedef struct HSD_SynthPStreamReq {
    /* 0x00 */ struct HSD_SynthPStreamReq* next;
    /* 0x04 */ s32 entrynum;
    /* 0x08 */ s16 vol;
    /* 0x0A */ s16 vol2;
    /* 0x0C */ u8 volMode;
    /* 0x0D */ u8 vol2Mode;
    /* 0x0E */ u8 pan;
    /* 0x0F */ u8 pan2;
    /* 0x10 */ u8 span;
    /* 0x11 */ u8 span2;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ f32 f1;
    /* 0x18 */ f32 f2;
    /* 0x1C */ f32 f3;
    /* 0x20 */ f32 f4;
    /* 0x24 */ f32 f5;
    /* 0x28 */ s16 channel;
    /* 0x2A */ s16 rear;
} HSD_SynthPStreamReq;

static inline void freePStreamBufs(HSD_SynthPStream** pit) {
    HSD_SynthPStream* e;
    s32* p;
    s32 b;
    HSD_SynthBmb* h;
    s32 v;

    while ((b = *(p = &(e = *pit)->bufTableHeadIx)) != -2) {
        h = hsd_SynthPStreamBuf[b].bmb;
        while (h != NULL) {
            HSD_SynthBmb* n = h->next;
            h->next = hsd_SynthBmbFreeList;
            hsd_SynthBmbFreeList = h;
            h = n;
        }
        hsd_SynthPStreamBuf[b].bmb = NULL;
        while (v = *p, v != b) {
            p = &hsd_SynthPStreamBufNext[v];
        }
        *p = hsd_SynthPStreamBufNext[*p];
        hsd_SynthPStreamBufNext[v] = -1;
    }
    *pit = (*pit)->next;
}

static inline void releasePStream(HSD_SynthPStream* pst) {
    HSD_SynthPStream** pit;

    pit = &hsd_SynthPStreamActive;
    if (pst->dvdscheID >= 0) {
        dvdsche_FreeStream(pst->dvdscheID);
    }
    for (; *pit != NULL && *pit != pst; pit = &(*pit)->next) {
    }
    if (*pit != NULL) {
        freePStreamBufs(pit);
    }
    pst->next = hsd_SynthPStreamFreeList;
    hsd_SynthPStreamFreeList = pst;
}

static inline void startNextPStreamReq(HSD_SynthPStream* pst) {
    if (pst->node->sfxID == hsd_SynthPStreamReqSFXID) {
        HSD_SynthPStreamReq** it = (HSD_SynthPStreamReq**)&hsd_SynthPStreamReqQueue;
        HSD_SynthPStreamReq* q = hsd_SynthPStreamReqQueue;
        HSD_SynthPStreamReq* n;
        s32 e;
        s32 r;

        while ((n = *it) != NULL) {
            if (n == q) {
                *it = q->next;
                break;
            }
            it = &n->next;
        }
        q->next = hsd_SynthPStreamReqFreeList;
        hsd_SynthPStreamReqFreeList = q;
        e = OSDisableInterrupts();
        q = hsd_SynthPStreamReqQueue;
        if (q != NULL) {
            r = HSD_SynthPStreamStart(
                q->entrynum, q->vol, q->volMode, q->vol2, q->vol2Mode, q->pan, q->pan2, q->span, q->f1, q->f2, q->f3, q->f4,
                q->f5, q->span2, q->channel, q->rear);
        } else {
            r = -1;
        }
        hsd_SynthPStreamReqSFXID = r;
        OSRestoreInterrupts(e);
    }
}

void HSD_SynthSFXStopNode(HSD_SynthSFXNode* node) {
    s32 enabled = OSDisableInterrupts();
    HSD_SynthSFXNode** it;
    HSD_SynthSFXNode* n;
    HSD_SynthSFXNode* b;
    s32 j;
    s32 i;

    if (!(node->flags & 1) && node->pst == NULL && driverInactivatedCallback != NULL) {
        driverInactivatedCallback(node->sfxID);
    }
    if (node->volPending != 0) {
        it = &hsd_SynthSFXVolQueue;
        while ((n = *it) != NULL) {
            if (n == node) {
                node->volPending = 0;
                *it = node->volNext;
                break;
            }
            it = &n->volNext;
        }
    }
    if (node->mixPending != 0) {
        HSD_SynthSFXNode* n;
        HSD_SynthSFXNode** it;
        it = &hsd_SynthSFXMixQueue;
        while ((n = *it) != NULL) {
            if (n == node) {
                node->mixPending = 0;
                *it = node->mixNext;
                break;
            }
            it = &n->mixNext;
        }
    }
    if (node->rearIndex != -1) {
        HSD_SynthSFXNode* rear = &hsd_SynthSFXNodes[node->rearIndex];
        HSD_SynthSFXNode* n;
        HSD_SynthSFXNode** it;
        it = &hsd_SynthSFXPitchQueue;
        while ((n = *it) != NULL) {
            if (n == rear) {
                *it = rear->pitchNext;
                break;
            }
            it = &n->pitchNext;
        }
    }
    if (node->pst != NULL) {
        HSD_SynthPStream* pst = node->pst;
        releasePStream(pst);
        startNextPStreamReq(pst);
    }
    for (i = 0; i < (node->rearIndex != -1 ? 1 : 0) + 1; i++) {
        if (i == 0) {
            b = node;
        } else {
            b = &hsd_SynthSFXNodes[node->rearIndex];
        }
        for (j = 0; j < node->voice_count; j++) {
            AXFreeVoice(b->voice[j]);
            hsd_SynthSFXNodes[((s32*)b->voice[j])[6]].sfxID = 0;
        }
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

void dropcallback(void* voice) {
    HSD_SynthSFXNode* node;
    s32 enabled;
    s32 i;

    enabled = (s32)OSDisableInterrupts();
    node = &hsd_SynthSFXNodes[((AXVPB*)voice)->index];
    for (i = 0; i < hsd_SynthVoiceListNum; i++) {
        if (voicelist[i] == voice) {
            voicelist[i] = NULL;
            break;
        }
    }
    if (node->sfxID == 0) {
        OSRestoreInterrupts(enabled);
        return;
    }
    if (node->sfxID == -1) {
        node = &hsd_SynthSFXNodes[node->voice[0]->index];
    }
    if (node->sfxID < -1) {
        HSD_SynthSFXNode* nb = hsd_SynthSFXNodes;
        node = &nb[nb[node->voice[0]->index].rearIndex];
    }
    if (node->pst != NULL) {
        OSReport("Program streaming dropped.\n");
        __assert("synth.c", 0x636, "0");
    }
    if (!(node->flags & 1) && node->pst == NULL && driverInactivatedCallback != NULL) {
        driverInactivatedCallback(node->sfxID);
    }
    if (node->volPending) {
        HSD_SynthSFXNode** it = &hsd_SynthSFXVolQueue;
        HSD_SynthSFXNode* n;
        while ((n = *it) != NULL) {
            if (n == node) {
                node->volPending = 0;
                *it = node->volNext;
                break;
            }
            it = &n->volNext;
        }
    }
    if (node->mixPending) {
        HSD_SynthSFXNode* n;
        HSD_SynthSFXNode** it = &hsd_SynthSFXMixQueue;
        while ((n = *it) != NULL) {
            if (n == node) {
                node->mixPending = 0;
                *it = node->mixNext;
                break;
            }
            it = &n->mixNext;
        }
    }
    if (node->rearIndex != -1) {
        HSD_SynthSFXNode* r = &hsd_SynthSFXNodes[node->rearIndex];
        HSD_SynthSFXNode** it = &hsd_SynthSFXPitchQueue;
        HSD_SynthSFXNode* n;
        while ((n = *it) != NULL) {
            if (n == r) {
                *it = r->pitchNext;
                break;
            }
            it = &n->pitchNext;
        }
    }
    {
        s32 v;
        for (v = 0; v < (node->rearIndex == -1 ? 0 : 1) + 1; v++) {
            HSD_SynthSFXNode* base;
            if (v == 0) {
                base = node;
            } else {
                base = &hsd_SynthSFXNodes[node->rearIndex];
            }
            for (i = 0; i < node->voice_count; i++) {
                if (base->voice[i] != voice) {
                    voicelist[hsd_SynthVoiceListNum++] = base->voice[i];
                }
                hsd_SynthSFXNodes[base->voice[i]->index].sfxID = 0;
            }
        }
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

/* dropcallback defined above */

s32 HSD_SynthSFXStart(s32 sfxID, s32 vol, s32 volMode, s32 vol2, s32 vol2Mode, u8 pan, u8 pan2, u8 span, f32 f1,
                f32 f2, f32 f3, u8 span2, int prio, s32 channel, s32 rear, s32 itd_on) {
    AXVPB* voices[4] = { NULL, NULL, NULL, NULL };
    s32 uid;
    HSD_SynthSFXData* entry;
    HSD_SynthSFXNode* node;
    s32 i;
    s32 enabled;
    s32 dup = 0;
    AXPBVE ve;
    HSD_SynthSFXNode* rnode;
    u32 raw;

    if ( 0 > channel || channel >= 0x40 )  {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    entry = hsd_SynthSFXDataHash[sfxID & 0x1F];
    if (hsd_SynthSoundMode != 4) {
        rear = 0;
    }
    for ( ; NULL != entry ; entry = entry -> next )  {
    s32 j;
        if (entry->id != sfxID) {
            continue;
        }
        for (i = 0; i < entry->count * (rear + 1); i += 1) {
            voices[i] = AXAcquireVoice(prio + 1, dropcallback, 0);
            if (voices[i] == NULL) {
    i--;
                for (; i >= 0; i--) {
                    if (voices[i] != NULL) {
                        AXFreeVoice(voices[i]);
                    }
                }
                OSRestoreInterrupts(enabled);
                return -1;
            }
        }
        for (i = 0; i < entry->count * (rear + 1); i++) {
            for (j = i + 1; j < entry->count * (rear + 1); j++) {
                __typeof__(i) cxp_c6474 = i;
                if (voices[cxp_c6474] == voices[j]) {
                    dup = 1;
                    voices[j] = NULL;
                }
            }
        }
        if (dup) {
            for (i = 0; i < entry->count * (rear + 1); i++) {
                if (voices[i] != NULL) {
                    AXFreeVoice(voices[i]);
                }
            }
            OSRestoreInterrupts(enabled);
            return -1;
        }
        if (entry->count == 1 && rear != 0) {
            voices[2] = voices[1];
            voices[1] = NULL;
        }
        if (entry->count == 2) {
            { AXVPB* vx = voices[1];
             hsd_SynthSFXNodes[vx->index].sfxID = -1;
             { HSD_SynthSFXNode* nb = hsd_SynthSFXNodes;
             nb[vx->index].voice[0] = voices[0]; } }
        }
        uid = voices[0]->index;
        node = &hsd_SynthSFXNodes[uid];
        node->pst = NULL;
        node->sfx_id = sfxID;
        node->flags = 0;
        node->voice_count = entry->count;
        node->channel = channel;
        node->voice[0] = voices[0];
        node->voice[1] = voices[1];
        node->baseRatio = (f32)entry->base / 32000.0f;
        node->pitchRatio[0] = 1.0f;
        node->pitchRatio[1] = 1.0f;
        if (!volMode) {
            node->uv[0].volume = 0.003921569f * (f32)vol;
            node->uv[0].target.f = node->uv[0].volume;
        } else {
            raw = vol << 16;
            node->uv[0].volume = HSD_SynthDBxToVol(raw);
            node->uv[0].target.i = raw;
            node->uv[0].raw = raw;
        }
        node->uv[0].mode = volMode;
        node->uv[0].fadeCount = 0;
        if (vol2Mode == 0) {
            __typeof__(node) cxp_c1014 = node;
            cxp_c1014->uv[1].volume = 0.003921569f * (f32)vol2;
            { cxp_c1014->uv[1].target.f = cxp_c1014->uv[1].volume; }
        } else {
            __typeof__(node) cxp_c2109 = node;
            __typeof__(raw) cxp_s5368 = vol2 << 16;
            cxp_c2109->uv[1].volume = HSD_SynthDBxToVol(cxp_s5368);
            cxp_c2109->uv[1].target.i = cxp_s5368;
            cxp_c2109->uv[1].raw = cxp_s5368;
        }
        node->uv[1].mode = vol2Mode;
        node->uv[1].fadeCount = 0;
        node->pan[0] = pan < 0xFE ? pan : 0xFE;
        node ->pan[1] = 0xFE > pan2 ? pan2 : 0xFE ;
        node->span[0] = span;
        node->span[1] = span2;
        node->mixMain = f1;
        node->mixAuxA = f2;
        node->mixAuxB = f3;
        node->var_itd_on = itd_on;
        if (rear != 0) {
            AXVPB* vx;
            u32 ridx;
            AXVPB* v2 = voices[2];
    ridx = v2->index;
            rnode = &((HSD_SynthSFXNode*)hsd_SynthSFXNodes)[ridx];
            rnode->sfxID = -2;
            rnode->rearIndex = uid;
            node->rearIndex = ridx;
            if (entry->count == 2) {
                { vx = voices[3];
                hsd_SynthSFXNodes[vx->index].sfxID = -3;
                { HSD_SynthSFXNode* nb = hsd_SynthSFXNodes;
                 nb[vx->index].voice[0] = v2; } }
            }
            rnode->voice_count = entry->count;
            rnode->voice[0] = (void*)voices[2];
            rnode->voice[1] = (void*)voices[3];
        } else {
            node->rearIndex = -1;
        }
        { ve.currentVolume = 32767.0f *
                 (node->uv[1].volume * (node->uv[0].volume * (hsd_SynthChannelVolume[node->channel].volume *
                  (node->channel < 0x3F ? hsd_SynthStreamVolume * hsd_SynthMasterVolume.volume : hsd_SynthStreamVolume)))); }
        ve.currentDelta = 0;
        node->curVolume = ve.currentVolume;
        if ( 0 != rear )  {
            rnode->curVolume = ve.currentVolume;
        }
        *(u32*)hsd_SynthVoiceSrc = 65536.0f * node->baseRatio;
        for (i = 0; i < rear + 1; i += 1) {
            if (i == 1) {
                rnode->ve.currentVolume = ve.currentVolume;
                rnode->ve.currentDelta = ve.currentDelta;
                rnode->srcRatio = node->baseRatio;
                HSD_SynthSFXLinkUpdateRearPitch(rnode);
            }
            for ( j = 0 ; entry -> count > j ; j ++ )  {
                AXSetVoicePriority ( voices[ 2 * i + j ] , prio ) ;
                AXSetVoiceVe(voices[i * 2 + j], &ve);
                AXSetVoiceSrcType(voices[i * 2 + j], 2);
                AXSetVoiceSrc(voices[i * 2 + j], (AXPBSRC*)hsd_SynthVoiceSrc); /* an AXPBSRC {1, 0, 0} padded to 0x10 */
                AXSetVoiceAddr(voices[i * 2 + j], &entry->smp[j].addr);
                AXSetVoiceAdpcm(voices[i * 2 + j], &entry->smp[j].adpcm);
                AXSetVoiceAdpcmLoop(voices[i * 2 + j], &entry->smp[j].loop);
                if (hsd_SynthSoundMode == 1) AXSetVoiceItdOn(voices[i * 2 + j]);
                if (i == 0) {
                    AXSetVoiceState(voices[i * 2 + j], 1);
                }
            }
    vol = vol;
        }
        HSD_SynthSFXUpdateVolume(node);
        HSD_SynthSFXInitMix(node);
        HSD_SynthSFXUpdateMix(node, 0);
        HSD_SynthSFXMixShort(node);
        hsd_SynthSFXIDSerial += 0x40;
        if (hsd_SynthSFXIDSerial < 0) {
            hsd_SynthSFXIDSerial = 0x40;
        }
        node->sfxID = hsd_SynthSFXIDSerial + uid;
        OSRestoreInterrupts(enabled);
        return node->sfxID;
    }
    OSRestoreInterrupts(enabled);
    return -1;
}

#include "types.h"

static inline HSD_SynthBmb* getNextBmb(HSD_SynthBmb* h) { return h->next; }
void HSD_SynthSFXKeyOff(s32 id)
{
    HSD_SynthSFXNode* node;
    s32 i;
    HSD_SynthPStream** pit;
    HSD_SynthPStream* pst;
    s32 en;
    HSD_SynthBmb* h;
    HSD_SynthPStreamBuf* bufs;
    s32 buf;
    s32* p;
    HSD_SynthBmb** hit;
    HSD_SynthPStream* e;
    s32 v;
    HSD_SynthBmb* nx;
    HSD_SynthPStreamReq* r;
    HSD_SynthPStreamReq** q;
    s32 en2;
    s32 res;

    en = OSDisableInterrupts();
    node = getSFXNode(id);
    if (node != NULL) {
        if (node->flags & 8) {
            HSD_SynthSFXStopNode(node);
        } else if (!(node->flags & 1)) {
            node->flags |= 1;
            HSD_SynthSFXUpdateVolume(node);
            for (i = 0; i < node->voice_count; i++) {
                AXSetVoicePriority(node->voice[i], 1);
            }
            {
                pst = node->pst;
                if (pst != NULL) {
                    pit = &hsd_SynthPStreamActive;
                    if (pst->dvdscheID >= 0) {
                        dvdsche_FreeStream(pst->dvdscheID);
                    }
                    for (; *pit != NULL && *pit != pst; pit = &(*pit)->next) {
                    }
                    if (*pit != NULL) {
                        bufs = hsd_SynthPStreamBuf;
                        while (e = *pit, p = &e->bufTableHeadIx, (buf = *p) != -2) {
                            hit = &bufs[buf].bmb; h = *hit;
                            while (h != NULL) {
                                nx = getNextBmb(h);
                                h->next = hsd_SynthBmbFreeList;
                                hsd_SynthBmbFreeList = h;
                                h = nx;
                            }
                            *hit = NULL;
                            while (v = *p, v != buf) {
                                p = &hsd_SynthPStreamBufNext[v];
                            }
                            *p = hsd_SynthPStreamBufNext[*p];
                            hsd_SynthPStreamBufNext[v] = -1;
                        }
                        *pit = e->next;
                    }
                    pst->next = hsd_SynthPStreamFreeList;
                    hsd_SynthPStreamFreeList = pst;
                    if (pst->node->sfxID == hsd_SynthPStreamReqSFXID) {
                        r = hsd_SynthPStreamReqQueue;
                        q = &hsd_SynthPStreamReqQueue;
                        while (*q != NULL) {
                            if (*q == r) {
                                *q = r->next;
                                break;
                            }
                            q = &(*q)->next;
                        }
                        r->next = hsd_SynthPStreamReqFreeList;
                        hsd_SynthPStreamReqFreeList = r;
                        en2 = OSDisableInterrupts();
                        r = hsd_SynthPStreamReqQueue;
                        if (r != NULL) {
                            res = HSD_SynthPStreamStart(r->entrynum, r->vol, r->volMode, r->vol2, r->vol2Mode, r->pan, r->pan2, r->span,
                                              r->f1, r->f2, r->f3, r->f4, r->f5, r->span2, r->channel, r->rear);
                        } else {
                            res = -1;
                        }
                        hsd_SynthPStreamReqSFXID = res;
                        OSRestoreInterrupts(en2);
                    }
                    node->pst = NULL;
                }
            }
        }
    }
    OSRestoreInterrupts(en);
}

#include "types.h"

#pragma auto_inline off
static void stopRange(u32 a, u32 b) {
    int i;
    s32 level;
    level = (s32)OSDisableInterrupts();
    i = 0;
    while (i < 0x40) {
        if (hsd_SynthSFXNodes[i].sfxID > 0) {
            u32 v = *(u32*)&hsd_SynthSFXNodes[i].voice[0]->pb.addr.currentAddressHi;
            if (v >= a && v < b) HSD_SynthSFXStopNode(&hsd_SynthSFXNodes[i]);
        }
        i++;
    }
    OSRestoreInterrupts(level);
}
#pragma auto_inline reset

#include "types.h"

void HSD_SynthSFXStopRange(s32 i) {
    stopRange(hsd_SynthSFXBankHead[i] << 1, hsd_SynthSFXBankHead[i + 1] << 1);
}

#include "types.h"

void HSD_SynthSFXPause(s32 id) {
    s32 level = (s32)OSDisableInterrupts();
    HSD_SynthSFXNode* p = getSFXNode(id);

    if (p != NULL) {
        p->flags |= 2;
        HSD_SynthSFXUpdateVolume(p);
        if (p->flags & 0x8) {
            p->flags |= 6;
        }
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

void HSD_SynthSFXResume(s32 id) {
    s32 level = (s32)OSDisableInterrupts();
    HSD_SynthSFXNode* p = getSFXNode(id);

    if (p != NULL) {
        if (p->flags & 2) {
            p->flags &= ~6;
            HSD_SynthSFXUpdatePitch(p);
            HSD_SynthSFXUpdateVolume(p);
        }
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

s32 HSD_SynthSFXCheck(s32 id) {
    s32 level = (s32)OSDisableInterrupts();
    HSD_SynthSFXNode* p = getSFXNode(id);
    s32 result = id;
    s32 i;

    if (p != NULL) {
        if (p->flags & 1) {
            result = -1;
        } else if (!(p->flags & 8)) {
            for (i = 0; i < p->voice_count; i++) {
                if (p->voice[i]->pb.state == 0) {
                    result = -1;
                }
            }
        }
    } else {
        result = -1;
    }
    OSRestoreInterrupts(level);
    return result;
}

#include "types.h"

static inline s32 volToDBx(f32 cur) {
    s32 dbx;
    if (cur < 3.0199517e-05f) {
        dbx = hsd_SynthDBxMin;
    } else if (cur >= 1.0f) {
        dbx = 0;
    } else {
        dbx = (s32)(5692384.633202305 * log(cur));
        if (dbx < hsd_SynthDBxMin) {
            dbx = hsd_SynthDBxMin;
        }
    }
    return dbx;
}

static inline s32 setVolumeFade(HSD_SynthSFXNode* n, s32 vol, s32 fadeFrames, s32 flag, s32 dbMode) {
    s32 frames;
    s32 changed;
        frames = fadeFrames;
        changed = 0;
        if (frames < 1) {
            frames = 1;
        }
        if (dbMode == 0) {
            n->uv[flag].target.f = (f32)(0.00392156862745098 * (f64)vol);
            if (n->uv[flag].volume != n->uv[flag].target.f) {
                n->uv[flag].fadeCount = frames;
                changed = 1;
            }
        } else {
            n->uv[flag].target.i = volToDBx(n->uv[flag].volume);
            n->uv[flag].raw = vol << 16;
            if (HSD_SynthDBxToVol(n->uv[flag].raw) != n->uv[flag].volume) {
                changed = 1;
                n->uv[flag].fadeCount = frames;
            }
        }
        n->uv[flag].mode = dbMode;
    return changed;
}
void HSD_SynthSFXSetVolumeFade(s32 id, s32 vol, s32 fadeFrames, s32 flag, s32 dbMode) {
    HSD_SynthSFXNode* node;
    s32 enabled;
    HSD_SynthSFXNode* n;

    enabled = (s32)OSDisableInterrupts();

    node = getSFXNode(id);
    if (node != NULL) {
        n = node;

        (flag >= 0 && flag < USERVOL_NUM) ? (void)0 : __assert("synth.c", 0x7EB, "flag >= 0 && flag < USERVOL_NUM");
        if (setVolumeFade(n, vol, fadeFrames, flag, dbMode)) {
            HSD_SynthSFXUpdateVolume(node);
        }
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

static inline BOOL chanValid(s32 chan) {
    return chan >= 0 && chan < USERPAN_NUM;
}

void HSD_SynthSFXSetPan(s32 id, u8 val, s32 flag) {
    s32 level = (s32)OSDisableInterrupts();
    HSD_SynthSFXNode* p = getSFXNode(id);

    if (p != NULL) {
        if (!chanValid(flag)) {
            __assert("synth.c", 0x80f, "flag >= 0 && flag < USERPAN_NUM");
        }
        if ((u8)val > 0xfe) {
            val = 0xfe;
        }
        p->pan[flag] = val;
        HSD_SynthSFXUpdateMix(p, 1);
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

void HSD_SynthSFXSetSPan(s32 id, u8 val, s32 flag) {
    s32 level = (s32)OSDisableInterrupts();
    HSD_SynthSFXNode* p = getSFXNode(id);

    if (p != NULL) {
        if (!chanValid(flag)) {
            __assert("synth.c", 0x824, "flag >= 0 && flag < USERPAN_NUM");
        }
        p->span[flag] = val;
        HSD_SynthSFXUpdateMix(p, 1);
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

void HSD_SynthSFXSetMix(s32 id, f32 mixMain, f32 mixAuxA, f32 mixAuxB) {
    s32 level = (s32)OSDisableInterrupts();
    HSD_SynthSFXNode* p = getSFXNode(id);

    if (p != NULL) {
        p->mixMain = mixMain;
        p->mixAuxA = mixAuxA;
        p->mixAuxB = mixAuxB;
        HSD_SynthSFXUpdateMix(p, 1);
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

void HSD_SynthSFXLinkUpdateRearPitch(HSD_SynthSFXNode* rearEntry) {
    HSD_SynthSFXNode* cur;
    HSD_SynthSFXNode* head;

    if (rearEntry->sfxID != -2) {
        __assert("synth.c", 0x845, "rearEntry->sfxID == -2");
    }
    head = hsd_SynthSFXPitchQueue;
    cur = head;
    while (cur != NULL) {
        if (cur == rearEntry) return;
        cur = cur->pitchNext;
    }
    rearEntry->pitchNext = head;
    hsd_SynthSFXPitchQueue = rearEntry;
}

#include "types.h"

void HSD_SynthSFXUpdatePitch(HSD_SynthSFXNode* node)
{
    f32 vol;
    s32 i;
    s32 flag;
    HSD_SynthSFXNode* rearEntry;
    HSD_SynthSFXNode* cur;

    if (node->sfxID != -2) {
        if (node->flags & 4) {
            vol = 0.0f;
        } else {
            vol = node->baseRatio * node->pitchRatio[0] * node->pitchRatio[1];
        }
    } else {
        vol = node->srcRatio;
        if (node->voice[0]->pb.state == 0) {
            for (i = 0; i < node->voice_count; i++) {
                AXSetVoiceState(node->voice[i], 1);
            }
        }
    }
    if ((node->flags & 8) == 0) {
        for (i = 0; i < node->voice_count; i++) {
            flag = 0;
            if (node->voice[i]->sync & 0x40000) {
                flag = 1;
            }
            AXSetVoiceSrcRatio(node->voice[i], vol);
            if (flag != 0) {
                node->voice[i]->sync &= ~0x80000;
                node->voice[i]->sync |= 0x40000;
            }
        }
    }
    if (node->sfxID == -2) {
        return;
    }
    if (node->rearIndex == -1) {
        return;
    }
    rearEntry = &hsd_SynthSFXNodes[node->rearIndex];
    if (rearEntry->sfxID != -2) {
        __assert("synth.c", 0x86f, "rearEntry->sfxID == -2");
    }
    rearEntry->srcRatio = vol;
    if (rearEntry->sfxID != -2) {
        __assert("synth.c", 0x845, "rearEntry->sfxID == -2");
    }
    cur = hsd_SynthSFXPitchQueue;
    while (cur != NULL) {
        if (cur == rearEntry) {
            return;
        }
        cur = cur->pitchNext;
    }
    rearEntry->pitchNext = hsd_SynthSFXPitchQueue;
    hsd_SynthSFXPitchQueue = rearEntry;
}

#include "types.h"

void HSD_SynthSFXSetPitchRatio(s32 id, s32 flag, f32 vol) {
    s32 level;
    HSD_SynthSFXNode* p;
    level = (s32)OSDisableInterrupts();
    p = getSFXNode(id);
    if (p != NULL && !(p->flags & 1)) {
        BOOL b = (flag == 0 || flag == 1);
        if (!b) {
            __assert("synth.c", 0x88a, "flag == 0 || flag == 1");
        }
        p->pitchRatio[flag] = vol;
        HSD_SynthSFXUpdatePitch(p);
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

void HSD_SynthSFXSetPriority(s32 id, s32 prio) {
    HSD_SynthSFXNode* node;
    s32 i;
    s32 enabled = (s32)OSDisableInterrupts();

    node = getSFXNode(id);
    if (node != NULL && !(node->flags & 1)) {
        int p = prio;
        for (i = 0; i < node->voice_count; i++) AXSetVoicePriority(node->voice[i], p);
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

static inline s32 tickVolFader(HSD_SynthVolFader* f) {
    if (f->delay != 0) {
        f->delay--;
        return 1;
    }
    if (f->fadeCount != 0) {
    if (f->mode == 0) {
        f->volume = f->volume * ((f32)f->fadeCount - 1.0f) / (f32)f->fadeCount + f->target.f / (f32)f->fadeCount;
    } else {
        f->target.i = (s32)((f32)f->target.i * ((f32)f->fadeCount - 1.0f) / (f32)f->fadeCount + (f32)f->raw / (f32)f->fadeCount);
        f->volume = HSD_SynthDBxToVol(f->target.i);
    }
    f->fadeCount--;
    if (f->fadeCount == 0) {
        return 0;
    }
    return 1;
    }
    return 0;
}

void HSD_SynthSFXVolumeEnvelope(void) {
    s32 enabled;
    HSD_SynthSFXNode* rearEntry;
    s32 bit;
    HSD_SynthSFXNode* entry;
    s32 g;
    HSD_SynthSFXNode** it;
    s32 masterActive;
    s32 oldVol;
    s32 i;
    s32 changed;
    s32 vol;
    s32 delta;
    s16 oldDelta;
    AXPBVE rp;
    AXPBVE vp;

    enabled = OSDisableInterrupts();
    masterActive = 0;
    if (hsd_SynthMasterVolume.fadeCount != 0) {
        if (tickVolFader(&hsd_SynthMasterVolume)) {
            masterActive = 1;
        }
    }
    for (g = 0; g < 2; g++) {
        if (hsd_SynthChannelVolActive[g] != 0) {
            for (bit = 0; bit < 0x20; bit++) {
                s32 chan = g * 0x20 + bit;
                if (hsd_SynthChannelVolActive[g] & (1 << bit)) {
                    if (!tickVolFader(&hsd_SynthChannelVolume[chan])) {
                        hsd_SynthChannelVolActive[g] &= ~(1 << bit);
                    }
                }
            }
        }
    }

    it = &hsd_SynthSFXVolQueue;
    while (*it != NULL) {
        HSD_SynthVolFader* cf;
        entry = *it;
        changed = 0;
        if (entry->sfxID <= 0) {
            entry->volPending = 0;
            *it = entry->volNext;
            continue;
        }
        for (i = 0; i < 2; i++) {
            if (entry->uv[i].fadeCount != 0) {
                if (tickVolFader(&entry->uv[i])) {
                    changed = 1;
                }
            }
        }
        cf = &hsd_SynthChannelVolume[entry->channel];
        if (cf->fadeCount != 0) {
            changed = 1;
        }
        if (masterActive && entry->channel < 0x3F) {
            changed = 1;
        }
        if (!(entry->flags & 3)) {
            f32 m;
            if (entry->channel < 0x3F) {
                m = hsd_SynthStreamVolume * hsd_SynthMasterVolume.volume;
            } else {
                m = hsd_SynthStreamVolume;
            }
            vol = (s32)(32767.0f * (entry->uv[1].volume * (entry->uv[0].volume * (cf->volume * m))));
        } else {
            vol = 0;
            changed = 0;
        }
        delta = (vol - entry->curVolume) / 160;
        if (delta > 0x14) {
            delta = 0x14;
        } else if (delta < -0x14) {
            delta = -0x14;
        }
        for (i = 0; i < entry->voice_count; i++) {
            if (!((entry->voice[i]->sync & AX_SYNC_USER_VE) == 0)) {
                __assert("synth.c", 0x919, "(entry->voice[i]->sync & AX_SYNC_USER_VE) == 0");
            }
            AXSetVoiceVeDelta(entry->voice[i], delta);
        }
        entry->curVolume += delta * 0xA0;
        if (entry->rearIndex != -1) {
            rearEntry = &hsd_SynthSFXNodes[entry->rearIndex];
            if (!(rearEntry->sfxID == -2)) {
                __assert("synth.c", 0x920, "rearEntry->sfxID == -2");
            }
            oldVol = rearEntry->ve.currentVolume;
            oldDelta = rearEntry->ve.currentDelta;
            if (rearEntry->voice_count == 1) {
                if (rearEntry->mixSide == 0) {
                    rp.currentVolume = -oldVol;
                    rp.currentDelta = -oldDelta;
                } else {
                    rp.currentVolume = oldVol;
                    rp.currentDelta = oldDelta;
                }
                AXSetVoiceVe(rearEntry->voice[0], &rp);
            } else {
                rp.currentVolume = -oldVol;
                rp.currentDelta = -oldDelta;
                if (!((rearEntry->voice[0]->sync & AX_SYNC_USER_VE) == 0)) {
                    __assert("synth.c", 0x92F, "(rearEntry->voice[0]->sync & AX_SYNC_USER_VE) == 0");
                }
                AXSetVoiceVe(rearEntry->voice[0], &rp);
                rp.currentVolume = oldVol;
                rp.currentDelta = oldDelta;
                if (!((rearEntry->voice[1]->sync & AX_SYNC_USER_VE) == 0)) {
                    __assert("synth.c", 0x933, "(rearEntry->voice[1]->sync & AX_SYNC_USER_VE) == 0");
                }
                AXSetVoiceVe(rearEntry->voice[1], &rp);
            }
            rearEntry->curVolume += oldDelta * 0xA0;
            if (rearEntry->ve.currentVolume != vol || rearEntry->ve.currentDelta != delta) {
                changed = 1;
            }
            rearEntry->ve.currentVolume = vol;
            rearEntry->ve.currentDelta = delta;
        }
        if (delta == 0 && (changed == 0 || 0.0f == (f32)vol)) {
            entry->curVolume = vol;
            vp.currentVolume = vol;
            vp.currentDelta = 0;
            for (i = 0; i < entry->voice_count; i++) {
                entry->voice[i]->sync &= ~0x400;
                AXSetVoiceVe(entry->voice[i], &vp);
            }
            if (entry->rearIndex != -1) {
                rearEntry->ve.currentVolume = vol;
                rearEntry->ve.currentDelta = 0;
            }
            if (changed == 0) {
                u8 flags;
                entry->volPending = 0;
                *it = entry->volNext;
                flags = entry->flags;
                if (flags & 1) {
                    if (entry->rearIndex == -1 || oldVol == 0) {
                        HSD_SynthSFXStopNode((void*)entry);
                    }
                } else if ((flags & 6) == 2) {
                    entry->flags = flags | 6;
                    for (i = 0; i < entry->voice_count; i++) {
                        HSD_SynthSFXUpdatePitch((void*)entry);
                    }
                    if (driverPauseCallback != NULL && entry->pst == NULL) {
                        driverPauseCallback(entry->sfxID);
                    }
                }
                continue;
            }
        }
        it = &entry->volNext;
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

void HSD_SynthSFXUpdateVolume(HSD_SynthSFXNode* p) {
    s32 level = (s32)OSDisableInterrupts();

    if (p->volPending == 0 && !(p->flags & 8)) {
        p->volPending = 1;
        p->volNext = hsd_SynthSFXVolQueue;
        hsd_SynthSFXVolQueue = p;
    }
    OSRestoreInterrupts(level);
}

#include "types.h"

static inline void calcMixSteps(HSD_SynthSFXNode* base, u16* out, s32* pc) {
    s32 k;
    u16* o;
    u16* c;
    u16* t;
    t = base->tgt.v;
    c = base->cur.v;
    o = out;
    *pc = 0;
    for (k = 0; k < 9; k++) {
        s16 d = (s16)((s32)(*c - *t) / 160);
        s32 ch;
        if (d > 20) {
            d = 20;
        } else if (d < -20) {
            d = -20;
        }
        o[1] = d;
        if (d != 0) {
            o[0] = *t;
            *t = *t + d * 160;
            ch = 1;
        } else {
            o[0] = *c;
            *t = *c;
            ch = 0;
        }
        *pc |= ch;
        t++;
        c++;
        o += 2;
    }
}

void HSD_SynthSFXMixEnvelope(void) {
    HSD_SynthSFXNode* node;
    s32 i;
    s32 v;
    s32 any;
    s32 changed;
    s32 enabled;
    HSD_SynthSFXNode** it;
    HSD_SynthSFXNode* base;
    enabled = (s32)OSDisableInterrupts();
    it = &hsd_SynthSFXMixQueue;
    while ((node = *it) != NULL) {
        any = 0;
        for (v = 0; v < (node->rearIndex == -1 ? 0 : 1) + 1; v++) {
            if (v == 0) {
                base = node;
            } else {
                base = &hsd_SynthSFXNodes[node->rearIndex];
            }
            for (i = 0; i < node->voice_count; i++) {
                u16 mix[9][2];
                AXVPB* vpb = base->voice[i];
                if (i == 1) {
                    base = &hsd_SynthSFXNodes[vpb->index];
                }
                calcMixSteps(base, mix[0], &changed);
                any |= changed;
                AXSetVoiceMix(vpb, (AXPBMIX*)mix);
                if (v == 1 && node->voice_count == 1 && base->mixSide != base->stagedSide && changed == 0) {
                    base->cur = base->stagedMix;
                    base->mixSide = base->stagedSide;
                    HSD_SynthSFXUpdateVolume(*it);
                    any = 1;
                    i--;
                }
            }
        }
        if (any == 0) {
            *it = node->mixNext;
            node->mixPending = 0;
        } else {
            it = &node->mixNext;
        }
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

typedef struct AXMixPair {
    u16 v;
    u16 delta;
} AXMixPair;

void HSD_SynthSFXMixShort(HSD_SynthSFXNode* node)
{
    HSD_SynthSFXNode** it;
    HSD_SynthSFXNode* base;
    s32 j;
    s32 i;
    it = &hsd_SynthSFXMixQueue;

    while (*it != NULL) {
        if (node == *it) {
            for (i = 0; i < (node->rearIndex != -1) + 1; i++) {
                if (i == 0) {
                    base = node;
                } else {
                    base = &hsd_SynthSFXNodes[node->rearIndex];
                }
                for (j = 0; j < node->voice_count; j++) {
                    AXMixPair mix[9];
                    u32 k;
                    AXVPB* v = base->voice[j];
                    if (j == 1) {
                        base = &hsd_SynthSFXNodes[v->index];
                    }
                    for (k = 0; k < 9; k++) {
                        mix[k].v = ((u16*)&base->cur)[k];
                        mix[k].delta = 0;
                    }
                    base->tgt = base->cur;
                    AXSetVoiceMix(v, (AXPBMIX*)mix);
                }
            }
            *it = node->mixNext;
            node->mixPending = 0;
            return;
        }
        it = &(*it)->mixNext;
    }
}

#include "types.h"

void HSD_SynthSFXInitMix(HSD_SynthSFXNode* obj)
{
    s32 i;

    for (i = 0; i < 1 + (obj->rearIndex != -1); i++) {
        HSD_SynthSFXNode* p;

        if (i == 0) {
            p = obj;
        } else {
            p = &hsd_SynthSFXNodes[obj->rearIndex];
        }
        p->tgt.v[0] = 0;
        p->tgt.v[1] = 0;
        p->tgt.v[2] = 0;
        p->tgt.v[3] = 0;
        p->tgt.v[4] = 0;
        p->tgt.v[5] = 0;
        p->tgt.v[6] = 0;
        p->tgt.v[7] = 0;
        p->tgt.v[8] = 0;
        p->cur.v[0] = 0;
        p->cur.v[1] = 0;
        p->cur.v[2] = 0;
        p->cur.v[3] = 0;
        p->cur.v[4] = 0;
        p->cur.v[5] = 0;
        p->cur.v[6] = 0;
        p->cur.v[7] = 0;
        p->cur.v[8] = 0;
        if (i != 0) {
            p->mixSide = 0;
            p->stagedMix.v[0] = 0;
            p->stagedMix.v[1] = 0;
            p->stagedMix.v[2] = 0;
            p->stagedMix.v[3] = 0;
            p->stagedMix.v[4] = 0;
            p->stagedMix.v[5] = 0;
            p->stagedMix.v[6] = 0;
            p->stagedMix.v[7] = 0;
            p->stagedMix.v[8] = 0;
        }
    }
}

char hsd_SynthITDTable[0x80] = {0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x02, 0x02, 0x03, 0x03, 0x04, 0x04, 0x05, 0x05, 0x06, 0x06, 0x07, 0x07, 0x08, 0x08, 0x09, 0x09, 0x0A, 0x0A, 0x0B, 0x0B, 0x0C, 0x0C, 0x0D, 0x0D, 0x0E, 0x0E, 0x0F, 0x0F, 0x10, 0x10, 0x11, 0x11, 0x12, 0x12, 0x13, 0x13, 0x14, 0x14, 0x15, 0x15, 0x16, 0x16, 0x16, 0x17, 0x17, 0x17, 0x17, 0x18, 0x18, 0x18, 0x18, 0x19, 0x19, 0x19, 0x19, 0x19, 0x1A, 0x1A, 0x1A, 0x1A, 0x1A, 0x1A, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1D, 0x1D, 0x1D, 0x1D, 0x1D, 0x1D, 0x1D, 0x1D, 0x1D, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F};

#include "types.h"

#define PANB2 ((f32*)hsd_SynthPanTable)
#define SURB2 ((f32*)hsd_SynthSurroundTable)

static inline s32 getSoundMode(void) { return hsd_SynthSoundMode; }
void HSD_SynthSFXUpdateMix(HSD_SynthSFXNode* arg, s32 interpolate) {
#define node (arg)
    f32 f31;
    f32 f31_2;
    f32 f30_2;
    s32 q;
    s32 enabled;
    s32 i;
    u16* m;
    f32 f29_2;
    u32 itdL;
    s32 p;
    u32 itdR;
    s32 mode;
    f32 f29;
    f32 f28_2;
    HSD_SynthSFXNode* rearEntry;
    f32 f28;
    s32 k;
    f32 f30;

    f32 f27;
    f32 f26;
    if (node->voice_count == 1) {
        p = node->pan[0] + node->pan[1] - 0x7F;
        if (p < 0) {
            p = 0;
        }
        if (p > 0xFE) {
            p = 0xFE;
        }
        mode = getSoundMode();
        if (mode == 0) {
            p = 0x7F;
        }
        f28 = PANB2[0xFE - p];
        f29 = PANB2[p];
        if ((u32)(mode - 2) <= 1 || mode == 4) {
            q = (node->span[0] + node->span[1]);
            if (q > 0xFF) {
                q = 0xFF;
            }
            f30 = SURB2[q];
            f31 = SURB2[0xFF - q];
            if (q > 0) {
                k = 0.52755904f * (f32)p + 60.0f;
                f27 = PANB2[0xFE - k];
                f26 = PANB2[k];
            } else {
                f26 = 0.0f;
                f27 = f26;
            }
        } else {
            f30 = 1.0f;
            f31 = 0.0f;
        }
        if (node->rearIndex != -1) {
            rearEntry = &hsd_SynthSFXNodes[node->rearIndex];
            if (rearEntry->sfxID != -2) {
                __assert("synth.c", 0xA60, "rearEntry->sfxID == -2");
            }
            if (hsd_SynthSoundMode == 4) {
                f32 t;
                m = rearEntry->cur.v;
                if (f27 >= f26) {
                    rearEntry->stagedSide = 0;
                    if (rearEntry->mixSide == 1) {
                        m[0] = 0;
                        m[1] = 0;
                        m[2] = 0;
                        m[3] = 0;
                        m[4] = 0;
                        m[5] = 0;
                        m = rearEntry->stagedMix.v;
                    }
                    m[0] = (s16)(32767.0f * (node->mixMain * (f31 * (f27 - f26))));
                    m[1] = 0;
                    m[2] = (s16)(32767.0f * (node->mixAuxA * (f31 * (f27 - f26))));
                    m[3] = 0;
                    m[4] = (s16)(32767.0f * (node->mixAuxB * (f31 * (f27 - f26))));
                    m[5] = 0;
                    f31 = f31 * f26;
                } else {
                    rearEntry->stagedSide = 1;
                    if (rearEntry->mixSide == 0) {
                        m[0] = 0;
                        m[1] = 0;
                        m[2] = 0;
                        m[3] = 0;
                        m[4] = 0;
                        m[5] = 0;
                        m = rearEntry->stagedMix.v;
                    }
                    t = f31 * (f26 - f27);
                    m[0] = 0;
                    f31 = f31 * f27;
                    m[1] = (s16)(32767.0f * (node->mixMain * t));
                    m[2] = 0;
                    m[3] = (s16)(32767.0f * (node->mixAuxA * t));
                    m[4] = 0;
                    m[5] = (s16)(32767.0f * (node->mixAuxB * t));
                }
            } else {
                rearEntry->cur.v[0] = 0;
                rearEntry->cur.v[1] = 0;
                rearEntry->cur.v[2] = 0;
                rearEntry->cur.v[3] = 0;
                rearEntry->cur.v[4] = 0;
                rearEntry->cur.v[5] = 0;
                if (hsd_SynthSoundMode == 2) {
                    f31 *= 0.7071678f;
                }
            }
        } else if (mode == 2) {
            f31 *= 0.7071678f;
        }
        if (hsd_SynthSoundMode != 3) {
            f32 a = f28 * f30;
            f32 b = f29 * f30;
            node->cur.v[0] = (s16)(32767.0f * (node->mixMain * a));
            node->cur.v[1] = (s16)(32767.0f * (node->mixMain * b));
            node->cur.v[7] = (s16)(32767.0f * (f31 * node->mixMain));
            node->cur.v[2] = (s16)(32767.0f * (node->mixAuxA * a));
            node->cur.v[3] = (s16)(32767.0f * (node->mixAuxA * b));
            node->cur.v[8] = (s16)(32767.0f * (f31 * node->mixAuxA));
            node->cur.v[4] = (s16)(32767.0f * (node->mixAuxB * a));
            node->cur.v[5] = (s16)(32767.0f * (node->mixAuxB * b));
            node->cur.v[6] = (s16)(32767.0f * (f31 * node->mixAuxB));
        } else {
            f32 a = f28 * f30;
            f32 b = f29 * f30;
            f32 c = f27 * f31;
            f32 d = f26 * f31;
            node->cur.v[0] = (s16)(32767.0f * (node->mixMain * a));
            node->cur.v[1] = (s16)(32767.0f * (node->mixMain * b));
            node->cur.v[4] = (s16)(32767.0f * (node->mixMain * c));
            node->cur.v[5] = (s16)(32767.0f * (node->mixMain * d));
            node->cur.v[2] = (s16)(32767.0f * (node->mixAuxA * a));
            node->cur.v[3] = (s16)(32767.0f * (node->mixAuxA * b));
            node->cur.v[8] = (s16)(32767.0f * (node->mixAuxA * c));
            node->cur.v[6] = (s16)(32767.0f * (node->mixAuxA * d));
            node->cur.v[7] = 0;
        }
    } else {
        p = node->pan[0] + node->pan[1] - 0x7F;
        if (p < 0) {
            p = 0;
        }
        if (p > 0xFE) {
            p = 0xFE;
        }
        mode = hsd_SynthSoundMode;
        if (mode == 0) {
            p = 0x7F;
        }
        if (p <= 0x7F) {
            f31_2 = 1.0f;
        } else {
            f31_2 = PANB2[0xFE - (p - 0x7F) * 2];
        }
        if (p >= 0x7F) {
            f30_2 = 1.0f;
        } else {
            f30_2 = PANB2[p * 2];
        }
        if ((u32)(mode - 2) <= 1 || mode == 4) {
            q = node->span[0] + node->span[1];
            if (q > 0xFF) {
                q = 0xFF;
            }
            f29_2 = SURB2[q];
            f28_2 = SURB2[0xFF - q];
        } else {
            f29_2 = 1.0f;
            f28_2 = 0.0f;
        }
        if (node->rearIndex != -1) {
            rearEntry = &hsd_SynthSFXNodes[node->rearIndex];
            if (rearEntry->sfxID != -2) {
                __assert("synth.c", 0xB13, "rearEntry->sfxID == -2");
            }
            if (hsd_SynthSoundMode == 4) {
                f64 kk = 0.38;
                f64 e1 = kk * f31_2;
                f64 e2 = kk * f30_2;
                m = rearEntry->cur.v;
                m[0] = (s16)(32767.0 * (node->mixMain * (e1 * f28_2)));
                m[1] = 0;
                m[2] = (s16)(32767.0 * (node->mixAuxA * (e1 * f28_2)));
                m[3] = 0;
                m[4] = (s16)(32767.0 * (node->mixAuxB * (e1 * f28_2)));
                m[5] = 0;
                m = hsd_SynthSFXNodes[rearEntry->voice[1]->index].cur.v;
                m[0] = 0;
                m[1] = (s16)(32767.0 * (node->mixMain * (e2 * f28_2)));
                m[2] = 0;
                m[3] = (s16)(32767.0 * (node->mixAuxA * (e2 * f28_2)));
                m[4] = 0;
                m[5] = (s16)(32767.0 * (node->mixAuxB * (e2 * f28_2)));
                kk = 0.49;
                f28_2 = f28_2 * kk;
            } else {
                rearEntry->cur.v[0] = 0;
                rearEntry->cur.v[1] = 0;
                rearEntry->cur.v[2] = 0;
                rearEntry->cur.v[3] = 0;
                rearEntry->cur.v[4] = 0;
                rearEntry->cur.v[5] = 0;
                m = hsd_SynthSFXNodes[rearEntry->voice[1]->index].cur.v;
                m[0] = 0;
                m[1] = 0;
                m[2] = 0;
                m[3] = 0;
                m[4] = 0;
                m[5] = 0;
                if (hsd_SynthSoundMode == 2) {
                    f28_2 *= 0.5f;
                }
            }
        } else if (mode == 2) {
            f28_2 *= 0.5f;
        }
        m = hsd_SynthSFXNodes[node->voice[1]->index].cur.v;
        if (hsd_SynthSoundMode == 0) {
            f32 half = 0.5f;
            f32 a = f31_2 * half;
            f32 b = f30_2 * half;
            node->cur.v[0] = (s16)(32767.0f * (a * node->mixMain));
            node->cur.v[1] = (s16)(32767.0f * (a * node->mixMain));
            node->cur.v[2] = (s16)(32767.0f * (a * node->mixAuxA));
            node->cur.v[3] = (s16)(32767.0f * (a * node->mixAuxA));
            node->cur.v[4] = (s16)(32767.0f * (a * node->mixAuxB));
            node->cur.v[5] = (s16)(32767.0f * (a * node->mixAuxB));
            node->cur.v[7] = 0;
            node->cur.v[8] = 0;
            node->cur.v[6] = 0;
            m[0] = (s16)(32767.0f * (b * node->mixMain));
            m[1] = (s16)(32767.0f * (b * node->mixMain));
            m[2] = (s16)(32767.0f * (b * node->mixAuxA));
            m[3] = (s16)(32767.0f * (b * node->mixAuxA));
            m[4] = (s16)(32767.0f * (b * node->mixAuxB));
            m[5] = (s16)(32767.0f * (b * node->mixAuxB));
            m[7] = 0;
            m[8] = 0;
            m[6] = 0;
        } else if (hsd_SynthSoundMode != 3) {
            f32 a = f31_2 * f29_2;
            f32 b = f31_2 * f28_2;
            f32 c = f30_2 * f29_2;
            f32 d = f30_2 * f28_2;
            node->cur.v[0] = (s16)(32767.0f * (node->mixMain * a));
            node->cur.v[2] = (s16)(32767.0f * (node->mixAuxA * a));
            node->cur.v[4] = (s16)(32767.0f * (node->mixAuxB * a));
            node->cur.v[1] = 0;
            node->cur.v[3] = 0;
            node->cur.v[5] = 0;
            node->cur.v[7] = (s16)(32767.0f * (node->mixMain * b));
            node->cur.v[8] = (s16)(32767.0f * (node->mixAuxA * b));
            node->cur.v[6] = (s16)(32767.0f * (node->mixAuxB * b));
            m[0] = 0;
            m[2] = 0;
            m[4] = 0;
            m[1] = (s16)(32767.0f * (node->mixMain * c));
            m[3] = (s16)(32767.0f * (node->mixAuxA * c));
            m[5] = (s16)(32767.0f * (node->mixAuxB * c));
            m[7] = (s16)(32767.0f * (node->mixMain * d));
            m[8] = (s16)(32767.0f * (node->mixAuxA * d));
            m[6] = (s16)(32767.0f * (node->mixAuxB * d));
        } else {
            f64 d6;
            f32 a = f31_2 * f29_2;
            f64 d8;
            f64 d3;
            f64 d4;
            node->cur.v[0] = (32767.0f * (node->mixMain * a));
            {
                f64 e6 = 0.87 * f31_2;
                d6 = e6 * f28_2;
            }
            {
                f64 e8 = 0.49 * f31_2;
                d8 = e8 * f28_2;
            }
            node->cur.v[1] = 0;
            {
                f64 e4 = 0.87 * f30_2;
                d4 = e4 * f28_2;
            }
            {
                f64 e3 = 0.49 * f30_2;
                d3 = e3 * f28_2;
            }
            node->cur.v[4] = (32767.0 * (node->mixMain * d6));
            node->cur.v[5] = (32767.0 * (node->mixMain * d8));
            node->cur.v[2] = (32767.0f * (node->mixAuxA * a));
            node->cur.v[3] = 0;
            node->cur.v[8] = (32767.0 * (node->mixAuxA * d6));
            node->cur.v[6] = (32767.0 * (node->mixAuxA * d8));
            node->cur.v[7] = 0;
            m[0] = 0;
            m[1] = (32767.0f * (node->mixMain * (f30_2 * f29_2)));
            m[4] = (32767.0 * (node->mixMain * d3));
            m[5] = (32767.0 * (node->mixMain * d4));
            m[2] = 0;
            m[3] = (32767.0f * (node->mixAuxA * (f30_2 * f29_2)));
            m[8] = (32767.0 * (node->mixAuxA * d3));
            m[6] = (32767.0 * (node->mixAuxA * d4));
            m[7] = 0;
        }
    }
    if (interpolate == 0) {
        node->tgt = node->cur;
        if (node->voice_count == 2) {
            HSD_SynthSFXNode* r2 = &hsd_SynthSFXNodes[node->voice[1]->index];
            r2->tgt = r2->cur;
        }
        if (node->rearIndex != -1) {
            rearEntry = &hsd_SynthSFXNodes[node->rearIndex];
            if (rearEntry->sfxID != -2) {
                __assert("synth.c", 0xBF5, "rearEntry->sfxID == -2");
            }
            if (rearEntry->mixSide != rearEntry->stagedSide) {
                rearEntry->mixSide = rearEntry->stagedSide;
                rearEntry->cur = rearEntry->stagedMix;
            }
            rearEntry->tgt = rearEntry->cur;
            if (rearEntry->voice_count == 2) {
                rearEntry = &hsd_SynthSFXNodes[rearEntry->voice[1]->index];
                if (rearEntry->sfxID != -3) {
                    __assert("synth.c", 0xBFD, "rearEntry->sfxID == -3");
                }
                rearEntry->tgt = rearEntry->cur;
            }
        }
    }
    enabled = OSDisableInterrupts();
    if (node->mixPending == 0 && !(node->flags & 8)) {
        node->mixPending = 1;
        node->mixNext = hsd_SynthSFXMixQueue;
        hsd_SynthSFXMixQueue = node;
    }
    OSRestoreInterrupts(enabled);
    itdR = 0;
    itdL = 0;
    if (hsd_SynthSoundMode == 1 && node->voice_count == 1 && node->var_itd_on != 0) {
        p = node->pan[0] + node->pan[1] - 0x7F;
        if (p < 0) {
            p = 0;
        }
        if (p > 0xFE) {
            p = 0xFE;
        }
        if (p < 0x7F) {
            itdL = ((u8*)hsd_SynthITDTable)[0x7E - p];
        } else {
            p += (s32)hsd_SynthITDTable;
            itdR = ((u8*)p)[-0x80];
        }
    }
    for (i = 0; i < node->voice_count; i++) {
        AXVPB* v = node->voice[i];
        if (v->pb.itd.flag == 1) {
            if ((v->sync & 0x20) || interpolate == 0) {
                AXSetVoiceItdTarget(v, itdL, itdR);
                node->voice[i]->pb.itd.shiftR = itdR;
                node->voice[i]->pb.itd.shiftL = itdL;
                node->voice[i]->sync &= ~0x40;
                node->voice[i]->sync |= 0x20;
            } else {
                AXSetVoiceItdTarget(v, itdL, itdR);
            }
        }
    }
#undef node
}

#include "types.h"

static inline void updateChannelVolumes(s32 channel) {
    s32 i;
    HSD_SynthSFXNode* node;
    s32 enabled;
    enabled = (s32)OSDisableInterrupts();
    hsd_SynthChannelVolActive[channel / 32] |= 1 << (channel & 31);
    node = (HSD_SynthSFXNode*)hsd_SynthSFXNodes;
    for (i = 0; i < 64; i++) {
        if (node->sfxID > 0 && node->channel == channel) {
            HSD_SynthSFXUpdateVolume(node);
        }
        node++;
    }
    OSRestoreInterrupts(enabled);
}

static inline s32 setChannelVolumeFade(s32 vol, u16 fadeFrames, s32 channel, s32 dbMode) {
    s32 frames;
    s32 changed;
    frames = fadeFrames;
    changed = 0;
    if (frames < 1) {
        frames = 1;
    }
    if (dbMode == 0) {
        hsd_SynthChannelVolume[channel].target.f = (f32)(0.00392156862745098 * (f64)vol);
        if (hsd_SynthChannelVolume[channel].volume != hsd_SynthChannelVolume[channel].target.f) {
            hsd_SynthChannelVolume[channel].fadeCount = frames;
            changed = 1;
        }
    } else {
        hsd_SynthChannelVolume[channel].target.i = volToDBx(hsd_SynthChannelVolume[channel].volume);
        hsd_SynthChannelVolume[channel].raw = vol << 16;
        if (hsd_SynthChannelVolume[channel].volume != HSD_SynthDBxToVol(hsd_SynthChannelVolume[channel].raw)) {
            changed = 1;
            hsd_SynthChannelVolume[channel].fadeCount = frames;
        }
    }
    hsd_SynthChannelVolume[channel].mode = dbMode;
    return changed;
}
void HSD_SynthSFXUpdateAllVolume(s32 vol, s32 fadeFrames, s32 channel, s32 dbMode) {
    s32 enabled;

    if (channel < 0 || channel >= 0x40) {
        return;
    }
    enabled = (s32)OSDisableInterrupts();
    if (setChannelVolumeFade(vol, fadeFrames, channel, dbMode)) {
        updateChannelVolumes(channel);
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

static inline void updateAllVolumes(void) {
    HSD_SynthSFXNode* node;
    s32 i;
    s32 enabled;
    enabled = (s32)OSDisableInterrupts();
    node = (HSD_SynthSFXNode*)hsd_SynthSFXNodes;
    for (i = 0; i < 64; i++) {
        if (node->sfxID > 0) {
            HSD_SynthSFXUpdateVolume(node);
        }
        node++;
    }
    OSRestoreInterrupts(enabled);
}
void HSD_SynthSFXSetMasterVolume(s32 vol, u16 fadeFrames, s32 dbMode) {
    s32 changed;
    s32 frames;
    u32 enabled;

    enabled = (s32)OSDisableInterrupts();
    if (fadeFrames == 0) {
        fadeFrames = 1;
    }
    frames = fadeFrames;
    changed = 0;
    if (frames < 1) {
        frames = 1;
    }
    if (dbMode == 0) {
        f32 t = 0.00392156862745098 * (f64)vol;
        hsd_SynthMasterVolume.target.f = t;
        if (hsd_SynthMasterVolume.volume != t) {
            hsd_SynthMasterVolume.fadeCount = frames;
            changed = 1;
        }
    } else {
        f32 v;
        hsd_SynthMasterVolume.target.i = volToDBx(hsd_SynthMasterVolume.volume);
        hsd_SynthMasterVolume.raw = vol << 16;
        v = HSD_SynthDBxToVol(hsd_SynthMasterVolume.raw);
        if (hsd_SynthMasterVolume.volume != v) {
            hsd_SynthMasterVolume.fadeCount = frames;
            changed = 1;
        }
    }
    hsd_SynthMasterVolume.mode = dbMode;
    if (changed) {
        updateAllVolumes();
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

void HSD_SynthSFXSetDriverInactivatedCallback(void (*callback)(s32)) {
    driverInactivatedCallback = callback;
}

#include "types.h"

void HSD_SynthSFXSetDriverMasterClockCallback(void (*callback)(s32)) {
    driverMasterClockCallback = callback;
}

#include "types.h"

void HSD_SynthSFXSetDriverPauseCallback(void (*callback)(s32)) {
    driverPauseCallback = callback;
}

#include "types.h"

void HSD_SynthCallback(void)
{
    s32 i;
    s32 enabled;
    s32 base;
    HSD_SynthSFXNode* node;
    HSD_SynthSFXNode* rel;

    base = hsd_SynthMasterClock % 8 * 8;
    enabled = (s32)OSDisableInterrupts();
    while (hsd_SynthVoiceListNum-- > 0) {
        if (voicelist[hsd_SynthVoiceListNum] != NULL) {
            AXFreeVoice(voicelist[hsd_SynthVoiceListNum]);
        }
    }
    hsd_SynthVoiceListNum = 0;
    for (i = 0; i < 8; i++) {
        node = &hsd_SynthSFXNodes[base + i];
        if (node->sfxID <= 0) {
            continue;
        }
        if (node->flags & 8) {
            continue;
        }
        if (node->voice[0]->pb.state != 0) {
            continue;
        }
        if (node->voice_count != 1 && node->voice[1]->pb.state != 0) {
            continue;
        }
        if (node->rearIndex != -1) {
            rel = &hsd_SynthSFXNodes[node->rearIndex];
            if (rel->voice[0]->pb.state != 0) {
                continue;
            }
            if (node->voice_count != 1 && rel->voice[1]->pb.state != 0) {
                continue;
            }
        }
        HSD_SynthSFXStopNode(node);
    }
    while (hsd_SynthSFXPitchQueue != NULL) {
        HSD_SynthSFXUpdatePitch(hsd_SynthSFXPitchQueue);
        hsd_SynthSFXPitchQueue = hsd_SynthSFXPitchQueue->pitchNext;
    }
    HSD_SynthSFXMixEnvelope();
    HSD_SynthSFXVolumeEnvelope();
    if (driverMasterClockCallback != NULL) {
        driverMasterClockCallback(hsd_SynthMasterClock);
    }
    HSD_SynthPStreamMasterClockCallback();
    hsd_SynthMasterClock++;
    OSRestoreInterrupts(enabled);
}

#include "types.h"

void HSD_SynthPStreamHakoDataCallback(int dcReq, u32 id, void* addr, int cancel) {
    HSD_SynthSFXNode* node = getSFXNode(id);
    HSD_SynthPStream* pst;

    if (node == NULL) {
        return;
    }
    pst = node->pst;
    if (pst != NULL) {
        s32 buf = pst->bufReading;
        s32* p = &pst->bufTableHeadIx;
        s32 v;
        while ((v = *p) != -2) {
            p = &hsd_SynthPStreamBufNext[v];
        }
        *p = buf;
        hsd_SynthPStreamBufNext[buf] = -2;
        node->pst->bufQueued++;
        dvdsche_SetStreamKey(node->pst->dvdscheID, node->pst->bufQueued);
        pst = node->pst;
        if (hsd_SynthPStreamBuf[pst->bufReading].nextOffset == -1) {
            dvdsche_FreeStream(pst->dvdscheID);
            node->pst->dvdscheID = -1;
        }
        node->pst->bufReading = -1;
    }
}

/* A beat-marker block (0x20, HAL "bmb"): a pstream buffer keeps the beat marks read from its stream header
 * in a chain of these from bmb, three marks per block. Unused blocks sit on the hsd_SynthBmbFreeList
 * free list, which is refilled 8 blocks (one 0x100 allocation) at a time. */

static inline HSD_SynthBmb* bmbAlloc(void) {
    HSD_SynthBmb* b;
    HSD_SynthBmb* m;
    s32 j;

    if ((b = hsd_SynthBmbFreeList) != NULL) {
        hsd_SynthBmbFreeList = b->next;
    } else {
        m = hsd_AudioMallocFunc(0x100);
        if (m == NULL) {
            OSReport("audio heap overflow. size = %u\n", 0x100);
            __assert("synth.c", 0xAE, "p");
        }
        for (j = 0; j < 7; j++) {
            HSD_SynthBmb* q = &m[j];
            q->next = hsd_SynthBmbFreeList;
            hsd_SynthBmbFreeList = q;
        }
        b = &m[7];
    }
    return b;
}

/* DevCom callback for the beat-marker read HSD_SynthPStreamHakoExtHeaderCallback queues (the follow-on buffer of a playing stream):
 * store the n beat marks of the buffer being read, then reset its beat cursor. */
void HSD_SynthPStreamLinkBeatMarker(int dcReq, u32 id, void* data, int cancel) {
    HSD_SynthSFXNode* node;
    int enabled;
    s32 i;
    s32 k;
    HSD_SynthBeatMark* p;
    HSD_SynthPStream* pst;
    HSD_SynthBmb* bmb;
    s32 buf; /* byte offset of the buffer in hsd_SynthPStreamBuf */
    u8 n;
    HSD_SynthBmb* bmbnext;
    s32 b;

    node = getSFXNode(id);
    if (node == NULL) {
        return;
    }
    pst = node->pst;
    if (pst == NULL) {
        return;
    }
    n = *(&hsd_SynthPStreamBuf->nBeats + (buf = pst->bufReading * sizeof(HSD_SynthPStreamBuf)));
    enabled = OSDisableInterrupts();
    p = data;
    for (i = 0; i < n; i++) {
        k = i;
        b = pst->bufReading;
        bmb = hsd_SynthPStreamBuf[b].bmb;
        if (bmb == NULL) {
            bmb = bmbAlloc();
            if (bmb == NULL) {
                __assert("synth.c", 0x4BC, "bmb");
            }
            hsd_SynthPStreamBuf[b].bmb = bmb;
            bmb->next = NULL;
        }
        while (k >= 3) {
            bmbnext = bmb->next;
            if (bmbnext == NULL) {
                bmbnext = bmbAlloc();
                if (bmbnext == NULL) {
                    __assert("synth.c", 0x4C4, "bmbnext");
                }
                bmb->next = bmbnext;
                bmbnext->next = NULL;
                bmbnext->e[0].pos = -1;
                bmbnext->e[0].pos = 0;
                bmbnext->e[1].pos = -1;
                bmbnext->e[1].pos = 0;
                bmbnext->e[2].pos = -1;
                bmbnext->e[2].pos = 0;
            }
            bmb = bmbnext;
            k -= 3;
        }
        bmb->e[k] = *p;
        p++;
    }
    OSRestoreInterrupts(enabled);
    *(s32*)((u8*)&hsd_SynthPStreamBuf->nextBeat + buf) = 0;
}

#include "types.h"

/* HSD_SynthPStreamHakoDataCallback defined above */

void HSD_SynthPStreamHakoExtHeaderCallback(int dcReq, u32 id, void* addr, int cancel) {
    HSD_SynthSFXNode* node = getSFXNode(id);
    HSD_SynthPStream* pst;

    if (node == NULL) {
        return;
    }
    pst = node->pst;
    if (pst != NULL) {
        s32* p = &pst->bufTableHeadIx;
        s32 v;
        s32 head;
        s32 nBeats;
        s32 off;

        while (hsd_SynthPStreamBufNext[v = *p] != -2) {
            p = &hsd_SynthPStreamBufNext[v];
        }
        head = pst->bufReading;
        off = hsd_SynthPStreamBuf[v].nextOffset;
        nBeats = hsd_SynthPStreamBuf[head].nBeats;
        if (nBeats > 0) {
            HSD_DevComRequest(pst->entrynum, off + 0x20, 0, (nBeats * 8 + 0x1F) & ~0x1F, 0x22, 0,
                        HSD_SynthPStreamLinkBeatMarker, id);
        }
        HSD_DevComRequest(node->pst->entrynum, off + 0x20 + ((nBeats * 8 + 0x1F) & ~0x1F),
                    hsd_SynthPStreamBufAR + (head << 16), hsd_SynthPStreamBuf[head].size,
                    0x23, 0, HSD_SynthPStreamHakoDataCallback, id);
    }
}

#include "types.h"

static inline s32 takeFreePStreamBuf(void) {
    s32 i;
    s32 cur = var_synthLastFreePStreamBuf;
    for (i = 0; i < hsd_SynthPStreamBufNum; i++) {
        if (hsd_SynthPStreamBufNext[i] == -1 && i != cur) {
            var_synthLastFreePStreamBuf = i;
        }
    }
    if (cur != var_synthLastFreePStreamBuf) {
        return cur;
    }
    return -1;
}

void HSD_SynthPStreamHakoHeaderCallback(s32 id) {
    HSD_SynthSFXNode* node;
    HSD_SynthPStream* pst;
    s32 enabled;
    enabled = enabled;
    enabled = (s32)OSDisableInterrupts();

    node = getSFXNode(id);
    { if ( NULL != node )  {
        { __typeof__(pst) cxp_s7400 = node->pst;
        if ( NULL != cxp_s7400 )  {
            s32* p = &cxp_s7400->bufTableHeadIx;
            int head;
            s32 v;
            s32 off;
            s32 i;
            s32 cur;

            while (hsd_SynthPStreamBufNext[v = *p] != -2) {
                p = &hsd_SynthPStreamBufNext[v];
            }
            off = hsd_SynthPStreamBuf[v].nextOffset;
            if (off == -1) {
                __assert("synth.c", 0xD4C, "0");
            }
            head = takeFreePStreamBuf();
            node->pst->bufReading = head;
            HSD_DevComRequest(node->pst->entrynum, off, (u32)&hsd_SynthPStreamBuf[head], 0x20, 0x21, 0,
                        HSD_SynthPStreamHakoExtHeaderCallback, id);
        } }
    }
    { OSRestoreInterrupts(enabled); } }
}

#include "types.h"

#define VADDRCF(v) (*(u32*)&(v)->pb.addr.currentAddressHi)

static inline HSD_SynthBmb* bmbAllocCF(void) {
    HSD_SynthBmb* p = *(HSD_SynthBmb**)&hsd_SynthBmbFreeList; p = (HSD_SynthBmb*)(u32)p; /* the cast read keeps HSD_SynthPStreamMasterClockCallback's registers */
    if (p != NULL) {
        hsd_SynthBmbFreeList = p->next;
    } else {
        HSD_SynthBmb* m;
        s32 i;
        m = hsd_AudioMallocFunc(0x100);
        if (m == NULL) {
            OSReport("audio heap overflow. size = %u\n", 0x100);
            __assert("synth.c", 0xAE, "p");
        }
        for (i = 0; i < 7; i++) {
            HSD_SynthBmb* q = &m[i];
            q->next = hsd_SynthBmbFreeList;
            hsd_SynthBmbFreeList = q;
        }
        p = &m[7];
    }
    return p;
}
static inline HSD_SynthBeatMark* bmbEntryCF(s32 buf, s32 k) {
    HSD_SynthBmb* bmb = hsd_SynthPStreamBuf[buf].bmb;
    if (bmb == NULL) {
        bmb = bmbAllocCF();
        if (bmb == NULL) {
            __assert("synth.c", 0x4BC, "bmb");
        }
        hsd_SynthPStreamBuf[buf].bmb = bmb;
        bmb->next = NULL;
    }
    while (k >= 3) {
        HSD_SynthBmb* bmbnext = getNextBmb(bmb); bmbnext = (HSD_SynthBmb*)(u32)bmbnext;
        if (bmbnext == NULL) {
            bmbnext = bmbAllocCF();
            if (bmbnext == NULL) {
                __assert("synth.c", 0x4C4, "bmbnext");
            }
            bmb->next = bmbnext;
            bmbnext->next = NULL;
            bmbnext->e[0].pos = -1;
            bmbnext->e[0].pos = 0;
            bmbnext->e[1].pos = -1;
            bmbnext->e[1].pos = 0;
            bmbnext->e[2].pos = -1;
            bmbnext->e[2].pos = 0;
        }
        bmb = bmbnext;
        k -= 3;
    }
    return &bmb->e[k];
}
static inline void bmbFreeCF(s32 h) {
    HSD_SynthBmb* q = hsd_SynthPStreamBuf[h].bmb;
    while (q != NULL) {
        HSD_SynthBmb* n = q->next;
        q->next = hsd_SynthBmbFreeList;
        hsd_SynthBmbFreeList = q;
        q = n;
    }
    hsd_SynthPStreamBuf[h].bmb = NULL;
}
static inline void ringUnlinkCF(s32* p, s32 h) {
    s32 w;
    while (*p != h) {
        p = &hsd_SynthPStreamBufNext[*p];
    }
    w = *p;
    *p = hsd_SynthPStreamBufNext[*p];
    hsd_SynthPStreamBufNext[w] = -1;
}
static inline u32 __ir4(u32 v) { return v; }
void HSD_SynthPStreamMasterClockCallback(void) {
    HSD_SynthSFXNode* node;
    u32 pos;
    u32 base;
    u32 off;
    s32 idx;
    HSD_SynthPStream* pstream;
    s32 j;
    s32 i;
    HSD_SynthSFXNode* v;
    u32 rem;
    HSD_SynthBeatMark* e;
    s32* p;
    HSD_SynthBmb* q;
    s32 h;
    s32 w;

    for (pstream = hsd_SynthPStreamActive; pstream != NULL; pstream = pstream->next) {
        node = pstream->node;

        if (node->flags & 8) {
            continue;
        }
        pos = VADDRCF(node->voice[0]);
        base = hsd_SynthPStreamBufAR * 2;
        if (pos < base) {
            continue;
        }
        off = __ir4(pos - base);
        idx = off >> 17;
        if (idx == pstream->bufTableHeadIx) {
            rem = off - (idx << 17);
            if (hsd_SynthPStreamBuf[idx].nextBeat < hsd_SynthPStreamBuf[idx].nBeats) {
                while (hsd_SynthPStreamBuf[idx].nextBeat < hsd_SynthPStreamBuf[idx].nBeats && (e = bmbEntryCF(idx, hsd_SynthPStreamBuf[idx].nextBeat))->pos < (s32)(rem * 0xE) / 16) {
                    if (pstream->cb != NULL) {
                        pstream->cb(node->sfxID, e->id, pstream->cbarg);
                    }
                    hsd_SynthPStreamBuf[idx].nextBeat++;
                }
            }
        } else {
            while (hsd_SynthPStreamBuf[pstream->bufTableHeadIx].nextBeat < hsd_SynthPStreamBuf[pstream->bufTableHeadIx].nBeats) {
                bmbEntryCF(pstream->bufTableHeadIx, hsd_SynthPStreamBuf[pstream->bufTableHeadIx].nextBeat);
                hsd_SynthPStreamBuf[pstream->bufTableHeadIx].nextBeat++;
            }
            h = pstream->bufTableHeadIx;
            p = &pstream->bufTableHeadIx;
            bmbFreeCF(h);
            ringUnlinkCF(p, h);
            if (pstream->bufTableHeadIx != idx) {
                OSReport("pst=%08x: pst->buftableheadix = %d, a=%d\n cadhi= %d pstbuf=%d\n", pstream, pstream->bufTableHeadIx, idx, VADDRCF(node->voice[0]), hsd_SynthPStreamBufAR * 2);
                __assert("synth.c", 0xD7A, "pstream->bufTableHeadIx == a");
            }
            pstream->bufQueued--;
            if (pstream->dvdscheID >= 0) {
                dvdsche_SetStreamKey(pstream->dvdscheID, pstream->bufQueued);
            }
            for (i = 0; i < (node->rearIndex == -1 ? 0 : 1) + 1; i++) {
                if (i == 0) {
                    v = node;
                } else {
                    v = &hsd_SynthSFXNodes[node->rearIndex];
                }
                for (j = 0; j < node->voice_count; j++) {
                    AXSetVoiceEndAddr(v->voice[j], (hsd_SynthPStreamBufAR + (pstream->bufTableHeadIx << 16)) * 2 + j * hsd_SynthPStreamBuf[pstream->bufTableHeadIx].size + hsd_SynthPStreamBuf[pstream->bufTableHeadIx].endOffset);
                }
            }
        }
        if (idx == pstream->loopBufIx) {
            if (pstream->bufQueued >= 2) {
                pstream->loopBufIx = hsd_SynthPStreamBufNext[pstream->bufTableHeadIx];
                for (i = 0; i < (node->rearIndex == -1 ? 0 : 1) + 1; i++) {
                    if (i == 0) {
                        v = node;
                    } else {
                        v = &hsd_SynthSFXNodes[node->rearIndex];
                    }
                    for (j = 0; j < node->voice_count; j++) {
                        AXSetVoiceLoopAddr(v->voice[j], (hsd_SynthPStreamBufAR + (pstream->loopBufIx << 16)) * 2 + j * hsd_SynthPStreamBuf[pstream->loopBufIx].size + 2);
                        AXSetVoiceAdpcmLoop(v->voice[j], (AXPBADPCMLOOP*)hsd_SynthPStreamBuf[pstream->loopBufIx].lp[j]);
                    }
                }
            } else if (hsd_SynthPStreamBuf[idx].nextOffset == -1) {
                pstream->loopBufIx = -2;
                for (i = 0; i < (node->rearIndex == -1 ? 0 : 1) + 1; i++) {
                    v = (i == 0) ? node : &hsd_SynthSFXNodes[node->rearIndex];
                    for (j = 0; j < node->voice_count; j++) {
                        AXSetVoiceLoopAddr(v->voice[j], hsd_SynthZeroBufAR);
                        AXSetVoiceLoop(v->voice[j], 0);
                    }
                }
            }
        }
    }
}

#include "types.h"

void HSD_SynthPStreamFirstHakoDataCallback(int dcReq, u32 id, void* addr, int cancel) {
    HSD_SynthSFXNode* node = getSFXNode(id);
    s32 j;
    HSD_SynthSFXNode* v;
    s32 head;
    s32 i;
    HSD_SynthSFXNode* rearEntry;
    AXPBVE ve;

    if (node == NULL) {
        return;
    }
    head = node->pst->bufReading;
    if (!(node->flags & 2)) {
        ve.currentVolume = 32767.0f *
                 (node->uv[1].volume * (node->uv[0].volume * (hsd_SynthChannelVolume[node->channel].volume *
                  (node->channel < 0x3F ? hsd_SynthStreamVolume * hsd_SynthMasterVolume.volume : hsd_SynthStreamVolume))));
    } else {
        ve.currentVolume = 0;
    }
    ve.currentDelta = 0;
    node->curVolume = ve.currentVolume;
    {
        HSD_SynthPStream* pst = node->pst;
        s32 buf = pst->bufReading;
        s32* p = &pst->bufTableHeadIx;
        s32 w;
        while ((w = *p) != -2) {
            p = &hsd_SynthPStreamBufNext[w];
        }
        *p = buf;
        hsd_SynthPStreamBufNext[buf] = -2;
    }
    node->pst->loopBufIx = head;
    for (i = 0; i < (node->rearIndex == -1 ? 0 : 1) + 1; i++) {
        if (i == 1) {
            rearEntry = &((HSD_SynthSFXNode*)hsd_SynthSFXNodes)[node->rearIndex];
            rearEntry->ve.currentVolume = ve.currentVolume;
            rearEntry->ve.currentDelta = ve.currentDelta;
            if (rearEntry->sfxID != -2) {
                __assert("synth.c", 0x845, "rearEntry->sfxID == -2");
            }
            {
                HSD_SynthSFXNode* it;
                for (it = hsd_SynthSFXPitchQueue; it != NULL; it = it->pitchNext) {
                    if (it == rearEntry) {
                        goto found;
                    }
                }
                rearEntry->pitchNext = hsd_SynthSFXPitchQueue;
                hsd_SynthSFXPitchQueue = rearEntry;
            found:;
            }
            if (node->flags & 4) {
                rearEntry->srcRatio = 0.0f;
            } else {
                rearEntry->srcRatio = node->pitchRatio[1] * (node->baseRatio * node->pitchRatio[0]);
            }
        }
        if (i == 0) {
            v = node;
        } else {
            v = rearEntry;
        }
        for (j = 0; j < node->voice_count; j++) {
            AXSetVoiceVe(v->voice[j], &ve);
            if (node->flags & 4) {
                *(u32*)hsd_SynthVoiceSrc = 0;
            } else {
                *(u32*)hsd_SynthVoiceSrc = 65536.0f * (node->pitchRatio[1] * (node->baseRatio * node->pitchRatio[0]));
            }
            AXSetVoiceSrcType(v->voice[j], 2);
            AXSetVoiceSrc(v->voice[j], (AXPBSRC*)hsd_SynthVoiceSrc);
            AXSetVoiceCurrentAddr(v->voice[j], (hsd_SynthPStreamBufAR + (head << 16)) * 2 + j * hsd_SynthPStreamBuf[head].size + 2);
            AXSetVoiceEndAddr(v->voice[j], (hsd_SynthPStreamBufAR + (head << 16)) * 2 + j * hsd_SynthPStreamBuf[head].size + hsd_SynthPStreamBuf[head].endOffset);
            AXSetVoiceLoopAddr(v->voice[j], (hsd_SynthPStreamBufAR + (head << 16)) * 2 + j * hsd_SynthPStreamBuf[head].size + 2);
            if (hsd_SynthSoundMode == 1) {
                AXSetVoiceItdOn(v->voice[j]);
            }
            if (i == 0) {
                AXSetVoiceState(v->voice[j], 1);
            }
        }
    }
    node->flags &= ~8;
    {
        s32 e = (s32)OSDisableInterrupts();
        if (node->volPending == 0 && !(node->flags & 8)) {
            node->volPending = 1;
            node->volNext = hsd_SynthSFXVolQueue;
            hsd_SynthSFXVolQueue = node;
        }
        OSRestoreInterrupts(e);
    }
    HSD_SynthSFXInitMix(node);
    HSD_SynthSFXUpdateMix(node, 0);
    HSD_SynthSFXMixShort(node);
    node->pst->bufQueued = 1;
    dvdsche_SetStreamKey(node->pst->dvdscheID, 1);
    if (hsd_SynthPStreamBuf[head].nextOffset == -1) {
        dvdsche_FreeStream(node->pst->dvdscheID);
        node->pst->dvdscheID = -1;
    } else {
        dvdsche_SetStreamCallback(node->pst->dvdscheID, HSD_SynthPStreamHakoHeaderCallback);
    }
}

/* DevCom callback for the beat-marker read HSD_SynthPStreamFirstHakoHeaderCallback queues: store the n beat marks of the buffer being read. */
void HSD_SynthPStreamFirstHakoExtHeaderCallback(int dcReq, u32 id, void* data, int cancel) {
    HSD_SynthSFXNode* node;
    int enabled;
    s32 i;
    s32 k;
    HSD_SynthBeatMark* p;
    HSD_SynthPStream* pst;
    HSD_SynthBmb* blk;
    s32 n;
    HSD_SynthBmb* nb;
    s32 buf;

    node = getSFXNode(id);
    if (node == NULL) {
        return;
    }
    pst = node->pst;
    n = hsd_SynthPStreamBuf[pst->bufReading].nBeats;
    enabled = OSDisableInterrupts();
    p = data;
    for (i = 0; i < n; i++) {
        k = i;
        buf = pst->bufReading;
        blk = hsd_SynthPStreamBuf[buf].bmb;
        if (blk == NULL) {
            blk = bmbAlloc();
            if (blk == NULL) {
                __assert("synth.c", 0x4BC, "bmb");
            }
            hsd_SynthPStreamBuf[buf].bmb = blk;
            blk->next = NULL;
        }
        while (k >= 3) {
            nb = blk->next;
            if (nb == NULL) {
                nb = bmbAlloc();
                if (nb == NULL) {
                    __assert("synth.c", 0x4C4, "bmbnext");
                }
                blk->next = nb;
                nb->next = NULL;
                nb->e[0].pos = -1;
                nb->e[0].pos = 0;
                nb->e[1].pos = -1;
                nb->e[1].pos = 0;
                nb->e[2].pos = -1;
                nb->e[2].pos = 0;
            }
            blk = nb;
            k -= 3;
        }
        blk->e[k] = *p;
        p++;
    }
    OSRestoreInterrupts(enabled);
}

#include "types.h"

void HSD_SynthPStreamFirstHakoHeaderCallback(int dcReq, u32 id, void* addr, int cancel) {
    HSD_SynthSFXNode* node = getSFXNode(id);
    s32 buf;
    s32 nBeats;

    if (node != NULL) {
        buf = node->pst->bufReading;
        nBeats = hsd_SynthPStreamBuf[buf].nBeats;
        if (nBeats > 0) {
            HSD_DevComRequest(node->pst->entrynum, 0xA0, 0, ((nBeats * 8) + 0x1F) & ~0x1F, 0x22, 0, HSD_SynthPStreamFirstHakoExtHeaderCallback, id);
        }
        HSD_DevComRequest(node->pst->entrynum, (((nBeats * 8) + 0x1F) & ~0x1F) + 0xA0,
                    hsd_SynthPStreamBufAR + (buf << 16), hsd_SynthPStreamBuf[buf].size, 0x23, 0,
                    HSD_SynthPStreamFirstHakoDataCallback, id);
    }
}

#include "types.h"

/* dropcallback defined above */

void HSD_SynthPStreamHeaderCallback(int dcReq, u32 id, void* addr, int cancel) {
    u32* entry = addr;
    HSD_SynthSFXNode* node = getSFXNode(id);

    if (node != NULL) {
        s32 i;
        s32 head;

        node->voice_count = entry[3];
        if (node->voice_count == 2) {
            node->voice[1] = AXAcquireVoice(0x1F, dropcallback, 0);
            if (node->voice[1] == NULL) {
                __assert("synth.c", 0xE3D, "entry->voice[1]");
            }
            if (node->rearIndex != -1) {
                AXVPB* v = AXAcquireVoice(0x1F, dropcallback, 0);
                HSD_SynthSFXNode* nb;
                HSD_SynthSFXNode* rear = &hsd_SynthSFXNodes[((s32*)v)[6]];
                nb = (HSD_SynthSFXNode*)hsd_SynthSFXNodes;

                rear->sfxID = -3;
                rear->voice[0] = nb[node->rearIndex].voice[0];
                nb[node->rearIndex].voice[1] = v;
                nb[node->rearIndex].voice_count = 2;
                rear->voice_count = 2;
            }
        }
        node->baseRatio = 3.125000148429535e-05f * (f32)entry[2];
        for (i = 0; i < node->voice_count; i++) {
            *(u32*)hsd_SynthVoiceSrc = (u32)(65536.0f * node->baseRatio);
            AXSetVoiceAddr(node->voice[i], (AXPBADDR*)&entry[i * 14 + 4]);
            AXSetVoiceAdpcm(node->voice[i], (AXPBADPCM*)&entry[i * 14 + 8]);
        }
        if (node->rearIndex != -1) {
            HSD_SynthSFXNode* rear = &hsd_SynthSFXNodes[node->rearIndex];

            for (i = 0; i < node->voice_count; i++) {
                AXSetVoiceAddr(rear->voice[i], (AXPBADDR*)&entry[i * 14 + 4]);
                AXSetVoiceAdpcm(rear->voice[i], (AXPBADPCM*)&entry[i * 14 + 8]);
            }
        }
        head = takeFreePStreamBuf();
        node->pst->bufReading = head;
        if (head == -1) {
            __assert("synth.c", 0xE5D, "bufReading != -1");
        }
        HSD_DevComRequest(node->pst->entrynum, 0x80, (u32)&hsd_SynthPStreamBuf[head], 0x20, 0x21, 0,
                    HSD_SynthPStreamFirstHakoHeaderCallback, id);
    }
}

static u32 hsd_SynthChannelVolActive[2] = { 0, 0 }; /* one bit per channel whose volume is still fading */
static f32 hsd_SynthStreamVolume = 1.0F;

#include "types.h"

void HSD_SynthPStreamStartCallback(s32 id) {
    HSD_SynthSFXNode* entry = getSFXNode(id);

    if (entry == NULL) {
        __assert("synth.c", 0xe6b, "entry");
    }
    HSD_DevComRequest((s32)entry->pst->entrynum, 0, 0, 0x80, 0x22, 0, HSD_SynthPStreamHeaderCallback, id);
}

#include "types.h"

/* dropcallback defined above */

static inline HSD_SynthPStream* pstAllocE2(void) {
    HSD_SynthPStream* p = hsd_SynthPStreamFreeList;
    if (p != NULL) {
        hsd_SynthPStreamFreeList = p->next;
        return p;
    }
    return NULL;
}

s32 HSD_SynthPStreamStart(s32 entrynum, s32 vol, s32 volMode, s32 vol2, s32 vol2Mode, u8 pan, u8 pan2, u8 span,
                f32 f1, f32 f2, f32 f3, f32 f4, f32 f5, s32 span2, s32 channel, s32 rear) {
    AXVPB* v;
    s32 uid;
    s32 enabled;
    HSD_SynthSFXNode* node;
    s32 raw;

    if (entrynum < 0) {
        return 0;
    }
    if (channel < 0 || channel >= 0x40) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    if (hsd_SynthSoundMode != 4) {
        rear = 0;
    }
    v = AXAcquireVoice(0x1F, dropcallback, 0);
    uid = v->index;
    node = &hsd_SynthSFXNodes[uid];
    if ((hsd_SynthSFXIDSerial += 0x40) < 0) {
        hsd_SynthSFXIDSerial = 0x40;
    }
    node->pst = pstAllocE2();
    node->pst->entrynum = entrynum;
    node->pst->node = node;
    node->pst->bufTableHeadIx = -2;
    node->pst->cb = 0;
    node->pst->cbarg = 0;
    {
        HSD_SynthPStream* p = node->pst;
        p->next = hsd_SynthPStreamActive;
        hsd_SynthPStreamActive = p;
    }
    node->sfxID = hsd_SynthSFXIDSerial + uid;
    node->sfx_id = 0;
    node->flags = 8;
    node->voice_count = 1;
    node->channel = channel;
    node->voice[0] = v;
    node->rearIndex = -1;
    node->pitchRatio[0] = f1;
    node->pitchRatio[1] = f2;
    if (volMode == 0) {
        node->uv[0].volume = 0.003921569f * (f32)vol;
        node->uv[0].target.f = node->uv[0].volume;
    } else {
        raw = vol << 16;
        node->uv[0].volume = HSD_SynthDBxToVol(raw);
        node->uv[0].target.i = raw;
        node->uv[0].raw = raw;
    }
    node->uv[0].mode = volMode;
    node->uv[0].fadeCount = 0;
    if (vol2Mode == 0) {
        node->uv[1].volume = 0.003921569f * (f32)vol2;
        node->uv[1].target.f = node->uv[1].volume;
    } else {
        raw = vol2 << 16;
        node->uv[1].volume = HSD_SynthDBxToVol(raw);
        node->uv[1].target.i = raw;
        node->uv[1].raw = raw;
    }
    node->uv[1].mode = vol2Mode;
    node->uv[1].fadeCount = 0;
    node->pan[0] = pan;
    node->pan[1] = pan2;
    node->span[0] = span;
    node->span[1] = span2;
    node->mixMain = f3;
    node->mixAuxA = f4;
    node->mixAuxB = f5;
    if (rear != 0) {
        AXVPB* v2 = AXAcquireVoice(0x1F, dropcallback, 0);
        s32 ridx = v2->index;
        HSD_SynthSFXNode* r = &hsd_SynthSFXNodes[ridx];
        r->sfxID = -2;
        r->rearIndex = uid;
        node->rearIndex = ridx;
        r->voice_count = 1;
        r->voice[0] = v2;
    } else {
        node->rearIndex = -1;
    }
    node->pst->dvdscheID = dvdsche_AllocStream(HSD_SynthPStreamStartCallback, node->sfxID);
    OSRestoreInterrupts(enabled);
    return node->sfxID;
}

#include "types.h"

void HSD_SynthStreamPause(void) {
    AISetStreamPlayState(0);
}

#include "types.h"

void HSD_SynthStreamResume(void) {
    AISetStreamPlayState(1);
}

#include "types.h"

void HSD_SynthStreamSetVolume(f32 volume) {
    hsd_SynthStreamVolume = volume;
    AISetStreamVolLeft(volume * (f32)hsd_SynthStreamVolScale);
    AISetStreamVolRight(hsd_SynthStreamVolume * (f32)hsd_SynthStreamVolScale);
    updateAllVolumes();
}

char lbl_8050957C[0x44] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

#include "types.h"

void HSD_SynthInit(s32 heapSize, int pstNum, int pstBufNum) {
    int i;
    f32* p;

    AXInit();
    if (!((pstNum >= 1 && pstNum <= HSD_SYNTHPSTREAM_MAX) ? 1 : 0)) {
        OSReport("HSD_AudioInit*: pstNum out of range.\n");
        __assert("synth.c", 0xF72, "pstNum >= 1 && pstNum <= HSD_SYNTHPSTREAM_MAX");
    }
    if (!((pstBufNum >= 1 && pstBufNum <= 3) ? 1 : 0)) {
        OSReport("HSD_AudioInit*: pstBufNum out of range.\n");
        __assert("synth.c", 0xF73, "pstBufNum >= 1 && pstBufNum <= 3");
    }
    dvdsche_ConfigureStreamScheduler(pstNum, pstBufNum);
    hsd_SynthPStreamBufNum = pstNum * (pstBufNum + 1) + 1;
    AISetDSPSampleRate(0);
    hsd_SynthZeroBufAR = ARAlloc(0x500);
    HSD_DevComRequest(0, 0, hsd_SynthZeroBufAR, 0x500, 3, 0, NULL, 0);
    hsd_SynthZeroBufAR = hsd_SynthZeroBufAR * 2;
    hsd_SynthSFXBankHead[0] = ARAlloc(heapSize);
    AXRegisterCallback(HSD_SynthCallback);
    hsd_SynthStreamVolScale = 0xFF;
    AISetStreamVolLeft(hsd_SynthStreamVolume * (f32)hsd_SynthStreamVolScale);
    AISetStreamVolRight(hsd_SynthStreamVolume * (f32)hsd_SynthStreamVolScale);
    hsd_SynthMasterVolume.volume = 1.0f;
    hsd_SynthMasterVolume.target.f = 1.0f;
    hsd_SynthMasterVolume.fadeCount = 0;
    for (i = 0; i < 0x40; i++) {
        hsd_SynthChannelVolume[i].volume = 1.0f;
        hsd_SynthChannelVolume[i].target.f = 1.0f;
        hsd_SynthChannelVolume[i].fadeCount = 0;
    }
    hsd_SynthSFXBankAREnd = hsd_SynthSFXBankHead[0] + heapSize;
    hsd_SynthPStreamBufAR = ARAlloc(hsd_SynthPStreamBufNum << 16);
    hsd_SynthSoundMode = OSGetSoundMode();
    p = (f32*)hsd_SynthPanTable;
    for (i = 0; i < 0xFF; i++) {
        f32 x = 0.003937008f * (f32)i;
        *p++ = synth_sqrt(x);
    }
    ((f32*)hsd_SynthPanTable)[0xFF] = ((f32*)hsd_SynthPanTable)[0xFE];
    for (i = 0; i < pstNum; i++) {
        hsd_SynthPStreams[i].next = hsd_SynthPStreamFreeList;
        hsd_SynthPStreamFreeList = &hsd_SynthPStreams[i];
    }
    for (i = 0; i < hsd_SynthPStreamBufNum; i++) {
        hsd_SynthPStreamBufNext[i] = -1;
    }
}

