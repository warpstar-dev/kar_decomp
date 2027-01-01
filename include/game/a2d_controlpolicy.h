#ifndef _GAME_A2D_CONTROLPOLICY_H_
#define _GAME_A2D_CONTROLPOLICY_H_

/* What drives a Kirby: Kirby::ControlPolicy and the policies behind it, as the classes themselves. */

#include "game/a2d_kirbyfull.h"
#include "game/a2d_gamemode.h"  /* KeyRecord */

/* kar::auto_ptr with the template conversion of the standard one: its delete names the class, so the policies' dtors come out behind the ctor that hands them over.
 * Not in game/kar_cpp.h: as a member of the shared template it holds functions of the HUD and game-mode files back and moves
 * BG1000's tables. The name is ours. */
template <class T>
struct auto_ptr_to_base {
    explicit auto_ptr_to_base(T* p) : ptr(p) {}
    ~auto_ptr_to_base() { delete ptr; }
    T* release()
    {
        T* p = ptr;
        ptr = 0;
        return p;
    }
    template <class Y>
    operator kar::auto_ptr_ref<Y>()
    {
        kar::auto_ptr_ref<Y> r;
        r.p = release();
        return r;
    }

    T* ptr;
};

struct Kirby::ControlPolicy {
    ControlPolicy(Kirby* k) : kirby(k) {}
    virtual ~ControlPolicy() {}
    virtual u8 GetInput(f32* x, f32* y) = 0;    /* the raw stick and, as the result, the push flag */
    virtual bool IsHumanControlled() = 0;
    /* GetInput through the packed 16-bit key format */
    virtual u8 ReadInput(f32* x, f32* y)
    {
        u8 push = GetInput(x, y);
        TopRide_UnpackStickInput(TopRide_PackStickInput(push, *x, *y), x, y, &push);
        return push;
    }

    Kirby* kirby;           /* 0x04 */
};

/* the replay: plays the record back */
struct Kirby::KeyPlayControlPolicy : Kirby::ControlPolicy {
    KeyPlayControlPolicy(KeyRecord* r, Kirby* k) : ControlPolicy(k), record(r) {}
    ~KeyPlayControlPolicy() {}
    virtual u8 GetInput(f32* x, f32* y)
    {
        KeyRecord* rec = record;
        u8 push;
        if (rec->pos < rec->keys.data + rec->keys.size) {
            u16* key = rec->pos;
            rec->pos = key + 1;
            TopRide_UnpackStickInput(*key, x, y, &push);
        }
        return push;
    }
    virtual bool IsHumanControlled() { return 1; }

    KeyRecord* record;      /* 0x08 */
};

/* plays the record back, and appends what it read */
struct Kirby::RecordControlPolicy : Kirby::ControlPolicy {
    RecordControlPolicy(KeyRecord* r, Kirby* k) : ControlPolicy(k), record(r) {}
    ~RecordControlPolicy() {}
    virtual u8 GetInput(f32* x, f32* y)
    {
        KeyRecord* rec = record;
        u8 push;
        if (rec->pos < rec->keys.data + rec->keys.size) {
            u16* key = rec->pos;
            rec->pos = key + 1;
            TopRide_UnpackStickInput(*key, x, y, &push);
        }
        return push;
    }
    virtual bool IsHumanControlled() { return 1; }
    virtual u8 ReadInput(f32* x, f32* y)
    {
        u8 result = ControlPolicy::ReadInput(x, y);
        TopRide_RecordStickInput(record, x, y, result);
        return result;
    }

    KeyRecord* record;      /* 0x08 */
};

/* the pad */
struct Kirby::PlayerControlPolicy : Kirby::RecordControlPolicy {
    PlayerControlPolicy(KeyRecord* r, Kirby* k) : RecordControlPolicy(r, k) {}
    ~PlayerControlPolicy() {}
    virtual u8 GetInput(f32* x, f32* y);
    virtual bool IsHumanControlled() { return 1; }

    u8 padC[4];
};

