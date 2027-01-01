#ifndef _GAME_A2D_GAMESESSION_H_
#define _GAME_A2D_GAMESESSION_H_

/*
 * The game-session screens (kar_wj splits: a2d_gamesession.cpp, 802B777C..802ED9A8, which holds the PauseBase /
 * FreeRunResult / NormalPause vtables and dtors and GameLogo's ctor GameLogo::GameLogo).
 *
 * PauseBase (RTTI 804D0F20 __vt__9PauseBase, no bases; slots: the dtor __dt__9PauseBaseFv,
 * PauseBase::update): the base of the pause / result screens FreeRunResult (804D0E3C) and NormalPause (804D0E8C). 0x4C,
 * from the inline ctor GameLogo's ctor expands (a2d_racepanel.cpp): x4 = the config argument, player / cursor = 0, xC = 1,
 * xD..xF = 0, __ct__11SoundHandleFv(&sound); the derived classes' members start at 0x4C (FreeRunResult: a model
 * auto_ptr x4C, x50 = -1; NormalPause: a model auto_ptr x4C).
 */

#include "types.h"
#include "game/a2d_sound.h"
#include "game/a2d_math.h" /* UnitPow<-2>, UnitPow<3> */
#include "game/a2d_hermitcurve.h" /* HermitCurve: the RumbleHandle2 curve getters */
#include "game/fl_cobj.h"
#include "game/a2d_kirby.h" /* FL_JObj */

struct ArcHdr;          /* game/fl_dvd.h */

struct EnemyMgr;
struct Vec;

struct RaceInfo;

typedef struct PauseBase {
    virtual ~PauseBase() {}
    virtual u8 update();        /* the pause menu input; returns `paused` */
    virtual void draw() = 0;
    const struct RaceInfo* cfg; /* 0x04 the ctor argument */
    u16 player;             /* 0x08 the port that paused (PauseBase::update: set on its Start press; the "plynum" frame) */
    u16 cursor;             /* 0x0A the pause menu cursor 0..2 (PauseBase::update; the "cursor" frame, NormalPause::update) */
    u8 pauseOff;            /* 0x0C ctor 1; while set, Start does not open the pause (PauseBase::update);
                             * Update__14GameModeNormalFv sets it from the mode's slot 6 IsPauseOff each frame */
    u8 paused;              /* 0x0D PauseBase::update: 1 on Start (lbaudio_PlayPauseSFX), 0 on confirm / cancel */
    u8 retry;               /* 0x0E PauseBase::update: set when the menu is confirmed on entry 1; Update__14GameModeNormalFv then
                             * reseeds and rebuilds the game (GameModeMgr::Restart, the pause menu retry) */
    u8 quit;                /* 0x0F set when the menu is confirmed on entry 2; Update__14GameModeNormalFv then ends the mode
                             * manager with result 0x200 (GameModeMgr::Finish) */
    SoundHandle sound;      /* 0x10 */
    PauseBase(const RaceInfo* cfg);
} PauseBase;                /* 0x4C */

#include "game/kar_cpp.h"


/* The screens' model is an FL_JObj (game/a2d_kirby.h; the GameLogo ctor news it with __ct__7FL_JObjFPv, the derived
 * slots +0x0C / +0x10 call its anim / disp): a unit that destroys or calls it includes game/a2d_kirby.h (an
 * incomplete type's `delete` would be a bare __dl__FPv instead of the virtual dtor). */
class FL_JObj;

/* FreeRunResult : PauseBase (RTTI 804D0E3C; dtor __dt__13FreeRunResultFv): the free-run result screen */
struct FreeRunResult : PauseBase {
    kar::auto_ptr<FL_JObj> model;   /* 0x4C */
    ~FreeRunResult() {}
    u8 update();
    void draw() { if (paused) model->disp(); }
    s32 time;                           /* 0x50: ctor: -1; GameLogo_Update stores the time it shows (showDigits_B234) */
    FreeRunResult(ArcHdr* arc, const RaceInfo* cfg);
};

