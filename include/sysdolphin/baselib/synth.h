#ifndef _SYSDOLPHIN_BASELIB_SYNTH_H_
#define _SYSDOLPHIN_BASELIB_SYNTH_H_

/* HSD synth (synth.c: SFX banks / entries / program streams on AX; src/lib/synth.c, the audio heap hooks
 * HSD_AudioSetMallocFreeProc / HSD_AudioMalloc / HSD_AudioFree); names after refs/melee synth.h where the function is
 * the same. */

#include "types.h"
#include "dolphin/ax.h"

#define USERVOL_NUM 2
#define USERPAN_NUM 2
#define HSD_SYNTHPSTREAM_MAX 4
typedef struct SMix845C {
    u16 v[9];
} SMix845C;

typedef struct HSD_SynthVolFader {
    f32 volume;
    s32 mode;
    union {
        f32 f;
        s32 i;
    } target;
    s32 raw;
    s32 fadeCount;
    s32 delay;
} HSD_SynthVolFader;

/* from synth.c (src/lib/synth.c), its only user; SMix845C / HSD_SynthVolFader / HSD_SynthPStream are member types of
 * HSD_SynthSFXNode (refs/melee synth.h names the struct). The SFX entry pool (hsd_SynthSFXNodes[64], 0x98 each; HAL
 * "entry", indexed by sfxID & 63). An entry with sfxID -2 / -3 is the rear entry of a 4-voice sound (rearEntry: its
 * second voice pair); it keeps a mix side switch (mixSide / stagedSide / stagedMix) and the saved volume envelope /
 * ratio of that pair where a sound entry has its USERVOL_NUM user volumes. */
typedef struct HSD_SynthSFXNode {
    /* 0x00 */ s32 sfxID;
    /* 0x04 */ s32 sfx_id; /* the sound number the entry plays (melee sfx_id) */
    /* 0x08 */ u8 x8;
    /* 0x09 */ u8 flags;
    /* 0x0A */ u8 voice_count;
    /* 0x0B */ u8 channel;
    /* 0x0C */ AXVPB* voice[2];
    /* 0x14 */ s16 rearIndex; /* the rear entry's index, -1 = none */
    /* 0x16 */ s8 var_itd_on;
    /* 0x18 */ f32 baseRatio; /* sample rate / 32000: AXSetVoiceSrcRatio gets baseRatio * pitchRatio[0] * pitchRatio[1] */
    /* 0x1C */ f32 pitchRatio[2]; /* HSD_SynthSFXSetPitchRatio's two ratios (flag 0 / 1); HSD_SynthSFXUpdatePitch: baseRatio * pitchRatio[0] * pitchRatio[1] */
    /* 0x24 */ struct HSD_SynthSFXNode* volNext; /* volume update queue */
    /* 0x28 */ struct HSD_SynthSFXNode* mixNext; /* mix update queue */
    /* 0x2C */ u16 curVolume; /* the volume envelope value the voices are at (HSD_SynthSFXUpdateVolume ramps it) */
    /* 0x2E */ u8 volPending; /* queued on the volume list */
    /* 0x2F */ u8 mixPending; /* queued on the mix list */
    union {
        /* 0x30 */ struct HSD_SynthPStream* pst;
        /* 0x30 */ struct HSD_SynthSFXNode* pitchNext; /* a rear entry: the pitch update queue */
    };
    union {
        /* 0x34 */ HSD_SynthVolFader uv[2];
        struct {
            /* 0x34 */ s16 mixSide; /* which voice of the rear pair carries the mix (HSD_SynthSFXUpdateMix mode 4; side 0 inverts the volume envelope) */
            /* 0x36 */ s16 stagedSide; /* the side the next mix wants; while it differs from mixSide the new mix goes to stagedMix */
            /* 0x38 */ SMix845C stagedMix; /* copied to cur when the switch happens (mixSide = stagedSide) */
            /* 0x4A */ AXPBVE ve; /* the pair's volume envelope (AXSetVoiceVe) */
            /* 0x4E */ u8 pad4E[2];
            /* 0x50 */ f32 srcRatio; /* the front entry's src ratio (HSD_SynthSFXUpdatePitch) */
        };
    };
    /* 0x64 */ u8 pan[2]; /* USERPAN_NUM user pans (HSD_SynthSFXSetPan) */
    /* 0x66 */ u8 span[2]; /* user surround pans (HSD_SynthSFXSetSPan) */
    /* 0x68 */ f32 mixMain; /* HSD_SynthSFXSetMix levels: main / aux A / aux B (HSD_SynthSFXUpdateMix scales the AXPBMIX pairs) */
    /* 0x6C */ f32 mixAuxA;
    /* 0x70 */ f32 mixAuxB;
    /* 0x74 */ SMix845C tgt;
    /* 0x86 */ SMix845C cur;
} HSD_SynthSFXNode;

