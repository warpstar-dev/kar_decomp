#ifndef _GAME_A2D_GAMEOBJ_H_
#define _GAME_A2D_GAMEOBJ_H_

/*
 * the game object GameModeMgr holds by value at +0x78, class GameModeOperate_Component, i.e.
 * GameModeOperate::Component (0xA18; no vtable, so no RTTI of its own: the name is the class around
 * GameModeOperate::Component::Memento, the memento its ctor takes, as CourseFactory::Memento and GameEffect::Memento
 * are what CourseFactory and GameEffect are built from; kar_wj labels the ctor TopRide_GameSessionInit). Ctor
 * GameModeOperate_Component::GameModeOperate_Component
 * (__ct__25GameModeOperate_ComponentFPQ315GameModeOperate9Component7MementoP11GameModeMgrUc: the Memento, the
 * GameModeMgr and whether to make a GameSession; GameModeMgr's ctor __ct__11GameModeMgrFP8RaceInfo and
 * GameModeMgr::Restart / GameModeMgr::StartCountDown build it in place), dtor ~GameModeOperate_Component (GameModeMgr's
 * dtor runs it). Members in ctor order, names from the ctor; quake / rumbleInfo are typed when game/a2d_sector.h (needs
 * Vec first) / game/a2d_rumbleinfo.h (clashes with controller.h) came first, else sized byte views.
 *
 * The ctor and the dtor (both a2d_gamemodeoperate.cpp) keep their own member classes (inline member ctors / the
 * dtor's vtable-word views); everything else that needs its members or GameModeMgr includes this header.
 */

#include "types.h"
#include "game/a2d_gamemode.h"
#include "game/a2d_base.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_audience.h"
#include "game/a2d_autorepeat.h"
#include "game/a2d_colorfade.h"
#include "game/a2d_wipeeffect.h"
#include "game/a2d_shadow.h"
#include "sysdolphin/baselib/random.h"
#include "game/a2d_gameeffect.h"
#include "game/a2d_ghostplayer.h"
#include "game/a2d_controlpolicy.h"

struct GameModeMgr;

#include "game/a2d_stardust.h"
#include "game/a2d_kirbymgr.h"
/* starts the random numbers from the seed; it holds nothing (the name is ours) */
struct RandomSeed {
    RandomSeed(u32 seed) { *HSD_RandSeedPtr = seed; }
    u8 pad[4];
};

class GameModeOperate_Component {
public:
    GameModeOperate_Component(GameModeOperate::Component::Memento* arg, GameModeMgr* mgr, u8 session);   /* a2d_gamemodeoperate.cpp */
    ~GameModeOperate_Component();
    GameModeMgr* mgr;                           /* 0x000 the ctor's second argument (GameModeMgr's ctor passes itself) */
    RandomSeed seed;                            /* 0x004 makes arg->seed the random seed */
    GameModeOperate::Component::Memento* arg;   /* 0x008 what the game is built from */
    AutoRepeat autoRepeat;                      /* 0x00C */
#ifdef _GAME_A2D_SECTOR_H_
    Quake quake;                                /* 0x3E0 */
#else
    u8 quake[0x34];                             /* 0x3E0 Quake (game/a2d_sector.h) */
#endif
    CpuObstacleMgr cpuObstacleMgr;              /* 0x414 */
    CourseFactory courseFactory;                /* 0x42C built from arg->course */
    GameCamera camera;                          /* 0x444 */
    GameCameraStd cameraStd;                    /* 0x494 the camera's first control policy */
    GameCameraCloseup cameraCloseup;            /* 0x4D0 */
    GameCameraFPV cameraFPV;                    /* 0x4F0 */
    GameCameraFix cameraFix;                    /* 0x508 */
    GameEffect gameEffect;                      /* 0x514 (GameEffect::GameEffect(camera.cobj, arg->effect)) */
    kar::auto_ptr<Kirby::ControlPolicy> controlPolicy[4];
    kar::auto_ptr<KirbyMgr> kirbyMgr;           /* 0x59C */
    Stardust stardust;                          /* 0x5A0 */
    SimpleShadowMgr shadowMgr;                  /* 0x5C0 */
    CollSphereMgr collSphereMgr;                /* 0x5C8 */
    SoundPlayer soundPlayer;                    /* 0x5CC the a2d sound player */
    ColorFadeObj colorFade;                          /* 0x68C the colour fade (game/a2d_colorfade.h; ctor ColorFadeObj::ColorFadeObj) */
    GameScriptMgr scriptMgr;                    /* 0x6CC */
    RumbleMgr rumbleMgr;                        /* 0x6D0 */
#ifdef _GAME_A2D_RUMBLEINFO_H_
    RumbleInfo rumbleInfo;                      /* 0x6FC */
#else
    u8 rumbleInfo[4];                           /* 0x6FC RumbleInfo (game/a2d_rumbleinfo.h) */
#endif
    GameLogo logo;                              /* 0x700 */
    SoundHandle timeCountSound;                 /* 0x8EC SFX_a2d_time_count1 / count2 (Update__17GameModeCountDownFv / the countdown's end) */
    SoundHandle goalFanfare;                    /* 0x928 SFX_a2d_fanf_goal_1st / _other / _cpu at a player's goal (a2d_gamemodenormal.cpp playSnd) */
    SoundHandle ambientSound;                   /* 0x964 the course's CourseFactory_GetAmbientSound loop; stopped by GameModeMgr's dtor / Restart */
    AudienceHandle audience;                    /* 0x9A0 */
    WipeEffect wipe;                            /* 0x9B4 */
    GhostPlayer ghostPlayer;                    /* 0x9C8 (ctor __ct__11GhostPlayerFP6ArcHdr) */
    kar::auto_ptr<GameSession> session;         /* 0xA04 operator new(0x5C) GameSession, only when the ctor's flag is set */
    kar::auto_ptr<GameSession_Kirby> sessionKirbys[4]; /* 0xA08 one per player */
};                                              /* 0xA18 */

