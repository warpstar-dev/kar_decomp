#ifndef GAME_LBQUAKE_H
#define GAME_LBQUAKE_H

/* the screen-shake (quake) list behind lbQuakeGlobal (lbQuakeInit..lbQuakeSetSrcPos; one file, lbquake.c, .text
 * 0x8006C798..0x8006E130 with .data "objalloc.h" 0x80499850 and the .sdata2 pool 0x805DEC40..0x805DECB8). Listeners
 * (pool listener_alloc) are created by the camera (camera.c: CmCamera's quake_listener = lbQuakeCreateListener()),
 * which copies its position into LbQuakeListener.pos every frame and, while magnitude > 0, offsets the camera by vol;
 * camFreeCamera frees it (lbQuakeFreeListener). Sources (pool src_alloc) are created by effects / enemies
 * (lbQuakeCreateSrc via lbQuakeCreateJointSrc, efRequest) under a listener or as orphans, and are driven per kind by
 * the proc lbQuakeProc (joint translate * scale, a fixed offset, or lbQuakeUpdateOsc). lbQuakeUpdateListener attenuates
 * the highest-priority source by its distance to the listener. Every load / store width matches the target. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/objalloctypes.h"

typedef struct LbQuakeSrc LbQuakeSrc;
typedef struct LbQuakeListener LbQuakeListener;

/* kind 1's oscillator (LbQuakeSrc.u, stepped by lbQuakeUpdateOsc every frame; lbQuakeProc passes &src->u.osc). phase
 * is in [0, 1) (wraps add / subtract 1.0f); on a wrap the target pair to_x / to_y is re-picked (random direction when
 * var_random_dir) and the previous one kept in from_x / from_y for the blend. */
typedef struct LbQuakeOsc {
    /* 0x00 */ u8 var_square : 1;          /* square wave: t > square_threshold ? 1 : 0 */
    /* 0x00 */ u8 var_random_dir : 1;          /* random direction (HSD_Randf) instead of flipping the sign */
    /* 0x00 */ u8 var_no_x : 1;          /* to_x stays 0 */
    /* 0x00 */ u8 var_no_y : 1;          /* to_y stays 0 */
    /* 0x00 */ u8 rest : 4;
    /* 0x01 */ u8 pad1[3];
    /* 0x04 */ f32 square_threshold; /* the square wave's switch point of t */
    /* 0x08 */ f32 amp;             /* the amplitude (+= amp_vel each frame): the new targets are +-amp (or amp * the random
                                     * direction's sin / cos); the output's z */
    /* 0x0C */ f32 amp_vel;         /* += amp_accel each frame */
    /* 0x10 */ f32 amp_accel;
    /* 0x14 */ f32 rate;            /* the phase step (+= rate_accel each frame) */
    /* 0x18 */ f32 rate_accel;
    /* 0x1C */ f32 phase;           /* t = sin(pi * phase - pi / 2) */
    /* 0x20 */ f32 to_x;            /* the targets the output blends to: x = lerp(from_x, to_x, t) */
    /* 0x24 */ f32 to_y;
    /* 0x28 */ f32 from_x;          /* the previous targets (the sign of from_x / from_y picks the next target's) */
    /* 0x2C */ f32 from_y;
    /* 0x30 */ s32 restart;         /* re-picks the targets on the next step without a wrap, then is cleared (else var_first_swing is) */
    /* 0x34 */ s32 var_first_swing;     /* no 0..1 remap of the sine until the first wrap */
} LbQuakeOsc;

/* 0x78 bytes (src_alloc item size). */
struct LbQuakeSrc {
    /* 0x00 */ LbQuakeSrc* next;    /* LbQuakeGlobal.srcs (every source) */
    /* 0x04 */ LbQuakeSrc* sibling; /* the listener's children, or LbQuakeGlobal.orphans */
    /* 0x08 */ u32 id;              /* listener id << 16 | serial */
    /* 0x0C */ Vec3 pos;            /* unused when no_pos */
    /* 0x18 */ u8 kind;             /* 1: lbQuakeUpdateOsc (u), 2: fixed offset (u.v), 3: joint (u.owner) */
    /* 0x19 */ u8 end_mode;         /* 1: frame >= duration, 2: offset.z < 0.0001, 4: joint gone */
    /* 0x1A */ u16 prio;            /* the highest (latest on ties) wins in lbQuakeUpdateListener */
    /* 0x1C */ u16 frame;           /* ++ every lbQuakeProc */
    /* 0x1E */ u16 duration;
    /* 0x20 */ union {
        struct HSD_GObj* owner; /* kind 3: the model GObj whose JObj (hsd_obj) the shake follows while its AObj plays (efRequest's model effect) */
        Vec3 v; /* kind 2: x, y, |(x, y)| (lbQuakeSetSrcOffset) */
        LbQuakeOsc osc; /* kind 1 */
    } u;
    /* 0x58 */ s32 (*cb)(LbQuakeSrc* src); /* nonzero return ends the source */
    /* 0x5C */ f32 scale_x;         /* lbQuakeSetSrcScale */
    /* 0x60 */ f32 scale_y;
    /* 0x64 */ Vec3 offset;         /* x, y and the length of (x, y) */
    /* 0x70 */ s32 no_vol2;         /* fn_lbQuakeSetNoVol2: vol2 stays zero */
    /* 0x74 */ s32 no_pos;          /* no position: no distance attenuation */
};