/* A program stream (HAL "pst" / "pstream": HSD_SYNTHPSTREAM_MAX = 4 in hsd_SynthPStreams): the streamed sound's entry
 * keeps it in pst. bufTableHeadIx heads its chain of queued buffers (hsd_SynthPStreamBufNext = the next table, -2 ends it); bufReading is the
 * buffer the next DevCom read fills. */
typedef struct HSD_SynthPStream {
    /* 0x00 */ struct HSD_SynthPStream* next;
    /* 0x04 */ struct HSD_SynthSFXNode* node;
    /* 0x08 */ s32 entrynum;
    /* 0x0C */ s32 dvdscheID; /* the dvdsche stream slot (its key = bufQueued), -1 = none */
    /* 0x10 */ s32 bufTableHeadIx;
    /* 0x14 */ s32 loopBufIx; /* the buffer the voices loop into next; -2 = the zero buffer (the stream ends) */
    /* 0x18 */ s32 bufQueued; /* buffers queued */
    /* 0x1C */ s32 bufReading;
    /* 0x20 */ void (*cb)(s32 sfxID, s32 id, s32 arg); /* HSD_SynthPStreamMasterClockCallback: called per beat mark passed */
    /* 0x24 */ s32 cbarg;
} HSD_SynthPStream;

void HSD_AudioSetMallocFreeProc(void* (*alloc)(u32), void (*free)(void*));
void* HSD_AudioMalloc(u32 size);
void HSD_AudioFree(void* p);

/* the entry updaters synth.c calls before their definitions (melee synth.h declares the first two alike) */
struct HSD_SynthSFXNode;
s32 HSD_SynthPStreamStart(s32 entrynum, s32 vol, s32 volMode, s32 vol2, s32 vol2Mode, u8 pan, u8 pan2, u8 span, f32 f1, f32 f2, f32 f3, f32 f4, f32 f5, s32 span2, s32 channel, s32 rear);
void HSD_SynthSFXUpdateVolume(struct HSD_SynthSFXNode* p);
void HSD_SynthSFXUpdatePitch(struct HSD_SynthSFXNode* node);
void HSD_SynthSFXLinkUpdateRearPitch(struct HSD_SynthSFXNode* rearEntry);
void HSD_SynthSFXMixShort(struct HSD_SynthSFXNode* node);
void HSD_SynthSFXInitMix(struct HSD_SynthSFXNode* obj);

f32 HSD_SynthDBxToVol(s32 x);
s32 HSD_SynthSFXUnloadBank(s32 bankID);
s32 HSD_SynthSFXLoad(char* filename, s32 bankID, void* cb, s32 mode);
void HSD_SynthSFXWaitForLoadCompletion(void (*f)(void));
u32 HSD_SynthGetSoundMode(void);
void HSD_SynthSetSoundMode(s32 mode);
void HSD_SynthSFXPause(s32 id);
void HSD_SynthSFXResume(s32 id);
s32 HSD_SynthSFXCheck(s32 id);
void HSD_SynthSFXSetMix(s32 id, f32 mixMain, f32 mixAuxA, f32 mixAuxB);
void HSD_SynthSFXSetPriority(s32 id, s32 prio);
void HSD_SynthCallback(void);
void HSD_SynthPStreamHakoDataCallback(int dcReq, u32 id, void* addr, int cancel);
void HSD_SynthPStreamLinkBeatMarker(int dcReq, u32 id, void* data, int cancel);
void HSD_SynthPStreamHakoExtHeaderCallback(int dcReq, u32 id, void* addr, int cancel);
void HSD_SynthPStreamHakoHeaderCallback(s32 id);
/* the AX driver's voice hooks (synth.c; the callees are
 * AXDriverKillCallback / MarkHardwareVoicePaused (s32 pid)).  The master clock hook gets hsd_SynthMasterClock (s32:
 * HSD_SynthCallback divides it as a signed value); AXDriverCallback does not read it. */