/* NormalPause : PauseBase (RTTI 804D0E8C; dtor __dt__11NormalPauseFv): the pause screen */
struct NormalPause : PauseBase {
    kar::auto_ptr<FL_JObj> model;   /* 0x4C */
    u8 update();
    void draw() { if (paused) model->disp(); }
    NormalPause(ArcHdr* arc, const RaceInfo* cfg);
};


/*
 * GameLogo : Singleton<GameLogo> (RTTI __vt__8GameLogo 804BD380; ctor GameLogo::GameLogo in a2d_racepanel.cpp, dtor
 * __dt__8GameLogoFv): the race HUD. Its member screens, in the ctor's order (each RTTI with no bases;
 * every one has its own vtable store and an out-of-line dtor): ReadyGoInfo (804BD2B0, x1C), PlayerPanel (804BD2C8,
 * x2C, ctor PlayerPanel::PlayerPanel), PlayerCursor (804BD2E4, x138, ctor PlayerCursor::PlayerCursor), TimeCountInfo (804BD300, x174),
 * ReplayInfo (804BD318, x194), TimeAttackResult (804BD338, x19C, TimeAttackResult::TimeAttackResult), LapTime (804BD344, x1B4,
 * ctor LapTime::LapTime), LoadingInfo (804BD35C, x1DC, LoadingInfo::LoadingInfo). Sizes from the member offsets; layouts from
 * the inline ctors GameLogo's ctor expands and the dtors. The 4-byte element arrays are model auto_ptrs. Every member model is an FL_JObj
 * (each member ctor allocates 0xC and runs __ct__7FL_JObjFPv; a2d_racepanel.cpp), and its draw is FL_JObj::disp (GameLogo_Draw);
 * camera is an FL_CObj and pause a PauseBase screen.
 */
#include "game/kar_cpp.h"
#include "game/singleton.h"

extern "C" {
void __destroy_arr(void*, void*, s32, s32);
}

struct ReadyGoInfo {
    virtual ~ReadyGoInfo() {}
    kar::auto_ptr<FL_JObj> model;    /* 0x04 */
    u8 active;                      /* 0x08 the race start (GameModeRace's ctor, __ct__14GameModeTuningFP25GameModeOperate_Component) sets it: the "ready, go" runs */
    u32 frame;                      /* 0x0C its frames: GameLogo_Update counts while active up to 130; unsigned
                                     * (GameLogo_Draw draws the model while frame < 0x5A, cmplwi) */
    ReadyGoInfo(ArcHdr* arc);     /* inline in GameLogo's ctor, as TimeCountInfo's and ReplayInfo's */
};                                  /* 0x10 */

