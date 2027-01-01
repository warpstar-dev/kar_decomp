#ifndef _GAME_A2D_GAMEEFFECT_H_
#define _GAME_A2D_GAMEEFFECT_H_

/*
 * GameEffect::Memento (vtable __vt__Q210GameEffect7Memento; dtor __dt__Q210GameEffect7MementoFv): the
 * effect files the game object's GameEffect is built from (GameModeOperate::Component::Memento's `effect`, 0x14 bytes
 * from the Memento's ctor). The ctor opens "A2EfCom.dat" into common and the
 * course's effect file into course, then GameEffect_Memento_Init loads each archive's form / ptcl / ref / texg sections
 * ("a2dcommon_*" / "course_*") as a particle bank (psInitDataBank, the bank number from the ptcl data's second u16).
 * C spelling of the nested name (Course_ControlPolicy style). GameEffect itself (C++ only) follows it.
 */

#include "types.h"

struct HSD_Archive;


#include "game/kar_cpp.h"
#include "game/singleton.h"
#include "sysdolphin/baselib/hsdtypes.h"
extern "C++" {
struct HSD_CObj;
struct ModelEffectContainer;
struct PostDrawEffectContainer;
struct WipeEffectContainer;
struct EffectLanternContainer;
struct EffectSlideBlurMgr;
struct EffectMapFadeContainer;
struct CommicSignContainer;
#define GAMEEFFECT_OWNER(T) kar::auto_ptr<T>
/* GameEffect : Singleton<GameEffect> (RTTI: __vt__10GameEffect; dtor __dt__10GameEffectFv GameEffect::~GameEffect): the
 * game object's effect manager (a2d_gameobj.h's gameEffect, 0x78). Layout from its ctor
 * GameEffect::GameEffect (a2d_game_effect.cpp): the containers are the seven it makes, in that order (each
 * class from its vtable). */
struct GameEffect : Singleton<GameEffect> {
    /* 0x00 vt (Singleton<GameEffect>, then __vt__10GameEffect) */
    struct HSD_CObj* cobj;                  /* 0x04 ctor argument 1 (an HSD_CObj*: the game object passes
                                             * its camera's cobj; GameEffect_Draw makes it current) */
    void* orthoCObj;                        /* 0x08 FL_CObjCreateOrtho(0x280, 0x1E0): the 640 x 480 orthographic CObj */
    HSD_ImageDesc var_image;                       /* 0x0C FL_ImageAlloc(.., 0x294, 0x1E0, 4); FL_ImageFree in the dtor */
    HSD_ImageDesc efbImage;                 /* 0x24 the same; the PostDrawEffectContainer keeps its address (its efbImage: the
                                             * EFB copy PostDrawEffect::Draw grabs) */
    HSD_ImageDesc* images[7];               /* 0x3C GameEffect_LoadAssets: the seven image sections GameEffect_GetImageName(i) names, loaded
                                             * from memento->common (assert "image_desc"); GameEffect_GetMaskImage..GameEffect_GetSlideBlurImage return them,
                                             * the slide blur draws images[6] as a texture */
    GAMEEFFECT_OWNER(ModelEffectContainer) modelEffects;       /* 0x58 */
    GAMEEFFECT_OWNER(PostDrawEffectContainer) postDraw;        /* 0x5C (PostDrawEffectContainer_Draw draws its passes) */
    GAMEEFFECT_OWNER(WipeEffectContainer) wipe;                /* 0x60 */
    GAMEEFFECT_OWNER(EffectLanternContainer) lantern;          /* 0x64 */
    GAMEEFFECT_OWNER(EffectSlideBlurMgr) slideBlur;            /* 0x68 */
    GAMEEFFECT_OWNER(EffectMapFadeContainer) mapFade;          /* 0x6C */
    GAMEEFFECT_OWNER(CommicSignContainer) commicSign;          /* 0x70 */
    struct Memento;
    Memento* memento;                       /* 0x74 */
    GameEffect(struct HSD_CObj* cobj, Memento* memento);
    ~GameEffect();
    void UpdateAllEffects();                /* the per-frame update of every effect list */
};                                          /* 0x78 */
struct GameEffect::Memento {
    inline Memento(char* courseFile);
    inline virtual ~Memento();
    struct HSD_Archive* common;     /* 0x04 "A2EfCom.dat" (sections a2dcommon_*) */
    struct HSD_Archive* course;     /* 0x08 the course's effect file (sections course_*) */
    u16 common_bank;                /* 0x0C common's particle bank (GameEffect_Memento_Init) */
    u16 course_bank;                /* 0x0E course's particle bank (GameEffect_Memento_Init) */
    char* courseFileName;                 /* 0x10: the ctor: the course effect file's name */
};                                  /* 0x14 */
typedef GameEffect::Memento GameEffect_Memento;
}

extern "C" {
/* loads common / course as particle banks and sets the particle callbacks */
void GameEffect_Memento_Init(GameEffect_Memento* self);
void GameEffect_ReleaseGenerator(void* self, void* key);
/* GameEffect's display: the ModelEffects and the particle passes through its cobj, then post-draw pass 0 */
void GameEffect_Draw(struct GameEffect* self);
u16 GameEffect_GetBank(struct GameEffect* self, s32 id);
}

#endif