struct LbQuakeListener {
    /* 0x00 */ LbQuakeListener* next; /* LbQuakeGlobal.listeners */
    /* 0x04 */ u32 id;
    /* 0x08 */ Vec3 pos;              /* the camera's position */
    /* 0x14 */ LbQuakeSrc* children;
    /* 0x18 */ s32 x18;
    /* 0x1C */ s32 enabled;           /* lbQuakeCreateListener sets 1; 0: lbQuakeUpdateListener clears vol / vol2 / magnitude */
    /* 0x20 */ f32 scale_x;           /* 1.0f at init (lbquake.c); the camera multiplies the shake's x (vol / vol2 .x) by it (camera.c) */
    /* 0x24 */ f32 scale_y;           /* the same for y */
    /* 0x28 */ Vec3 vol;
    /* 0x34 */ Vec3 vol2;
    /* 0x40 */ s32 src_num;           /* sources seen by the last lbQuakeUpdateListener */
    /* 0x44 */ f32 magnitude;         /* vol.z of the winning source */
};

typedef struct LbQuakeGlobal {
    /* 0x00 */ HSD_ObjAllocData src_alloc;      /* 0x78, limit 0x100 */
    /* 0x2C */ HSD_ObjAllocData listener_alloc; /* 0x78, limit 0x20 */
    /* 0x58 */ LbQuakeListener* listeners;
    /* 0x5C */ LbQuakeSrc* srcs;
    /* 0x60 */ LbQuakeSrc* orphans;
    /* 0x64 */ u16 src_serial;                  /* 0 is skipped */
    /* 0x66 */ u16 listener_serial;
} LbQuakeGlobal;

extern LbQuakeGlobal lbQuakeGlobal;

/* The id lookups the module inlines (listener ids are never 0). */
static inline LbQuakeListener* lbQuakeFindListener(u32 id)
{
    LbQuakeListener* p;
    if (id != 0) {
        for (p = lbQuakeGlobal.listeners; p != NULL; p = p->next) {
            if (p->id == id) {
                return p;
            }
        }
    }
    return NULL;
}

static inline LbQuakeSrc* lbQuakeFindSrc(u32 id)
{
    LbQuakeSrc* p;
    for (p = lbQuakeGlobal.srcs; p != NULL; p = p->next) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

void lbQuakeInit(void);
void lbQuakeRemoveSrc(LbQuakeListener* listener, u32 id);
void lbQuakeFreeSrc(u32 id); /* frees source id (looked up under its listener) */
void lbQuakeFreeListener(u32 id);
s32 lbQuakeUpdateOsc(LbQuakeOsc* o, Vec3* out); /* steps kind 1's oscillator, writes the offset */
void lbQuakeUpdateListener(LbQuakeListener* l);
void lbQuakeProc(struct HSD_GObj* gobj);
LbQuakeListener* lbQuakeCreateListener(void);
LbQuakeSrc* lbQuakeCreateSrc(LbQuakeListener* parent, s16 prio, s8 end_mode, s16 duration, Vec3* pos,
                        s32 (*cb)(LbQuakeSrc*), f32 scale_x, f32 scale_y);
s32 lbQuakeCreateJointSrc(LbQuakeListener* parent, s16 prio, s8 end_mode, s16 duration, struct HSD_GObj* owner, Vec3* pos,
                s32 (*cb)(LbQuakeSrc*), f32 scale_x, f32 scale_y); /* kind 3; 0 when owner is NULL */
s32 lbQuakeCreateOffsetSrc(LbQuakeListener* parent, s16 prio, f32 x, f32 y); /* kind 2 */
s32 lbQuakeSetSrcOffset(u32 id, f32 x, f32 y);
void fn_lbQuakeSetNoVol2(u32 id, s32 no_vol2);
void lbQuakeSetSrcScale(u32 id, f32 scale_x, f32 scale_y);
void lbQuakeSetSrcPos(u32 id, Vec3* pos);

#endif
