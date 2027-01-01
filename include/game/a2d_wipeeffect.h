#ifndef _GAME_A2D_WIPEEFFECT_H_
#define _GAME_A2D_WIPEEFFECT_H_

/*
 * EffectMapFade : ObjCollect<EffectMapFade> (RTTI: __vt__13EffectMapFade 804BF260, slot 0
 * the dtor __dt__13EffectMapFadeFv; no other base). Its ctor __ct__13EffectMapFadeFv sits in
 * refs/kar_wj's a2d_wipeeffect.cpp range (8037E3CC..8037FFD0). Owners embed it by value (KurakkoMgr::Kurakko x184).
 * Layout from that ctor: ObjCollect level (link), own vtable, timer 0, duration 0, hold 0 (byte); the colours from its
 * update EffectMapFade_Update (colour = startColor * t + endColor * (1 - t), t = timer / duration, timer counting down) and the
 * screen fill EffectMapFadeContainer::DrawAll (averages the colour of every active fade: timer != 0 or hold set); 0x24 (the Kurakko ctor's next member,
 * a2d_kurakko.cpp, is at fade + 0x24).
 *
 * EffectLantern : ObjCollect<EffectLantern> (RTTI 804BD6FC, 8 slots, the dtor __dt__13EffectLanternFv first): its ctor
 * EffectLantern::EffectLantern is in the same a2d_wipeeffect.cpp range. Layout from that ctor: ObjCollect level (link),
 * own vtable, xC 0, x10 the model jobj (EffectLantern_SetModel loads it from the EffectLanternContainer's archive root;
 * the dtor HSD_JObjUnref's it), x14 the ctor argument, x18..x24 0; 0x28 (KirbyWork embeds one as lantern at 0xACC, the
 * next member is loupe).
 */

#include "game/singleton.h"
#include "types.h"
#include "dolphin/gxcolor.h"
#include "game/objcollect.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"

struct DynamicModelDesc;   /* sctypes.h: an a2d "_model_set" (FL_JObj_AddModelSetAnim's "modelset") */
struct SceneDesc;          /* mnglobal.h: a "_scene_data" (GameEffect_LoadAssets' "scenedesc") */
struct HSD_Joint;

extern "C" {

/* functions defined in the a2d files of this header's classes */
void WipeEffect_DrawLetterbox(s32 arg0, s32 arg1);
}

extern "C++" {
struct EffectMapFade;
struct EffectMapFade : ObjCollect<EffectMapFade> {
    EffectMapFade();        /* EffectMapFade::EffectMapFade */
    u32 timer;              /* 0x0C ctor 0; frames left (the update EffectMapFade_Update counts it down; the starter sets it to duration) */
    u32 duration;           /* 0x10 ctor 0; the fade's length in frames (EffectMapFade_Update: t = timer / duration) */
    u8 hold;                /* 0x14 ctor 0; nonzero keeps the fade (at endColor) after timer reaches 0; the screen fill
                             * EffectMapFadeContainer::DrawAll counts a fade with timer or hold set */
    GXColor startColor;     /* 0x15 the colour while timer == duration */
    GXColor endColor;       /* 0x19 the colour once timer reaches 0 */
    GXColor color;          /* 0x1D the current colour (EffectMapFade_Update) */
};                          /* 0x24 */
typedef struct EffectMapFade EffectMapFade;
}


extern "C++" {
struct EffectLantern;
struct EffectLantern : ObjCollect<EffectLantern> {
    struct DynamicModelDesc* anim; /* 0x0C ctor 0; the container's model, kept by EffectLantern_SetModel (FL_JObj_AddModelSetAnim's
                               animation set; anim->joint the joint desc) */
    struct HSD_JObj* jobj;  /* 0x10 the lantern model (EffectLantern_SetModel) */
    Vec3* pos;              /* 0x14 ctor argument (the Kirby's position, a2d_kirbyoperate.cpp); EffectLantern_UpdateModel puts the model there */
    s32 time;               /* 0x18 ctor 0; frames left (KirbyLantern sets it from ItemInfoLantern.time), counted down by
                               EffectLantern_Update (reaching 0 clears time..state); EffectLanternContainer::RenderImage darkens the screen while nonzero */
    s32 var_active;                /* 0x1C ctor 0; KirbyLantern sets it to the same time; nonzero: EffectLantern_Update animates and
                               places the model, EffectLanternContainer::RenderImage draws it */
    u32 timer;              /* 0x20 ctor 0; the state's frame counter (counted down; t = timer / 60 in states 1 and 3) */
    s32 state;              /* 0x24 ctor 0; 0 off, 1 fading in (KirbyLantern: timer 60), 2 held until time <= 60,
                               3 fading out (timer from 60) */
    EffectLantern(Vec3* pos);
    ~EffectLantern();
};                          /* 0x28 */
typedef struct EffectLantern EffectLantern;
}


