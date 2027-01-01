#include "types.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_sound.h"
#include "game/gmclearchecker.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_toprideclear.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "game/objcollect.h"
#include "msl/MWRTTI.h"
#include "game/colldobjdesc.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/a2d_stardust.h"
#include "game/a2d_effector.h"
#include "dolphin/os.h"
#include "game/a2d_courseperform.h"
#include "game/heap.h"
inline FreeRunResult* AsFreeRunResult(PauseBase* p) { return dynamic_cast<FreeRunResult*>(p); }
#include "game/a2d_filemenu.h"
inline WinStdBase* AsWinStdBase(Window* w) { return dynamic_cast<WinStdBase*>(w); }
#include "game/a2d_rumblemgr.h"
#include "game/a2d_bg0000.h"
#include "game/a2d_bg1000.h"
#include "game/a2d_bg3000.h"
#include "game/a2d_bg4000.h"
#include "game/a2d_bg8000.h"
#include "game/a2d_bga000.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"

inline GameSession* GetGameSession();

static void reportBestRecord(u32 time) { OSReport("BestRecord(%d)\n", time); }

/* plain statics: their texts stand in front of the records below */
static u8 getFlag(u8 id)
{
    if (id >= 0x78) {
        __assert("a2d_gamesession.cpp", 0xEC, "num < GameHistory::FLAG_MAX");
    }
    return ClearChecker_GetClearKindFlags(1, id);
}

static void open(u8 id)
{
    GetGameSession();
    lbaudio_PlaySFXFullVolume(SFX_info_cck_open);
    ClearChecker_SetNewUnlockNoSfx(1, id);
    OSReport("ClearChecker(%d)\n", id + 1);
}

inline GameSession* GetGameSession() { return dynamic_cast<GameSession*>(Singleton<GameSession>::instance); }

GameSession::GameSession(s32 mode, s32 course, s32 lapNum, s32 xA)
    : mode(mode), course(course), lapNum(lapNum), xA(xA), whirlpoolTotal(0), doodlebugTotal(0),
      grindTotal(0), recordPlayer(-1)
{
    GmTopRideCounters* setup = TopRide_GetCounters();
    RaceInfo* st = RaceInfo_Get();
    u32 n;
    s32 i;

    var_anyNonHuman = 0;
    multiPlayer = 0;
    n = 0;
    for (i = 0; i < 4; i++) {
        if (st->setting.players[i].kind) {
            var_anyNonHuman = 1;
        } else {
            n++;
        }
    }
    if (n >= 2) {
        multiPlayer = 1;
    }
    itemTotal = 0;
    itemKinds = 0;
    for (i = 0; i < 22; i++) {
        itemTotal += setup->items[i];
        if (setup->items[i] != 0) {
            itemKinds++;
        }
    }
    bestTime = 0x7fffffff;
    bestLap = 0x7fffffff;
    if (st->result.var_sessionRecord < st->result.courseRecord) {
        st->result.courseRecord = st->result.var_sessionRecord;
    }
    OSReport("course record=%d time=%d\n", st->result.courseRecord, st->result.recordDate);
}

/* a2d_gamesession.cpp (the assert file name that TopRide_CheckSessionFinalizeObjectives, GameSession_Update and
 * GameSession_Kirby_Update pass to __assert, .data 0x804C7ECC, read through the run's base
 * String__ObjCollect_Template_Window__6 + 0x774): the game session's objective / record bookkeeping,
 * TopRide_CheckSessionFinalizeObjectives..GameSession_Kirby_Update (TopRide_CheckSessionFinalizeObjectives,
 * GameSession_Update, GameSession::Kirby::Kirby, GameSession_Kirby_Update). The file's .data opens at 0x804C7758 with
 * the RTTI run of the headers it includes (the base its functions read the texts through). */

#include "game/a2d_gameobj.h"

static inline KirbyHandle* firstKirbyHandle(void)
{
    return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head);
}

static inline GameSession* getMode(void)
{
    return GetGameSession();
}