struct RaceInfo;
struct PlayerPanel {
    virtual ~PlayerPanel() {}
    const struct RaceInfo* info;    /* 0x04 the ctor's info argument (PlayerPanel::PlayerPanel) */
    u32 finish_timer[4];            /* 0x08 frames since the player finished (PlayerPanel_StartFinish starts it on the
                                     * finish, Update__12GameModeRaceFv; PlayerPanel_Update counts it); 0 from the ctor
                                     * PlayerPanel::PlayerPanel (finish_timer / rank / final_lap_timer unsigned,
                                     * GameLogo_Draw tests them with cmplwi) */
    u32 rank[4];                    /* 0x18 -1; PlayerPanel_SetRank stores KirbyHandle::GetRank, the "rankp" joints' frame (a2d_racepanel.cpp) */
    s32 resultRank[4];              /* 0x28 -1; GameModeCountDown's ctor (replay) copies GameModeMgr::GetResultRank(i)
                                     * (GameModeMgr::GetResultRank) into it */
    u32 lap[4];                     /* 0x38 0; KirbyHandle::GetLap (a2d_gamemodetuning.cpp), shown as min(lap, lapNum - 1) + 1 on the lap digits */
    u32 rank_anim[4];               /* 0x48 0; PlayerPanel_SetRank: 10 on a rank change, the rankp frame roll PlayerPanel_Update counts down
                                     * (rank * 10 + 9 - rank_anim) */
    u32 final_lap_timer[4];         /* 0x58 0; Update__12GameModeRaceFv: 180 on the final lap, finalLapModel is drawn while it runs
                                     * (GameLogo_Draw) */
    f32 charge[4];                      /* 0x68: per player Kirby's GetCharge() (the charge, CpuControl's own reading of it): 1.0 = full, the base joint's animation runs */
    kar::auto_ptr<FL_JObj> model;   /* 0x78 the panel model, holder of every player's ply / rankp / lap / basep joints */
    kar::auto_ptr<FL_JObj> winModel[4];       /* 0x7C the finish label for a winner (rank 0; GameLogo_Draw) */
    kar::auto_ptr<FL_JObj> loseModel[4];      /* 0x8C the others' */
    kar::auto_ptr<FL_JObj> finalLapModel[4];  /* 0x9C */
    struct HSD_JObj* ply_jobj[4]; /* 0xAC model's "ply1".."ply4" joints */
    struct HSD_JObj* plynm_jobj[4]; /* 0xBC winModel[i]'s "plynm" joint */
    struct HSD_JObj* rank_jobj[4]; /* 0xCC model's "rankp1".."rankp4" joints */
    struct HSD_JObj* lap_jobj[4][2]; /* 0xDC model's "lap1pN" ([0]: ones digit) / "lap2pN" ([1]: tens digit) joints */
    struct HSD_JObj* base_jobj[4]; /* 0xFC model's "basep1".."basep4" joints */
    PlayerPanel(void* arc, const struct RaceInfo* info);
};                                  /* 0x10C */

/* a 4-byte f32 value class whose operator= copies through a temporary (the GameMode ctors
 * GameModeCameraMove::GameModeCameraMove / GameModeCountDown::GameModeCountDown / GameModeRace::GameModeRace assign
 * values converted through the UnitPow* chains through it; a plain f32 store schedules differently). Structural name;
 * the real one is unknown. */
struct ScaledF32 {
    f32 v;
    ScaledF32() {}
    void set(const F32Value& o) { F32Value c = o; v = c.v; }
    ScaledF32& operator=(const F32Value& o) { set(o); return *this; }
};

struct PlayerCursor {
    virtual ~PlayerCursor() {}
    const struct RaceInfo* info;    /* 0x04 the ctor's info argument (PlayerCursor::PlayerCursor; GameLogo_DrawCursors reads setting / players[i]) */
    kar::auto_ptr<FL_JObj> model[4]; /* 0x08 the player's cursor (PlayerCursor_Update places it at pos_x / pos_y, angle) */
    u8 visible[4];                  /* 0x18 0 (PlayerCursor::PlayerCursor); GameLogo_DrawCursors draws model[i] only
                                     * while set (GameModeCameraMove: the player state's IsCursorVisible,
                                     * a2d_gamemodetuning.cpp: 1) */
    s16 pos_x[4];                   /* 0x1C screen x, 0x140 (centre); PlayerCursor_Update: (pos_x - 320) / scale = joint x */
    s16 pos_y[4];                   /* 0x24 screen y, 0xF0 (centre) */
    ScaledF32 angle[4];             /* 0x2C the cursor joint's rotate z (PlayerCursor_Update); GameModeRace's ctor
                                     * (GameModeRace::GameModeRace) stores 0 degrees converted to radians per player (getScale: deg * pi / 180 * the UnitPow<0> chain, 1) */
    PlayerCursor(ArcHdr* arc, const struct RaceInfo* info);
};                                  /* 0x3C */

struct TimeCountInfo {
    virtual ~TimeCountInfo() {}
    kar::auto_ptr<FL_JObj> model;    /* 0x04 */
    struct HSD_JObj* digits[6];                 /* 0x08 the model's six digit joints (FL_JObj_FindJoint) */
    TimeCountInfo(ArcHdr* arc);
};                                  /* 0x20 */

