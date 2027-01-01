#ifndef GAME_AXDRIVER_H
#define GAME_AXDRIVER_H

/*
 * Prototypes of the axdriver functions.  The fn_axdriver_* names rest on weaker evidence than the plain ones (most come
 * from refs/kar_wj).
 */

#include "types.h"
#include "game/sfxid.h"

/* one sound voice of axdriver.c (its asserts: "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE"), Melee's HSD_SM (sysdolphin
 * axdriver.h: prev / next / flags / vID agree; KAR's is 0x48 bytes). axdriver_GetActiveVoices returns the active
 * list (lbaudio.c and the sound-test menu dbAudioPrint walk it). */
typedef struct HSD_SM {
    /* 0x00 */ struct HSD_SM* prev;
    /* 0x04 */ struct HSD_SM* next;
    /* 0x08 */ u32 flags;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 pid;
    /* 0x14 */ s32 sound_id;   /* PlaySequenceVoice's id (bank << 16 | index; Melee StartParam's sound_id); the per-sound instance check compares it */
    /* 0x18 */ u16 fid;        /* the sfx id the sequence starts (cmd 1; HSD_SynthSFXStart's first argument; Melee HSD_SM.fid) */
    /* 0x1A */ u16 track;      /* PlaySequenceVoice's track (<= the track count); StopVoicesByGroup matches it (Melee HSD_SM.track, KeyOffTrack) */
    /* 0x1C */ u8 pri;        /* the synth voice priority (HSD_SynthSFXSetPriority): pri_terms[0] + pri_terms[1] + 2, clamped to 2..0x1D */
    /* 0x1D */ u8 pri_terms[2]; /* pri = pri_terms[0] + pri_terms[1] + 2: [0] the sequence's base (cmds 4 / 5,
                                         * 0..0x1B, 0 at the start), [1] axdriver_SetVoicePriorityOffset's offset
                                         * (-0x1B..0x1B; its flag picks the term) */
    /* 0x1F */ u8 seq_volume_db; /* seq_volume's mode: 0 linear 0..0xFF (sequence cmds 6 / 7), 1 dB (cmds 23 /
                                         * 24); the dbMode of HSD_SynthSFXSetVolumeFade (pending flag 4) and of
                                         * HSD_SynthSFXStart's first volume */
    /* 0x20 */ u8 volume_db; /* volume's mode (HSD_SynthSFXSetVolumeFade's dbMode on the start, HSD_SynthSFXStart's second); always 0 */
    /* 0x21 */ u8 pad21;
    /* 0x22 */ s16 seq_volume; /* the volume the sequence sets (cmds 6 / 7 / 23 / 24; 0xFF from
                                         * PlaySequenceVoice): chan 0 of the voice's volume (volume is chan 1) */
    /* 0x24 */ s16 volume;     /* PlaySequenceVoice's volume (Melee HSD_SM.volume); SetVoiceVolumeRamp sets it with fade_frames */
    /* 0x26 */ u16 fade_frames; /* HSD_SynthSFXSetVolumeFade's fadeFrames for volume (SetVoiceVolumeRamp's second argument) */
    /* 0x28 */ u8 seq_pan; /* the pan the sequence sets (cmds 8 / 9, or from angle by cmds 25 / 26; 0x7F at
                                         * the start): HSD_SynthSFXSetPan chan 0 (pending flag 8) */
    /* 0x29 */ u8 pan;         /* PlaySequenceVoice's pan (Melee HSD_SM.pan); SetVoicePan; HSD_SynthSFXSetPan chan 1 (seq_pan is chan 0) */
    /* 0x2A */ s16 angle;      /* degrees, kept in 0..359 (sequence cmds 25/26, SetVoiceAnglePan); sets seq_pan / seq_span through the speaker angles */
    /* 0x2C */ u8 var_rear;             /* HSD_SynthSFXStart's rear: in the 4 speaker mode every channel takes a second voice */
    /* 0x2D */ u8 var_itd_on;
    /* 0x2E */ u8 seq_span; /* the surround pan the sequence sets (cmds 10 / 11, or from angle):
                                         * HSD_SynthSFXSetSPan chan 0 (pending flag 0x10) */
    /* 0x2F */ u8 span;        /* the user surround pan: SetVoiceSurroundPan, HSD_SynthSFXSetSPan chan 1 (seq_span is chan 0) */
    /* 0x30 */ u16 var_id_limit;        /* the most voices of the same sound_id that may play, 0 = no limit */
    /* 0x32 */ s16 pitch;      /* cents, sequence cmds 12/13 (clamped -0x2A30..0x960); HSD_SynthSFXSetPitchRatio chan 0 */
    /* 0x34 */ s16 pitch_bend; /* cents, SetVoicePitchBend; the pitch ratio uses pitch_bend + pitch_offset */
    /* 0x36 */ s16 pitch_offset; /* cents, SetVoicePitchOffset / SetOwnerPitchOffset */
    /* 0x38 */ u8 send[2];    /* aux A / B send level (sequence cmds 16-19, SetVoiceChannelMixLevel(vid, which, val); Melee HSD_SM.x24[aux_bus], HSD_AudioSFXSetMix's send_level); scaled by aux_a_scale / aux_b_scale */
    /* 0x3A */ u8 aux_a_scale; /* sequence cmd 20 (0xFF at the start): scales send[0] (aux A = aux_a_scale * send[0] / 255^2) */
    /* 0x3B */ u8 aux_b_scale; /* sequence cmd 21: scales send[1] (aux B) */
    /* 0x3C */ u8 x3C;
    /* 0x3D */ u8 channel;     /* PlaySequenceVoice's owner channel 0..0x3F (Melee StartParam's channel, stored in itdflag); the Owner functions match it */
    /* 0x3E */ u16 loop_count; /* sequence cmd 2 sets it, cmd 3 jumps back while it is non-zero and decrements it */
    /* 0x40 */ u32* cmd;      /* the sequence command stream AXDriverInterp reads (Melee HSD_SM.cmd_stream) */
    /* 0x44 */ s32 tick;       /* the axdriver_tick its next sequence command runs at (StepSequenceVoice adds each command's wait) */
} HSD_SM;
HSD_SM* axdriver_GetActiveVoices(void);
void* AXDriverAlloc(u32 size);
void AXDriverFree(void* ptr);


