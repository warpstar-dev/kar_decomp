#ifndef _DOLPHIN_AX_H_
#define _DOLPHIN_AX_H_

/* Dolphin SDK AX (audio voice mixer: AX.c, AXAlloc.c, AXCL.c, AXOut.c, AXSPB.c, AXVPB.c, AXProf.c). */

#include "types.h"
#include "dolphin/dsp.h"

#define AX_SYNC_USER_VE 0x200
/* SDK AX parameter-block / voice types (AX.c, AXAlloc.c, AXVPB.c). The DOL decides two SDK differences: AXPB is 0xEC (pad[25]: AXVPB.c indexes PBs with mulli 0xEC) and priority is unsigned (AXAlloc.c cmplwi). */
typedef struct _AXPBMIX {
    /* 0x00 */ u16 vL;
    /* 0x02 */ u16 vDeltaL;
    /* 0x04 */ u16 vR;
    /* 0x06 */ u16 vDeltaR;
    /* 0x08 */ u16 vAuxAL;
    /* 0x0A */ u16 vDeltaAuxAL;
    /* 0x0C */ u16 vAuxAR;
    /* 0x0E */ u16 vDeltaAuxAR;
    /* 0x10 */ u16 vAuxBL;
    /* 0x12 */ u16 vDeltaAuxBL;
    /* 0x14 */ u16 vAuxBR;
    /* 0x16 */ u16 vDeltaAuxBR;
    /* 0x18 */ u16 vAuxBS;
    /* 0x1A */ u16 vDeltaAuxBS;
    /* 0x1C */ u16 vS;
    /* 0x1E */ u16 vDeltaS;
    /* 0x20 */ u16 vAuxAS;
    /* 0x22 */ u16 vDeltaAuxAS;
} AXPBMIX;

typedef struct _AXPBITD {
    /* 0x00 */ u16 flag;
    /* 0x02 */ u16 bufferHi;
    /* 0x04 */ u16 bufferLo;
    /* 0x06 */ u16 shiftL;
    /* 0x08 */ u16 shiftR;
    /* 0x0A */ u16 targetShiftL;
    /* 0x0C */ u16 targetShiftR;
} AXPBITD;

typedef struct _AXPBUPDATE {
    /* 0x00 */ u16 updNum[5];
    /* 0x0A */ u16 dataHi;
    /* 0x0C */ u16 dataLo;
} AXPBUPDATE;

typedef struct _AXPBDPOP {
    /* 0x00 */ s16 aL;
    /* 0x02 */ s16 aAuxAL;
    /* 0x04 */ s16 aAuxBL;
    /* 0x06 */ s16 aR;
    /* 0x08 */ s16 aAuxAR;
    /* 0x0A */ s16 aAuxBR;
    /* 0x0C */ s16 aS;
    /* 0x0E */ s16 aAuxAS;
    /* 0x10 */ s16 aAuxBS;
} AXPBDPOP;

typedef struct _AXPBVE {
    /* 0x00 */ u16 currentVolume;
    /* 0x02 */ s16 currentDelta;
} AXPBVE;

typedef struct _AXPBFIR {
    /* 0x00 */ u16 numCoefs;
    /* 0x02 */ u16 coefsHi;
    /* 0x04 */ u16 coefsLo;
} AXPBFIR;

typedef struct _AXPBADDR {
    /* 0x00 */ u16 loopFlag;
    /* 0x02 */ u16 format;
    /* 0x04 */ u16 loopAddressHi;
    /* 0x06 */ u16 loopAddressLo;
    /* 0x08 */ u16 endAddressHi;
    /* 0x0A */ u16 endAddressLo;
    /* 0x0C */ u16 currentAddressHi;
    /* 0x0E */ u16 currentAddressLo;
} AXPBADDR;

typedef struct _AXPBADPCM {
    /* 0x00 */ u16 a[8][2];
    /* 0x20 */ u16 gain;
    /* 0x22 */ u16 pred_scale;
    /* 0x24 */ u16 yn1;
    /* 0x26 */ u16 yn2;
} AXPBADPCM;

typedef struct _AXPBSRC {
    /* 0x00 */ u16 ratioHi;
    /* 0x02 */ u16 ratioLo;
    /* 0x04 */ u16 currentAddressFrac;
    /* 0x06 */ u16 last_samples[4];
} AXPBSRC;

typedef struct _AXPBADPCMLOOP {
    /* 0x00 */ u16 loop_pred_scale;
    /* 0x02 */ u16 loop_yn1;
    /* 0x04 */ u16 loop_yn2;
} AXPBADPCMLOOP;

