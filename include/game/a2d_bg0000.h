#ifndef _GAME_A2D_BG0000_H_
#define _GAME_A2D_BG0000_H_

/* The course class of a2d_bg0000.cpp. */

#include "game/a2d_effector.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_objlist.h"
#include "game/a2d_modeleffect.h"

/* BG0000::Bomb : CollSphere (RTTI __RTTI__Q26BG00004Bomb; vtable __vt__Q26BG00004Bomb, the CollSphere ObjCollect
 * part's vtable +0x28 in it): a bomb of the BG0000 stage. Layout from its ctor (CollSphere(4), the model from the desc argument, x60 the BG0000Info bombFuseTime + a random
 * bombFuseJitter, the Shadow, EffectorExplode, EffectHandle, ModelEffect(NULL), SoundHandle, x17C zeroing and
 * CpuObstacleHandle inline ctors; then the center from the f32* argument and the pop velocity x2C) and its copy ctor. */
struct BG0000_Btree;          /* one bomb tree (below) */
/* BG0000 (__vt__6BG0000) : Course::ControlPolicy: the course with the two bomb trees and the dash panels. BG0000_instance is the
 * live one (set by the ctor, cleared by the dtor). Update stands ahead of the dtor: the table belongs to its
 * file. */
struct BG0000 : Course::ControlPolicy {
    BG0000();
    struct Bomb;
    virtual void Update();                      /* 1 */
    virtual ~BG0000();
    virtual void Draw();                        /* 2 */
    virtual void OnWallHit(WallQuery* q);       /* 6 */
    virtual void OnGroundHit(GroundQuery* q);   /* 7 */
    virtual void Reset();                       /* 9 (the ctor's last call) */
    Vector<BG0000_Btree*> trees;    /* 0x04 the two bomb trees on the "BTREE_A*" / "BTREE_B*" items (the dtor deletes each) */
    typedef ObjList<Bomb, 32> BombList;
    BombList bombs;             /* 0x10 the bombs shaken off the trees (BG0000_Btree::OnWallHit) */
    void* bombDesc;             /* 0x24: the desc of the course item Course_ControlPolicy_FindPart finds by "IGNITBOMB*"
                                 * (BG0000_Btree::OnWallHit: the Bomb ctor's desc) */
    u8 bombsMade;               /* 0x28 ctor 0; the spawner BG0000_Btree::OnWallHit counts the bombs a rider shakes loose (when its
                                 * KirbyHandle::IsHumanControlled), saturating at 0xFF (as BG4000::bombsMade) */
    u8 x29[3];
    DashBordContainer dashbord; /* 0x2C (game/a2d_dashbord.h; __ct__17DashBordContainerFUcP7FL_JObjllPfPfPfUl) */
};                              /* 0x74 (CourseFactory::CourseFactory) */
struct BG0000::Bomb : CollSphere {
    FL_JObj model;                  /* 0x054 */
    u32 fuse;                        /* 0x060 ctor: the fuse (bombFuseTime + HSD_Randi(bombFuseJitter)) */
    u8 exploding;                   /* 0x064 ctor 0; BG0000::Update sets it when the fuse runs out (the blast starts, fuse =
                                     * bombExplodeTime) */
    u8 landed;                      /* 0x065 ctor 0; set by the first ground hit (OnCourseHit plays the landing sound) */
    SimpleShadowMgr::Shadow shadow; /* 0x068 */
    EffectorExplode explode;        /* 0x098 */
    EffectHandle effect;            /* 0x0E0 */
    ModelEffect modelEffect;        /* 0x12C */
    SoundHandle sound;              /* 0x140 */
    Vec soundPos;                 /* 0x17C ctor 0.0f: where OnCourseHit plays the bomb's 0x80003 sound
                                     * (the position SoundHandle_Play is given) */
    CpuObstacleHandle cpuObstacle;          /* 0x188: BG0000::Update starts it (CpuObstacleHandle_SetJObj) when the fuse is at bombBlinkTime, CpuObstacleHandle_Disable stops it */
    u32 x18c;                       /* 0x18C ctor 0 */
    u32 hitCooldown;                /* 0x190 ctor 0: BG0000::Update tests the KirbyHandles against the bomb only while it
                                     * is 0, sets it to 0x1E on a hit and counts it down otherwise */
    f32 x194;                       /* 0x194 ctor 0.0f */
    f32 x198;                       /* 0x198 ctor 0.0f */
    f32 x19c;                       /* 0x19C ctor 0.0f */
    Bomb(void* desc, const Vec& pos);     /* BG0000::Bomb::Bomb */
    Bomb(const Bomb& o);
    bool IsDead();
    void Draw();
    virtual void OnCourseHit(struct SegmentQuery* q);
    virtual void OnSphereHit(CollSphere* o);
};                                  /* 0x1A0 */

/* Rail: a bomb growing on a bomb tree, the elements of BG0000_Btree::rails (its ctor makes one per "BOMB" joint; plain
 * heap objects, the BG0000 dtor frees them). growFrame counts the growth frames (GrowStep scales the joint by it /
 * BG0000Info bombGrowTime and adds 1 while it is nonzero and below that, BG0000_Btree::Update starts one at 1,
 * ResetGrow and the spawner BG0000_Btree::OnWallHit reset it to 0). The ctor is defined inline by the tree's ctor TU
 * (a2d_bg0000.cpp). */
struct Rail {
    struct HSD_JObj* jobj;
    u32 growFrame;              /* the growth frames, above */
    Rail(struct HSD_JObj* j);
    ~Rail() {}
    void ResetGrow();
    void GrowStep();
};

/* BG0000_Btree (no RTTI; named after its joints; 0xB8 bytes:
 * __ct__6BG0000Fv's operator new): one bomb tree, BG0000::trees holds two. Layout from its ctor and BG0000_Btree::Reset / BG0000_Btree::Update /
 * BG0000_Btree::OnWallHit (a2d_bg0000.cpp). */
struct BG0000_Btree {
    FL_JObj* model;             /* 0x00 the tree model (the ctor's first argument; drawn by BG0000_Btree::Draw) */
    Vector<Rail*> rails;        /* 0x04 its growing bombs, one per "BOMB" joint */
    char* name;                 /* 0x10 the tree item's name pattern (FL_GlobMatch: "WALL_BTREE_A" picks the anims; the
                                 * spawner BG0000_Btree::OnWallHit matches its argument's name against it) */
    u32 growing;                /* 0x14 bombs started growing (BG0000_Btree::Update starts one every 240 frames while some are idle;
                                 * the spawner takes the ripe ones back) */
    u32 shaking;                /* 0x18 set to 0x1E when the spawner starts the hit (shake) anim (it does nothing while
                                 * nonzero); BG0000_Btree::Reset resets it, BG0000_Btree::Update clears it when the anim ends */
    u32 frame;                  /* 0x1C BG0000_Btree::Update's frame count */
    f32 animRate;               /* 0x20 the idle anim's rate (HSD_AObjSetRate; BG0000_Btree::Reset picks it at random) */
    Vec pos;                  /* 0x24 the model root's translation (the ctor); the hit sound plays there */
    EffectHandle effect;        /* 0x30 */
    SoundHandle sound;          /* 0x7C */
    BG0000_Btree(FL_JObj* model, char* name);
    ~BG0000_Btree()
    {
        for (u32 i = 0; i < rails.size; i++) {
            delete rails.data[i];
        }
    }
    void Draw();
    void Reset();
    void SetLoopAnim();
    void Update();
    void OnWallHit(WallQuery* q);
};                              /* 0xB8 */

#endif
