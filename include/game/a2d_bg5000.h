#ifndef _GAME_A2D_BG5000_H_
#define _GAME_A2D_BG5000_H_

/* The course class of a2d_bg5000.cpp. Include after game/a2d_effector.h. */

#include "game/a2d_effector.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_cpuobstaclehandle.h"

/* BG5000_Takitubo (no RTTI; ctor BG5000_Takitubo::BG5000_Takitubo): a
 * whirlpool of the BG5000 course, 0x120 bytes (__ct__6BG5000Fv's operator new). Layout from that ctor and the inline dtor
 * __ct__6BG5000Fv's auto_ptr assignments expand. */
struct BG5000_Takitubo {
    struct HSD_JObj* jobj_;             /* 0x000 ctor argument (asserted non-NULL) */
    struct HSD_JObj* exitjobj_;         /* 0x004 ctor argument */
    struct HSD_JObj* ptcljobjU_;        /* 0x008: ctor argument; BG5000_Takitubo_Update sets effect0 at its world position */
    struct HSD_JObj* ptcljobjD_;        /* 0x00C: ctor argument; BG5000_Takitubo_Update sets effect1 at its world position */
    u8 setUp;                           /* 0x010: the ctor's setUp argument (the course policy's IsYakumonoOn()): nonzero sets the whirlpool up */
    EffectorWhirlpool whirlpool;    /* 0x014 */
    EffectHandle effect0;           /* 0x07C */
    s32 effect0Id;                  /* 0x0C8 ctor argument; BG5000_Takitubo_Update kills effect0 and sets this id again */
    EffectHandle effect1;           /* 0x0CC */
    s32 effect1Id;                  /* 0x118 ctor argument; likewise for effect1 */
    CpuObstacleHandle cpuObstacle;  /* 0x11C */
    BG5000_Takitubo(u8 setUp, struct HSD_JObj* j0, struct HSD_JObj* j1, struct HSD_JObj* j2, s32 id0, struct HSD_JObj* j3, s32 id1); /* BG5000_Takitubo::BG5000_Takitubo */
    ~BG5000_Takitubo();
};                                  /* 0x120 */

/* BG5000 : Course::ControlPolicy (RTTI; __vt__6BG5000, 10 slots: the dtor BG5000::~BG5000, slot 9 Reset__6BG5000Fv):
 * the policy of course 5. Layout from its ctor __ct__6BG5000Fv (a2d_bg5000.cpp: the two whirlpools, a
 * Course::GimmickHandle and a BG5000::River on the Course archive's joints). */
class BG5000 : public Course_ControlPolicy {
public:
    BG5000();
    struct River;
    struct Sea;
    virtual void Update();                       /* 1: declared ahead of the dtor (the table stands with it) */
    virtual void Draw();                       /* 2 */
    virtual void OnWallHit(WallQuery* q);           /* 6 */
    virtual void OnGroundHit(GroundQuery* q);         /* 7 */
    virtual void OnSegmentHit(SegmentQuery* q);        /* 8 */
    virtual void Reset();                       /* 9 */
    virtual ~BG5000();
    kar::auto_ptr<BG5000_Takitubo> whirlpoolL;      /* 0x04 the whirlpool on the "TAKITUBO_L" joints (滝壺: the plunge pool) */
    kar::auto_ptr<BG5000_Takitubo> whirlpoolR;      /* 0x08 the one on the "TAKITUBO_R" joints */
    kar::auto_ptr<Sea> sea;
    kar::auto_ptr<River> river;
};

/* BG5000::River : Course::GimmickHandle (vtable 804E7AB4, 2 slots) */
struct BG5000::River : Course::GimmickHandle {
    River(u8 on) : yakumonoOn(on) {}
    virtual ~River() {}
    virtual void slot1();       /* empty */
    u8 yakumonoOn;          /* the BG5000 ctor (a2d_bg5000.cpp): its Course::ControlPolicy IsYakumonoOn(); the river only
                             * pushes a Kirby while it is set (BG5000_River_OnGroundHit, BG5000_River_OnSegmentHit) */
};

/* BG5000::Sea : Course::GimmickHandle (vtable 804E7ADC, 2 slots; built by the BG5000 ctor, kept in BG5000::sea; update BG5000_Sea_Update from BG5000 slot 1): the sea's
 * wave animation. jobj_ / texjobj_ are the ctor's assert expressions (a2d_bg5000.cpp lines 0x15D / 0x15E). */
struct BG5000::Sea : Course::GimmickHandle {
    Sea(u8 yakumonoOn, struct HSD_JObj* model, struct HSD_JObj* texture);
    virtual ~Sea() {}
    virtual void slot1();       /* empty */
    struct HSD_JObj* jobj_; /* 0x04 the sea model (all AObjs): "SEA_ANIMACTION" (FL_JObj_FindJoint, __ct__6BG5000Fv) */
    struct HSD_JObj* texjobj_; /* 0x08 the texture joint (AObj flag 0x20 follows the sea): "SEA_ANIMLOOP" */
    f32 rate;               /* 0x0C animation rate (BG5000Info::seaAnimRate) */
    f32 loopStart;          /* 0x10 loop range of the current wave animation */
    f32 loopEnd;            /* 0x14 */
    s32 state;              /* 0x18 0 start, 1 calm, 2 small, 3 mid, 4 large waves */
    u32 calmFrames;         /* 0x1C calm frames left (BG5000Info::seaCalmMin/MaxFrames) */
    f32 drag;               /* 0x20 seaDragSmall/Mid/Large times the wave phase's sine; BG5000_Sea_OnGroundHit pushes riders by it */
    u8 yakumonoOn;          /* 0x24 the ctor's flag: BG5000's Course::ControlPolicy IsYakumonoOn() (as the river's);
                             * 0 keeps the sea calm (no wave animations: BG5000_Sea_StartCalm / BG5000_Sea_Update) */
};              /* 0x28 */

typedef BG5000::River BG5000_River;
typedef BG5000::Sea BG5000_Sea;
extern "C" {
void BG5000_Sea_StartWave(BG5000_Sea* w);
void BG5000_Sea_Update(BG5000_Sea* w);
void BG5000_Sea_OnGroundHit(BG5000_Sea* sea, GroundQuery* q);
void BG5000_Sea_OnSegmentHit(BG5000_Sea* sea, SegmentQuery* x);
void BG5000_River_OnGroundHit(BG5000_River* river, GroundQuery* q);
void BG5000_River_OnSegmentHit(BG5000_River* bg, SegmentQuery* x);
}

#endif
