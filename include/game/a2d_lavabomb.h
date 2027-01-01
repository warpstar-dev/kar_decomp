#include "game/a2d_effector.h"        /* Sphere; ahead of the guard: it includes this header in front of BG4000 */
#ifndef _GAME_A2D_LAVABOMB_H_
#define _GAME_A2D_LAVABOMB_H_

/*
 * a2d_lavabomb.cpp (the assert file name): the lava bombs of the BG4000 (volcano) course's YOGANDAN gimmick.
 * Class names from the RTTI:
 *   LavaBomb          : Course::GimmickHandle
 *   BurnMgr::Sphere   : Sphere, ObjCollect<BurnMgr::Sphere> (+0x14)
 *   LavaBombContainer : Singleton<LavaBombContainer>
 * The container ctor finds each bomb's model joint "*YOGANDAN_AA" (the last two letters
 * advanced by row and index), then the joints asserted by name in a2d_lavabomb.cpp: "*PTCL_YOGANDAN_DA*"
 * (bulletjb), "*PTCL_YOGANDAN_CR*" (crushjb) and "*hit*" (groundjb), and FL_JObj_FindDObjNameUnder's "GROUND_YOGANDAN*".
 * The container sits at BG4000 + 0x18 (0x3C bytes, up to BG4000's vector at 0x54).
 */

#include "types.h"
#include "game/a2d_effect.h"          /* EffectHandle */
#include "game/a2d_cpuobstaclehandle.h"   /* CpuObstacleHandle */
#include "game/heap.h"
#include "game/singleton.h"
#include "msl/vector_t.h"

namespace BurnMgr {
    struct Sphere;
}

/* BurnMgr::Sphere: the sphere a lava bomb burns what it touches with (no ctor of its own: LavaBomb's ctor
 * writes each base level in turn). */
struct BurnMgr::Sphere : ::Sphere, ObjCollect<BurnMgr::Sphere> {
};                          /* 0x20 */

/* LavaBomb states (state): 0 idle (counted in *idle), 1 erupting (the model animation runs), 2 cooling down
 * (timer, then back to idle). */
#define LAVABOMB_BASE Course::GimmickHandle
struct LavaBomb : LAVABOMB_BASE {
    s32 row;                /* 0x04 ctor: the row of the "*YOGANDAN_AA" joint name */
    s32 index;              /* 0x08 ctor: the index within the row (LavaBombContainer::LaunchBig picks bombs by it) */
    char* groundName;       /* 0x0C FL_JObj_FindDObjNameUnder(arc, jobj, "GROUND_YOGANDAN*"); LavaBombContainer::OnGroundHit strcmps it */
    HSD_JObj* jobj;         /* 0x10 the bomb's model joint (its animation: HSD_JObjReqAnimAll) */
    HSD_JObj* bulletjb;     /* 0x14 "*PTCL_YOGANDAN_DA*": effect 0x28B3 attached; the sphere follows it */
    HSD_JObj* crushjb;      /* 0x18 "*PTCL_YOGANDAN_CR*": effect 0x28B6 attached */
    HSD_JObj* groundjb;     /* 0x1C "*hit*" */
    u16* idle;              /* 0x20 &container->idle: ++ back to state 0, -- leaving it */
    u16* count;             /* 0x24 &container->count */
    s32 state;              /* 0x28 */
    u8 var_hitSphereOn;                 /* 0x2C nonzero: the sphere is moved onto bulletjb and armed (sphereActive); this TU only clears it */
    u8 pad2D;
    u16 timer;              /* 0x2E countdown (FL_RandSpread) */
    BurnMgr::Sphere sphere; /* 0x30 */
    u8 sphereActive;        /* 0x50 1 while the burn sphere is placed on bulletjb (radius 3, LavaBomb::Update), else 0 */
    u8 pad51[3];
    EffectHandle bulletEffect;  /* 0x54 effect 0x28B3 on bulletjb */
    EffectHandle crushEffect;   /* 0xA0 effect 0x28B6 on crushjb */
    u16 frame;              /* 0xEC frames since the eruption started (effects at 2 and 0x78) */
    u8 padEE[2];
    CpuObstacleHandle cpuObstacle;  /* 0xF0 */
    u16 refractTimer;       /* 0xF4 countdown from 0x294 at the launch: cpuObstacle is enabled
                             * while it is 1..0x21C */
    u8 padF6[2];
    LavaBomb(HSD_JObj* jobj, HSD_JObj* bulletjb, HSD_JObj* crushjb, HSD_JObj* groundjb, char* groundName, u16* count, u16* idle,
             s32 row, s32 index);
    virtual ~LavaBomb() {}
    virtual void slot1() {}
    void Reset();           /* state 2, then LavaBomb_ReturnToIdle; var_hitSphereOn = 0 */
    void Update();          /* the per-frame update of the states */
    void Draw();            /* empty */
};                          /* 0xF8 */
#undef LAVABOMB_BASE

extern "C" {
void LavaBomb_ReturnToIdle(LavaBomb* self);   /* state 2 -> idle: timer / frame cleared, ++*idle */
}

struct LavaBombContainer : Singleton<LavaBombContainer> {
    Vector<LavaBomb*> bombs;   /* 0x04 */
    u16 count;              /* 0x10 bombs found (the ctor stops past 0x10) */
    u16 rowCount[3];        /* 0x12 bombs per row */
    u16 idle;               /* 0x18 bombs in state 0 (LavaBomb::idle points here; Reset clears it) */
    u16 sel[17];            /* 0x1A LavaBombContainer::LaunchBig: the bomb indices FL_RandPickIndices picks */
    LavaBombContainer(u8 make, struct FL_JObj* arc);
    void Update();          /* every bomb's: the callers are BG4000's slots */
    void Draw();
    void Reset();
    void LaunchBig(u16 n, s32 type);
    void LaunchRandom(f32 f, s32 type);
    void OnGroundHit(GroundQuery* q);
    virtual ~LavaBombContainer()    /* deletes every bomb, then the vector's storage */
    {
        for (u32 i = 0; i < bombs.size; i++) {
            delete bombs.data[i];
        }
    }
};                          /* 0x3C */


#endif
