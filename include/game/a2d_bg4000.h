#ifndef _GAME_A2D_BG4000_H_
#define _GAME_A2D_BG4000_H_

/* The course class of a2d_bg4000.cpp. */

#include "game/a2d_effector.h"
#include "game/a2d_objlist.h"
#include "game/a2d_lavabomb.h"
#include "game/a2d_coursepolicy.h"

/* BG4000 (the volcano course, a2d_bg4000.cpp; __vt__6BG4000) : Course::ControlPolicy. BG4000_instance is the live one (set by the
 * ctor, cleared by the dtor). Reset stands ahead of the dtor: the table belongs to its file. */
struct BG4000 : Course::ControlPolicy {
    BG4000();
    struct Bomb;
    virtual void Update();                      /* 1 */
    virtual ~BG4000();
    virtual void Draw();                        /* 2 */
    virtual void OnWallHit(WallQuery* q);       /* 6 */
    virtual void OnGroundHit(GroundQuery* q);   /* 7 */
    virtual void Reset();                       /* 9 (the ctor's last call) */
    MagmaPlateContainer magmaPlates; /* 0x04 built with IsYakumonoOn(), the course archive and 6; the dtor's
                                 * teardown */
    LavaBombContainer lavaBombs; /* 0x18 (__ct__17LavaBombContainerFUcP7FL_JObj) */
    Vector<Lbl8033C7D8*> craters; /* 0x54 the three Lbl8033C7D8 on the "WALL_SW_MAGMA_A..C*" joints (the dtor
                                 * deletes each) */
    typedef ObjList<Bomb, 32> BombList;
    BombList bombs;             /* 0x60 */
    void* bombDesc;             /* 0x74 the desc of the course item Course_ControlPolicy_FindPart finds by "KAZANDAN*"
                                 * (the eruptions' Bomb ctor desc, Lbl8033C7D8::OnWallHit / Lbl8033C7D8::Update; as
                                 * BG0000::bombDesc) */
    EffectHandle effect;        /* 0x78 */
    struct HSD_JObj* mapEffectJObj_; /* 0xC4 the "*PTCL_HINOKO*" joint (the ctor's assert expression, a2d_bg4000.cpp
                                      * line 0x108) */
    u8 bigEruptions;            /* 0xC8 ctor 0; +1 per big eruption a crater's full gauge starts, saturating at 0xFF
                                 * (Lbl8033C7D8::Update) */
    u8 bombsMade;               /* 0xC9 ctor 0; +1 per Bomb ctor (BG4000::Bomb::Bomb), saturating at 0xFF */
};                              /* 0xCC */
struct BG4000::Bomb : CollSphere {
    FL_JObj model;                  /* 0x054 */
    s32 hits;                       /* 0x060 ctor: BG4000Info bombHitsToVanish */
    SimpleShadowMgr::Shadow shadow; /* 0x064 */
    EffectHandle effect0;           /* 0x094 */
    EffectHandle effect1;           /* 0x0E0 */
    SoundHandle sound;              /* 0x12C */
    Vec landPos;                  /* 0x168 ctor 0.0f; the first ground hit's position (OnCourseHit plays the landing
                                     * sound there) */
    u32 state;                      /* 0x174 ctor 0; the frame (BG4000::Update) steps it: 0 starts effect1, 1 rising until
                                     * velocity.y < 0, 2 falling (vanishes at hits == 1), 3 counting hits down */
    u8 landed;                      /* 0x178 ctor 0; set by the first ground hit (OnCourseHit); a landed bomb stops
                                     * sliding below a speed (BG4000::Update) */
    Bomb(void* desc, const Vec& pos);     /* BG4000::Bomb::Bomb */
    Bomb(const Bomb& o);            /* inline in the bomb list's insert */
    bool IsDead();
    void Draw();
    virtual void OnCourseHit(struct SegmentQuery* q);
    virtual void OnSphereHit(CollSphere* o);
};                                  /* 0x17C */


#endif