static inline const s32& min(const s32& a, const s32& b)
{
    return (a < b) ? a : b;
}

static inline void unlock(u8 id)
{
    if ((u8)(getFlag(id) & 5) == 0) {
        open(id);
    }
}
const T_8048A028 ByteArray_1[7] = {
    { 26, { 0, 0, 0 }, 2580, { { { 1980, 1680 }, { 91, 98 }, { 0, 0 } }, { { 360, 270 }, { 105, 112 }, { 0, 0 } } }, 300, 34, { 0, 0, 0 } },
    { 35, { 0, 0, 0 }, 3120, { { { 2100, 1740 }, { 92, 99 }, { 0, 0 } }, { { 390, 300 }, { 106, 113 }, { 0, 0 } } }, 300, 44, { 0, 0, 0 } },
    { 45, { 0, 0, 0 }, 3720, { { { 3420, 2820 }, { 94, 101 }, { 0, 0 } }, { { 660, 540 }, { 108, 115 }, { 0, 0 } } }, 300, 53, { 0, 0, 0 } },
    { 54, { 0, 0, 0 }, 3180, { { { 2760, 2340 }, { 96, 103 }, { 0, 0 } }, { { 480, 390 }, { 110, 117 }, { 0, 0 } } }, 300, 62, { 0, 0, 0 } },
    { 71, { 0, 0, 0 }, 2580, { { { 2280, 1980 }, { 93, 100 }, { 0, 0 } }, { { 450, 360 }, { 107, 114 }, { 0, 0 } } }, 300, 80, { 0, 0, 0 } },
    { 63, { 0, 0, 0 }, 3720, { { { 3960, 3360 }, { 95, 102 }, { 0, 0 } }, { { 720, 630 }, { 109, 116 }, { 0, 0 } } }, 300, 70, { 0, 0, 0 } },
    { 81, { 0, 0, 0 }, 3480, { { { 3420, 3060 }, { 97, 104 }, { 0, 0 } }, { { 690, 570 }, { 111, 118 }, { 0, 0 } } }, 300, 90, { 0, 0, 0 } },
};

