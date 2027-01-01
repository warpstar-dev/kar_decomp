#ifndef _GAME_A2D_DASHBORD_H_
#define _GAME_A2D_DASHBORD_H_

/*
 * The dash panels of a course (class names from the RTTI):
 *   DashBord          : Course::GimmickHandle          (__vt__8DashBord 804E0EA8; dtor __dt__8DashBordFv)
 *   DashBordContainer : Singleton<DashBordContainer>  (__vt__17DashBordContainer 804E0E60; ctor
 *                       __ct__17DashBordContainerFUcP7FL_JObjllPfPfPfUl, dtor __dt__17DashBordContainerFv
 *                       DashBordContainer::~DashBordContainer)
 * The container ctor picks `n` panel numbers (FL_RandPickIndices into ids), builds each panel's two joint names from the
 * DashBord_JointNames patterns (the number written into the last two characters) and makes a DashBord for every pair of
 * joints found. DashBord layout from its inline ctor (expanded by the container ctor; `new DashBord` = 0x74) and its
 * dtor (CpuObstacleHandle, then EffectHandle). C++ only.
 */

#include "types.h"
#include "game/a2d_base.h"          /* Course::GimmickHandle */
#include "game/a2d_effect.h"        /* EffectHandle */
#include "game/a2d_cpuobstaclehandle.h" /* CpuObstacleHandle */
#include "game/singleton.h"
#include "msl/vector_t.h"

typedef struct HSD_JObj HSD_JObj;

struct DashBord : Course::GimmickHandle {
    s32 state;              /* 0x04 1: shown and animated (kind 2), 0: hidden; 3 / 4 ask DashBord::Update to show / hide it
                             * (DashBordContainer::OnGroundHit sets 3 when a kart touches a hidden panel) */
    s32 kind;               /* 0x08 the ctor's kind (0..3): picks the animation end frame and whether it is a CPU obstacle (0 and 2) */
    HSD_JObj* jobj;         /* 0x0C the panel joint */
    char* name;             /* 0x10 FL_JObj_FindDObjNameUnder(arc, second joint, ...) */
    f32* boostSpeed;                    /* 0x14: the container ctor's per-kind argument: the boost speed (BG info's dashPanelASpeed
                             * / dashPanelBSpeed); DashBordContainer::OnGroundHit reads it when the panel boosts a kart */
    u16 cooldown[4];        /* 0x18 ctor 0; per player (KirbyHandle::GetPlayer, DashBordContainer::OnGroundHit): frames until the panel boosts that kart
                             * again (set to 20; DashBord::Update counts them down) */
    EffectHandle effect;    /* 0x20 */
    CpuObstacleHandle cpuObstacle;  /* 0x6C CpuObstacleHandle_SetJObj(&cpuObstacle, 6, jobj, ..) for kinds 0 / 2 */
    u8 active;              /* 0x70 ctor 1; DashBordContainer::SetActiveNum sets it on the first n panels only (n clamped to the container's
                             * count); DashBordContainer::OnGroundHit boosts karts on active panels only */
    DashBord(char* name, HSD_JObj* jobj, s32 kind, f32* x14);   /* a2d_dashbord.cpp */
    virtual ~DashBord() {}
    virtual void slot1() {}
    void Reset();           /* the panel's reset (DashBordContainer::Reset, DashBordContainer::SetActiveNum) */
    void Update();          /* the panel's frame (DashBordContainer::Update) */
};                          /* 0x74 */

struct DashBordContainer : Singleton<DashBordContainer> {
    u16 ids[16];            /* 0x04 the panel numbers FL_RandPickIndices picked */
    Vector<DashBord*> panels;   /* 0x24 */
    s32 count;              /* 0x30 panels made (one per vector entry); DashBordContainer::SetActiveNum clamps its n to it */
    s32 activeCount;        /* 0x34 ctor: count once all are made; DashBordContainer::Update reactivates the first n panels
                             * (DashBordContainer::SetActiveNum) when its n differs and stores it here; 0 stops the panels' frames */
    u32 boosts[4];          /* 0x38 per player (KirbyHandle::GetPlayer): boosts taken, saturating at 0xFFFFFFFF (DashBordContainer::OnGroundHit); the resets
                             * DashBordContainer::Reset / DashBordContainer::SetActiveNum clear them */
    DashBordContainer(u8 flag, struct FL_JObj* arc, s32 n, s32 max, f32* a, f32* b, f32* c, u32 opts);
    virtual ~DashBordContainer()    /* deletes every panel, then the vector's storage */
    {
        for (u32 i = 0; i < panels.size; i++) {
            delete panels.data[i];
        }
    }
    void Update(s32 activeCount);
    void Reset();
    void SetActiveNum(s32 n);
    void OnGroundHit(GroundQuery* b);
};                          /* 0x48: BG0000 (0x74, CourseFactory::CourseFactory) embeds it at 0x2C */

extern "C" {
void DashBord_Start(DashBord* obj);    /* starts its animation; kinds 0 / 2 also become a CPU obstacle */
}

#endif