/*
 * EffectLanternContainer : Singleton<EffectLanternContainer> (RTTI 805DBD88; dtor __dt__22EffectLanternContainerFv
 * EffectLanternContainer::~EffectLanternContainer): GameEffect's lantern (+0x64, a2d_gameeffect.h). Layout from its inline ctor in GameEffect::GameEffect
 * (a2d_game_effect.cpp: x4 FL_ImageAlloc(&image, 0x294, 0x1E0, 4), x20 the ctor argument, x24 FL_CObjCreateOrtho(0x280, 0x1E0)),
 * EffectLantern::EffectLantern (x1C) and the draws EffectLanternContainer::RenderImage / EffectLanternContainer::Draw (a2d_wipeeffect.cpp range).
 */
struct HSD_CObj;
extern "C++" {
struct EffectLanternContainer : Singleton<EffectLanternContainer> {
    HSD_ImageDesc image;    /* 0x04 FL_ImageAlloc(.., 0x294, 0x1E0, 4); EffectLanternContainer::RenderImage copies the EFB into it, EffectLanternContainer::Draw
                               draws it */
    struct DynamicModelDesc* anim; /* 0x1C the lantern model, "a2dEF_CM00_TopN_model_set" (EffectLantern::EffectLantern hands it to EffectLantern_SetModel) */
    struct HSD_CObj* cobj;  /* 0x20 GameEffect's ctor argument; the lanterns face it (EffectLantern_Update) and are drawn with it */
    struct HSD_CObj* orthoCObj; /* 0x24 FL_CObjCreateOrtho(0x280, 0x1E0): the 640 x 480 orthographic CObj; EffectLanternContainer::Draw draws the image through it */
    u8 darkening;           /* 0x28 EffectLanternContainer::RenderImage clears it and sets it while any lantern has time left; it then darkens the
                             * screen and copies the EFB into image, and EffectLanternContainer::Draw draws image only while it is set */
    EffectLanternContainer(struct HSD_CObj* cobj);   /* a2d_game_effect.cpp defines these inline (GameEffect's functions expand them) */
    void setModel(struct DynamicModelDesc* model);  /* for the lanterns to come and the ones that are there */
    void update();
    ~EffectLanternContainer();
    void RenderImage();
    void Draw();
};   /* 0x2C */
}

/* a2d_wipeeffect.cpp's EffectLantern / EffectLanternContainer functions */
extern "C" {
void EffectLantern_SetModel(EffectLantern* s, struct DynamicModelDesc* anim);
void EffectLantern_UpdateModel(EffectLantern* lantern, struct HSD_CObj* cobj);
void EffectLantern_Update(EffectLantern* p, struct HSD_CObj* cobj);
void EffectLanternContainer_DrawQuad(GXColor c, s32 doColor, s32 doAlpha, s32 useTex, f32 y0, f32 y1, f32 x0, f32 x1, f32 z);
}

