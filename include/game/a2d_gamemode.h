#ifndef _GAME_A2D_GAMEMODE_H_
#define _GAME_A2D_GAMEMODE_H_

/*
 * the GameMode class family (RTTI / vtables). Layouts from the ctors; member names only
 * where the code shows the role.
 *
 *   GameModeHandle      vtable 804BFB00, dtor GameModeHandle::~GameModeHandle
 *   GameModeMgr         : GameModeHandle, vtable 804BFAD0 (10 slots), operator new(0xB48) in Race2D_Step, ctor __ct__11GameModeMgrFP8RaceInfo,
 *                       dtor GameModeMgr::~GameModeMgr. It owns the Memento, the game object (class GameModeOperate_Component, a2d_gamemodeoperate.cpp: its
 *                       ctor takes the Memento and the manager) and the running GameModeOperate, built in place in
 *                       operateBuf. Restart rebuilds the game + GameModeCameraMove, StartCountDown
 *                       and StartRace build the next mode, SetFinishTime sets finishTime and newRecord.
 *   GameModeOperate::Component::Memento
 *                       vtable 804BE4E0, ctor the Memento's ctor, dtor GameModeOperate::Component::Memento::~Memento
 *   GameModeOperate     vtable 804BFA40 (dtor GameModeOperate::~GameModeOperate): the running mode; slot 1 is the per-frame update
 *                       (Race2D_Step calls it through GameModeMgr::operate).
 *   GameModeNormal      : GameModeOperate, vtable 804BFA54 (dtor GameModeNormal::~GameModeNormal; update Update__14GameModeNormalFv counts `frame`)
 *   GameModeCameraMove  : GameModeNormal, vtable 804BFA1C (ctor GameModeCameraMove::GameModeCameraMove, dtor GameModeCameraMove::~GameModeCameraMove)
 *   GameModeCountDown   : GameModeNormal, vtable 804BF978 (ctor __ct__17GameModeCountDownFP25GameModeOperate_Componentb, update
 *                       Update__17GameModeCountDownFv, dtor GameModeCountDown::~GameModeCountDown)
 *   GameModeRace        : GameModeNormal, vtable 804BF92C (ctor __ct__12GameModeRaceFP25GameModeOperate_Componentb, dtor GameModeRace::~GameModeRace)
 *   GameModeTuning      : GameModeOperate, vtable 804C04BC (ctor __ct__14GameModeTuningFP25GameModeOperate_Component, dtor in a2d_gamemodetuning.cpp)
 *   GameModeDemo        : GameModeOperate, vtable 804C4D3C (ctor GameModeDemo::GameModeDemo, dtor GameModeDemo::~GameModeDemo)
 *
 * The game object's class GameModeOperate_Component and GameModeMgr, which holds it, are game/a2d_gameobj.h's.
 */

#include "types.h"

#include "game/kar_cpp.h"
#include "msl/vector_t.h"
#include "game/a2d_tuningdb.h"
#include "game/fl_dvd.h"      /* DVDData */
#include "game/a2d_base.h"    /* CourseFactory::Memento */
#include "game/a2d_gameeffect.h"  /* GameEffect_Memento */

class GameModeOperate_Component;
struct RaceInfo;

/* KeyRecord (vtable __vt__9KeyRecord; ctor __ct__9KeyRecordFv, dtor KeyRecord::~KeyRecord): keys is set up by
 * keys.reserve(0x8CA0), the dtor frees keys.data; GameModeMgr::Restart rewinds it (pos = keys.data, keys.size = 0). The entries are u16
 * keys: Kirby::RecordControlPolicy slot 3 (ReadInput__Q25Kirby19RecordControlPolicyFPfPf) appends through TopRide_RecordStickInput; the KeyPlay / RecordControlPolicy slot 1 (GetInput__Q25Kirby20KeyPlayControlPolicyFPfPf / GetInput__Q25Kirby19RecordControlPolicyFPfPf) reads pos forward while it is
 * below keys.data + keys.size */
