#ifndef _GAME_A2D_EFFECTRUN_H_
#define _GAME_A2D_EFFECTRUN_H_

/*
 * EffectRun (RTTI "EffectRun", no bases; vtable __vt__9EffectRun 804BDE14, slot 0 the dtor __dt__9EffectRunFv
 * EffectRun::~EffectRun): the effects a running Kirby trails (spray, ripples, its sound). Layout from the inline ctor the Kirby
 * ctor __ct__5KirbyFllllP6ArcHdrUcPC3VecPC3Vecf expands (ModelEffect(2) at x1AC, the Kirby, the player
 * sound handle, the spray; then the reset EffectRun_Reset and EffectRun_Enable) and from the a2d effect-handle functions
 * EffectRun_Update (the x4 hook) .. EffectRun_Disable (a2d_effectrun.cpp). Members past the spray (the vtable pointer) not recovered.
 *
 * SpraySubMgr (no vtable; structural name): a ring of ten EffectHandles fired at a rate. SpraySubMgr_Accumulate adds
 * the frame's share to accum, SpraySubMgr_TakeUnit takes one whole unit off it (1 while one is left), SpraySubMgr_Fire
 * fires the next handle around a direction, SpraySubMgr_Update does all three. Embedded in EffectRun (x208) and
 * EffectOptionRun (x4..x30F). Defined in a2d_effect.h, beside EffectOptionRun.
 */

#include "types.h"
#include "game/a2d_effect.h"        /* EffectHandle */
#include "game/a2d_modeleffect.h"   /* ModelEffect, ModelEffectRipple */
#include "game/a2d_sound.h"         /* SoundHandle */

class KirbyHandle;

typedef struct EffectRun {
    s32 kind;               /* 0x000 the spray effect id; 0x7531 (none) after the reset EffectRun_Reset; 10504 (0x2908, the
                             * ripple kind) on water */
    EffectHandle updateHook; /* 0x004 EffectRun_Enable: hook EffectRun_Update (the per-frame update), hook_arg this; EffectRun_Disable unhooks it */
    EffectHandle splash;    /* 0x050 EffectRun_Update: effect 0x2910 on the Kirby's model joint, once per splashPending */
    EffectHandle x9C;       /* 0x09C */
    u8 splashPending;       /* 0x0E8 reset 0; EffectRun_UpdateKind sets it when the ground kind turns 8 / 9 (CoursePerform ground[] rows
                             * 川 GROUND_NAGARE* / 海 GROUND_SEA*: the water) from another kind; EffectRun_Update fires splash
                             * once the Kirby is down (ground dist < 1) and clears it */
    u8 onWater;             /* 0x0E9 reset 0; EffectRun_Update clears it every frame, EffectRun_UpdateKind sets it again while the ground kind is
                             * 8 / 9 (water); while set (and pushing, down, state kind != 9) EffectRun_Update shows `model` at the Kirby */
    u8 padEA[2];
    s32 xEC;                /* 0x0EC set to 0 by EffectRun_UpdateKind when the spray kind switches to 10504 */
    ModelEffectRipple ripple;   /* 0x0F0 */
    ModelEffect model;      /* 0x1AC ModelEffect(2); EffectRun_Update shows it at the Kirby's position */
    KirbyHandle* kirby;     /* 0x1C0 the owner (EffectRun_Update / EffectRun_PlaySound call its slots) */
    SoundHandle sound;      /* 0x1C4 __ct__11SoundHandleFlUc(kirby->GetPlayer(), 0) */
    s32 soundId;            /* 0x200 reset -1; EffectRun_PlaySound plays it on `sound` */
    f32 soundWait;          /* 0x204 reset 0.0f; EffectRun_PlaySound plays nothing while it is above 0 (counts down
                             * 0.75 a call) and adds 1.0f after each play: the sound's repeat delay */
    SpraySubMgr spray;      /* 0x208 */
    EffectRun(KirbyHandle* k);
#ifdef A2D_KIRBY_CLASS
    virtual ~EffectRun();
#else
    virtual ~EffectRun() {}  /* 0x514 the table pointer, after the members */
#endif
} EffectRun;

extern "C" {
void SpraySubMgr_Accumulate(SpraySubMgr* m, u8 flag, f32 speed);
u8 SpraySubMgr_TakeUnit(SpraySubMgr* m);         /* 1 while a whole unit was taken off accum (a byte: a2d_effectoptionrun.cpp and SpraySubMgr_Update test it with clrlwi) */
/* fire the next handle around -dir (mode 3 at pos, scaled by flag; pos NULL: attached to jobj) */
void SpraySubMgr_Fire(SpraySubMgr* m, s32 kind, const Vec3* pos, const Vec3* dir, struct HSD_JObj* jobj, u8 flag, f32 dist);
/* SpraySubMgr_Accumulate + SpraySubMgr_TakeUnit + SpraySubMgr_Fire: 1 when at least one handle was fired */
u8 SpraySubMgr_Update(SpraySubMgr* m, s32 kind, const Vec3* pos, const Vec3* dir, struct HSD_JObj* jobj, u8 flag, f32 speed, f32 dist);
void EffectRun_Update(EffectHandle* item);  /* the updateHandle's hook: the per-frame update (h->hook_arg is the run) */
void EffectRun_PlaySound(EffectRun* s);     /* play soundId on `sound` (volume from the Kirby's speed) */
void EffectRun_Reset(EffectRun* s);     /* reset the run (kind 0x7531, spray, model and ripple off) */
void EffectRun_Enable(EffectRun* s);     /* hook the per-frame update (EffectRun_Update) */
void EffectRun_Disable(EffectRun* s);     /* unhook it and reset the run */
void EffectRun_UpdateKind(EffectRun* s);     /* pick kind from the Kirby's GetGroundKind() */
void EffectRun_UpdateSound(EffectRun* s);     /* pick soundId from the Kirby's GetGroundKind() */
}

#endif
