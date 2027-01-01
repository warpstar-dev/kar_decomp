#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/synth.h"
#include "game/axdriver.h"
#include "dolphin/axfx.h"
#include "msl/runtime.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "dolphin/os/OSInterrupt.h"
#include "msl/math.h"
#include "dolphin/dvd.h"
#include "msl/math_ppc.h"
static s32 axdriver_voice_max;
static s32 axdriver_vid_shift;
static s32 axdriver_vid_mask;
static u32 vidhigh;
static HSD_SM* axdriver_voices; /* the voice pool (0x48 each; a voice id & 1805DE494 indexes it) */
static s32 axdriver_tick;
static HSD_SM* axdriver_free_voices; /* the free voice list */
static HSD_SM* axdriver_active_voices; /* the active voice list */
static s32 STRUCT_BYTE4_COUNT_1805DE47C;
static s32* STRUCT_BYTE4_COUNT_1805DE478;
static s32 STRUCT_BYTE4_COUNT_1805DE474;
static s32* STRUCT_BYTE4_COUNT_1805DE470;
static s32 axdriver_bank_count;
static s32* axdriver_bank_starts;
static s32 axdriver_seq_count;
static s32* axdriver_seq_table;
static s32 STRUCT_BYTE4_COUNT_1805DE45C;
static s32* STRUCT_BYTE4_COUNT_1805DE458;
static s32 axdriver_hw_voice_count;
static u32 axdriver_paused_channels;
static s32 axdriver_sw_voice_count;
static u32 axfxmaxsize;
static s32 axdriver_track_max;
static u16* axdriver_track_voice_limits;
static u32 axfxallocsize;
static void* axdriver_axfx_heap;
s32 axdriver_mix_override = 2;
s32 axdriver_angle_front_right = 30;
s32 axdriver_angle_rear_right = 120;
s32 axdriver_angle_rear_left = 240;
s32 axdriver_angle_front_left = 330;

struct HSD_SM* pvoices[0x40]; /* the voice playing on each hardware pid (pid & 0x3F) */
u8 axdriver_owner_channel_mix_table[0x80];
struct AXFX_REVERBHI axd_reverbHi[2];
struct AXFX_REVERBSTD axd_reverbStd[2];
struct AXFX_CHORUS axd_chorus[2];
struct { struct AXFX_DELAY d[2]; u8 tail[8]; } axd_delay;
extern s32 axdriver_slot_pid_table[6];

#define SMSTATE_MASK 0xC0000000
#define SMSTATE_ACTIVE 0x40000000
#define SMSTATE_SLEEP 0x80000000
#define AXDRIVER_PIDMASK 0x3F

HSD_SM* axdriver_GetActiveVoices(void)
{
    return axdriver_active_voices;
}

void* AXDriverAlloc(u32 size)
{
    u8* ptr = (u8*)axdriver_axfx_heap + axfxallocsize;

    axfxallocsize += size;
    HSD_ASSERT(0x53, axfxallocsize < axfxmaxsize);
    return ptr;
}

/* The sequencer's volume conversions between 0..255 and whole decibel steps. Plain statics: compiled here, so 255.0F,
 * 1.0F / 255.0F and the int-to-float magic head the pool; auto-inlined into AXDriverInterp and the unreferenced copies
 * stripped by the linker. */
static s32 AXDriverDBToVolume(s32 db)
{
    return 255.0F * HSD_SynthDBxToVol(db << 16);
}

static s32 AXDriverVolumeToDB(s32 volume)
{
    return HSD_SynthVolToDBx((1.0F / 255.0F) * volume) >> 16;
}

void AXDriverFree(void* ptr) {
}

/* The voice-list unlink / append of Melee's axdriver.c (same assert lines). Plain statics: compiled here, so the "*head
 * != v" literal takes its .data slot at this point; auto-inlined into AXDriverCallback and HSD_AudioSFXStartParam, the
 * unreferenced copies stripped by mwld. */
static void AXDriverUnlink(HSD_SM* v, HSD_SM** head)
{
    HSD_SM* p;
    HSD_SM* n;
    if (v != NULL) {
        p = v->prev;
        n = v->next;
        v->next = NULL;
        v->prev = NULL;
        if (p != NULL) {
            p->next = n;
        }
        if (n != NULL) {
            n->prev = p;
        }
        if (*head == v) {
            *head = n;
        }
        HSD_ASSERT(0x76, *head != v);
    }
}

static void AXDriverLink(HSD_SM* v, HSD_SM** head)
{
    HSD_SM* p;
    if (v != NULL) {
        HSD_ASSERT(0x7F, *head != v);
        v->next = NULL;
        p = *head;
        if (p == NULL) {
            v->prev = NULL;
            *head = v;
            return;
        }
        for (; p->next != NULL; p = p->next) {
        }
        p->next = v;
        v->prev = p;
    }
}