struct KeyRecord {
    KeyRecord() : pos(keys.data) { keys.reserve(0x8CA0); }
    virtual ~KeyRecord() {}
    Vector<u16> keys;               /* 0x04 */
    u16* pos;                       /* 0x10 the playback position */
};                                  /* 0x14 */

extern "C" void TopRide_RecordStickInput(KeyRecord* self, f32* a, f32* b, u8 c);

struct GameModeHandle {
    virtual ~GameModeHandle();      /* 0 */
    virtual void Finish(s32 result) = 0; /* 1 done is set: Race2D_Step deletes the manager and returns result */
    virtual void Restart() = 0;     /* 2 the game object is rebuilt, GameModeCameraMove runs (the pause menu retry) */
    virtual void StartCountDown(bool replay) = 0; /* 3 -> GameModeCountDown; replay: on a rebuilt game object */
    virtual void StartRace(bool replay) = 0;      /* 4 -> GameModeRace */
    virtual s32 GetResultRank(s32 player) = 0;  /* 5 the result panel reads it */
    virtual void SetResultRank(s32 player, s32 rank) = 0;   /* 6 Update__12GameModeRaceFv, when the player finishes */
    virtual s32 GetFinishTime() = 0;            /* 7 */
    virtual u8 IsNewRecord() = 0;               /* 8 */
    virtual void SetFinishTime(s32 time) = 0;   /* 9 asks the session as well whether it is a record */
};                                  /* 0x04 */

struct GameModeOperate {
    struct Component {
        struct Memento;
    };
    GameModeOperate(GameModeOperate_Component* g) : game(g), frame(0) {}
    virtual ~GameModeOperate() {}
    virtual bool Update() = 0;       /* the per-frame slot */
    virtual void Draw() = 0;
    GameModeOperate_Component* game;              /* 0x04 the ctor argument: GameModeMgr::game */
    u32 frame;                      /* 0x08 ctor 0; frames run (GameModeNormal's update Update__14GameModeNormalFv counts it) */
};                                  /* 0x0C */

/* GameModeOperate::Component::Memento: what the game object is built from. The files it loads are
 * named in the Memento's ctor (game/a2d_gamemodeoperate.cpp). */
struct GameModeOperate::Component::Memento {
    Memento(RaceInfo* info);
    virtual ~Memento() {}
    RaceInfo* info;                 /* 0x04 the ctor argument (Race2D_Step passes var_defaultRaceInfo) */
    kar::auto_ptr<CourseFactory::Memento> course; /* 0x08 (__ct__Q213CourseFactory7MementoFP8RaceInfo) */
    kar::auto_ptr<DVDData> kirby;    /* 0x0C "A2Kirby.dat" */
    kar::auto_ptr<DVDData> item;     /* 0x10 "A2Item.dat" */
    kar::auto_ptr<DVDData> texture;  /* 0x14 "A2Texture.dat" */
    kar::auto_ptr<DVDData> infoData; /* 0x18 "A2Info.dat" */
    kar::auto_ptr<GameEffect_Memento> effect; /* 0x1C ("A2EfCom.dat") */
    KeyRecord keys[4];              /* 0x20 (__construct_array(.., __ct__9KeyRecordFv, __dt__9KeyRecordFv, 0x14, 4)) */
    u32 seed;                       /* 0x70 OSGetTime(); the game object's ctor makes it the random seed */
};                                  /* 0x74 */

/* what the race modes share. Every class of the family is written in full here; only the Updates, GameModeNormal::Draw and the ctors
 * are out of line (game/a2d_gamemodenormal.cpp). */
struct GameModeNormal : GameModeOperate {
    GameModeNormal(GameModeOperate_Component* game);
    virtual bool Update();
    virtual void Draw();
    virtual u8 IsFieldActive() { return 1; } /* 3 Update and Draw run the course, stardust, items and effects only while set */
    virtual s32 slot4() { return 1; }           /* 4 no caller */
    virtual bool IsReplay() { return 0; }       /* 5 the race is played back */
    virtual u8 IsPauseOff() { return 0; }       /* 6 -> PauseBase::pauseOff */
};                                  /* 0x0C */