void HSD_SynthSFXSetDriverMasterClockCallback(void (*callback)(s32));
void HSD_SynthSFXSetDriverInactivatedCallback(void (*callback)(s32));
void HSD_SynthSFXSetDriverPauseCallback(void (*callback)(s32));
void HSD_SynthStreamSetVolume(f32 volume);
void HSD_SynthStreamPause(void);
void HSD_SynthStreamResume(void);

void dvdsche_SetStreamKey(s32 id, s32 key);
void dvdsche_DispatchStreamSchedulerCallbacks(void);
s32 HSD_SynthVolToDBx(f32 x);
s32 HSD_SynthSFXStart(s32 sfxID, s32 vol, s32 volMode, s32 vol2, s32 vol2Mode, u8 pan, u8 pan2, u8 span, f32 f1,
                f32 f2, f32 f3, u8 span2, int prio, s32 channel, s32 rear, s32 itd_on);
void HSD_SynthSFXKeyOff(s32 id);
void HSD_SynthSFXSetVolumeFade(s32 id, s32 vol, s32 fadeFrames, s32 flag, s32 dbMode);
void HSD_SynthSFXSetPan(s32 id, u8 val, s32 flag);
void HSD_SynthSFXSetSPan(s32 id, u8 val, s32 flag);
void HSD_SynthSFXSetPitchRatio(s32 id, s32 flag, f32 vol);
void HSD_SynthInit(s32 heapSize, int pstNum, int pstBufNum);

void HSD_SynthSFXLoadNewProc(void);
void HSD_SynthSFXStopRange(s32 i);
void HSD_SynthSFXMixEnvelope(void);
void HSD_SynthSFXVolumeEnvelope(void);
void HSD_SynthPStreamHeaderCallback(int dcReq, u32 id, void* addr, int cancel); /* a DevCom callback (devcom.h HSD_DevComCallback) */
void HSD_SynthPStreamStartCallback(s32 id);
u32 HSD_SynthSFXGetPendingLoadCount(void);
void dvdsche_FreeStream(s32 id);

void HSD_SynthPStreamMasterClockCallback(void);
void HSD_SynthPStreamFirstHakoDataCallback(int dcReq, u32 id, void* addr, int cancel);
void HSD_SynthPStreamFirstHakoExtHeaderCallback(int dcReq, u32 id, void* data, int cancel);
void HSD_SynthPStreamFirstHakoHeaderCallback(int dcReq, u32 id, void* addr, int cancel);
void HSD_SynthSFXUpdateMix(struct HSD_SynthSFXNode* arg, s32 interpolate);
s32 dvdsche_AllocStream(void (*callback)(s32 param), s32 param);
void dvdsche_SetStreamCallback(s32 id, void (*callback)(s32 param));
/* functions lbaudio.c calls */
s32 HSD_SynthSFXAllocateBank(u32 size);
extern s32 hsd_SynthDBxMin; /* the lowest level of the decibel scale, 16.16 */
void HSD_SynthInitPantable(s32 mode);
void HSD_SynthSFXStopNode(HSD_SynthSFXNode* node);
void dropcallback(void* voice);
void HSD_SynthSFXSetMasterVolume(s32 vol, u16 fadeFrames, s32 dbMode);
void HSD_SynthSFXUpdateAllVolume(s32 vol, s32 fadeFrames, s32 channel, s32 dbMode);

#endif