static inline s32 AXDriverKeyOff(HSD_SM* v)
{
    u32 state = v->flags & SMSTATE_MASK;
    s32 idx;

    HSD_ASSERTSTR("axdriver.c", 0x9E, state == SMSTATE_ACTIVE || state == SMSTATE_SLEEP, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE || (v->flags&SMSTATE_MASK) == SMSTATE_SLEEP");
    idx = v->pid;
    if (v->pid != -1) {
        pvoices[idx & 0x3F] = 0;
        v->pid = -1;
        HSD_SynthSFXKeyOff(idx);
        axdriver_hw_voice_count--;
    }
    v->flags &= ~0x20000000;
    v->flags &= ~SMSTATE_MASK;
    return 1;
}

s32 HSD_AudioSFXKeyOff(s32 vid)
{
    s32 result;
    s32 idx;
    s32 enabled;
    HSD_SM* v;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = (HSD_SM*)&axdriver_voices[idx];
    if (v->id != vid || !(v->flags & SMSTATE_MASK)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (v == 0) {
        result = 0;
    } else {
        result = AXDriverKeyOff(v);
    }
    OSRestoreInterrupts(enabled);
    return result;
}

s32 HSD_AudioSFXKeyOffAll(void)
{
    s32 enabled = (s32)OSDisableInterrupts();
    HSD_SM* v = axdriver_active_voices;

    while (v != NULL) {
        if (v->flags & SMSTATE_MASK) {
            if (v != NULL) {
                AXDriverKeyOff(v);
            }
        }
        v = v->next;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

s32 HSD_AudioSFXKeyOffTrack(s32 track)
{
    s32 result;
    s32 enabled;
    HSD_SM* v;

    if (track >= 0 && track <= axdriver_track_max) {
        enabled = (s32)OSDisableInterrupts();
        v = axdriver_active_voices;
        while (v != NULL) {
            if ((v->flags & SMSTATE_MASK) && v->track == track) {
                if (v != NULL) {
                    AXDriverKeyOff(v);
                }
            }
            v = v->next;
        }
        OSRestoreInterrupts(enabled);
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

s32 axdriver_StopVoicesByOwner(s32 track)
{
    s32 result;
    s32 enabled;
    HSD_SM* v;

    if (track >= 0 && track <= 0x3F) {
        enabled = (s32)OSDisableInterrupts();
        v = axdriver_active_voices;
        while (v != NULL) {
            if ((v->flags & SMSTATE_MASK) && v->channel == track) {
                if (v != NULL) {
                    AXDriverKeyOff(v);
                }
            }
            v = v->next;
        }
        OSRestoreInterrupts(enabled);
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static inline void sm_kill(HSD_SM* v)
{
    u32 st;
    s32 ok;
    s32 pid;
    if (v != NULL) {
        ok = 0;
        st = v->flags & 0xC0000000;
        if (st == 0x40000000 || st == 0x80000000) {
            ok = 1;
        }
        if (!ok) {
            __assert("axdriver.c", 0x9E, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE || (v->flags&SMSTATE_MASK) == SMSTATE_SLEEP");
        }
        pid = v->pid;
        if (pid != -1) {
            pvoices[pid & 0x3F] = NULL;
            v->pid = -1;
            HSD_SynthSFXKeyOff(pid);
            axdriver_hw_voice_count--;
        }
        v->flags &= 0xDFFFFFFF;
        v->flags &= 0x3FFFFFFF;
    }
}

static inline s32 sm_grpcheck(HSD_SM* v)
{
    HSD_SM* p;
    HSD_SM* lo;
    HSD_SM* eq;
    s32 n;
    u16 grp = v->track;

    lo = v;
    eq = v;
    n = 0;
    for (p = axdriver_active_voices; p != v; p = p->next) {
        if ((p->flags & 0xC0000000) && p->track == grp) {
            n++;
            if (p->pri < lo->pri) {
                lo = p;
            }
            if (p->pri == eq->pri) {
                eq = p;
            }
        }
    }
    if (n >= axdriver_track_voice_limits[grp]) {
        if (lo != v) {
            sm_kill(lo);
            return 1;
        }
        if (eq != v) {
            sm_kill(eq);
            return 1;
        }
        return 0;
    }
    return 1;
}

static inline s32 sm_idcheck(HSD_SM* v, s32 lim)
{
    HSD_SM* p;
    s32 n = 0;
    for (p = axdriver_active_voices; p != NULL; p = p->next) {
        if ((p->flags & 0xC0000000) && p->sound_id == v->sound_id) {
            n++;
            if (n > lim) {
                return 0;
            }
        }
    }
    return 1;
}

static s32 axdriver_TryStartHardwareVoice(HSD_SM* v)
{
    f32 a;
    f32 b;
    f32 sa;
    f32 s1a;
    f32 sb;
    f32 s1b;

    if (v->track != 0) {
        if (!sm_grpcheck(v)) {
            return -1;
        }
    }
    if (v->var_id_limit != 0) {
        if (!sm_idcheck(v, v->var_id_limit)) {
            return -1;
        }
    }
    a = (f32)(v->aux_a_scale * v->send[0]) / 65025.0f;
    b = (f32)(v->aux_b_scale * v->send[1]) / 65025.0f;
    sa = sqrtf(a);
    s1a = sqrtf(1.0f - a);
    sb = s1a * sqrtf(b);
    s1b = s1a * sqrtf(1.0f - b);
    return HSD_SynthSFXStart(v->fid, v->seq_volume, v->seq_volume_db, v->volume, v->volume_db, v->seq_pan, v->pan, v->seq_span,
                       s1b, sa, sb, v->span, v->pri, v->channel, v->var_rear, v->var_itd_on);
}

void AXDriverExec(HSD_SM* v)
{
    s32 i;
    u32 bit;
    s32 c;
    f32 a;
    f32 b;
    f32 sa;
    f32 s1a;
    f32 sb;
    f32 s1b;

    for (i = 0; i <= 8; i++) {
        bit = 1 << i;
        if (v->flags & bit) {
            switch (bit) {
            case 0x1:
                if ((v->pid = axdriver_TryStartHardwareVoice(v)) != -1) {
                    if (pvoices[v->pid & AXDRIVER_PIDMASK] != NULL) {
                        __assert("axdriver.c", 0x1F8, "pvoices[v->pid&AXDRIVER_PIDMASK] == NULL");
                    }
                    pvoices[v->pid & 0x3F] = v;
                    HSD_SynthSFXSetVolumeFade(v->pid, v->volume, v->fade_frames, 1, v->volume_db);
                    v->flags &= 0xFFE8FFE1;
                    if (v->flags & 0x80000) {
                        c = v->pitch_bend + v->pitch_offset;
                        HSD_SynthSFXSetPitchRatio(v->pid, 1, pow(2.0, (f32)MAX(-0x2A30, MIN(c, 0x960)) / 1200.0f));
                        v->flags &= ~0x80000;
                    }
                    axdriver_hw_voice_count++;
                    break;
                }
                sm_kill(v);
                return;
            case 0x2:
                HSD_SynthSFXSetPriority(v->pid, v->pri);
                break;
            case 0x4:
                HSD_SynthSFXSetVolumeFade(v->pid, v->seq_volume, 1, 0, v->seq_volume_db);
                break;
            case 0x8:
                HSD_SynthSFXSetPan(v->pid, v->seq_pan, 0);
                break;
            case 0x10:
                HSD_SynthSFXSetSPan(v->pid, v->seq_span, 0);
                break;
            case 0x20:
                HSD_SynthSFXSetPitchRatio(v->pid, 0, pow(2.0, (f32)v->pitch / 1200.0f));
                break;
            case 0x40:
                a = (f32)(v->aux_a_scale * v->send[0]) / 65025.0f;
                b = (f32)(v->aux_b_scale * v->send[1]) / 65025.0f;
                sa = sqrtf(a);
                s1a = sqrtf(1.0f - a);
                sb = s1a * sqrtf(b);
                s1b = s1a * sqrtf(1.0f - b);
                HSD_SynthSFXSetMix(v->pid, s1b, sa, sb);
                break;
            case 0x80:
                v->flags = (v->flags & 0x3FFFFFFF) | 0x80000000;
                return;
            case 0x100:
                sm_kill(v);
                return;
            }
        }
        v->flags &= ~bit;
    }
}

#define MIN2(x, y) ((x) < (y) ? (x) : (y))
#define MAX2(x, y) ((x) < (y) ? (y) : (x))
#define CLAMP(min, val, max) MAX2(MIN2(val, max), min)
#define CLAMPM(min, val, max) ((min) > MIN2(val, max) ? (min) : MIN2(val, max))

static inline s32 parseCmdWait(s32 type, u32 w)
{
    switch (type) {
    case 0:
    case 14:
    case 15:
        return w & 0xFFFFFF;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
        return (w >> 8) & 0xFFFF;
    case 1:
    case 2:
    case 3:
    case 12:
    case 13:
    case 23:
    case 24:
    case 25:
    case 26:
        return (w >> 16) & 0xFF;
    default:
        return 0;
    }
}

static inline s32 angleToPan(s32 a)
{
    if (a < axdriver_angle_front_right) {
        return a * 0x7F / axdriver_angle_front_right + 0x7F;
    } else if (a <= axdriver_angle_rear_right) {
        return 0xFE;
    } else if (a < axdriver_angle_rear_left) {
        return 0xFE - (a - axdriver_angle_rear_right) * 0xFE / (axdriver_angle_rear_left - axdriver_angle_rear_right);
    } else if (a <= axdriver_angle_front_left) {
        return 0;
    } else {
        return (a - axdriver_angle_front_left) * 0x7F / (0x168 - axdriver_angle_front_left);
    }
}
static inline s32 angleToSPan(s32 a)
{
    if (a <= axdriver_angle_front_right) {
        return 0;
    } else if (a < axdriver_angle_rear_right) {
        return (a - axdriver_angle_front_right) * 0xFF / (axdriver_angle_rear_right - axdriver_angle_front_right);
    } else if (a <= axdriver_angle_rear_left) {
        return 0xFF;
    } else if (a < axdriver_angle_front_left) {
        return (axdriver_angle_front_left - a) * 0xFF / (axdriver_angle_front_left - axdriver_angle_rear_left);
    } else {
        return 0;
    }
}

static inline void normAngle(HSD_SM* v)
{
    s16 a = v->angle;
    if (a < 0) {
        v->angle = a + ((0x167 - a) / 360) * 360;
    } else if (a >= 360) {
        v->angle = a % 360;
    }
}

void AXDriverInterp(HSD_SM* v, s32 a)
{
    u32 type;
    u32 w;
    s32 wait;
    s32 val;

    while (v->tick == axdriver_tick) {
        w = *v->cmd;
        type = w >> 24;
        if (v->flags & 0x180) {
            AXDriverExec((struct HSD_SM*)v);
            return;
        }
        wait = parseCmdWait(type, w);
        if (wait != 0) {
            if (a != 0) {
                AXDriverExec((struct HSD_SM*)v);
            } else {
                return;
            }
        }
        v->tick += wait;
        switch (type) {
        case 2:
            v->loop_count = *v->cmd;
            if (v->loop_count == 0) {
                v->flags |= 0x200000;
            }
            break;
        case 3:
            if ((v->flags & 0x200000) || v->loop_count != 0) {
                v->cmd -= *v->cmd & 0xFFFF;
                v->loop_count--;
            }
            break;
        case 1:
            v->flags |= 1;
            v->fid = *v->cmd;
            break;
        case 4:
            v->flags |= 2;
            val = (u8)*v->cmd;
            v->pri_terms[0] = CLAMP(0, val, 0x1B);
            v->pri = v->pri_terms[0] + v->pri_terms[1] + 2;
            if (v->pri < 2) {
                v->pri = 2;
            } else if (v->pri > 0x1D) {
                v->pri = 0x1D;
            }
            break;
        case 5:
            v->flags |= 2;
            val = v->pri_terms[0] + (s8)(u8)*v->cmd;
            v->pri_terms[0] = CLAMP(0, val, 0x1B);
            v->pri = v->pri_terms[0] + v->pri_terms[1] + 2;
            if (v->pri < 2) {
                v->pri = 2;
            } else if (v->pri > 0x1D) {
                v->pri = 0x1D;
            }
            break;
        case 6:
            v->flags |= 4;
            v->seq_volume_db = 0;
            v->seq_volume = (u8)*v->cmd;
            break;
        case 7:
            v->flags |= 4;
            if (v->seq_volume_db == 0) {
                val = v->seq_volume + (s8)(u8)*v->cmd;
                v->seq_volume = (u8)CLAMP(0, val, 0xFF);
            } else {
                v->seq_volume_db = 0;
                val = (s8)(u8)*v->cmd + AXDriverDBToVolume(v->seq_volume);
                v->seq_volume = (u8)CLAMP(0, val, 0xFF);
            }
            break;
        case 23:
            v->flags |= 4;
            v->seq_volume_db = 1;
            val = (s16)(u16)*v->cmd;
            v->seq_volume = CLAMPM(hsd_SynthDBxMin >> 16, val, 0);
            break;
        case 24:
            v->flags |= 4;
            if (v->seq_volume_db == 1) {
                val = v->seq_volume + (s16)(u16)*v->cmd;
                v->seq_volume = CLAMPM(hsd_SynthDBxMin >> 16, val, 0);
            } else {
                v->seq_volume_db = 1;
                val = (s16)(u16)*v->cmd + AXDriverVolumeToDB(v->seq_volume);
                v->seq_volume = CLAMPM(hsd_SynthDBxMin >> 16, val, 0);
            }
            break;
        case 25:
            v->flags |= 0x18;
            v->angle = *v->cmd;
            normAngle(v);
            v->seq_pan = angleToPan(v->angle);
            v->seq_span = angleToSPan(v->angle);
            break;
        case 26:
            v->flags |= 0x18;
            v->angle += (s16)(u16)*v->cmd;
            normAngle(v);
            v->seq_pan = angleToPan(v->angle);
            v->seq_span = angleToSPan(v->angle);
            break;
        case 8:
            v->flags |= 8;
            v->seq_pan = *v->cmd;
            break;
        case 9:
            v->flags |= 8;
            val = v->seq_pan + (s8)(u8)*v->cmd;
            v->seq_pan = CLAMP(0, val, 0xFE);
            break;
        case 10:
            v->flags |= 0x10;
            v->seq_span = *v->cmd;
            break;
        case 11:
            v->flags |= 0x10;
            val = v->seq_span + (s8)(u8)*v->cmd;
            v->seq_span = CLAMP(0, val, 0xFF);
            break;
        case 12:
            v->flags |= 0x20;
            v->pitch = *v->cmd;
            break;
        case 13:
            v->flags |= 0x20;
            val = v->pitch + (s16)(u16)*v->cmd;
            v->pitch = CLAMP(-0x2A30, val, 0x960);
            break;
        case 16:
            if (!(axdriver_mix_override & 1)) {
                v->flags |= 0x40;
                v->send[0] = *v->cmd;
            }
            break;
        case 20:
            if (!(axdriver_mix_override & 1)) {
                v->aux_a_scale = *v->cmd;
            }
            break;
        case 21:
            if (!(((u32)axdriver_mix_override >> 1) & 1)) {
                v->aux_b_scale = *v->cmd;
            }
            break;
        case 17:
            if (!(axdriver_mix_override & 1)) {
                v->flags |= 0x40;
                val = v->send[0] + (s8)(u8)*v->cmd;
                v->send[0] = CLAMP(0, val, 0xFF);
            }
            break;
        case 18:
            if (!(((u32)axdriver_mix_override >> 1) & 1)) {
                v->flags |= 0x40;
                v->send[1] = *v->cmd;
            }
            break;
        case 19:
            if (!(((u32)axdriver_mix_override >> 1) & 1)) {
                v->flags |= 0x40;
                val = v->send[1] + (s8)(u8)*v->cmd;
                v->send[1] = CLAMP(0, val, 0xFF);
            }
            break;
        case 22:
            v->var_id_limit = (u8)*v->cmd;
            break;
        case 27:
            v->var_rear = *v->cmd;
            break;
        case 28:
            v->var_itd_on = *v->cmd;
            break;
        case 15:
            v->flags |= 0x100;
            if (wait == 0) {
                AXDriverExec((struct HSD_SM*)v);
            }
            return;
        case 14:
            v->flags |= 0x80;
            if (wait == 0) {
                AXDriverExec((struct HSD_SM*)v);
            }
            return;
        }
        v->cmd++;
    }
}

static inline void removeActive(HSD_SM* v)
{
    AXDriverUnlink(v, &axdriver_active_voices);
}

/* the free-list head is read through its address (*(HSD_SM**)&..): the inlined copy in fn_axdriver_Initialize colours
   6/0 this way and 28/0 with a plain `axdriver_free_voices`; same code for every C user here */
static inline void appendFree(HSD_SM* v)
{
    AXDriverLink(v, &axdriver_free_voices);
}

static void AXDriverCallback(s32 clock)
{
    HSD_SM* v;
    HSD_SM* next;

    axdriver_tick++;
    for (v = axdriver_active_voices; v != NULL; v = next) {
        next = v->next;
        if (v->tick == -1) {
            v->tick = axdriver_tick;
        } else if (v->flags & 0x20000000) {
            v->tick++;
        }
        switch (v->flags & 0xC0000000) {
        case 0x40000000:
            if (v->tick == axdriver_tick) {
                AXDriverInterp(v, 1);
            }
            break;
        case 0:
            removeActive(v);
            appendFree(v);
            axdriver_sw_voice_count--;
            break;
        case 0x80000000:
            break;
        default:
            __assert("axdriver.c", 0x372, "0");
            break;
        }
    }
    for (v = axdriver_active_voices; v != NULL; v = next) {
        next = v->next;
        if ((v->flags & 0xC0000000) == 0x40000000 && v->tick == axdriver_tick) {
            AXDriverInterp(v, 1);
        }
    }
}

static void AXDriverKillCallback(s32 pid)
{
    s32 idx = pid & 0x3F;
    HSD_SM* v;
    s32 ok;

    HSD_ASSERT(0x38B, pid > 0);
    v = pvoices[idx];
    ok = v != NULL && v->pid == pid;
    if (!ok) {
        __assert("axdriver.c", 0x38D, "v && v->pid == pid");
    }
    pvoices[idx] = NULL;
    v->flags &= 0xDFFFFFFF;
    v->flags &= 0x3FFFFFFF;
    axdriver_hw_voice_count--;
}

static void AXDriverPauseCallback(s32 pid)
{
    s32 idx = pid & 0x3F;
    HSD_SM* v;
    s32 ok;

    HSD_ASSERT(0x39E, pid > 0);
    v = pvoices[idx];
    ok = v != NULL && v->pid == pid;
    if (!ok) {
        __assert("axdriver.c", 0x3A0, "v && v->pid == pid");
    }
    v->flags |= 0x20000000;
}

s32 axdriver_SetAnglePanCurve(s32 a, s32 b, s32 c, s32 d)
{
    if (a < 0 || a > b || b > c || c > d || d >= 0x168) {
        return 0;
    }
    axdriver_angle_front_right = a;
    axdriver_angle_rear_right = b;
    axdriver_angle_rear_left = c;
    axdriver_angle_front_left = d;
    return 1;
}

static inline void sm2_freeRemove(HSD_SM* v)
{
    AXDriverUnlink(v, &axdriver_free_voices);
}
static inline void sm2_activeAppend(HSD_SM* v)
{
    AXDriverLink(v, &axdriver_active_voices);
}
static inline HSD_SM* sm2_assign(void)
{
    if (axdriver_free_voices == NULL) {
        return NULL;
    } else {
        HSD_SM* v;
        s32 en = OSDisableInterrupts();
        v = axdriver_free_voices;
        sm2_freeRemove(v);
        OSRestoreInterrupts(en);
        v->pid = -1;
        v->tick = -1;
        v->flags = 0;
        v->flags &= 0x3FFFFFFF;
        return v;
    }
}
s32 HSD_AudioSFXStartParam(s32 id, u8 volume, u8 pan, s32 span, s32 pitch_bend, s32 send_a, s32 send_b, s32 track, s32 pid)
{
    s32 bank;
    s32 lo;
    HSD_SM* v;
    s32 idx;
    s32 en;

    bank = (u32)(id & 0xFFFF0000) >> 16;
    lo = id & 0xFFFF;
    if (axdriver_bank_count <= bank) {
        return -1;
    }
    idx = lo + axdriver_bank_starts[bank];
    if (axdriver_seq_count <= idx) {
        return -1;
    }
    if (bank < axdriver_bank_count - 1 && (u32)axdriver_bank_starts[bank + 1] <= (u32)idx) {
        return -1;
    }
    if (track < 0 || axdriver_track_max < track) {
        return -1;
    }
    if (pid < 0 || pid > 0x3F) {
        return -1;
    }
    if (axdriver_paused_channels & (1 << pid)) {
        return -1;
    }
    v = sm2_assign();
    if (v == NULL) {
        return -1;
    }
    v->sound_id = id;
    v->cmd = (u32*)axdriver_seq_table[idx]; /* a stream offset, relocated in place by the bank load */
    v->seq_volume = 0xFF;
    v->volume = volume;
    v->seq_volume_db = 0;
    v->volume_db = 0;
    v->fade_frames = 1;
    v->seq_pan = 0x7F;
    v->pan = pan;
    v->seq_span = 0;
    v->span = span;
    v->pitch = 0;
    v->pitch_bend = pitch_bend;
    v->pitch_offset = 0;
    v->angle = 0;
    v->var_rear = 1;
    v->var_itd_on = 1;
    v->send[0] = send_a;
    v->send[1] = send_b;
    v->aux_a_scale = 0xFF;
    v->aux_b_scale = 0xFF;
    v->pri_terms[0] = 0;
    v->pri_terms[1] = 0;
    v->pri = v->pri_terms[0] + v->pri_terms[1] + 2;
    if (v->pri < 2) {
        v->pri = 2;
    } else if (v->pri > 0x1D) {
        v->pri = 0x1D;
    }
    v->track = track;
    v->channel = pid;
    v->var_id_limit = 0;
    v->flags |= 0x1F0000;
    if (vidhigh & ~((1 << (32 - axdriver_vid_shift)) - 1)) {
        OSReport("vidhigh exceeds the max value\n");
        __assert("axdriver.c", 0x43B, "0");
    }
    v->id = ((u32)((u8*)v - (u8*)axdriver_voices) / 0x48) | (vidhigh << axdriver_vid_shift);
    vidhigh++;
    en = OSDisableInterrupts();
    v->flags = (v->flags & 0x3FFFFFFF) | 0x40000000;
    sm2_activeAppend(v);
    axdriver_sw_voice_count++;
    OSRestoreInterrupts(en);
    return v->id;
}

s32 HSD_AudioSFXStart(SfxId a, u8 b, u8 c, s32 d, s32 e) {
    return HSD_AudioSFXStartParam(a, b, c, 0, 0, axdriver_owner_channel_mix_table[e], axdriver_owner_channel_mix_table[e + 0x40], d, e);
}

s32 HSD_AudioSFXSetPan(s32 vid, u8 pan)
{
    s32 idx;
    s32 enabled;
    HSD_SM* v;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = (HSD_SM*)&axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (v->pid != -1) {
        HSD_SynthSFXSetPan(v->pid, MAX(0, MIN(pan, 0xFE)), 1);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x48D, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pan = pan;
        v->flags |= 0x20000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

static inline void SetVol(s32 id, s32 idx, u8 val)
{
    s32 intr2;
    HSD_SM* v;
    intr2 = (s32)OSDisableInterrupts();
    v = &axdriver_voices[idx];
    if (v->id != id || !(v->flags & 0xC0000000)) {
        OSRestoreInterrupts(intr2);
        return;
    }
    if (v->pid != -1) {
        HSD_SynthSFXSetPan(v->pid, MIN(val, 0xFE) < 0 ? 0 : MIN(val, 0xFE), 1);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x48D, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pan = val;
        v->flags |= 0x20000;
    }
    OSRestoreInterrupts(intr2);
}

s32 axdriver_SetChannelPan(s32 chan, u8 val)
{
    s32 intr;
    HSD_SM* v;
    s32 id;
    s32 idx;

    if (chan >= 0 && chan <= 0x3f) {
        intr = (s32)OSDisableInterrupts();
        for (v = axdriver_active_voices; v != NULL; v = v->next) {
            if ((v->flags & 0xC0000000) && v->channel == chan) {
                id = v->id;
                idx = id & axdriver_vid_mask;
                if (id >= 0 && idx <= axdriver_voice_max) {
                    SetVol(id, idx, val);
                }
            }
        }
        OSRestoreInterrupts(intr);
        return 1;
    }
    return 0;
}

s32 axdriver_SetVoiceSurroundPan(s32 vid, u8 pan)
{
    s32 idx;
    s32 enabled;
    HSD_SM* v;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = (HSD_SM*)&axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (v->pid != -1) {
        HSD_SynthSFXSetSPan(v->pid, MAX(0, MIN(pan, 0xFF)), 1);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x4FE, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->span = pan;
        v->flags |= 0x40000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

static inline void SetPan(s32 id, s32 idx, u8 val)
{
    s32 intr2;
    HSD_SM* v;
    intr2 = (s32)OSDisableInterrupts();
    v = &axdriver_voices[idx];
    if (v->id != id || !(v->flags & 0xC0000000)) {
        OSRestoreInterrupts(intr2);
        return;
    }
    if (v->pid != -1) {
        HSD_SynthSFXSetSPan(v->pid, MIN(val, 0xFF) < 0 ? 0 : MIN(val, 0xFF), 1);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x4FE, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->span = val;
        v->flags |= 0x40000;
    }
    OSRestoreInterrupts(intr2);
}
s32 axdriver_SetChannelSurroundPan(s32 chan, u8 val)
{
    s32 intr;
    HSD_SM* v;
    s32 id;
    s32 idx;

    if (chan >= 0 && chan <= 0x3f) {
        intr = (s32)OSDisableInterrupts();
        for (v = axdriver_active_voices; v != NULL; v = v->next) {
            if ((v->flags & 0xC0000000) && v->channel == chan) {
                id = v->id;
                idx = id & axdriver_vid_mask;
                if (id >= 0 && idx <= axdriver_voice_max) {
                    SetPan(id, idx, val);
                }
            }
        }
        OSRestoreInterrupts(intr);
        return 1;
    }
    return 0;
}

s32 axdriver_SetVoiceAnglePan(s32 vid, s32 angle)
{
    s32 enabled;
    s32 idx;
    HSD_SM* v;
    s32 vID;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = &axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    vID = v->pid;
    if (vID != -1) {
        HSD_SynthSFXSetPan(vID, angleToPan(angle), 1);
        HSD_SynthSFXSetSPan(v->pid, angleToSPan(angle), 1);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x56D, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pan = angleToPan(angle);
        v->span = angleToSPan(angle);
        v->flags |= 0x60000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

s32 axdriver_SetVoiceVolumeRamp(s32 vid, u8 a, u16 fade_frames)
{
    s32 idx;
    HSD_SM* v;
    s32 enabled;

    if (a > 0xFF) {
        a = 0xFF;
    }
    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = (HSD_SM*)&axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (v->pid != -1) {
        HSD_SynthSFXSetVolumeFade(v->pid, a, fade_frames, 1, 0);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x5D2, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->volume = a;
        v->volume_db = 0;
        v->fade_frames = fade_frames;
        v->flags |= 0x10000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

static inline f32 sm_pitch(s32 c)
{
    return pow(2.0, (f32)MAX(-0x2A30, MIN(c, 0x960)) / 1200.0f);
}

s32 axdriver_SetVoicePitchBend(s32 vid, s16 val)
{
    s32 idx;
    HSD_SM* v;
    s32 enabled;
    s32 c;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = &axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (MIN(val, 0x960) < -0x2A30) {
        c = -0x2A30;
    } else {
        c = 0x960;
        if (val < 0x960) {
            c = val;
        }
    }
    if (v->pid != -1) {
        v->pitch_bend = c;
        HSD_SynthSFXSetPitchRatio(v->pid, 1, sm_pitch(v->pitch_bend + v->pitch_offset));
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x6B9, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pitch_bend = c;
        v->flags |= 0x80000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

s32 axdriver_SetVoicePitchOffset(s32 vid, s16 val)
{
    s32 idx;
    HSD_SM* v;
    s32 enabled;
    s32 c;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    v = &axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (MIN(val, 0x960) < -0x2A30) {
        c = -0x2A30;
    } else {
        c = 0x960;
        if (val < 0x960) {
            c = val;
        }
    }
    if (v->pid != -1) {
        v->pitch_offset = c;
        HSD_SynthSFXSetPitchRatio(v->pid, 1, sm_pitch(v->pitch_bend + v->pitch_offset));
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x6B9, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pitch_offset = c;
        v->flags |= 0x80000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

static inline void setVoicePitch(s32 id, s32 idx, s16 val)
{
    s32 enabled;
    HSD_SM* v;
    s32 c;
    enabled = (s32)OSDisableInterrupts();
    v = &axdriver_voices[idx];
    if (v->id != id || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return;
    }
    c = MIN(val, 0x960) < -0x2A30 ? -0x2A30 : MIN(val, 0x960);
    if (v->pid != -1) {
        v->pitch_offset = c;
        HSD_SynthSFXSetPitchRatio(v->pid, 1, sm_pitch(v->pitch_bend + v->pitch_offset));
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x6B9, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pitch_offset = c;
        v->flags |= 0x80000;
    }
    OSRestoreInterrupts(enabled);
}
s32 axdriver_SetChannelPitchOffset(s32 chan, s16 val)
{
    s32 intr;
    HSD_SM* v;
    s32 id;
    s32 idx;

    if (chan >= 0 && chan <= 0x3f) {
        intr = (s32)OSDisableInterrupts();
        for (v = axdriver_active_voices; v != NULL; v = v->next) {
            if ((v->flags & 0xC0000000) && v->channel == chan) {
                id = v->id;
                idx = id & axdriver_vid_mask;
                if (id >= 0 && idx <= axdriver_voice_max) {
                    setVoicePitch(id, idx, val);
                }
            }
        }
        OSRestoreInterrupts(intr);
        return 1;
    }
    return 0;
}

s32 HSD_AudioSFXSetMix(s32 vid, s32 which, u8 val)
{
    s32 idx;
    s32 enabled;
    HSD_SM* v;
    s32 on;
    f32 a;
    f32 b;
    f32 sa;
    f32 s1a;
    f32 sb;
    f32 s1b;

    idx = vid & axdriver_vid_mask;
    if (vid < 0 || idx > axdriver_voice_max) {
        return 0;
    }
    if (which < 0 || which > 1) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    if (which == 0) {
        on = axdriver_mix_override & 1;
    } else {
        on = (axdriver_mix_override >> 1) & 1;
    }
    if (on != 1) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    v = &axdriver_voices[idx];
    if (v->id != vid || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    if (MIN(val, 0xFF) < 0) {
        idx = 0;
    } else {
        idx = 0xFF;
        if (val < 0xFF) {
            idx = val;
        }
    }
    if (v->pid != -1) {
        v->send[which] = idx;
        a = (f32)(v->aux_a_scale * v->send[0]) / 65535.0f;
        b = (f32)(v->aux_b_scale * v->send[1]) / 65535.0f;
        sa = sqrtf(a);
        s1a = sqrtf(1.0f - a);
        sb = s1a * sqrtf(b);
        s1b = s1a * sqrtf(1.0f - b);
        HSD_SynthSFXSetMix(v->pid, s1b, sa, sb);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x772, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->send[which] = idx;
        v->flags |= 0x100000;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

#define axdriver_owner_channel_mix_table (*(s8(*)[][0x40])&axdriver_owner_channel_mix_table)

s32 HSD_AudioSFXSetMixGroup(s32 channel, s32 aux_bus, u8 send_level) {
    s32 enabled;
    HSD_SM* v;

    if (channel < 0 || channel > 0x3F) {
        return 0;
    }
    if (aux_bus < 0 || aux_bus > 1) {
        return 0;
    }
    enabled = (s32)OSDisableInterrupts();
    for (v = axdriver_active_voices; v != NULL; v = v->next) {
        if ((v->flags & 0xC0000000) && v->channel == channel) {
            HSD_AudioSFXSetMix(v->id, aux_bus, send_level);
        }
    }
    {
        u8* row = (u8*)axdriver_owner_channel_mix_table[aux_bus];
        row[channel] = send_level;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

s32 HSD_AudioSFXCheck(s32 a) {
    u32 idx = a & axdriver_vid_mask;
    HSD_SM* e;
    BOOL en;
    s32 r;
    if (a < 0 || (s32)idx > axdriver_voice_max) {
        return 0;
    }
    en = (s32)OSDisableInterrupts();
    e = (HSD_SM*)&axdriver_voices[idx];
    if (e->id != a || (e->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(en);
        return 0;
    }
    r = HSD_SynthSFXCheck(e->pid);
    r = (r != -1);
    OSRestoreInterrupts(en);
    return r;
}

s32 axdriver_CountPlayingOwnerVoices(s32 chan)
{
    s32 idx;
    s32 enabled2;
    s32 count = 0;
    s32 enabled;
    HSD_SM* node;
    s32 id;
    HSD_SM* obj;
    s32 r;

    if (chan >= 0 && chan <= 0x3f) {
    enabled = (s32)OSDisableInterrupts();
    node = axdriver_active_voices;
    while (node != NULL) {
        if ((node->flags & 0xC0000000) != 0 && node->channel == chan) {
            id = node->id;
            idx = id & axdriver_vid_mask;
            if (id < 0 || idx > axdriver_voice_max) {
                r = 0;
            } else {
                enabled2 = (s32)OSDisableInterrupts();
                obj = &axdriver_voices[idx];
                if (obj->id != id || (obj->flags & 0xC0000000) == 0) {
                    OSRestoreInterrupts(enabled2);
                    r = 0;
                } else {
                    r = (HSD_SynthSFXCheck(obj->pid) != -1);
                    OSRestoreInterrupts(enabled2);
                }
            }
            count += r;
        }
        node = node->next;
    }
    OSRestoreInterrupts(enabled);
    return count;
    }
    return -1;
}

s32 axdriver_CountPlayingGroupVoices(s32 chan)
{
    s32 idx;
    s32 enabled2;
    s32 count = 0;
    s32 enabled;
    HSD_SM* node;
    s32 id;
    HSD_SM* obj;
    s32 r;

    if (chan >= 0 && chan <= axdriver_track_max) {
    enabled = (s32)OSDisableInterrupts();
    node = axdriver_active_voices;
    while (node != NULL) {
        if ((node->flags & 0xC0000000) != 0 && node->track == chan) {
            id = node->id;
            idx = id & axdriver_vid_mask;
            if (id < 0 || idx > axdriver_voice_max) {
                r = 0;
            } else {
                enabled2 = (s32)OSDisableInterrupts();
                obj = &axdriver_voices[idx];
                if (obj->id != id || (obj->flags & 0xC0000000) == 0) {
                    OSRestoreInterrupts(enabled2);
                    r = 0;
                } else {
                    r = (HSD_SynthSFXCheck(obj->pid) != -1);
                    OSRestoreInterrupts(enabled2);
                }
            }
            count += r;
        }
        node = node->next;
    }
    OSRestoreInterrupts(enabled);
    return count;
    }
    return -1;
}

s32 axdriver_SetVoicePriorityOffset(s32 id, s32 value, s32 flag)
{
    s32 level;
    s32 masked;
    HSD_SM* v;

    masked = id & axdriver_vid_mask;
    if (id < 0 || masked > axdriver_voice_max) {
        return 0;
    }
    level = (s32)OSDisableInterrupts();
    v = (HSD_SM*)&axdriver_voices[masked];
    if (v->id != id || (v->flags & 0xC0000000) == 0) {
        OSRestoreInterrupts(level);
        return 0;
    }
    if (flag == 0) {
        if (value < 0 || value > 0x1b) {
            OSRestoreInterrupts(level);
            return 0;
        }
    } else {
        if (value < -0x1b || value > 0x1b) {
            OSRestoreInterrupts(level);
            return 0;
        }
    }
    if (v->pid != -1) {
        v->pri_terms[flag] = value;
        v->pri = v->pri_terms[0] + v->pri_terms[1] + 2;
        if (v->pri < 2) {
            v->pri = 2;
        } else if (v->pri > 0x1d) {
            v->pri = 0x1d;
        }
        HSD_SynthSFXSetPriority(v->pid, v->pri);
    } else {
        if ((v->flags & 0xC0000000) != 0x40000000) {
            __assert("axdriver.c", 0x87a, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
        }
        v->pri_terms[flag] = value;
        v->pri = v->pri_terms[0] + v->pri_terms[1] + 2;
        if (v->pri < 2) {
            v->pri = 2;
        } else if (v->pri > 0x1d) {
            v->pri = 0x1d;
        }
        v->flags |= 2;
    }
    OSRestoreInterrupts(level);
    return 1;
}

s32 axdriver_SetChannelPriorityOffset(s32 a, s32 b, s32 c)
{
    s32 enabled;
    HSD_SM* v;

    if (a >= 0 && a <= 0x3F) {
        enabled = (s32)OSDisableInterrupts();
        v = axdriver_active_voices;
        while (v != NULL) {
            if ((v->flags & SMSTATE_MASK) && v->channel == a) {
                axdriver_SetVoicePriorityOffset(v->id, b, c);
            }
            v = v->next;
        }
        OSRestoreInterrupts(enabled);
        return 1;
    }
    return 0;
}

s32 axdriver_SetPlaylistData(s32* p)
{
    s32 off;
    s32 i;

    off = 0;
    STRUCT_BYTE4_COUNT_1805DE47C = *(s32*)((u8*)p + off);
    off += 4;
    STRUCT_BYTE4_COUNT_1805DE478 = STRUCT_BYTE4_COUNT_1805DE47C ? (s32*)((u8*)p + off) : NULL;
    off += STRUCT_BYTE4_COUNT_1805DE47C * 4;
    STRUCT_BYTE4_COUNT_1805DE474 = *(s32*)((u8*)p + off);
    off += 4;
    STRUCT_BYTE4_COUNT_1805DE470 = STRUCT_BYTE4_COUNT_1805DE474 ? (s32*)((u8*)p + off) : NULL;
    for (i = 0; i < STRUCT_BYTE4_COUNT_1805DE474; i++) {
        STRUCT_BYTE4_COUNT_1805DE470[i] += (u32)p & ~3;
    }
    off += STRUCT_BYTE4_COUNT_1805DE474 * 4;
    axdriver_bank_count = *(s32*)((u8*)p + off);
    off += 4;
    axdriver_bank_starts = axdriver_bank_count ? (s32*)((u8*)p + off) : NULL;
    off += axdriver_bank_count * 4;
    axdriver_seq_count = *(s32*)((u8*)p + off);
    off += 4;
    axdriver_seq_table = axdriver_seq_count ? (s32*)((u8*)p + off) : NULL;
    for (i = 0; i < axdriver_seq_count; i++) {
        axdriver_seq_table[i] += (u32)p & ~3;
    }
    off += axdriver_seq_count * 4;
    STRUCT_BYTE4_COUNT_1805DE45C = *(s32*)((u8*)p + off);
    off += 4;
    STRUCT_BYTE4_COUNT_1805DE458 = STRUCT_BYTE4_COUNT_1805DE45C ? (s32*)((u8*)p + off) : NULL;
    for (i = 0; i < STRUCT_BYTE4_COUNT_1805DE45C; i++) {
        STRUCT_BYTE4_COUNT_1805DE458[i] += (u32)p & ~3;
    }
    return 1;
}

s32 axdriver_SetChannelMixOverrideEnable(s32 a, s32 b)
{
    if (a < 0 || a > 1) {
        return 0;
    }
    if (b < 0 || b > 1) {
        return 0;
    }
    if (a == 0) {
        axdriver_mix_override &= ~1;
        axdriver_mix_override |= b;
    } else {
        axdriver_mix_override &= ~2;
        axdriver_mix_override |= b << 1;
    }
    return 1;
}

s32 AXDriverSetupAux(s32 channel, s32 type, void* param)
{
    struct AXFX_REVERBHI* rhi = &axd_reverbHi[channel];
    struct AXFX_REVERBSTD* rstd = &axd_reverbStd[channel];
    struct AXFX_CHORUS* chorus = &axd_chorus[channel];
    struct AXFX_DELAY* delay = &axd_delay.d[channel];
    s32 ok;
    void (*cb)(); /* one of four AXFX callbacks, each with its own second parameter type */
    void* ctx;
    s32 old;

    ok = 0;
    cb = NULL;
    ctx = NULL;
    HSD_ASSERT(0x940, channel == 0 || channel == 1);
    HSD_ASSERTMSG(0x941, type >= 0 && type <= 4, "0 <= type && type <= 4");
    HSD_ASSERT(0x942, type == 0 || param != NULL);
    if (channel == 0) {
        old = (axdriver_mix_override >> 8) & 0xF;
        axdriver_mix_override = axdriver_mix_override & ~(axdriver_mix_override & 0xF00);
        axdriver_mix_override |= type << 8;
        AXRegisterAuxACallback(NULL, NULL);
    } else {
        old = (axdriver_mix_override >> 12) & 0xF;
        axdriver_mix_override = axdriver_mix_override & ~(axdriver_mix_override & 0xF000);
        axdriver_mix_override |= type << 12;
        AXRegisterAuxBCallback(NULL, NULL);
    }
    switch (old) {
    case 1:
        AXFXReverbHiShutdown(rhi);
        break;
    case 2:
        AXFXReverbStdShutdown(rstd);
        break;
    case 3:
        AXFXChorusShutdown(chorus);
        break;
    case 4:
        AXFXDelayShutdown(delay);
        break;
    }
    switch (type) {
    case 0:
        ok = 1;
        break;
    case 1:
        memcpy(rhi, param, sizeof(struct AXFX_REVERBHI));
        if (AXFXReverbHiInit(rhi) == 1) {
            ctx = rhi;
            ok = 1;
            cb = AXFXReverbHiCallback;
        }
        break;
    case 2:
        memcpy(rstd, param, sizeof(struct AXFX_REVERBSTD));
        if (AXFXReverbStdInit(rstd) == 1) {
            ctx = rstd;
            ok = 1;
            cb = AXFXReverbStdCallback;
        }
        break;
    case 3:
        memcpy(chorus, param, sizeof(struct AXFX_CHORUS));
        if (AXFXChorusInit(chorus) == 1) {
            ctx = chorus;
            ok = 1;
            cb = AXFXChorusCallback;
        }
        break;
    case 4:
        memcpy(delay, param, sizeof(struct AXFX_DELAY));
        if (AXFXDelayInit(delay) == 1) {
            ctx = delay;
            ok = 1;
            cb = AXFXDelayCallback;
        }
        break;
    }
    if (channel == 0) {
        AXRegisterAuxACallback(cb, ctx);
    } else {
        AXRegisterAuxBCallback(cb, ctx);
    }
    return ok;
}

s32 HSD_AudioGetAuxHeapSize(s32 sel, void* p) {
    s32 r = 0;
    if (sel < 0 || sel > 4 || (sel != 0 && p == NULL)) {
        return 0;
    }
    switch (sel) {
    case 0:
        break;
    case 1:
        r = (s32)(384000.0f * ((struct AXFX_REVERBHI*)p)->preDelay
                  + 81328.0f);
        break;
    case 2:
        r = (s32)(384000.0f * ((struct AXFX_REVERBSTD*)p)->preDelay
                  + 52536.0f);
        break;
    case 3:
        r = 0x1680;
        break;
    case 4: {
        s32 a = (((struct AXFX_DELAY*)p)->delay[0] * 32 - 1) / 160 * 640;
        s32 b = (((struct AXFX_DELAY*)p)->delay[1] * 32 - 1) / 160 * 640;
        s32 c = (((struct AXFX_DELAY*)p)->delay[2] * 32 - 1) / 160 * 640;
        r = a + b;
        r += c;
        break;
    }
    default:
        break;
    }
    return r;
}

s32 HSD_AudioSFXSetupAux(s32 channel, s32 type, void* param, u8* heap, u32 heap_size)
{
    if (channel < 0 || channel > 1) {
        return 0;
    }
    if (type < 0 || type > 4 || (type != 0 && param == NULL)) {
        return 0;
    }
    axdriver_axfx_heap = heap;
    axfxallocsize = 0;
    axfxmaxsize = heap_size;
    return AXDriverSetupAux(channel, type, param);
}

s32 HSD_AudioSFXGetDefaultAuxParam(s32 type, void* param)
{
    if (type < 0 || type > 4 || (type != 0 && param == NULL)) {
        return 0;
    }
    switch (type) {
    case 0:
        break;
    case 1: {
        struct AXFX_REVERBHI* p = (struct AXFX_REVERBHI*)param;
        p->tempDisableFX = 0;
        p->time = 3.0f;
        p->preDelay = 0.1f;
        p->damping = 0.5f;
        p->coloration = 0.5f;
        p->crosstalk = 0.3f;
        p->mix = 0.5f;
        break;
    }
    case 2: {
        struct AXFX_REVERBSTD* p = (struct AXFX_REVERBSTD*)param;
        p->tempDisableFX = 0;
        p->time = 1.48f;
        p->preDelay = 0.002f;
        p->damping = 0.64f;
        p->coloration = 0.5f;
        p->mix = 1.0f;
        break;
    }
    case 3: {
        struct AXFX_CHORUS* p = (struct AXFX_CHORUS*)param;
        p->baseDelay = 0xF;
        p->variation = 0;
        p->period = 0x1F4;
        break;
    }
    case 4: {
        struct AXFX_DELAY* p = (struct AXFX_DELAY*)param;
        p->delay[0] = 0x104;
        p->delay[1] = 0x136;
        p->delay[2] = 0xA;
        p->feedback[0] = 0x18;
        p->feedback[1] = 0x18;
        p->feedback[2] = 0;
        p->output[0] = 0x23;
        p->output[1] = 0x23;
        p->output[2] = 0;
        break;
    }
    default:
        break;
    }
    return 1;
}

s32 axdriver_SetTrackVoiceLimit(s32 idx, s32 val)
{
    u16* limits = axdriver_track_voice_limits;

    if (limits == NULL) {
        return 0;
    }
    if (idx < 1 || axdriver_track_max < idx) {
        return 0;
    }
    limits[idx] = val;
    return 1;
}

static inline void initVoice(HSD_SM* v)
{
    v->flags &= 0x3FFFFFFF;
    appendFree(v);
}
static inline void initVidMask(void)
{
    s32 mask;
    s32 n;
    n = 0;
    mask = n;
    for (; (1 << n) < axdriver_voice_max; n++) {
        mask = (mask << 1) | 1;
    }
    axdriver_vid_mask = mask;
    axdriver_vid_shift = n;
    vidhigh = 0x20 - n;
}
static inline void initVoices(u32* pi, u32 nslots) { u32 off; for (*pi = 0, off = 0; *pi < nslots; (*pi)++) { initVoice((HSD_SM*)((u8*)axdriver_voices + off)); off += 0x48; } }
s32 axdriver_slot_count = 1;

s32 fn_axdriver_Initialize(u32 aram, u32 nslots, u32 nvoices, s32 pstNum, s32 pstBufNum)
{
    u32 i;

    if (aram & 0x1F) {
        return 0;
    }
    if (aram == 0) {
        aram = 0x800000;
    }
    if (nvoices == 0) {
        nvoices = 0x180;
    }
    axdriver_track_max = nvoices - 1;
    axdriver_track_voice_limits = HSD_AudioMalloc((nvoices * 2 + 0x1F) & ~0x1F);
    if (axdriver_track_voice_limits == NULL) {
        return 0;
    }
    for (i = 0; i < nvoices; i++) {
        axdriver_track_voice_limits[i] = 1;
    }
    if (nslots == 0) {
        nslots = 0x60;
    }
    axdriver_voice_max = nslots - 1;
    axdriver_voices = HSD_AudioMalloc((nslots * 0x48 + 0x1F) & ~0x1F);
    if (axdriver_voices == NULL) {
        return 0;
    }
    initVidMask();
    initVoices(&i, nslots);
    axdriver_slot_count = pstNum;
    HSD_SynthInit(aram, pstNum, pstBufNum);
    HSD_SynthSFXSetDriverMasterClockCallback(AXDriverCallback);
    HSD_SynthSFXSetDriverInactivatedCallback(AXDriverKillCallback);
    HSD_SynthSFXSetDriverPauseCallback(AXDriverPauseCallback);
    axfxallocsize = 0;
    axdriver_axfx_heap = 0;
    axfxmaxsize = 0;
    AXDriverSetupAux(0, 0, 0);
    axfxallocsize = 0;
    axdriver_axfx_heap = 0;
    axfxmaxsize = 0;
    AXDriverSetupAux(1, 0, 0);
    AXFXSetHooks(AXDriverAlloc, AXDriverFree);
    return 1;
}

u32 axdriver_GetHardwareVoiceCount(void) {
    return axdriver_hw_voice_count;
}

s32 axdriver_GetSoftwareVoiceCount(void) {
    return axdriver_sw_voice_count;
}

s32 HSD_AudioPStreamPauseCh(s32 idx)
{
    s32 level;
    HSD_SM* n;
    HSD_SM* v;
    s32 masked;
    s32 l2;
    s32 id;

    if (idx < 0 || idx > 0x3f) {
        return 0;
    }
    level = (s32)OSDisableInterrupts();
    for (n = axdriver_active_voices; n != NULL; n = n->next) {
        if ((n->flags & 0xC0000000) != 0 && n->channel == idx) {
            id = n->id;
            masked = id & axdriver_vid_mask;
            if (id >= 0 && masked <= axdriver_voice_max) {
                l2 = (s32)OSDisableInterrupts();
                v = &axdriver_voices[masked];
                if (v->id != id || (v->flags & 0xC0000000) == 0) {
                    OSRestoreInterrupts(l2);
                } else {
                    if (v->pid != -1) {
                        HSD_SynthSFXPause(v->pid);
                    } else {
                        if ((v->flags & 0xC0000000) != 0x40000000) {
                            __assert("axdriver.c", 0xb4c, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
                        }
                        v->flags |= 0x20000000;
                    }
                    OSRestoreInterrupts(l2);
                }
            }
        }
    }
    axdriver_paused_channels |= 1 << idx;
    OSRestoreInterrupts(level);
    return 1;
}

s32 axdriver_PauseAllVoices(void)
{
    s32 level;
    HSD_SM* n;
    u32 i;
    HSD_SM* p;
    s32 masked;
    s32 l2;
    s32 id;

    level = (s32)OSDisableInterrupts();
    for (n = axdriver_active_voices; n != NULL; n = n->next) {
        if ((n->flags & 0xC0000000) != 0) {
            id = n->id;
            masked = id & axdriver_vid_mask;
            if (id >= 0 && masked <= axdriver_voice_max) {
                l2 = (s32)OSDisableInterrupts();
                p = (HSD_SM*)&axdriver_voices[masked];
                if (p->id != id || (p->flags & 0xC0000000) == 0) {
                    OSRestoreInterrupts(l2);
                } else {
                    if (p->pid != -1) {
                        HSD_SynthSFXPause(p->pid);
                    } else {
                        if ((p->flags & 0xC0000000) != 0x40000000) {
                            __assert("axdriver.c", 0xb4c, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
                        }
                        p->flags |= 0x20000000;
                    }
                    OSRestoreInterrupts(l2);
                }
            }
        }
    }
    for (i = 0; i < 0x40; i++) {
        axdriver_paused_channels |= 1 << i;
    }
    OSRestoreInterrupts(level);
    return 1;
}

s32 HSD_AudioPStreamResumeCh(s32 idx)
{
    s32 level;
    HSD_SM* n;
    u32 i;
    HSD_SM* v;
    s32 masked;
    s32 l2;
    s32 id;

    if (idx < 0 || idx > 0x3f) {
        return 0;
    }
    level = (s32)OSDisableInterrupts();
    for (n = axdriver_active_voices; n != NULL; n = n->next) {
        if ((n->flags & 0xC0000000) != 0 && n->channel == idx) {
            id = n->id;
            masked = id & axdriver_vid_mask;
            if (id >= 0 && masked <= axdriver_voice_max) {
                l2 = (s32)OSDisableInterrupts();
                v = &axdriver_voices[masked];
                if (v->id != id || (v->flags & 0xC0000000) == 0) {
                    OSRestoreInterrupts(l2);
                } else {
                    if (v->pid != -1) {
                        HSD_SynthSFXResume(v->pid);
                    } else {
                        if ((v->flags & 0xC0000000) != 0x40000000) {
                            __assert("axdriver.c", 0xbd4, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
                        }
                    }
                    v->flags &= ~0x20000000;
                    OSRestoreInterrupts(l2);
                }
            }
        }
    }
    axdriver_paused_channels &= ~(1 << idx);
    OSRestoreInterrupts(level);
    return 1;
}

s32 axdriver_ResumeAllVoices(void)
{
    s32 level;
    HSD_SM* n;
    u32 i;
    HSD_SM* p;
    s32 masked;
    s32 l2;
    s32 id;

    level = (s32)OSDisableInterrupts();
    for (n = axdriver_active_voices; n != NULL; n = n->next) {
        if ((n->flags & 0xC0000000) != 0) {
            id = n->id;
            masked = id & axdriver_vid_mask;
            if (id >= 0 && masked <= axdriver_voice_max) {
                l2 = (s32)OSDisableInterrupts();
                p = &axdriver_voices[masked];
                if (p->id != id || (p->flags & 0xC0000000) == 0) {
                    OSRestoreInterrupts(l2);
                } else {
                    if (p->pid != -1) {
                        HSD_SynthSFXResume(p->pid);
                    } else {
                        if ((p->flags & 0xC0000000) != 0x40000000) {
                            __assert("axdriver.c", 0xbd4, "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE");
                        }
                    }
                    p->flags &= ~0x20000000;
                    OSRestoreInterrupts(l2);
                }
            }
        }
    }
    for (i = 0; i < 0x40; i++) {
        axdriver_paused_channels &= ~(1 << i);
    }
    OSRestoreInterrupts(level);
    return 1;
}

static s32 axdriver_PlayFileInSlot(char* path, u8 vol, u32 pan, u8 span, s16 cents, u8 a5, u8 a6, u32 channel, s32 slot, u32 rear)
{
    s32 entry;
    f32 sa;
    f32 s1a;
    f32 sb;
    f32 s1b;

    entry = DVDConvertPathToEntrynum(path);
    if (slot < 1 || slot > axdriver_slot_count) {
        return 0;
    }
    if (entry == -1) {
        return 0;
    }
    if (axdriver_slot_pid_table[slot] != -1) {
        HSD_SynthSFXKeyOff(axdriver_slot_pid_table[slot]);
    }
    sa = sqrtf(a5);
    s1a = sqrtf(1.0f - a5);
    sb = s1a * sqrtf(a6);
    s1b = sqrtf(1.0f - a6);
    axdriver_slot_pid_table[slot] = HSD_SynthPStreamStart(entry, 0xFF, 0, vol, 0, 0x7F, (u8)pan, 0, 1.0f,
                                   pow(2.0, (f32)cents / 1200.0f), s1a * s1b, sa, sb,
                                   span, channel, rear);
    if (axdriver_slot_pid_table[slot] == -1) {
        return 0;
    }
    return slot;
}

/* returns axdriver_PlayFileInSlot's result: the lbaudio callers test it == 1 */
s32 axdriver_PlayFileInSlotDefault(char* path, u8 vol, s32 a, s32 b) {
    return axdriver_PlayFileInSlot(path, vol, 0x7f, 0, 0, 0, 0, a, b, 0);
}

void axdriver_StopSlot(s32 i) {
    if (i < 1 || i > axdriver_slot_count) return;
    if (axdriver_slot_pid_table[i] != -1) {
        HSD_SynthSFXKeyOff(axdriver_slot_pid_table[i]);
        axdriver_slot_pid_table[i] = -1;
    }
}

s32 axdriver_SetSlotVolumeRamp(u8 val, u16 a, s32 idx) {
    if (idx < 1 || idx > axdriver_slot_count) {
        return 0;
    }
    if (val > 0xFF) {
        val = 0xFF;
    }
    HSD_SynthSFXSetVolumeFade(axdriver_slot_pid_table[idx], val, a, 1, 0);
    return 1;
}

s32 fn_axdriver_SetStreamMasterVolume(u8 a, s32 b) {
    HSD_SynthSFXUpdateAllVolume(a, b, 0x3f, 0);
    return 1;
}

s32 axdriver_PauseSlot(s32 i) {
    if (i < 1 || i > axdriver_slot_count) return 0;
    HSD_SynthSFXPause(axdriver_slot_pid_table[i]);
    return 1;
}

s32 axdriver_PauseAllSlots(void) {
    s32* p = &axdriver_slot_pid_table[1];
    s32 i;
    for (i = 1; i <= axdriver_slot_count; i++) {
        if (i >= 1 && i <= axdriver_slot_count) {
            HSD_SynthSFXPause(*p);
        }
        p++;
    }
    return 1;
}

s32 axdriver_ResumeSlot(s32 i) {
    if (i < 1 || i > axdriver_slot_count) return 0;
    HSD_SynthSFXResume(axdriver_slot_pid_table[i]);
    return 1;
}

s32 axdriver_ResumeAllSlots(void) {
    s32* p = &axdriver_slot_pid_table[1];
    s32 i;
    for (i = 1; i <= axdriver_slot_count; i++) {
        if (i >= 1 && i <= axdriver_slot_count) {
            HSD_SynthSFXResume(*p);
        }
        p++;
    }
    return 1;
}

static inline s32 sm_streampitch(s32 i, s16 pitch)
{
    if (i < 1 || i > axdriver_slot_count) {
        return 0;
    }
    HSD_SynthSFXSetPitchRatio(axdriver_slot_pid_table[i], 1, pow(2.0, (f32)MAX(-0x2A30, MIN(pitch, 0x960)) / 1200.0f));
    return 1;
}

s32 axdriver_SetAllSlotPitch(s16 pitch)
{
    s32 i;

    for (i = 1; i <= axdriver_slot_count; i++) {
        sm_streampitch(i, pitch);
    }
    return 1;
}

s32 axdriver_slot_pid_table[6] = {0, -1, -1, -1, -1, 0};

s32 axdriver_IsSlotPlaying(s32 i) {
    s32 v = axdriver_slot_pid_table[i];
    if (v == -1) return 0;
    return HSD_SynthSFXCheck(v) != -1;
}