typedef struct _AXPB {
    /* 0x00 */ u16 nextHi;
    /* 0x02 */ u16 nextLo;
    /* 0x04 */ u16 currHi;
    /* 0x06 */ u16 currLo;
    /* 0x08 */ u16 srcSelect;
    /* 0x0A */ u16 coefSelect;
    /* 0x0C */ u16 mixerCtrl;
    /* 0x0E */ u16 state;
    /* 0x10 */ u16 type;
    /* 0x12 */ AXPBMIX mix;
    /* 0x36 */ AXPBITD itd;
    /* 0x44 */ AXPBUPDATE update;
    /* 0x52 */ AXPBDPOP dpop;
    /* 0x64 */ AXPBVE ve;
    /* 0x68 */ AXPBFIR fir;
    /* 0x6E */ AXPBADDR addr;
    /* 0x7E */ AXPBADPCM adpcm;
    /* 0xA6 */ AXPBSRC src;
    /* 0xB4 */ AXPBADPCMLOOP adpcmLoop;
    /* 0xBA */ u16 pad[25];
} AXPB;

/* the SDK ax.h types the voice / studio parameter blocks use (refs/melee, refs/tp ax.h) */
typedef struct _AXPBITDBUFFER {
    /* 0x00 */ s16 data[32];
} AXPBITDBUFFER;

typedef struct _AXPBU {
    /* 0x00 */ u16 data[128];
} AXPBU;

typedef struct _AXSPB {
    /* 0x00 */ u16 dpopLHi;
    /* 0x02 */ u16 dpopLLo;
    /* 0x04 */ s16 dpopLDelta;
    /* 0x06 */ u16 dpopRHi;
    /* 0x08 */ u16 dpopRLo;
    /* 0x0A */ s16 dpopRDelta;
    /* 0x0C */ u16 dpopSHi;
    /* 0x0E */ u16 dpopSLo;
    /* 0x10 */ s16 dpopSDelta;
    /* 0x12 */ u16 dpopALHi;
    /* 0x14 */ u16 dpopALLo;
    /* 0x16 */ s16 dpopALDelta;
    /* 0x18 */ u16 dpopARHi;
    /* 0x1A */ u16 dpopARLo;
    /* 0x1C */ s16 dpopARDelta;
    /* 0x1E */ u16 dpopASHi;
    /* 0x20 */ u16 dpopASLo;
    /* 0x22 */ s16 dpopASDelta;
    /* 0x24 */ u16 dpopBLHi;
    /* 0x26 */ u16 dpopBLLo;
    /* 0x28 */ s16 dpopBLDelta;
    /* 0x2A */ u16 dpopBRHi;
    /* 0x2C */ u16 dpopBRLo;
    /* 0x2E */ s16 dpopBRDelta;
    /* 0x30 */ u16 dpopBSHi;
    /* 0x32 */ u16 dpopBSLo;
    /* 0x34 */ s16 dpopBSDelta;
} AXSPB;

extern u16 __AXCompressorTable[]; /* AXComp.c */

#define AX_DSP_SLAVE_LENGTH 0xF90 /* DSP instruction words */
extern u16 axDspSlaveLength;                /* DSPCode.c: bytes */
extern u16 axDspSlave[AX_DSP_SLAVE_LENGTH]; /* DSPCode.c */

typedef struct _AXVPB {
    /* 0x000 */ struct _AXVPB* next;
    /* 0x004 */ struct _AXVPB* prev;
    /* 0x008 */ void* next1;
    /* 0x00C */ u32 priority;
    /* 0x010 */ void (*callback)(void*);
    /* 0x014 */ u32 userContext;
    /* 0x018 */ u32 index;
    /* 0x01C */ u32 sync;
    /* 0x020 */ u32 depop;
    /* 0x024 */ u32 updateMS;
    /* 0x028 */ u32 updateCounter;
    /* 0x02C */ u32 updateTotal;
    /* 0x030 */ u16* updateWrite;
    /* 0x034 */ u16 updateData[128];
    /* 0x134 */ void* itdBuffer;
    /* 0x138 */ AXPB pb;
} AXVPB;