extern "C" void TopRide_CheckSessionFinalizeObjectives(GameSession* self)
{
    bool skip = false;
    GmTopRideCounters* stats = TopRide_GetCounters();
    RaceInfo* res = RaceInfo_Get();
    u32 i;
    KirbyHandle* r;

    for (r = firstKirbyHandle(); r != NULL; r = r->nextT()) {
        s32 idx = r->GetPlayer();
        res->result.resultRank[idx] = r->GetResultRank();
        res->result.raceFrames[idx] = r->GetRaceFrames();
        res->result.finished[idx] = r->IsFinished() != 0;
        if (r->IsHumanControlled() && !r->IsFinished()) {
            skip = true;
        }
    }
    if (getMode()->mode == 1) {
        s32 v = getMode()->bestTime;
        res->result.courseRecord = min(res->result.var_sessionRecord, v);
    }
    if (getMode()->mode == 2) {
        s32 v = getMode()->bestLap;
        res->result.courseRecord = min(res->result.var_sessionRecord, v);
    }
    if (res->result.courseRecord == 0x7FFFFFFF) {
        res->result.courseRecord = 0;
    }
    if (!skip) {
        if (stats->race_total < 0xFF) {
            stats->race_total++;
        }
        switch (self->mode) {
        case 0:
            if (stats->normal_race_total < 0xFF) {
                stats->normal_race_total++;
            }
            break;
        case 1:
            if (self->anyFinished != 0) {
                if (stats->time_attack_goal_total < 0xFF) {
                    stats->time_attack_goal_total++;
                }
            }
            break;
        }
        if (self->multiPlayer != 0) {
            if (stats->multi_race_total < 0xFF) {
                stats->multi_race_total++;
            }
        }
    }
    if (!skip) {
        if (stats->race_total >= 20) {
            unlock(0);
        }
        if (stats->multi_race_total >= 10) {
            unlock(2);
        }
        if (stats->multi_race_total >= 50) {
            unlock(3);
        }
        if (stats->time_attack_goal_total >= 30) {
            unlock(5);
        }
        if (self->anyFinished != 0 && ObjCollect<KirbyHandle>::count >= 2) {
            u32 a = 0;
            u32 b = 0;
            KirbyHandle* r;
            for (r = firstKirbyHandle(); r != NULL; r = r->nextT()) {
                if (r->IsHumanControlled() && r->IsFinished() && r->GetResultRank() == 0) {
                    a = r->GetRaceFrames();
                }
                if (r->GetResultRank() == 1) {
                    b = r->GetRaceFrames();
                }
            }
            if (a != 0 && b != 0) {
                if (b - a >= ByteArray_1[self->course].leadFrames) {
                    unlock(ByteArray_1[self->course].clearId);
                }
            }
        }
    }
    for (i = 0; i < 0x78; i++) {
        getFlag(i);
    }
}
#include "game/a2d_topride.h"
extern "C" {

static inline u8 isOpen(u8 id) { return getFlag(id) & 5; }

static inline void check(u8 id) {
    if (!isOpen(id)) {
        open(id);
    }
}

/* the goals of the course */
static inline void checkCourse(GameSession* arg, GmTopRideCounters* st)
{
    Course::ControlPolicy* v = GetCourse()->policy;
    switch (arg->course) {
    case 0: {
        BG0000* bg = dynamic_cast<BG0000*>(v);
        if (arg->mode == 0 && bg->bombsMade >= 30) {
            check(0x21);
        }
        break;
    }
    case 1:
        dynamic_cast<BG1000*>(v);
        if (st->doodlebug_total >= 50) {
            check(0x2a);
        }
        if (arg->doodlebugTotal >= 20) {
            check(0x2b);
        }
        break;
    case 3: {
        BG4000* bg = dynamic_cast<BG4000*>(v);
        if (arg->mode == 0 && bg->bigEruptions >= 3) {
            check(0x3c);
        }
        break;
    }
    case 4:
        if (st->grind_total >= 50) {
            check(0x4d);
        }
        break;
    case 5:
    case 6:
        break;
    }
}

inline EmberMgr* GetEmberMgr() { return dynamic_cast<EmberMgr*>(Singleton<EmberMgr>::instance); }

void GameSession_Update(GameSession* arg) {
    GmTopRideCounters* st = TopRide_GetCounters();
    u32 i;
    u32 j;

    if (st->lap_total >= 300) {
        check(1);
    }
    if (st->free_lap_total >= 100) {
        check(4);
    }
    if (st->no_item_mask == 0x7f) {
        check(9);
    }
    for (i = 0; i < 7; i++) {
        if (!isOpen(ByteArray_1[i].id)) {
            break;
        }
    }
    if (i == 7) {
        check(10);
    }
    if (arg->itemTotal >= 500) {
        check(11);
    }
    if (st->no_push_mask == 0x7f) {
        check(12);
    }
    for (j = 0; j < 7; j++) {
        if (!isOpen(ByteArray_1[j].id + 1)) {
            break;
        }
    }
    if (j == 7) {
        check(13);
    }
    if (st->laps[arg->course] >= 100) {
        check(ByteArray_1[arg->course].id + 5);
    }
    if (arg->mode == 2) {
        for (i = 0; i < 2; i++) {
            if (arg->bestLap <= ByteArray_1[arg->course].mode[1].thr[i]) {
                check(ByteArray_1[arg->course].mode[1].ids[i]);
            }
        }
    }
    if (st->items[TOPRIDE_ITEM_FOOTBAS] >= 20) {
        check(0x13);
    }
    if (st->items[TOPRIDE_ITEM_CANDY] >= 20) {
        check(0x14);
    }
    if (st->items[TOPRIDE_ITEM_MIKE] >= 20) {
        check(0x15);
    }
    if (GetEmberMgr()->hitMax >= 3) {
        check(0x16);
    }
    if ((u32)GetGrenadeMgr()->hitTotal >= 3) {
        check(0x18);
    }
    if (arg->itemKinds >= 18) {
        check(0x19);
    }
    checkCourse(arg, st);
}
}