s32 axdriver_SetTrackVoiceLimit(s32, s32); /* 0x80444984 */

void axdriver_StopSlot(s32 i);
s32 axdriver_CountPlayingOwnerVoices(s32 chan);
s32 axdriver_PlayFileInSlotDefault(char* path, u8 vol, s32 a, s32 b); /* the lbaudio callers' form (they test the result) */
s32 axdriver_PauseSlot(s32 i);
s32 axdriver_ResumeSlot(s32 i);
s32 HSD_AudioSFXStart(SfxId a, u8 b, u8 c, s32 d, s32 e);
s32 axdriver_SetVoiceSurroundPan(s32 vid, u8 pan);
s32 axdriver_GetSoftwareVoiceCount(void); /* s32, the lbaudio callers test it with cmpwi */
s32 axdriver_ResumeAllVoices(void);
s32 HSD_AudioSFXKeyOffTrack(s32 track);
/* the sound-test menu's calls. */
s32 HSD_AudioSFXSetPan(s32 vid, u8 pan);
s32 axdriver_SetVoiceAnglePan(s32 vid, s32 angle);
s32 axdriver_SetAllSlotPitch(s16 pitch); /* every stream's pitch (sm_streampitch) */

s32 HSD_AudioSFXKeyOff(s32 vid);
s32 HSD_AudioSFXKeyOffAll(void);
s32 axdriver_StopVoicesByOwner(s32 track);
void AXDriverExec(HSD_SM* v);
void AXDriverInterp(HSD_SM* v, s32 a);
s32 axdriver_SetAnglePanCurve(s32 a, s32 b, s32 c, s32 d);
s32 HSD_AudioSFXStartParam(s32 id, u8 volume, u8 pan, s32 span, s32 pitch_bend, s32 send_a, s32 send_b, s32 track, s32 pid);
s32 axdriver_SetChannelPan(s32 chan, u8 val);
s32 axdriver_SetChannelSurroundPan(s32 chan, u8 val);
s32 axdriver_SetVoiceVolumeRamp(s32 vid, u8 a, u16 fade_frames);
s32 axdriver_SetVoicePitchBend(s32 vid, s16 val);
s32 axdriver_SetVoicePitchOffset(s32 vid, s16 val);
s32 axdriver_SetChannelPitchOffset(s32 chan, s16 val);
s32 HSD_AudioSFXSetMix(s32 vid, s32 which, u8 val);
s32 HSD_AudioSFXSetMixGroup(s32 channel, s32 aux_bus, u8 send_level);
s32 HSD_AudioSFXCheck(s32 a);
s32 axdriver_CountPlayingGroupVoices(s32 chan);
s32 axdriver_SetVoicePriorityOffset(s32 id, s32 value, s32 flag);
s32 axdriver_SetChannelPriorityOffset(s32 a, s32 b, s32 c);
s32 axdriver_SetPlaylistData(s32* p);
s32 axdriver_SetChannelMixOverrideEnable(s32 a, s32 b);
s32 AXDriverSetupAux(s32 channel, s32 type, void* param);
s32 HSD_AudioSFXSetupAux(s32 channel, s32 type, void* param, u8* heap, u32 heap_size);
s32 HSD_AudioSFXGetDefaultAuxParam(s32 type, void* param);
u32 axdriver_GetHardwareVoiceCount(void);
s32 HSD_AudioPStreamPauseCh(s32 idx);
s32 axdriver_PauseAllVoices(void);
s32 HSD_AudioPStreamResumeCh(s32 idx);
s32 axdriver_SetSlotVolumeRamp(u8 val, u16 a, s32 idx);
s32 axdriver_PauseAllSlots(void);
s32 axdriver_ResumeAllSlots(void);

s32 axdriver_IsSlotPlaying(s32 i);
/* functions lbaudio.c calls */
s32 fn_axdriver_Initialize(u32 aram, u32 nslots, u32 nvoices, s32 pstNum, s32 pstBufNum);
s32 HSD_AudioGetAuxHeapSize(s32 sel, void* p);

#ifdef __cplusplus
extern "C" {
#endif
s32 fn_axdriver_SetStreamMasterVolume(u8 a, s32 b);
#ifdef __cplusplus
}
#endif

#endif
