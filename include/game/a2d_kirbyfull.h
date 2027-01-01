#ifndef _GAME_A2D_KIRBYFULL_H_
#define _GAME_A2D_KIRBYFULL_H_

/*
 * The class Kirby (vtable 804D2304, 80 slots): every member, from its ctor (Kirby::Kirby), its dtor (__dt__5KirbyFv) and the
 * slot bodies. game/a2d_kirby.h has its interface KirbyHandle, its KirbyWork and its states, and only declares Kirby: the
 * members behind the KirbyWork take their types from the effect, item, shadow and stardust headers, and those include
 * a2d_kirby.h themselves.
 */

#include "types.h"
#include "game/a2d_kirby.h"
#include "game/a2d_stardust.h"      /* KirbyStarSlip, Stardust::Absorber */
#include "game/a2d_effector.h"      /* ItemMgr::Absorber */
#include "game/a2d_shadow.h"
#include "game/a2d_effectrun.h"
#include "game/a2d_blur.h"
#include "game/a2d_sound.h"

struct ArcHdr;          /* game/fl_dvd.h */

class Kirby : public KirbyHandle {
public:
    Kirby(s32 player, s32 v, s32 c, s32 color, ArcHdr* arc, u8 startSlot, const Vec* pos, const Vec* dir, f32 handicap);
    /* the state switches, ahead of the dtor: the table stands with them */
    virtual bool StartPress();
    virtual bool StartBurn(u32 frames, F32Value speed, u32 invincibleFrames);
    virtual bool StartFreeze();
    virtual bool StartCrush(u32 kind, const Vec* dir);
    virtual bool StartExplode(u32 frames, const Vec& vel, u16 spinYaw, u16 spinPitch);
    virtual bool StartStrike(u32 frames, const Vec& vel, u32 spinYaw, u32 spinPitch);
    virtual bool StartSpin(u32 frames, const Vec& vel, s16 spin);
    virtual bool StartSandSpin(u32 frames, const Vec& vel, s16 spin);
    virtual void StartNumb();
    virtual void StartElec(u32 frames);
    virtual void StartConfuse(u32 loopSound);
    virtual void StartShortcut(const Vec& start, const Vec& target, u16 frames);
    virtual u8 StartSpeedDown(const Vec* pos);
    virtual bool StartTransparent();
#ifdef A2D_KIRBY_CLASS /* the file with the class has them behind the state switches */
    virtual ~Kirby();
#else
    virtual ~Kirby()
    {
        state->~KirbyOperate();
        operator delete(state);
    }
#endif
    void StartClacco();
    /* the getters that other files use first */
    virtual u8 IsFinished();
    virtual bool IsHumanControlled() const;
    virtual u32 GetResultRank();
    virtual s32 GetRank();
    virtual u32 GetRaceFrames();
    virtual u32 GetLastLapFrames();
    virtual s32 GetLap() const;
#ifdef A2D_KIRBY_CLASS /* the file with the class has them behind the state switches */
    virtual KirbyScalar GetRouteDist();
#else
    virtual KirbyScalar GetRouteDist() { return routeDist; }
#endif
    virtual KirbyScalar GetCharge();
    virtual const Vec& GetPos();
    virtual const Vec& GetDir();
#ifdef A2D_KIRBY_CLASS /* the file with the class has them behind the state switches */
    virtual const Vec& GetVel();
#else
    virtual const Vec& GetVel() { return work.vel; }
#endif
    virtual void GetScreenPos(s32* x, s32* y);