extern "C" f32 GameModeOperate_Component_GetRaceProgress(GameModeOperate_Component* self);
extern "C" void GameSession_Kirby_Update(GameSession_Kirby* self);
extern "C" void fn_GameSession_Kirby_Finalize(GameSession_Kirby* self);
extern "C" u8 GameSession_CheckNewRecord(GameSession* self, u32 id); /* player id holds the new course record */
extern "C" u32 GameSession_GetCourseRecord(GameSession* self);
extern "C" void KirbyMgr_Update(struct KirbyMgr* self, bool replay); /* replay: GameModeNormal slot 5 */
/* every caller passes the manager; the bodies only walk the ObjCollect lists */
extern "C" void SimpleShadowMgr_Draw(SimpleShadowMgr* self);

/* the course calls of the game modes */
extern "C" {
void Course_Update(struct Course* self);
void Course_Draw(struct Course* self);
void Course_SetupKirbyLights(struct Course* self);     /* the course's second lights become the current lights */
void TopRide_CheckSessionFinalizeObjectives(GameSession* self);
}

struct GameModeMgr : GameModeHandle {
    GameModeMgr(RaceInfo* info);
    virtual ~GameModeMgr();
    virtual void Finish(s32 result);
    virtual void Restart();
    virtual void StartCountDown(bool replay);
    virtual void StartRace(bool replay);
    virtual s32 GetResultRank(s32 player);
    virtual void SetResultRank(s32 player, s32 rank);
    virtual s32 GetFinishTime();
    virtual u8 IsNewRecord();
    virtual void SetFinishTime(s32 time);

    GameModeOperate::Component::Memento memento;   /* 0x004 */
    GameModeOperate_Component game; /* 0x078 */
    u8 operateBuf[0x90];            /* 0xA90 the GameModeOperate is built here (GameModeTuning is 0x90) */
    GameModeOperate* operate;       /* 0xB20 */
    u8 done;                        /* 0xB24 ctor 0; set -> Race2D_Step deletes the manager and returns result */
    u8 xB25[3];
    s32 result;                     /* 0xB28 ctor 0 */
    u8 xB2C;                        /* 0xB2C ctor 0; Restart clears it */
    u8 xB2D[0xB30 - 0xB2D];
    s32 resultRank[4];              /* 0xB30 per player: the finishing rank Update__12GameModeRaceFv stores through
                                     * SetResultRank (Kirby::resultRank) when player i finishes; the result panel
                                     * reads it by GetResultRank */
    s32 finishTime;                 /* 0xB40 ctor 0; SetFinishTime stores GameLogo::time when a player finishes
                                     * in mode 1 (Update__12GameModeRaceFv); GetFinishTime returns it to TimeAttackResult_SetTime (GameModeCountDown's
                                     * ctor, replay) */
    u8 newRecord;                   /* 0xB44 ctor 0; SetFinishTime stores GameSession_CheckNewRecord(session, first Kirby's GetPlayer()): 1 when that
                                     * player's race time (session mode 1) / best lap (mode 2) equals the lower of the stored and the
                                     * course record; IsNewRecord returns it and then TimeAttackResult::newRecord is set (GameModeRace's ctor) */
};                                  /* 0xB48 */

#endif /* _GAME_A2D_GAMEOBJ_H_ */