struct GameModeCameraMove : GameModeNormal {
    GameModeCameraMove(GameModeOperate_Component* game);
    virtual bool Update();
    virtual u8 IsFieldActive() { return 0; }
    virtual s32 slot4() { return 0; }
    virtual u8 IsPauseOff() { return 1; }
};                                  /* 0x0C */

struct GameModeCountDown : GameModeNormal {
    bool replay;                    /* 0x0C the ctor's second argument; IsReplay returns it. Set: the race is
                                     * played back (the Kirbys get Kirby::KeyPlayControlPolicy on their recorded keys
                                     * instead of PlayerControlPolicy, GameLogo::drawReplay is set; GameModeCountDown::GameModeCountDown); Update hands it
                                     * on to the GameModeRace */
    GameModeCountDown(GameModeOperate_Component* game, bool replay);
    virtual bool Update();
    virtual void Draw() { GameModeNormal::Draw(); }
    virtual s32 slot4() { return 0; }
    virtual u8 IsPauseOff() { return 1; }
    virtual bool IsReplay() { return replay; }
};                                  /* 0x10 */

struct GameModeRace : GameModeNormal {
    bool replay;                    /* 0x0C the ctor's second argument (GameModeCountDown::replay); IsReplay returns it. Set: Start ends the replay, the camera buttons switch views and no
                                     * result is stored; a race that ends unset restarts as the replay (Update) */
    u8 ending;                      /* 0x0D ctor 0; set by Update once the race is over
                                     * (end_frame counting); IsPauseOff returns it */
    u32 end_frame;                  /* 0x10 ctor 0; frames since every human-controlled Kirby finished (or a replay's
                                     * keys ran out), counted while not paused: the wipe-out starts at 0xEF - its
                                     * length, the next mode at 0xF1 (Update); Draw runs GameModeNormal::Draw while <
                                     * 0xF0 */
    u32 x14;
    u32 camera;                     /* 0x18 ctor 0; Update counts camera-button presses while replay is set and picks
                                     * the view by camera % (human players + 2): the two GameCameraStd views or a
                                     * GameCameraCloseup on one Kirby */
    GameModeRace(GameModeOperate_Component* game, bool replay);
    virtual bool Update();
    virtual void Draw()
    {
        if (end_frame < 0xF0)
            GameModeNormal::Draw();
    }
    virtual u8 IsPauseOff() { return ending; }
    virtual bool IsReplay() { return replay; }
};                                  /* 0x1C */

struct GameMenu;
struct GameModeTuning : GameModeOperate {
    GameModeTuning(GameModeOperate_Component* game);
    ~GameModeTuning() {}
    virtual bool Update();
    virtual void Draw();
    virtual BOOL slot3() { return 1; }
    void DrawDebugVectors();        /* player 0's direction, velocity and ground normal as lines */

    kar::auto_ptr<GameMenu> menu;   /* 0x0C (game/a2d_allitem.h) */
    TuningDB db;                    /* 0x10 __ct__8TuningDBFl(&db, 0); the ctor registers the tuned tables in it */
    Vector<u32> lapFrames;          /* 0x7C eight entries: the frame counts of player 0's last laps. The update
                                     * (Update__14GameModeTuningFv) counts frames into the last one; when player 0's lap changes it
                                     * shifts them down and starts a new one; the draw (Draw__14GameModeTuningFv) prints them / 60 */
    u32 bestLapFrames;              /* 0x88 ctor -1; the minimum of the finished laps' counts (printed unless -1) */
    u32 lap;                        /* 0x8C ctor 0; player 0's lap (KirbyHandle::GetLap) when the update last looked */
};                                  /* 0x90 */

struct GameModeDemo : GameModeOperate {
    GameModeDemo(GameModeOperate_Component* game);
    virtual ~GameModeDemo() {}
    virtual bool Update();
    virtual void Draw();
    virtual BOOL slot3() { return 0; }

    u32 demoFrame;                      /* 0x0C: frames since the demo began (GameModeOperate::frame is the base class's own): fades 0x28 before RaceInfo::demoFrames and ends after it */
};                                  /* 0x10 */



#endif /* _GAME_A2D_GAMEMODE_H_ */