/* the CPU rider (a2d_cpu_kirby.cpp) */
struct CpuControl : Kirby::ControlPolicy {
    CpuControl(Kirby* kirby, u32 level);
    ~CpuControl() {}
    virtual u8 GetInput(f32* out, f32* y);
    virtual bool IsHumanControlled();
    struct U;

    u8 UpdateState(U* u);
    u8 FollowDrivingLine(U* u);
    u8 FollowRoute(U* u);
    bool SeekItem(U* u);
    u8 SpinAtHazards(U* u);
    bool AttackOrFlee(U* u);
    bool ReactToObstacles(U* u);
    bool CheckNearerOnRoute(U* u, const Vec* pos, f32* dist, f32 lo, f32 hi);
    bool CheckNearerInSight(U* u, const Vec* pos, f32* dist, f32 lo, f32 hi, f32 angle);
    bool CheckRate(f32 rate);       /* rate [%] passes the roll; the roll is redone then, or when the action timer is out */
    void TryQuickSpin(U* u);

    Vec dir;                /* 0x08 the heading the rider steers to (unit vector; GetInput steers by its cross product with
                             * KirbyHandle::GetDir, the debug line runs from GetPos along it) */
    u32 cpuType;            /* 0x14 CpuControlInfo::cpuType[color] */
    s32 color;              /* 0x18 kirby->GetColor(): the player colour (cpuType is per colour) */
    u32 cpuLevel_;          /* 0x1C ctor arg, at most 4 (assert "cpuLevel_ <= 4"); CpuControlInfo::cpuLevel[GetPlayer()] */
    f32 roll;               /* 0x20 a random 0..100 the action rates [%] are compared with (rerolled when the action timer runs
                             * out or a rate exceeds it, CheckRate) */
    s32 var_attack_pushed;  /* 0x24 */
    s32 quickSpin;          /* 0x28 frames of quick spin left (5 when quickSpinRate passes, TryQuickSpin; the stick
                             * alternates -1 / 1 while it counts down) */
    s32 bombWait;           /* 0x2C 30 after a bomb attack starts, counts down before the next one */
    bool debug;             /* 0x30 this rider is CpuControlInfo::debugCpuPlayer - 1 (GetInput then draws its debug lines) */
    f32 steerDelta[9];      /* 0x34 ring of the last 9 |stick - prevSteer| (GetInput keeps the old stick when their sum plus the new
                             * change reaches 2.48) */
    f32 prevSteer;          /* 0x58 last frame's stick x */
    u32 deltaIndex;         /* 0x5C steerDelta's write index */
    u8 prevPush;            /* 0x60 last frame's push button (GetInput's result) */
    u32 dumbTimer;          /* 0x64 frames of dumbTime left (prevSteer / prevPush repeat while it runs) */
    u32 prevState;          /* 0x68 last frame's KirbyHandle::GetStateKind (the roll is redone when it changes) */
    u32 actionTimer;        /* 0x6C CpuControlInfo::actionTimer, counted down per frame */
    u32 jumpFrames;         /* 0x70 frames on a GROUND_JUMP_UK* ground without a push (push after 60) */
    Kirby* var_owner;       /* 0x74 the ctor's Kirby again (its handicap becomes CpuControlInfo::handicapRate[cpuLevel_]) */
};                          /* 0x78 */

/* U: the per-frame CPU work block CpuControl::GetInput builds on its stack (0xBC there) and hands to every decision helper of
 * a2d_cpu_kirby.cpp (UpdateState fills it). No binary name. */
