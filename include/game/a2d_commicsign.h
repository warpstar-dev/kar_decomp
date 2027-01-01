#ifndef _GAME_A2D_COMMICSIGN_H_
#define _GAME_A2D_COMMICSIGN_H_

/*
 * The comic sign (漫符, the "!" / lever-mash marks over a Kirby). File name from the DOL: the CommicSign ctor's
 * joint-load assert names "a2d_commicsign.h" (line 0x48), so the ctor and its inline helpers lived in this header.
 *   CommicSignInfo                                   the tuning block (0x20): a2d_commicsign.cpp's `static CommicSignInfo
 *                                                    infoDesc` (0x804F40A0), named by the "static CommicSignInfo
 *                                                    infoDesc = {" line its dumper CommicSignInfo_Print prints; the members from
 *                                                    that dumper's and the debug menu's (GameMenu::Manpu::Manpu,
 *                                                    "漫符設定") field labels
 *   CommicSign : ObjCollect<CommicSign>              (RTTI 805D7640; vtable __vt__10CommicSign 804BD7DC, the ObjCollect
 *                                                    part's ObjCollect<CommicSign>::__vt 804BD7B4) one sign; every
 *                                                    Kirby has one at KirbyWork+0xBB4
 *   CommicSignContainer : Singleton<CommicSignContainer> (RTTI 805D787C; vtable 804BCFBC; 0xC) the shared sign model
 *                                                    (built inline by GameEffect::GameEffect: x4 = 0)
 * Layout of CommicSign from its ctor (the ObjCollect level, own vtable, xC / x10 0, x2C the
 * argument, the model loaded from the container's x4 (assert "jobj_") and hidden, then the hide state: x14 0, x18 2,
 * x1C..x24 0.0f, x28 0), CommicSign_Show (CommicSign_Show: kind -> x18, time -> x28, x14 = 1, the kind's animation via
 * FL_JObj_AddModelSetAnim(jobj, xC, kind)), CommicSign_Update (the per-frame update: places the jobj at the player's screen position
 * with the kind's scale / offset, counts x28 down and hides at 0) and the dtor __dt__10CommicSignFv.
 */

#include "types.h"
#include "game/objcollect.h"

struct DynamicModelDesc;   /* sctypes.h */

/* CommicSignInfo: labels from the debug menu (無効[1]／有効[0]設定, 表示スケール(驚き), 表示Ｘ / Ｙオフセット(驚き)[dot],
 * 表示時間(驚き)[f], 表示スケール / Ｘ / Ｙオフセット（レバガチャ）); kind 0 is the surprise sign, kind 1 the lever-mash one. */
typedef struct CommicSignInfo {
    f32 disable;            /* 0x00 1 = off */
    f32 surpriseScale;      /* 0x04 */
    f32 surpriseOffsetX;    /* 0x08 [dot] */
    f32 surpriseOffsetY;    /* 0x0C [dot] */
    f32 surpriseTime;       /* 0x10 [frames] Show's default time for kind 0 */
    f32 mashScale;          /* 0x14 */
    f32 mashOffsetX;        /* 0x18 [dot] */
    f32 mashOffsetY;        /* 0x1C [dot] */
} CommicSignInfo;           /* 0x20 */

extern "C" {
CommicSignInfo* CommicSign_GetParam(void);              /* &infoDesc */
}

#include "game/singleton.h"
extern "C++" {
struct CommicSignContainer : Singleton<CommicSignContainer> {
    struct DynamicModelDesc* model; /* 0x04 the sign model, models[0] of "a2dEF_CM03_scene_data" (CommicSign::anim) */
    struct HSD_CObj* cobj;              /* 0x08: HSD_CObjLoadDesc of the sign scene's camera (GameEffect_LoadAssets), made current to draw the signs; unref'd by the dtor */
    CommicSignContainer();   /* a2d_game_effect.cpp defines these inline (GameEffect's functions expand them) */
    void setScene(struct SceneDesc* desc);
    void update();
    void draw();             /* the signs that show, through cobj */
    ~CommicSignContainer();
};                          /* 0x0C */

struct CommicSign;
struct CommicSign : ObjCollect<CommicSign> {
    struct DynamicModelDesc* anim; /* 0x0C the container's model (FL_JObj_AddModelSetAnim's animation set) */
    struct HSD_JObj* jobj_;  /* 0x10 */
    u8 visible;             /* 0x14 Show sets 1, the hide clears it */
    s32 kind;               /* 0x18 0 surprise, 1 lever mash, 2 none */
    f32 x1C;                /* 0x1C the hide clears x1C..x24 */
    f32 x20;
    f32 x24;
    u32 time;               /* 0x28 frames left (0 = until hidden) */
    s32 player;             /* 0x2C ctor argument: the KirbyMgr players[] index */
    CommicSign(s32 player);
    ~CommicSign();
};                          /* 0x30 */
}

extern "C" {
void CommicSign_Show(struct CommicSign* sign, s32 kind, u32 time);  /* time -1 with kind 0: CommicSignInfo::surpriseTime */
void CommicSign_Update(CommicSign* sign);                    /* the per-frame update (every ObjCollect<CommicSign>) */
void CommicSignInfo_Print(CommicSignInfo* info);                /* prints the values as "static CommicSignInfo infoDesc = {..}" */
}

#endif