GameSession::Kirby::Kirby(::Kirby* kirby) : kirby(kirby)
{
    u32 i;
    lastState = (u8)kirby->GetStateKind(); /* the state kind is a byte (KirbyState slot +0x0C) */
    lastLap = 0;
    for (i = 0; i < 15; i++) {
        (&wallHit)[i] = 0;
    }
    x38 = 0;
    for (i = 0; i < 22; i++) {
        items[i] = 0;
    }
}

#include "game/kar_vector.h"

static inline GameSession* G(void)
{
    return GetGameSession();
}

static inline u8 Chk(u8 id)
{
    return ClearChecker_GetClearKindFlags(1, id) & 5;
}

static inline void Unlock_(u8 id_) {
    if (!isOpen(id_)) {
        open(id_);
    }
}
#define Unlock(idx) Unlock_(idx)

#define INC8(x) if ((x) < 0xFF) (x)++
#define INC16(x) if ((x) < 0xFFFF) (x)++

static inline Course::ControlPolicy* GetCoursePolicy(void)
{
    return GetCourse()->policy;
}

static inline void CheckBG0000Unlocks(Course::ControlPolicy* policy, s32 me)
{
    BG0000* d = dynamic_cast<BG0000*>(policy);
    if (d->dashbord.boosts[me] >= 5) {
        Unlock(0x20);
    }
}

static inline void CheckBG1000Unlocks(Course::ControlPolicy* policy, s32 me)
{
    BG1000* d = dynamic_cast<BG1000*>(policy);
    if (d->wormCatchCount[me] >= 3) {
        Unlock(0x29);
    }
}

static inline void CheckBG3000Unlocks(Course::ControlPolicy* policy, s32 me)
{
    BG3000* d = dynamic_cast<BG3000*>(policy);
    if (d->island.ptr->switchCount[me] >= 5) {
        Unlock(0x33);
    }
    if (d->jumpCount[me] == 0) {
        Unlock(0x34);
    }
}

static inline void CheckBG8000Unlocks(Course::ControlPolicy* policy, s32 me)
{
    BG8000* d = dynamic_cast<BG8000*>(policy);
    if (d->poles.breakCount[me] >= 6) {
        Unlock(0x4F);
    }
}

static inline void CheckBGA000Unlocks(Course::ControlPolicy* policy, s32 me)
{
    BGA000* d = dynamic_cast<BGA000*>(policy);
    if (d->bladeBreakCount[me] == 0) {
        Unlock(0x57);
    }
    if (d->propellerToggleCount[me] >= 10) {
        Unlock(0x58);
    }
    if (d->bladeBreakCount[me] >= 5) {
        Unlock(0x59);
    }
}

inline CourseFactory* GetCourseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

static inline void Fin(CourseFactory* factory, u8 r29)
{
                if (G()->lapNum == CourseFactory_GetLapNum(factory)) {
                    if (G()->bestTime < ByteArray_1[r29].lim4) {
                        Unlock(ByteArray_1[r29].id + 4);
                    }
                }
}

