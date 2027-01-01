#ifndef _GAME_A2D_GRINDRAIL_H_
#define _GAME_A2D_GRINDRAIL_H_

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_cpuobstaclehandle.h" /* the CpuObstacle handle */
#include "game/fl_jobj.h"
#include "game/kar_cpp.h"
extern "C" void HSD_JObjSetFlagsAll(struct HSD_JObj* jobj, u32 flags);

/*
 * The BG8000 course's grind rails (RTTI GrindRail, vtable __vt__9GrindRail; GrindRailContainer).
 *
 * BG8000 (game/a2d_bg8000.h) holds the container; Update__9GrindRailFv counts the rails whose state is non-zero through
 * BG8000_instance.
 *
 * A rail has two elements (elems[2]); a rider is put on one of them (OnGroundHit__9GrindRailFP11GroundQuery: a weighted
 * coin, forced to 1 at every third pick equal to the one before) in the element's first free runner slot.
 * GrindElem_MoveRider moves the runners along the element's path joint.
 */

struct HSD_JObj;

/* One rider on a rail element (0x54; GrindElem_MoveRider RailRunner, OnGroundHit__9GrindRailFP11GroundQuery's slot). */
typedef struct GrindRunner {
    struct KirbyHandle* kirby; /* 0x00 (OnGroundHit__9GrindRailFP11GroundQuery: StartGrind; GrindElem_MoveRider: IsPushing, the pos / dir / vel getters and setters) */
    struct HSD_JObj* jobj;  /* 0x04 the rail path joint (its aobj runs along the rail) */
    s32 state;              /* 0x08 0 free (OnGroundHit__9GrindRailFP11GroundQuery's free-slot scan), 1 enter, 2 approach, 3 ride, 4 leave */
    f32 x0C;                /* 0x0C GrindRail ctor (__ct__9GrindRailFlP7FL_JObj) 0.0f */
    f32 speed;              /* 0x10 */
    Vec3 dir;               /* 0x14 */
    Vec3 exitDir;           /* 0x20 */
    Vec3 pos;               /* 0x2C */
    Vec3 vel;               /* 0x38 set from KirbyHandle::GetVel when the rider is attached (OnGroundHit__9GrindRailFP11GroundQuery) */
    f32 frames;             /* 0x44 */
    f32 length;             /* 0x48 */
    f32 frame;              /* 0x4C the path animation's current value */
    u32 count;              /* 0x50 */
} GrindRunner;

/* An element's six BG8000 info values (BG8000Info rail<n><A|B>*, a2d_bginfo.h: the GrindRail ctor __ct__9GrindRailFlP7FL_JObj stores
 * their addresses, element A the rail<n>A ones, B the rail<n>B ones). */
typedef struct GrindParams {
    f32* maxSpeed;          /* 0x00 rail<n>XMaxSpeed [km/h] */
    f32* minSpeed;          /* 0x04 rail<n>XMinSpeed [km/h] */
    f32* accel;             /* 0x08 rail<n>XAccel [m/f/f] */
    f32* pushAccel;         /* 0x0C rail<n>XPushAccel [m/f/f] */
    f32* pushSpeed;         /* 0x10 rail<n>XPushSpeed [km/h] */
    f32* decel;             /* 0x14 rail<n>XDecel [%] */
} GrindParams;

/* A rail element: four runner slots and its joints (OnGroundHit__9GrindRailFP11GroundQuery shows jobj and model and plays dispModel's range when a
 * rider gets on; Update__9GrindRailFv shows / hides them as the rail opens and closes). */