struct ReplayInfo {
    virtual ~ReplayInfo() {}
    kar::auto_ptr<FL_JObj> model;    /* 0x04 */
    ReplayInfo(ArcHdr* arc);
};                                  /* 0x08 */

struct TimeAttackResult {
    virtual ~TimeAttackResult() {}
    kar::auto_ptr<FL_JObj> timeModel; /* 0x04 the race time display: TimeAttackResult_SetTime sets its "num0".."num5" digit joints */
    kar::auto_ptr<FL_JObj> newRecordModel; /* 0x08 the scene's model 1 (TimeAttackResult::TimeAttackResult): animated / drawn only while newRecord */
    s32 time;                       /* 0x0C TimeAttackResult_SetTime stores the frame count it shows as min/sec/frac */
    u32 frames;                         /* 0x10: unsigned: GameLogo_Update's frames++ > 60 (cmplwi) */
    u8 newRecord;                   /* 0x14 ctor 0; set in mode 1 when GameModeMgr::IsNewRecord answers 1
                                     * (GameModeRace's ctor, replay); GameLogo_Update / GameLogo_Draw animate / draw newRecordModel while
                                     * it is set */
    TimeAttackResult(ArcHdr* arc);
};                                  /* 0x18 */

struct LapTime {
    virtual ~LapTime() {}
    kar::auto_ptr<FL_JObj> lapModel[5]; /* 0x04 one row per lap (LapTime_FinishLap: lap n on row (n - 1) % 5) */
    kar::auto_ptr<FL_JObj> bestLapModel; /* 0x18 the best lap (LapTime_FinishLap) */
    u32 lap;                        /* 0x1C LapTime_FinishLap counts the laps (the "cnt0"/"cnt1" joints) */
    u32 time;                       /* 0x20 the running lap's frames (GameLogo_Update counts, LapTime_FinishLap clears) */
    u32 best_time;                  /* 0x24 -1, then the lowest lap time */
    LapTime(ArcHdr* arc);
};                                  /* 0x28 */

struct LoadingInfo {
    virtual ~LoadingInfo() {}
    u32 frame;                      /* 0x04 frames shown: GameLogo_Update animates and GameLogo_Draw draws the models
                                     * while frame < 0x3C (unsigned, cmplwi) */
    kar::auto_ptr<FL_JObj> models[2];   /* 0x08: two models of the scene the ctor is given, drawn and animated while frame < 0x3C */
    LoadingInfo(ArcHdr* arc, s32 course);
};                                  /* 0x10 */

struct GameLogo : Singleton<GameLogo> {
    const struct RaceInfo* info;    /* 0x04 the ctor's cfg argument; the ctor (GameLogo::GameLogo) hands it to PlayerPanel's and
                                     * PlayerCursor's ctors as their info, GameLogo_Draw reads its setting */
    /* the draw switches of the member screens: GameLogo_Draw / GameLogo_DrawCursors draw a screen's models only
     * while its byte is set; the game modes set them (GameModeMgr's ctor __ct__11GameModeMgrFP8RaceInfo the loading screen,
     * GameModeCameraMove's the panel and cursors, GameModeRace's the panel, time and lap time, GameModeTuning's ctor
     * clears panel, cursors and time) */
    bool drawTimeCount;             /* 0x08 bool: GameModeRace's ctor stores !arg there (GameModeRace::GameModeRace; a u8 store differs) */
    u8 timeRunning;                 /* 0x09 ctor 1; GameLogo_Update counts time only while it is set (and drawTimeCount); a player's
                                     * finish in mode 1 clears it (Update__12GameModeRaceFv) */
    u8 drawPanel;                   /* 0x0A */
    u8 drawCursor;                  /* 0x0B */
    u8 drawReplay;                  /* 0x0C ctor 0; set: the replay info is animated / drawn (unless drawTimeAttack) and the panel,
                                     * ready-go and cursors and the pause screen's update are not (GameLogo_Update, GameLogo_Draw);
                                     * GameModeCountDown's ctor sets it for a replay */
    u8 drawLapTime;                 /* 0x0D */
    u8 drawTimeAttack;              /* 0x0E */
    u8 drawLoading;                 /* 0x0F (while loading.frame < 0x3C) */
    s32 time;                       /* 0x10 the race time in frames: GameLogo_Update counts it while drawTimeCount and shows it */
    kar::auto_ptr<FL_CObj> camera;  /* 0x14 */
    kar::auto_ptr<PauseBase> pause; /* 0x18 the FreeRunResult / NormalPause screen */
    ReadyGoInfo readyGo;            /* 0x1C */
    PlayerPanel panel;              /* 0x2C */
    PlayerCursor cursor;            /* 0x138 */
    TimeCountInfo timeCount;        /* 0x174 */
    ReplayInfo replay;              /* 0x194 */
    TimeAttackResult timeAttack;    /* 0x19C */
    LapTime lapTime;                /* 0x1B4 */
    LoadingInfo loading;            /* 0x1DC */
    GameLogo(ArcHdr* arc, const RaceInfo* cfg); /* __ct__8GameLogoFP6ArcHdrPC8RaceInfo */
    ~GameLogo() {}
};                                  /* 0x1EC (the GameModeOperate_Component ctor's next member follows at +0x1EC) */

