#ifndef _GAME_A2D_MODELEFFECT_H_
#define _GAME_A2D_MODELEFFECT_H_

/*
 * a2d_modeleffect.h (the file name is the assert string String__a2d_modeleffect_h "a2d_modeleffect.h" of the inline model
 * setup, line 0x24, expanded in ModelEffect(DynamicModelDesc*) / ModelEffect(s32) and ModelEffectRipple::SetModel).
 *
 * ModelEffect : ObjCollect<ModelEffect> (RTTI: __vt__11ModelEffect 804BDDD8; slot 0 the dtor __dt__11ModelEffectFv,
 * slots 1..7 ObjCollect<ModelEffect>'s, slot 8 ModelEffect::Update (animate; hides the model and clears `active` when
 * its animation ends), slot 9 ModelEffect::Draw (display, 3 passes)). One loaded joint tree played as an effect. Layout
 * from ModelEffect() (__ct__11ModelEffectFv) / ModelEffect(DynamicModelDesc* model) (ModelEffect::ModelEffect) /
 * ModelEffect(s32 idx) (ModelEffect::ModelEffect): ObjCollect level, own vtable, jobj = NULL, active = 0; 0x14
 * (__construct_array / __destroy_arr(.., 0x14, 6) in ModelEffectRipple). Owners embed it by value (MissileMgr::Missile,
 * BG0000::Bomb, EffectRun.model).
 *
 * ModelEffectRipple : ObjCollect<ModelEffectRipple> (RTTI __vt__17ModelEffectRipple 804BDD58; dtor ModelEffectRipple::~ModelEffectRipple):
 * six ModelEffects fired one after another (ModelEffectRipple::Update). Layout from its ctor __ct__17ModelEffectRippleFv
 * (ModelEffectRipple::ModelEffectRipple) and ModelEffectRipple::Update; 0xBC (EffectRun's next member at +0xBC).
 */

#include "game/singleton.h"
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/objcollect.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_jobj.h"

struct HSD_JObj;
struct DynamicModelDesc;   /* sctypes.h */
struct ModelEffect;

/* ModelEffectContainer : Singleton<ModelEffectContainer> (vtable 804BD1E8, 1 slots; 0x14, GameEffect::modelEffects; its
 * inline ctor in GameEffect::GameEffect zeroes models, its dtor is __dt__20ModelEffectContainerFv) */
extern "C++" {
struct ModelEffectContainer : Singleton<ModelEffectContainer> {
    struct DynamicModelDesc* models[4]; /* 0x04 the table ModelEffect(s32 idx) indexes; GameEffect_LoadAssets fills
                             * [1] the course's "a2dEF_B500_TopN_model_set" (the ModelEffectRipples are built from it),
                             * [2] the course's "a2dEF_B501_TopN_model_set", [3] models[0] of the common "a2dEF_CM04_scene_data" */
    ModelEffectContainer();   /* a2d_game_effect.cpp defines these inline (GameEffect's functions expand them) */
    void updateRipples();
    ~ModelEffectContainer();
};     /* 0x14 */
}

extern "C" {
/* the C-symbol ctors: from the model desc `model` (its joint loaded, its anims bound by FL_JObj_AddModelSetAnim; NULL: no model), or from entry
 * `idx` of ModelEffectContainer's model table */
}

extern "C++" {
struct ModelEffect;
struct ModelEffectRipple;
struct ModelEffect : ObjCollect<ModelEffect> {
    struct HSD_JObj* jobj_;      /* 0x0C the loaded model (HSD_JObjLoadJoint), unref'd by the dtor */
    u8 active;                  /* 0x10 1 while its animation plays */
    ModelEffect();              /* ModelEffect::ModelEffect */
    ModelEffect(struct DynamicModelDesc* model); /* ModelEffect::ModelEffect */
    ModelEffect(s32 idx);       /* ModelEffect::ModelEffect */
    virtual void Update()    /* 8 */
    {
        if (active) {
            HSD_JObjAnimAll(jobj_);
            if (FL_JObj_IsAllAObjFinished(jobj_)) {
                HSD_JObjSetFlagsAll(jobj_, 0x10);
                active = 0;
            }
        }
    }
    virtual void Draw()      /* 9 */
    {
        if (active) {
            HSD_JObjDispAll(jobj_, 0, 1, 0);
            HSD_JObjDispAll(jobj_, 0, 4, 0);
            HSD_JObjDispAll(jobj_, 0, 2, 0);
        }
    }
    ~ModelEffect();
};                              /* 0x14 */

struct ModelEffectRipple : ObjCollect<ModelEffectRipple> {
    ModelEffect items[6];       /* 0x0C */
    u8 flags[6];                /* 0x84 cleared by the ctor's reset */
    u8 pad8A[2];
    s32 next;                   /* 0x8C the item fired next (wraps at 6) */
    f32 rate;                   /* 0x90 items per frame / 0.0625 (ctor 1.0f) */
    f32 animRate;               /* 0x94 the fired item's AObj rate (ctor 1.0f) */
    f32 count;                  /* 0x98 fire accumulator (ctor 0.0f) */
    u8 active;                  /* 0x9C */
    u8 pad9D[3];
    Vec3 pos;                   /* 0xA0 copied into the fired item's translation */
    u8 padAC[0xB8 - 0xAC];
    struct DynamicModelDesc* model; /* 0xB8 the model desc the items were loaded from (ModelEffectRipple::SetModel) */
    void reset();               /* hides the fired items (inline in the ctor's TU) */
    ModelEffectRipple();
    ~ModelEffectRipple();
    /* the ripple's model setup (the ctor's call; loads `d`'s joint into each item, a2d_modeleffect.h line 0x24) */
    void SetModel(struct DynamicModelDesc* d);
    void Update();
};                              /* 0xBC */
typedef struct ModelEffect ModelEffect;
typedef struct ModelEffectRipple ModelEffectRipple;
}

#endif