    virtual u32 GetStateKind() const;
    virtual u32 GetPlayer() { return player; }
    virtual s32 GetColor() { return color; }
    virtual KirbyScalar GetRaceDist() { return raceDist; }
    virtual f32 GetHandicapClamped();
    virtual f32 GetHandicap() { return handicap; }
    virtual f32 GetBoost() { return boost; }
    virtual u8 IsPushing() { return work.pushing; }
    virtual bool IsPushTriggered() { return work.push_frame == 0; }
    virtual BOOL fn_IsDashing() const;
    virtual void SetPos(const Vec& pos) { work.pos = pos; }
    virtual void SetDir(const Vec& dir) { work.dir = dir; }
    virtual void SetVel(const Vec& vel) { work.vel = vel; }
    virtual KirbyScalar GetCollRadius()
    {
        KirbyScalar r;
        f32 v = Kirby_GetParam()->collRadius;
        r.v = v * unitM();
        return r;
    }
    virtual u8 GetGroundHit() { return work.ground_hit; }
    virtual f32 GetGroundDist() { return work.ground_dist; }
    virtual s32 GetGroundKind() { return work.ground_kind; }
    virtual void* GetGroundNormal() { return &work.ground_normal; }
    virtual FL_JObj* GetAnimModel() { return work.anim_model.get(); }
    virtual FL_JObj* GetModel() { return work.model.get(); }
    virtual void SetBlowVel(const Vec& blow_vel)
    {
        work.blow_vel = blow_vel;
    }
    virtual void SetDashBordVel(const Vec& v)
    {
        KirbySound_PlayDashPanel(&work.sound);
        SetBlowVel(v);
    }
    virtual void slot42(f32 x) { work.x44 = x; }
    virtual void slot43(f32 x) { work.x48 = x; }
    virtual bool CanQuickSpin() { return state->CanQuickSpin() && work.recover_frame > 30; }
    virtual bool IsInvincible() const { return state->IsInvincible(); }
    virtual bool IsTargetable() const { return state->IsTargetable(); }
    virtual bool CanCollideKirbys() const { return !state->IsKirbyCollisionOff(); }   /* 78 gates KirbyMgr_CollideKirbys */
#ifdef A2D_KIRBY_CLASS /* the file with the class has them behind the state switches */
    virtual const Vec& fn_GetGroundNormal();    /* 79 */
#else
    virtual const Vec& fn_GetGroundNormal() { return work.ground_normal; }
#endif
    virtual void StartGrind();
    virtual void EndGrind();
    virtual void StartDoodlebug();
    virtual void StartDoodlebugOut(const Vec& mid, const Vec& end, u16 leg1, u16 leg2);
    virtual void SetCarryVel(const Vec& carry_vel) { work.carry_vel = carry_vel; }
    virtual void Jump(F32Value speed)
    {
        f32 v;
        work.airborne = work.jumping = 1;
        v = speed.v;
        work.air_frame = 0;
        work.vel.y = v / unitMPerFrame();
    }
    virtual void StartWhirlpool(const Vec& mid, const Vec& end, u16 leg1, u16 leg2);
    virtual s32 PopPickedItem()
    {
        s32 item = pickedItem;
        pickedItem = -1;
        return item;
    }
    virtual u8 IsRadioControl() { return radioControl; }
    virtual f32 GetStickSpeed() { return StickHist_LastSpeed(stickHist); }
    virtual void SetHitStop(s32 frames) { work.hit_stop = frames; }
    virtual bool IsWallHit() { return work.wall_frame == 0; }
    virtual u32 GetMaxHitPlayers() { return work.max_hit_players; }
    virtual u8 IsRacing() { return racing; }
    virtual const char* GetGroundName() { return work.ground_name; }
    virtual void ClearTurnSpeed();
    /* data: from the ctor (Kirby::Kirby: args, constants, member ctors) and the slot bodies above */
    u8 player;                              /* 0x0C ctor arg 1 (KirbyMgr_CreateKirby's index; GetPlayer): the player index, the
                                             * pad port and the per-player array index of every caller */
    u8 color;                               /* 0x0D ctor arg (Kirby::GetColor): the player colour 0..7
                                             * (KirbyMgr_CreateKirby passes RacePlayerInfo::color; KirbyWork::color,
                                             * CpuControl::color take it) */
    u8 startSlot;                           /* 0x0E ctor arg: KirbyMgr_CreateKirby passes KirbyMgr::startSlot[player] (the
                                             * slot it took the start position from) */
    u8 rank;                                /* 0x0F 0 (GetRank): the race position, 0 = first (KirbyMgr_Update numbers
                                             * the Kirbys in raceDist order, or sets KirbyMgr.forceRankValue:
                                             * WidgetKirbyFolder::ForceRank); the star slip takes it
                                             * (KirbyStarSlip_Emit) */
    u8 resultRank;                          /* 0x10 0 (GetResultRank): the placing by race time: KirbyMgr_Update sorts the Kirbys by
                                             * raceFrames (KirbyMgr_ByRaceTime; ties by rank) and numbers them; GameModeRace stores it in
                                             * RaceInfo::resultRank at the finish, the clear checker tests it for the win */
    s8 pickedItem;                          /* 0x11 -1; the item ability taken (Kirby_TakeItem: the 0..21 switch to KirbyHammer ..
                                             * KirbyUshiroyurerun with the アイテムゲット rumble); PopPickedItem returns it and resets it to
                                             * -1, GameSession_Kirby_Update's clear checker counts the pickups per item by it */
    u8 x12[2];
    s32 lap;                                /* 0x14 -1; the laps done: KirbyMgr's update (KirbyMgr_Update) adds the Route
                                             * line crossings, the Kirby finishes when it reaches RaceInfo::lapNum; GetLap
                                             * returns max(lap, 0) (the HUD's lap count) */
    u8 crossedBack;                         /* 0x18 set when the Kirby crosses the Route line backwards; the next forward
                                             * crossing only clears it (no lap), and raceDist counts one lap less while it
                                             * is set (KirbyMgr_Update) */
    u8 x19[3];
    u32 raceFrames;                         /* 0x1C (GetRaceFrames): the race time in frames: the Kirby's update counts it up until
                                             * finished; KirbyMgr_Update stores the finish frame, or extrapolates it from
                                             * raceDist for the unfinished; the result screen / records take it */
    u32 lastLapFrames;                      /* 0x20 (GetLastLapFrames): the last lap's time in frames (lapFrames at the lap crossing);
                                             * compared with the best lap time when the lap count changes */
    s32 lapFrames;                          /* 0x24 -1; the current lap's time in frames (counted up with raceFrames, cleared
                                             * at each lap crossing) */
    u32 rankFrames;                         /* 0x28 the frames the Kirby has kept its rank: KirbyMgr_Update clears it when the
                                             * rank changes (the audience cheers on losing first / second place after > 360 / > 720
                                             * frames, AudienceHandle_Play) and counts it up otherwise */
    f32 handicap;                           /* 0x2C ctor arg f1 (GetHandicapClamped / GetHandicap); KirbyMgr_Update sets it to RacePlayerInfo::handicap / 4
                                             * each frame. GetHandicapClamped (clamped to [0, 1]) is the outer blend of the KirbyPerform [4]
                                             * curve rows (KirbyHermitCurve_Eval: lerp(lerp([0], [1], boost), lerp([2], [3], boost),
                                             * handicap); rows 2 / 3 are the menu's ハンデ通常用 / ハンデブースト用) */
    f32 boost;                              /* 0x30 0 (GetBoost): the inner blend of the same curves (rows 1 / 3 are ブースト用);
                                             * KirbyMgr_Update sets it from the distance to the leader through KirbyPerform
                                             * topLerpNormal / topLerpStrong (RaceInfo::boostMode 1 / 2), or KirbyMgr::forceBoostValue */
    F32ValueOut routeDist;                  /* 0x34 (GetRouteDist): the distance along the Route (KirbyMgr_Update) */
    F32ValueOut raceDist;                   /* 0x38 (GetRaceDist): the distance raced, laps * Route length + routeDist
                                             * (KirbyMgr_Update ranks by it) */
    u8 x3C;
    bool cameraTarget;                      /* 0x3D 1: KirbyMgr_Update adds the Kirby (pos + 1.5 up) to the GameCamera targets
                                             * only while set; WidgetKirbyFolder's per-player カメラ無視 box shows / writes it
                                             * (WidgetKirbyFolder::WidgetKirbyFolder / Update__17WidgetKirbyFolderFP6Windowll) */
    u8 finished;                            /* 0x3E 0 (IsFinished): KirbyMgr_Update sets it when lap reaches
                                             * RaceInfo::lapNum in modes 0 / 1 and stores the finish frame in
                                             * raceFrames; the Kirby's update stops counting raceFrames / lapFrames once
                                             * it is set */
    void setRadioControl(bool on) { radioControl = on; }
    u8 radioControl;                        /* 0x3F 1 (IsRadioControl): the radio-control steering (stick relative to the Kirby);
                                             * WidgetKirbyFolder's per-player ラジコン操作 box writes it (Update__17WidgetKirbyFolderFP6Windowll); while
                                             * it is clear Kirby_Update turns the Kirby towards the stick's absolute direction */
    bool racing;                            /* 0x40 0 (IsRacing): Kirby_Update stores KirbyMgr::phase == 2 (the race is on) each
                                             * frame; CpuControl (a2d_cpu_kirby.cpp) zeroes its stick and push while it is clear */
    u8 x41;
    s16 screenX;                            /* 0x42 0x140 (GetScreenPos): the screen position, which KirbyMgr's update
                                             * (KirbyMgr_Update) projects each frame through the GameCamera (FL_CObj_ProjectPos); the HUD
                                             * cursor (Update__14GameModeNormalFv, a2d_gamemodenormal.cpp) and CommicSign_Update place themselves by it */
    s16 screenY;                            /* 0x44 0xF0 (GetScreenPos) */
    u8 x46[2];
    struct ControlPolicy;                   /* game/a2d_controlpolicy.h */
    struct KeyPlayControlPolicy;
    struct RecordControlPolicy;
    struct PlayerControlPolicy;
    ControlPolicy* policy;                  /* 0x48 */
    Vec startPos;                           /* 0x4C ctor arg (copied from a Vec pointer): the start position; Kirby_Update puts
                                             * the Kirby back here (pos = startPos, dir = startDir, vel = 0) when it falls below
                                             * y -10 */
    Vec startDir;                           /* 0x58 ctor arg (copied from a Vec pointer): the start direction */
    StickHist stickHist;                /* 0x64 the last 10 stick positions: StickHist_Clear in
                                             * the ctor, Kirby_Update's StickHist_Push / StickHist_SpinDir (the quick spin),
                                             * GetStickSpeed StickHist_LastSpeed */
    KirbyOperate* state;                    /* 0x7C the current state (constructed over &work, see the top) */
    KirbyWork work;                         /* 0x80 */
    KirbyStarSlip slip;             /* 0xCB4 the star-slip emitter */
    Stardust::Absorber stardust;    /* 0xCD0 it pulls in the other Kirbys' stars */
    ItemMgr::Absorber absorber;     /* 0xD00 */
    SimpleShadowMgr::Shadow shadow; /* 0xD6C Kirby_Update sets pos, scale and visible */
    EffectRun effectRun;            /* 0xD9C */
    EffectHandle effect;            /* 0x12B4 Kirby_CollideWalls plays effect 0x14 on it at a wall hit */
    SlideBlur blur;                 /* 0x1300 the ctor's SlideBlur::SlideBlur(&blur, this, 0, 0) */
    SoundHandle sound;              /* 0x139C */
};                                  /* 0x13D8 */

#endif