/*
 * WipeEffect : ObjCollect<WipeEffect> (RTTI: __vt__10WipeEffect 804BE188, slot 0 the dtor
 * __dt__10WipeEffectFv; no other base). The game object embeds one (a2d_gameobj.h's wipe, 0x14). Layout
 * from its inline ctor in GameModeOperate_Component's ctor (a2d_gamemodeoperate.cpp: ObjCollect level (link), own vtable, xC 0) and its reader
 * WipeEffectContainer_Update: the first effect with request set starts the container's wipe animation of kind x10; when that animation ends
 * (or none is set) every effect's request is cleared.
 *
 * WipeEffectContainer : Singleton<WipeEffectContainer> (RTTI 804BD12C; dtor __dt__19WipeEffectContainerFv):
 * GameEffect's wipe (+0x60, a2d_gameeffect.h). Layout from its inline ctor in GameEffect::GameEffect (a2d_game_effect.cpp:
 * x4..x10 0, x14 FL_CObjCreateOrtho(0x280, 0x1E0), x18 0, x1C 0); its methods WipeEffectContainer_LoadModel..WipeEffectContainer_Draw sit in refs/kar_wj's
 * a2d_wipeeffect.cpp range. GameEffect_LoadAssets loads its model: x4 the archive's sections ([0] the model, whose [0] is the
 * joint desc; [1] the camera desc; [2] the lights), the jobj (WipeEffectContainer_LoadModel, assert "jobj_"), the cobj and the lobj.
 */

extern "C++" {
struct WipeEffect;
struct WipeEffect : ObjCollect<WipeEffect> {
    u8 request;             /* 0x0C ctor 0; set (with kind) by WipeEffect_Request: start the wipe of this kind (WipeEffectContainer_Update clears it
                             * again once the wipe has ended) */
    s32 kind;               /* 0x10 the container's animation kind (FL_JObj_AddModelSetAnim's index) */
    WipeEffect() { request = 0; }   /* the game object's ctor expands it (GameModeOperate_Component::GameModeOperate_Component) */
    ~WipeEffect();
};                          /* 0x14 */
typedef struct WipeEffect WipeEffect;
}

struct HSD_CObj;
struct HSD_LObj;
extern "C++" {
struct WipeEffectContainer : Singleton<WipeEffectContainer> {
    struct SceneDesc* scene; /* 0x04 ctor 0; "a2dEF_CM01_scene_data" (GameEffect_LoadAssets): models[0] the model, cameras, lights */
    struct HSD_CObj* cobj;  /* 0x08 ctor 0; GameEffect_LoadAssets loads it from section [1]; WipeEffectContainer_Draw draws the jobj with it */
    struct HSD_LObj* lobj;  /* 0x0C ctor 0; from section [2] (GameEffect_LoadAssets) */
    struct HSD_JObj* jobj_;  /* 0x10 ctor 0; the model (WipeEffectContainer_LoadModel, assert "jobj_") */
    void* orthoCObj;        /* 0x14 FL_CObjCreateOrtho(0x280, 0x1E0): the 640 x 480 orthographic CObj; WipeEffectContainer_DrawLetterbox draws the black bars through it */
    u8 playing;             /* 0x18 ctor 0; set while the wipe animation runs (WipeEffectContainer_Update), WipeEffectContainer_Draw draws then */
    s32 kind;               /* 0x1C ctor 0; the animation kind playing (WipeEffect::kind) */
    WipeEffectContainer();   /* a2d_game_effect.cpp defines these inline (GameEffect's functions expand them) */
    void setScene(struct SceneDesc* desc);
    ~WipeEffectContainer();
};      /* 0x20 */
}

extern "C" {
void WipeEffect_Request(WipeEffect* p, s32 x);   /* starts wipe kind x */
s32 WipeEffect_GetEndFrame(WipeEffect* self);  /* FL_JObj_GetMaxAObjEndFrame over the container's jobj (the wipe animation's length); self is unused, but the
                                     * caller (Update__12GameModeRaceFv) passes the game object's wipe (lwz + addi r3) */
void WipeEffectContainer_SetAnim(WipeEffectContainer* self, struct DynamicModelDesc* anim, s32 kind);
void WipeEffectContainer_Draw(WipeEffectContainer* s);  /* definer prototype */
void WipeEffectContainer_DrawLetterbox(WipeEffectContainer* self);
void WipeEffectContainer_LoadModel(WipeEffectContainer* s, struct HSD_Joint* desc);
void EffectMapFade_Update(EffectMapFade* self);
void WipeEffectContainer_Update(struct WipeEffectContainer* self);
}

#endif