static inline KirbyHandle* __ir15(KirbyHandle* v) { return v; }
extern "C" void GameSession_Kirby_Update(GameSession_Kirby* self)
{
    GmTopRideCounters* r22;
    RaceInfo* r21;
    u32 r31;
    s32 r23;
    u8 r24;
    u8 r25;
    bool r27;
    s32 r26;
    u8 r29;
    u32 i;

    if (self->kirby->IsHumanControlled()) {
        r22 = TopRide_GetCounters();
        r21 = RaceInfo_Get();
        r31 = self->kirby->GetStateKind();
        r23 = self->kirby->PopPickedItem();
        r24 = self->kirby->IsFinished();
        r25 = self->kirby->IsPushing();
        r27 = self->kirby->IsWallHit();
        r26 = self->kirby->GetLap();
        r29 = G()->course;
        if (r23 != -1) {
            if (r22->items[r23] == 0) {
                G()->itemKinds++;
            }
            INC8(r22->items[r23]);
            INC8(self->items[r23]);
            INC16(G()->itemTotal);
            if (!r24) {
                self->pickedItem = 1;
            }
        }
        if (r25 && !r24) {
            self->pushed = 1;
        }
        if (r27 && !r24) {
            self->wallHit = 1;
            self->lapWallHit = 1;
        }
        if (r26 != self->lastLap) {
            if (G()->mode == 0) {
                INC16(r22->lap_total);
            }
            if (G()->mode == 0) {
                INC8(r22->laps[r29]);
            }
            if (G()->mode == 2) {
                INC8(r22->free_lap_total);
            }
            if (!self->lapWallHit && !self->finished) {
                r22->no_wall_lap_mask |= 1 << r29;
            }
            self->lapWallHit = 0;
            if (r24 && !self->finished) {
                if (self->kirby->GetResultRank() == 0 && ObjCollect<KirbyHandle>::count >= 2) {
                    INC8(r22->wins[r29]);
                }
                if (!self->pickedItem && r21->setting.itemAmount != 3 && G()->mode == 0) {
                    r22->no_item_mask |= 1 << r29;
                }
                if (!self->pushed && G()->mode == 0) {
                    r22->no_push_mask |= 1 << r29;
                }
                if (G()->bestTime > self->kirby->GetRaceFrames()) {
                    G()->bestTime = self->kirby->GetRaceFrames();
                    if (G()->mode == 1) {
                        GameSession* g = G();
                        if (GameSession_GetCourseRecord(G()) > g->bestTime) {
                            r21->result.courseRecord = G()->bestTime;
                            r21->result.var_sessionRecord = G()->bestTime;
                            r21->result.recordDate = OSGetTime();
                            G()->recordPlayer = self->kirby->GetPlayer();
                            reportBestRecord(r21->result.courseRecord);
                        }
                    }
                }
            }
            if (G()->bestLap > self->kirby->GetLastLapFrames()) {
                G()->bestLap = self->kirby->GetLastLapFrames();
                if (G()->mode == 2) {
                    GameSession* g = G();
                        if (GameSession_GetCourseRecord(G()) > g->bestLap) {
                        r21->result.courseRecord = G()->bestLap;
                        r21->result.var_sessionRecord = G()->bestLap;
                        r21->result.recordDate = OSGetTime();
                        G()->recordPlayer = self->kirby->GetPlayer();
                        reportBestRecord(r21->result.courseRecord);
                    }
                }
            }
        }
        if (r31 != self->lastState && G()->mode == 0) {
            switch ((s32)r31) {
            case 1:
                INC8(self->quickSpins);
                break;
            case 13:
                INC8(r22->doodlebug_total);
                INC8(G()->doodlebugTotal);
                break;
            case 14:
                INC8(r22->grind_total);
                INC8(self->grinds);
                INC8(G()->grindTotal);
                break;
            case 9:
                INC8(self->whirlpools);
                INC8(G()->whirlpoolTotal);
                break;
            }
        }
        if (G()->mode == 0 && r23 != -1 && self->items[r23] >= 3) {
            Unlock(0xE);
        }
        if (r31 == 0x1F && self->kirby->GetMaxHitPlayers() >= 3) {
            Unlock(0x17);
        }
        if (r24 && !self->finished) {
            self->finished = 1;
            G()->anyFinished = 1;
            if (self->kirby->GetResultRank() == 0 && ObjCollect<KirbyHandle>::count >= 2) {
                s32 me = self->kirby->GetPlayer();
                KirbyHandle* p;
                u8 near;
                u8 two;
                switch ((s32)r31) {
                case 1:
                    Unlock(0xF);
                    break;
                case 27:
                    Unlock(0x10);
                    break;
                }
                if (!self->pickedItem && r21->setting.itemAmount != 3) {
                    Unlock((u8)ByteArray_1[r29].id);
                }
                if (!self->pushed) {
                    Unlock(ByteArray_1[r29].id + 1);
                }
                for (i = 0; i < 4; i++) {
                    for (p = __ir15(dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head)); p != NULL; p = p->nextT()) {
                        if (i == p->GetPlayer()) {
                            break;
                        }
                    }
                    if (p != NULL && r21->setting.players[i].kind != 0 && r21->setting.players[i].cpu_level == 4) {
                        Unlock(ByteArray_1[r29].id + 2);
                        break;
                    }
                }
                if (r22->wins[r29] >= 10) {
                    Unlock(ByteArray_1[r29].id + 3);
                }
                if (!self->wallHit) {
                    Unlock(7);
                }
                if (self->quickSpins >= 20) {
                    Unlock(8);
                }
                Course::ControlPolicy* policy = GetCoursePolicy();
                switch (r29) {
                case 0:
                    CheckBG0000Unlocks(policy, me);
                    break;
                case 1:
                    CheckBG1000Unlocks(policy, me);
                    break;
                case 2:
                    CheckBG3000Unlocks(policy, me);
                    break;
                case 3:
                    if (r31 == 0x17) {
                        Unlock(0x3D);
                    }
                    break;
                case 5:
                    if (self->whirlpools >= 5) {
                        Unlock(0x45);
                    }
                    break;
                case 4:
                    if (self->grinds >= 5) {
                        Unlock(0x4E);
                    }
                    CheckBG8000Unlocks(policy, me);
                    break;
                case 6:
                    CheckBGA000Unlocks(policy, me);
                    break;
                }
                near = 0;
                two = 0;
                for (p = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); p != NULL; p = p->nextT()) {
                    if (me != p->GetPlayer()) {
                        s32 d = r26 - p->GetLap();
                        if (d <= 1) {
                            near = 1;
                            break;
                        }
                        if (d == 2) {
                            two = 1;
                        }
                    }
                }
                if (!near) {
                    Unlock(0x11);
                    if (!two) {
                        Unlock(0x12);
                    }
                }
                for (i = 0; i < 7; i++) {
                    if (r22->wins[i] == 0) {
                        break;
                    }
                }
                if (i == 7) {
                    Unlock(6);
                }
            }
            if (G()->mode == 1) {
                const T_8048A028* e = &ByteArray_1[r29];
                for (i = 0; i < 2; i++) {
                    if (G()->bestTime <= e->mode[0].thr[i]) {
                        Unlock(ByteArray_1[r29].mode[0].ids[i]);
                    }
                }
            }
            if (G()->mode == 0) {
                Fin(GetCourseFactory(), r29);
            }
        }
        self->lastState = r31;
        self->lastLap = r26;
    }
}