#ifdef __cplusplus
extern "C" {
#endif

void AXInit(void);
/* AXAux.c: the aux bus callbacks (SDK ax.h) */
typedef void (*AXAuxCallback)(void* data, void* context);
void AXRegisterAuxACallback(AXAuxCallback callback, void* context);
void AXRegisterAuxBCallback(AXAuxCallback callback, void* context);
/* AXCL.c: the command list mode AXSetMode sets (SDK __ax.h) */
extern u32 __AXClMode;
void AXRegisterCallback(void (*callback)(void));
void AXSetMode(u32 mode);
void __AXAllocInit(void);
void __AXAuxInit(void);
void __AXClInit(void);
void __AXGetAuxAInput(u32* p);
void __AXGetAuxBInput(u32* p);
u32 __AXGetCommandListAddress(void);
u32 __AXGetCommandListCycles(void);
u32 __AXGetNumVoices(void);
u32 __AXGetStudio(void);
void __AXOutAiCallback(void);
void __AXOutInit(void);
void __AXOutInitDSP(void);
void __AXOutNewFrame(u32 lessDspCycles);
void __AXPrintStudio(void);
void __AXProcessAux(void);
void __AXSPBInit(void);
void __AXServiceCallbackStack(void);
void __AXSyncPBs(u32 lessDspCycles);
void __AXVPBInit(void);

AXVPB* AXAcquireVoice(u32 priority, void (*callback)(void*), u32 userContext);
void AXFreeVoice(AXVPB* p);
void AXSetVoiceAddr(AXVPB* p, AXPBADDR* addr);
void AXSetVoiceAdpcm(AXVPB* p, AXPBADPCM* adpcm);
void AXSetVoiceAdpcmLoop(AXVPB* p, AXPBADPCMLOOP* adpcmloop);
void AXSetVoiceCurrentAddr(AXVPB* p, u32 addr);
void AXSetVoiceEndAddr(AXVPB* p, u32 addr);
void AXSetVoiceItdOn(AXVPB* p);
void AXSetVoiceItdTarget(AXVPB* p, u16 lShift, u16 rShift);
void AXSetVoiceLoop(AXVPB* p, u16 loop);
void AXSetVoiceLoopAddr(AXVPB* p, u32 addr);
void AXSetVoiceMix(AXVPB* p, AXPBMIX* mix);
void AXSetVoicePriority(AXVPB* p, u32 priority);
void AXSetVoiceSrc(AXVPB* p, AXPBSRC* src_);
void AXSetVoiceSrcRatio(AXVPB* p, float ratio);
void AXSetVoiceSrcType(AXVPB* p, u32 type);
void AXSetVoiceState(AXVPB* p, u16 state);
void AXSetVoiceVe(AXVPB* p, AXPBVE* ve);
void AXSetVoiceVeDelta(AXVPB* p, s16 delta);
void __AXDepopVoice(AXPB* p);
AXPB* __AXGetPBs(void);
AXVPB* __AXGetStackHead(u32 priority);
AXVPB* __AXPopCallbackStack(void);
void __AXPushCallbackStack(AXVPB* p);
void __AXPushFreeStack(AXVPB* p);
void __AXRemoveFromStack(AXVPB* p);
void __AXServiceVPB(AXVPB* pvpb);
void __AXGetAuxAInputDpl2(u32* p);
void __AXGetAuxAOutput(u32* p);
void __AXGetAuxAOutputDpl2Ls(u32* p);
void __AXGetAuxAOutputDpl2R(u32* p);
void __AXGetAuxAOutputDpl2Rs(u32* p);
void __AXGetAuxBForDPL2(u32* p);
void __AXGetAuxBOutput(u32* p);
void __AXGetAuxBOutputDPL2(u32* p);
void __AXNextFrame(void* sbuffer, void* buffer);
void __AXSetPBDefault(AXVPB* p);



#ifdef __cplusplus
}
#endif

/* SDK AX profile record (AXCL/AXOut/AXSPB units). */
typedef struct _AXPROFILE {
    /* 0x00 */ u64 axFrameStart;
    /* 0x08 */ u64 auxProcessingStart;
    /* 0x10 */ u64 auxProcessingEnd;
    /* 0x18 */ u64 userCallbackStart;
    /* 0x20 */ u64 userCallbackEnd;
    /* 0x28 */ u64 axFrameEnd;
    /* 0x30 */ u32 axNumVoices;
} AXPROFILE;
AXPROFILE* __AXGetCurrentProfile(void); /* AXProf.c */

/* AXOut.c's DSP output state (output/surround buffers, the DSP task, the microcode image, the profile) as one
 * block: AXCL.c and AXSPB.c reach it through __AXOutBuffer. */
typedef struct AXOutData {
    /* 0x0000 */ s16 outBuffer[2][320];
    /* 0x0500 */ s32 sBuffer[160];
    /* 0x0780 */ DSPTaskInfo task;
    /* 0x07D0 */ u16 dramImage[8192];
    /* 0x47D0 */ AXPROFILE profile;
} AXOutData;

/* c-TD: SDK AX aux data (AX.c / AXAlloc.c). */
struct AX_AUX_DATA {
    /* 0x00 */ long* l;
    /* 0x00 */ long* r;
    /* 0x00 */ long* s;
};

#endif
