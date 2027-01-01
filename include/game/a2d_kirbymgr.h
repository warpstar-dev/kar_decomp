#ifndef _GAME_A2D_KIRBYMGR_H_
#define _GAME_A2D_KIRBYMGR_H_

/*
 * KirbyMgr : Singleton<KirbyMgr> (RTTI; vtable __vt__8KirbyMgr 804BE12C): the race-state manager, owner of the Kirbys and of the
 * item, weapon and display managers. Its ctor, KirbyMgr_CreateKirby, _Update and _Draw are in game/a2d_kirbymgr.cpp, the dtor the
 * linker keeps in game/a2d_gamemodeoperate.cpp. The other files reach it through GetKirbyMgr() (game/a2d_kirbylists.h).
 */

#include "types.h"
#include "game/singleton.h"
#include "game/kar_cpp.h"
#include "game/a2d_base.h"      /* EnemyMgr, KirbyEffector and the weapon managers */
#include "game/a2d_itemmgr.h"   /* ItemMgr */
#include "game/a2d_kirby.h"     /* Kirby */
#include "game/a2d_effector.h"  /* ItemBall */
#include "game/a2d_refract.h"   /* KirbyDisplayMgr */
#include "game/a2d_sound.h"     /* SoundHandle */

struct ArcHdr;          /* game/fl_dvd.h */

struct KirbyMgr : Singleton<KirbyMgr> {
    struct RaceInfo* info;          /* ctor argument 4: the race info (game/a2d_raceinfo.h) */
    kar::auto_ptr<Kirby> players[4]; /* per player index: the player's Kirby (KirbyMgr_CreateKirby), NULL when unused */
    ArcHdr* archive;                 /* ctor argument 1: the archive (ItemBall / GrenadeMgr / ChickMgr / KirbyMgr_CreateKirby take it) */
    ArcHdr* texture;                 /* ctor argument 2: the GameModeOperate_Component ctor passes its texture archive (arg->texture) */
    EnemyMgr enemy_mgr;             /* 0x0020 */
    u32 x3DE4;
    ItemMgr item_mgr;               /* 0x3DE8 */
    ItemBall item_ball;             /* 0x3E80 */
    ChickMgr chick_mgr;             /* 0x3F1C */
    GrenadeMgr grenade_mgr;         /* 0x3F38 */
    MineMgr mine_mgr;               /* 0x3F58 */
    EmberMgr ember_mgr;             /* 0x3F74 */
    SmokeMgr smoke_mgr;             /* 0x3F90 */
    MissileMgr missile_mgr;         /* 0x3FA8 */
    KurakkoMgr kurakko_mgr;         /* 0x3FC4 */
    KirbyDisplayMgr display_mgr;    /* 0x3FE4 */
    KirbyEffector effector;         /* 0x4020 */
    u8 startSlot[4];                /* 0x4024 per player: the ctor's body fills it with a shuffled start order (modes 0 / 3 / 4), else 0;
                                     * KirbyMgr_CreateKirby passes it on as the start slot (Route_GetStartPos: the start position) */
    u8 phase;                       /* 0x4028 ctor 2; the race phase the game modes set: 0 GameModeCameraMove's ctor (the course fly-over),
                                     * 1 GameModeCountDown, 2 GameModeRace's start (a2d_gamemodenormal.cpp). KirbyMgr_Update runs the Kirbys only while
                                     * it is != 0 (Kirby_Update(kirby, phase)), the item managers and the frame count only at 2 */
    s32 frame;                      /* 0x402C ctor 1; the race frame count (KirbyMgr_Update adds 1 per frame at phase 2, Update__14GameModeNormalFv
                                     * per paused frame in modes 1 / 2, with every Kirby.lapFrames): a Kirby's finish frame is taken from it */
    SoundHandle sound;              /* 0x4030 the Kirbys' bump sound: KirbyMgr_Update plays SFX_a2d_phit1 on it when two Kirbys collide */
    bool updated;                   /* 0x406C ctor 0; set by KirbyMgr_Update once phase != 0 (right after EnemyMgr_Update); KirbyMgr_Draw
                                     * draws nothing while it is 0 */
    bool blast;                     /* ctor info->setting.blast != 0 (also the GameModeOperate_Component ctor); the ブラスト (blast on / off)
                                     * button of WidgetKirbyFolder */
    bool var_boost;                 /* ctor info->setting.boostMode != 0 */
    bool showArrow;                 /* ctor 1; the 矢印表示 (show arrow) button of WidgetKirbyFolder */
    bool forceBoost;                /* 0x4070 ctor 0; the "強制ブースト" (forced boost) switch of WidgetKirbyFolder::ForceBoost: KirbyMgr_Update then
                                     * gives every Kirby forceBoostValue as its boost instead of the KirbyPerform topLerp* curves */
    f32 forceBoostValue;            /* 0x4074 ctor 0.0f; the same menu's number */
    bool forceRank;                 /* 0x4078 ctor 0; the "ForceRank" switch of WidgetKirbyFolder::ForceRank: KirbyMgr_Update then gives every Kirby
                                     * forceRankValue as its rank instead of ranking them by raceDist */
    u32 forceRankValue;             /* 0x407C ctor 0; the same menu's number - 1 */

    KirbyMgr(ArcHdr* arc, ArcHdr* a2, ArcHdr* a3, const RaceInfo* info);
    ~KirbyMgr();
    Kirby* player(u32 i) const { return players[i].get(); }
    void setBlast(bool on) { blast = on; }
    void setShowArrow(bool on) { showArrow = on; }
    void setForceBoost(bool on) { forceBoost = on; }
    void setForceRank(bool on) { forceRank = on; }
};                                  /* 0x4080 */

/* what orders KirbyMgr_Update's Kirby pointers: by race distance / race time */
typedef bool (*KirbyPtrCmp)(Kirby* a, Kirby* b);

extern "C" {
bool KirbyMgr_ByRaceTime(Kirby* a, Kirby* b);
f32 KirbyMgr_CollideKirbys(void* unused, Kirby* a, Kirby* b);
void KirbyMgr_CreateKirby(struct KirbyMgr* self, s32 player);
}

#endif