extern "C" void fn_GameSession_Kirby_Finalize(GameSession_Kirby* self)
{
}

u32 GameSession_GetCourseRecord(struct GameSession* self)
{
    s32 r = RaceInfo_Get()->result.courseRecord;
    if (r == 0) {
        r = 0x7FFFFFFF;
    }
    return r;
}

static inline GameSession* gameSession(void)
{
    return GetGameSession();
}

static inline s32 getStoredRecord(void)
{
    s32 v = RaceInfo_Get()->result.var_storedRecord;
    if (v == 0) {
        v = 0x7FFFFFFF;
    }
    return v;
}

static inline s32 getCourseRecord(void)
{
    s32 v = RaceInfo_Get()->result.courseRecord;
    if (v == 0) {
        v = 0x7FFFFFFF;
    }
    return v;
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

extern "C" u8 GameSession_CheckNewRecord(GameSession* self, u32 id)
{
    KirbyHandle* p;
    s32 lim;
    for (p = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); p != NULL; p = p->nextT()) {
        if (id == p->GetPlayer()) {
            break;
        }
    }
    if (p != NULL) {
        if (p->GetPlayer() == gameSession()->recordPlayer) {
            lim = getStoredRecord();
            if (lim > getCourseRecord()) {
                lim = getCourseRecord();
            }
            if (gameSession()->mode == 1 && lim == p->GetRaceFrames()) {
                return 1;
            }
            if (gameSession()->mode == 2 && lim == p->GetLastLapFrames()) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

