#ifndef _GAME_A2D_KURAKKO_H_
#define _GAME_A2D_KURAKKO_H_

/*
 * KurakkoMgr::Kurakko : ObjCollect<KurakkoMgr::Kurakko> (RTTI 804BF288; no other base): the kurakko (the bird that
 * grabs a Kirby). Its ctor __ct__Q210KurakkoMgr7KurakkoFP11KirbyHandle and the copy ctor KurakkoMgr::Kurakko::Kurakko
 * open refs/kar_wj's a2d_kurakko.cpp range (8036DBF8..803789C4); they store __vt__Q210KurakkoMgr7Kurakko after the
 * ObjCollect level, and the dtor __dt__Q210KurakkoMgr7KurakkoFv unwinds the same members. Layout from those ctors and
 * the per-frame functions of a2d_kurakko.cpp (KurakkoMgr_Kurakko_Init init, KurakkoMgr_Kurakko_StartRise /
 * KurakkoMgr_Kurakko_SetupRisePath rise path, KurakkoMgr_Kurakko_UpdateEye eye steer, KurakkoMgr_Kurakko_Update the
 * state machine); KurakkoMgr's step KurakkoMgr_Update / draw KurakkoMgr_Draw / remove_if walk the list of them,
 * KurakkoMgr_Add (called by KirbyClacco::KirbyClacco) builds one on the stack and copies it into the list.
 */

#include "types.h"
#include "game/a2d_effector.h"   /* EffectorElec, EffectHandle, FL_JObj, AudienceHandle */
#include "game/a2d_wipeeffect.h" /* EffectMapFade */
#include "game/a2d_sound.h"      /* SoundHandle */


extern "C++" {
struct KurakkoMgr::Kurakko : ObjCollect<KurakkoMgr::Kurakko> {
    Vec3 path[10];              /* 0x00C: path[0] = the model position when a move starts; KurakkoMgr_Kurakko_SetupRisePath builds the rise
                                 * path from it to the hover points over center, walked as a spline (splGetBSplinePoint) */
    KirbyHandle* owner;         /* 0x084: the kirby that released it (ctor argument; its GetPos position is the start
                                 * point in KurakkoMgr_Kurakko_Init; the target search skips it) */
    KirbyHandle* target;        /* 0x088: the kirby it flies to (nearest other KirbyHandle; NULL at start) */
    FL_JObj model;              /* 0x08C: built from the KurakkoMgr archive root (KurakkoMgr::data) */
    struct HSD_JObj* sparkTopJobj_; /* 0x098: "KAMINARI_TRANS_NULL*" (name: the ctor's assert expression, a2d_kurakko.cpp
                                 * line 0x2E); aimed at the target in the thunder state */
    struct HSD_JObj* eyeJobj_;  /* 0x09C: "EYE_TRANS_NULL*" (name: the ctor's assert expression, line 0x2F) */
    s32 state;                  /* 0x0A0: 0 rise, 1 wait for the anim, 2 fly to target, 3 wait / track, 4 thunder
                                 * (AC_OB12_KAMINARI_LOOP), 5 leave (KurakkoMgr_Kurakko_Update's switch); the copy ctor copies it */
    Vec3 eye_pos;               /* 0x0A4: eyeJobj_'s translate, turned toward the target (KurakkoMgr_Kurakko_UpdateEye) */
    Vec3 eye_home;              /* 0x0B0: eyeJobj_'s translate at init (the steer blends toward it) */
    f32 eye_weight;             /* 0x0BC: the eye steer weight, 0..1 (KurakkoMgr_Kurakko_UpdateEye) */
    Vec3 billboard_rot;         /* 0x0C0: rotation input of FL_CalcBillboardAngles (x = clacco.billboardOfsX) */
    bool finished;              /* 0x0CC: ctor 0; set when the leave timer runs out (KurakkoMgr's remove_if predicate
                                 * IsFinished returns it) */
    u32 timer;                  /* 0x0D0: ctor 0; the state timer (frames left) */
    u32 attack_count;           /* 0x0D4: thunder attacks so far, against clacco.attackMax (KurakkoMgr_Kurakko_Update case 4) */
    u32 frame;                  /* 0x0D8: frames since init (GameCameraStd::followBlend falls from 1 to 0 over the first 120) */
    Vec3 center;                /* 0x0DC: the course box centre (KurakkoMgr_Kurakko_Init, Route + 0x30); .z clamped to claccoZLimit */
    f32 radius;                 /* 0x0E8: half the course box's xz diagonal (KurakkoMgr_Kurakko_Init) */
    EffectHandle effect;        /* 0x0EC */
    EffectorElec elec;          /* 0x138 */
    EffectMapFade fade;         /* 0x184: the screen flash (KurakkoMgr_Kurakko_Update starts it on entering states 1 and 5) */
    s32 var_fadeId;                   /* 0x1A8: ColorFade_StartScriptByKey(&var_fadeId, 2, 0) when the thunder state starts (its s32* out) */
    SoundHandle sound;          /* 0x1AC */
    AudienceHandle audience;    /* 0x1E8 */
    Kurakko(KirbyHandle* owner);
    Kurakko(const Kurakko& o);
    bool IsFinished();
    inline virtual Kurakko* GetNext() const; /* +0x28; defined by the file that makes the table */
};                              /* 0x1FC */
}

extern "C" {
/* functions defined in the a2d files of this header's classes */
f32 GameCamera_cos(f32 x);
f32 GameCamera_sin(f32 x);
f32 Stardust_cos(f32 x);
f32 Stardust_sin(f32 x);
void KurakkoMgr_Add(KurakkoMgr* self, KirbyHandle* kirby); /* adds a Kurakko to the list while it has fewer than 4 (called by KirbyClacco::KirbyClacco) */
void endCurrent__10GameCameraFv(void);
struct GameCameraStd;
void KurakkoMgr_Update(KurakkoMgr* self, bool replay);
void KurakkoMgr_Draw(KurakkoMgr* self);
void ChickMgr_Chick_Update(ChickMgr::Chick* k);
void KurakkoMgr_Kurakko_Init(KurakkoMgr::Kurakko* self);
void KurakkoMgr_Kurakko_StartRise(KurakkoMgr::Kurakko* s);
void KurakkoMgr_Kurakko_SetupRisePath(KurakkoMgr::Kurakko* self);
void KurakkoMgr_Kurakko_Update(KurakkoMgr::Kurakko* self, bool replay);

}

#include "game/a2d_nodepool.h"

/* the pools behind the lists of these (each publishes itself in its instance word; game/a2d_nodepool.h) */
NODE_POOL(KurakkoMgr_Pool, KurakkoMgr::Kurakko, 4)

#endif