struct CpuControl::U {
    Vec pos;
    Vec vel;                /* Kirby::GetVel: |vel| gives speed, the probe runs along it */
    Vec probe;              /* pos + vel scaled by speed / CpuControlInfo::wallDistConst (the wall-check point ahead) */
    Vec dir;                /* KirbyHandle::GetDir (KirbyWork::dir, the facing; CpuControl::GetInput steers by CpuControl::dir x it) */
    f32 speed;              /* |vel| in km/h (pushSpeed is raised to at least it) */
    f32 charge;             /* KirbyHandle::GetCharge (KirbyWork::charge) */
    f32 pushSpeed;          /* charge / 100 * CpuControlInfo::virtualPushSpeed, at least speed */
    u8 charged;             /* charge > 0 */
    u32 point;              /* the route point the rider is at (EnemyMgr_FindSector) */
    Vec target;             /* the farthest route point ahead (point + 2..14, by bisection) that a line from pos reaches without crossing the walls, else point + 1 */
    u32 targetPoint;        /* its index */
    Vec targetDir;          /* unit vector pos -> target */
    f32 targetDist;         /* |target - pos| */
    Vec nextDir;            /* unit vector target -> the point after it */
    Vec routeDir;           /* unit vector point + 1 -> point + 2 */
    f32 routeDist;          /* distance to the nearer of point and point + 1 */
    f32 x80;                /* cleared, not read */
    f32 targetAngle;        /* angle between targetDir and vel (VecAngle) */
    f32 x88, x8C;           /* cleared, not read */
    u8 probeHit;            /* EnemyMgr_CrossesWalls: the line pos -> probe crosses the route edge */
    u8 targetHit;           /* EnemyMgr_CrossesWalls: the line probe -> target crosses the route edge */
    u8 x92, x93;            /* cleared, not read */
    u8 push;                /* the push button CpuControl::GetInput returns (Kirby::ControlPolicy::GetInput) */
    u8 onRoute;             /* EnemyMgr_FindSector found the route point */
    u8 var_middleWalls;     /* the sector has the middle walls (wall2 set): the target direction is the route direction then */
    u8 var_inObstacle;      /* the rider is inside a type-3 obstacle's radius: the push is let go at the yakumono rate */
    u32 state;              /* KirbyHandle::GetStateKind (CpuControl::prevState keeps it) */
    f32 routePos;           /* EnemyMgr_FindSector: distance along the route (sector start + length share) */
    f32 routeSide;          /* EnemyMgr_FindSector: offset from the sector's middle line */
    f32 routeWidth;         /* EnemyMgr_FindSector: the sector's width there */
    f32 typePushSpeed;      /* CpuControlInfo::typePushSpeed[cpuType] */
    f32 typeItem;           /* CpuControlInfo::typeItem[cpuType] */
    f32 typeAttack;         /* CpuControlInfo::typeAttack[cpuType] */
    f32 typeSpin;           /* CpuControlInfo::typeSpin[cpuType] */

    U()
        : pos(0.0f, 0.0f, 0.0f), vel(0.0f, 0.0f, 0.0f), probe(0.0f, 0.0f, 0.0f), dir(0.0f, 0.0f, 0.0f), speed(0.0f), charge(0.0f), pushSpeed(0.0f),
          charged(0), point(0), target(0.0f, 0.0f, 0.0f), targetDir(0.0f, 0.0f, 0.0f), targetDist(0.0f), nextDir(0.0f, 0.0f, 0.0f),
          routeDir(0.0f, 0.0f, 0.0f), routeDist(0.0f), x80(0.0f), targetAngle(0.0f),
          x88(0.0f), x8C(0.0f), probeHit(0), targetHit(0), x92(0), x93(0), push(0), onRoute(0), var_middleWalls(0), var_inObstacle(0), state(0),
          routePos(0.0f), routeSide(0.0f), routeWidth(0.0f), typePushSpeed(0.0f)
    {
    }
};

/* the tuning mode's: the pad, or the CPU rider while useCpu is set */
struct TuningControl : Kirby::ControlPolicy {
    TuningControl(Kirby* kirby, u32 level);
    ~TuningControl() {}
    virtual u8 GetInput(f32* x, f32* y) { return useCpu ? cpu.GetInput(x, y) : player.GetInput(x, y); }
    virtual bool IsHumanControlled() { return !useCpu; }
    void setCpu(bool on) { useCpu = on; }

    Kirby::PlayerControlPolicy player;  /* 0x08 */
    CpuControl cpu;         /* 0x18 */
    bool useCpu;            /* 0x90 the Kirby folder's CPU row (WidgetKirbyFolder::cpuActive) */
};

#endif