extern "C" {
/* functions defined in the a2d files of this header's classes */
HermitCurve RumbleHandle2_GetOffHCurve(); /* the curve-edit folder's keys: RumbleHandle2_offHCurve, 5 */
HermitCurve RumbleHandle2_GetOffCurve();
HermitCurve RumbleHandle2_GetOnCurve();
f32 PlayerCursor_cos(f32 x);
f32 PlayerCursor_sin(f32 x);
void __ct__3VecFv(f32* p);
u8 EnemyMgr_CrossesWalls(struct EnemyMgr* self, const struct Vec* __restrict a, const struct Vec* __restrict b, u32 i, u32 end, f32 scale);
void EnemyMgr_StraightenRoute(struct EnemyMgr* self);
bool EnemyMgr_FindSector(struct EnemyMgr* self, struct Vec* pos, u32* idx, f32* routePos, f32* side, f32* width);
s8 EnemyMgr_IsInsideWalls(struct EnemyMgr* self, struct Vec* pos, u32 idx);
void EnemyMgr_ShiftRouteInside(struct EnemyMgr* self);
f32 EnemyMgr_cos(f32 x);
f32 EnemyMgr_sin(f32 x);
u8 EnemyMgr_SegmentsCross(Vec3* a, Vec3* b, Vec3* c, Vec3* d);
f32 EnemyMgr_DistToLine(struct Vec* a, struct Vec* b, struct Vec* c);
f32 Kirby_sin(f32 x);
f32 Kirby_cos(f32 x);
struct GameMenu_Camera;
struct GameMenu_Info;
struct GameMenu_Sound;
struct Kirby;
void Kirby_OnBump(struct Kirby* self);   /* empty; KirbyMgr_CollideKirbys calls it for both Kirbys of a bump */
struct GameMenu_Camera;
struct GameMenu_Enemy;
struct GameMenu_Field;
struct GameMenu_Info;
struct GameMenu_Manpu;
struct GameMenu_QuakeMenu;
struct GameMenu_RumbleTop;
struct GameMenu_Sound;
struct KirbyMgr;
struct MgrObjList;
struct SelectMode;
void KirbyMgr_Draw(struct KirbyMgr* self);
/* the game modes' calls into the game object's GameLogo */
void GameLogo_Update(GameLogo* self);
void GameLogo_DrawCursors(GameLogo* self);
void GameLogo_Draw(GameLogo* self);
void PlayerPanel_HidePlayers(PlayerPanel* self, s32 flag);
void PlayerPanel_SetRank(PlayerPanel* self, s32 i, u32 rank);
void PlayerPanel_StartFinish(PlayerPanel* self, s32 i);
void LapTime_FinishLap(LapTime* s);
struct GameSession;
void GameSession_Update(struct GameSession* arg);

void TimeAttackResult_SetTime(struct TimeAttackResult* self, u32 time);
}

#endif