extern "C" void GrindRunner_Reset(struct GrindElem* elem, GrindRunner* runner); /* frees a runner slot (no rider, path animation at its start) */
typedef struct GrindElem {
    GrindRunner runner[4];  /* 0x000 */
    struct HSD_JObj* jobj;  /* 0x150 the path joint "*GRIND_ED_MODEL_<rail><elem>" (assert "endnull"; GrindElem_MoveRider reads
                             * its rotation) */
    struct HSD_JObj* dispModel; /* 0x154 "LIGHT_<rail><elem>*" (the ctor's assert "dispmodelnull") */
    struct HSD_JObj* model; /* 0x158 "*GRIND_MODEL_<rail><elem>" (assert "modelnull") */
    s32 kind;               /* 0x15C the rail's kind (GrindRail::kind; the ctor's first argument) */
    s32 side;               /* 0x160 the element index (0: A, 1: B) */
    f32 animSpeed;          /* 0x164 */
    GrindParams params;     /* 0x168 */
    /* defined at the head of game/a2d_grindrail.cpp and inlined into __ct__9GrindRailFlP7FL_JObj (`new GrindElem(..)` per element: path
     * joint, dispModel, model and the four runner joints "*GRIND_NULL_<rail><elem><n>"); the out-of-line copy is stripped */
    void Reset()            /* its joints hidden, its lights to the closed range, all four runner slots free */
    {
        HSD_JObjSetFlagsAll(model, 0x10);
        FL_JObj_SetAllAObjRateByFlags(model, 0xFFFF, 0.0f);
        HSD_JObjSetFlagsAll(jobj, 0x10);
        FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjOnceRangeByFlags(dispModel, 0xFFFF, 0.0f, 16.0f);
        FL_JObj_SetAllAObjRateByFlags(dispModel, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(dispModel, 0xFFFF, 0.0f);
        for (u32 i = 0; i < 4; i++) {
            GrindRunner_Reset(this, &runner[i]);
        }
    }
    GrindElem(s32 kind, s32 side, const GrindParams& params, struct HSD_JObj* jobj, struct HSD_JObj* dispModel,
              struct HSD_JObj* model, struct HSD_JObj** runners);
    /* the ctor's auto_ptr holders delete an element with an inline null test before the global one */
    static void operator delete(void* p) { if (p != 0) ::operator delete(p); }
} GrindElem;                /* 0x180 */

extern "C" {
s32 GrindElem_Update(GrindElem* elem);  /* steps the element's four runners (GrindElem_MoveRider each ridden one); non-zero while one rides */
u8 GrindElem_MoveRider(GrindElem* rail, GrindRunner* r);
}
struct GrindRail {
    GrindRail(s32 kind, struct FL_JObj* model);
    ~GrindRail() {}
    virtual void OnGroundHit(struct GroundQuery* q);   /* puts a rider on the rail */
    void Close();           /* state 0, elem -1, a random railAvgWait before it opens, startModel hidden */
    void Update();          /* the per-frame state step (open / riders on / close sequence, timer) */
    void Reset()
    {
        prev_elem = -1;
        repeat = 0;
        FL_JObj_SetAllAObjOnceRangeByFlags(dispModel_, 0xFFFF, 0.0f, 16.0f);
        FL_JObj_SetAllAObjRateByFlags(dispModel_, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(dispModel_, 0xFFFF, 0.0f);
        Close();
        for (u32 j = 0; j < 2; j++) {
            elems[j]->Reset();
        }
    }
    void StartRide();       /* state = 2 (riders on), CpuObstacleHandle_Enable(&cpuObstacle) */

    char* name;             /* 0x04 the start part's name, compared with the name of the ground part under the rider (OnGroundHit__9GrindRailFP11GroundQuery) */
    struct HSD_JObj* startModel_; /* 0x08 "*GRIND_ST_MODEL_<rail>" (the ctor's assert "startModel_"); hidden (flag 0x10)
                             * while the rail is closed (Update__9GrindRailFv) */
    struct HSD_JObj* dispModel_; /* 0x0C "LIGHT_<rail>_*" (assert "dispModel_"); its open / close animation (Update__9GrindRailFv) */
    kar::auto_ptr<GrindElem> elems[2];  /* 0x10 */
    s32 elem;               /* 0x18 the element the last rider was put on (-1: none; OnGroundHit__9GrindRailFP11GroundQuery, Update__9GrindRailFv) */
    s32 prev_elem;          /* 0x1C the one before (OnGroundHit__9GrindRailFP11GroundQuery) */
    u32 repeat;             /* 0x20 picks equal to prev_elem, not cleared by a different one (OnGroundHit__9GrindRailFP11GroundQuery: the third forces element 1 and clears it) */
    s32 kind;               /* 0x24 the ctor's rail index (0..2: joint name suffix A / B / C, BG8000 rail<n> info);
                             * picks the BG8000 info weight of the coin (rail1ARate / rail2ARate / rail3ARate) */
    s32 state;              /* 0x28 Update__9GrindRailFv: 0 closed, 1 open, 2 riders on, 3..5 the close sequence */
    u32 timer;              /* 0x2C frames left in the state */
    CpuObstacleHandle cpuObstacle;  /* 0x30 enabled when the rail opens, disabled when it closes */
}; /* 0x34 */

/* GrindRailContainer : Course::GimmickHandle (__vt__18GrindRailContainer 804E8F60, 3 slots): the course's three rails. */
struct GrindRailContainer : Course::GimmickHandle {
    GrindRailContainer(u8 on, struct FL_JObj* model) : railA(0, model), railB(1, model), railC(2, model), active(on) {}
    virtual ~GrindRailContainer() {}
    virtual void slot1() {}
    virtual void OnGroundHit(struct GroundQuery* q)
    {
        if (active) {
            railA.OnGroundHit(q);
            railB.OnGroundHit(q);
            railC.OnGroundHit(q);
            runnerMax = 0;
        }
    }
    void Reset()
    {
        railA.Reset();
        railB.Reset();
        railC.Reset();
    }
    GrindRail railA;
    GrindRail railB;
    GrindRail railC;
    u8 active;              /* 0xA0 the course's IsYakumonoOn(); gates the rails' state step (BG8000::Update) and OnGroundHit */
    u32 runnerMax;                      /* 0xA4: raised to the highest count of runners on one rail, cleared by OnGroundHit */
}; /* 0xA8 */

extern "C" {
struct CheckLine;
struct CollSphere;
void CheckLine_Reset(struct CheckLine* self);
void CheckLine_Update(struct CheckLine* self);
}

#endif
