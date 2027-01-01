#ifndef _GAME_A2D_BGA000_H_
#define _GAME_A2D_BGA000_H_

/*
 * BGA000 (the machine course; RTTI, __vt__6BGA000 804E9F60) : Course::ControlPolicy. Layout from its ctor __ct__6BGA000Fv
 * and its dtor __dt__6BGA000Fv. The ctor publishes the object in BGA000_instance (the dtor
 * clears it) and builds the gimmicks from the Course archive's joints and the course's BGA000Info (game/a2d_bginfo.h):
 *   propellers  three 0x14C objects (ctor BGA000_Pera::BGA000_Pera) on the "PERA_A".."PERA_C" items, each given its propeller
 *               radius / height (BGA000Info propellerARadius.., propellerAHeight..)
 *   ygears      three BGA000::Ygear (__ct__Q26BGA0005YgearFP8HSD_JObjlPf; ratios yGearARatio..)
 *   zgears      five BGA000::Zgear (__ct__Q26BGA0005ZgearFP8HSD_JObjPcPf; ratios zGearAARatio..)
 * C++ only.
 */

#include "types.h"
#include "game/kar_vec.h"
#include "game/a2d_base.h"
#include "game/a2d_objlist.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_effect.h"    /* EffectHandle */
#include "game/a2d_sound.h"     /* SoundHandle */
#include "game/a2d_audience.h"  /* AudienceHandle */
#include "game/a2d_effector.h"  /* EffectorBlowCylinder; a2d_kirby.h FL_JObj */

/* BGA000_BigGear (no RTTI; named after its joint and its functions): BGA000's bigGear, 0x64 bytes, the gear BGA000Info's
 * bigGear* params drive. ctor __ct__14BGA000_BigGearFP8HSD_JObjPc, reset Reset__14BGA000_BigGearFv (BGA000 slot Reset__6BGA000Fv), update Update__14BGA000_BigGearFv
 * (Update__6BGA000Fv), the hit slots OnGroundHit__14BGA000_BigGearFP11GroundQuery (slot 7, OnGroundHit__6BGA000FP11GroundQuery) / OnSegmentHit__14BGA000_BigGearFP12SegmentQuery (slot 8, OnSegmentHit__6BGA000FP12SegmentQuery), push
 * AddSpeed__14BGA000_BigGearFf; its speed turns the sub gear (Update__17BGA000_BigSubGearFv) and the zgears (Update__Q26BGA0005ZgearFv); BGA000's dtor stops its sound. */
struct BGA000_BigGear {
    BGA000_BigGear(struct HSD_JObj* jobj, char* name);
    ~BGA000_BigGear() {}
    void Reset();
    void Update();
    void OnGroundHit(GroundQuery* q);
    void OnSegmentHit(SegmentQuery* q);
    Vec GetFloorVel(const Vec& p) const;
    void AddSpeed(f32 d);
    struct HSD_JObj* jobj;                      /* 0x00 ctor argument 2 */
    Vec pos;                                   /* 0x04 ctor: the joint's translation */
    char* name;                                 /* 0x10 ctor argument 3: the toucher pattern of the hit slots (FL_GlobMatch) */
    u8 x14[4];
    s32 x18;                                    /* 0x18 reset 0 */
    f32 speed;                                  /* 0x1C added to the joint's rotate.y each frame; decays by bigGearDecel,
                                                 * clamped to bigGearMaxSpeed (AddSpeed__14BGA000_BigGearFf) */
    f32 prevSpeed;                              /* 0x20 last frame's speed (Update__14BGA000_BigGearFv) */
    SoundHandle sound;                          /* 0x24 0x80033..0x80035 by speed (gearSoundSpeedCoef) */
    s32 soundId;                                /* 0x60 the sound playing, 0 none */
};                                              /* 0x64 */

/* BGA000_BigSubGear (no RTTI; named after its joint and its functions): BGA000's bigSubGear, 0x14 bytes: ctor __ct__17BGA000_BigSubGearFP8HSD_JObjPf, reset
 * Reset__17BGA000_BigSubGearFv (empty), update Update__17BGA000_BigSubGearFv (turns the joint's rotate.x by bigGear's speed * *ratio). */
struct BGA000_BigSubGear {
    BGA000_BigSubGear(struct HSD_JObj* jobj, f32* ratio);
    ~BGA000_BigSubGear() {}
    void Reset();       /* empty */
    void Update();
    struct HSD_JObj* jobj;                      /* 0x00 ctor argument 2 */
    Vec pos;                                   /* 0x04 ctor: the joint's translation */
    f32* ratio;                                 /* 0x10 ctor argument 3 (BGA000Info bigSubGearRatio) */
};                                              /* 0x14 */

struct BGA000_Pera;
class BGA000 : public Course_ControlPolicy {
public:
    BGA000();
    virtual void Update();                      /* 1: declared ahead of the dtor */
    virtual void Draw();                        /* 2 */
    virtual void OnWallHit(WallQuery* q);       /* 6 */
    virtual void OnGroundHit(GroundQuery* q);   /* 7 */
    virtual void OnSegmentHit(SegmentQuery* q); /* 8 */
    virtual void Reset();                       /* 9 */
    virtual ~BGA000();
    struct Ygear;
    struct Zgear;
    struct Hahen;
    SoundHandle sound;                          /* 0x04 */
    typedef ObjList<Hahen, 24> ShardList;
    ShardList shards;                           /* 0x40 the blade shards: Ygear's Update puts in four per broken blade,
                                                 * Update drops the fallen ones; a pool of 24 nodes */
    void* shardDesc[4];                         /* 0x54 the desc of the course items "HAHEN_A*".."HAHEN_D*" (破片,
                                                 * Course_ControlPolicy_FindPart): the model descs of the blade shards a
                                                 * breaking Ygear blade throws (Update__Q26BGA0005YgearFv passes
                                                 * shardDesc[k] to the shard ctor BGA000::Hahen::Hahen) */
    Vector<BGA000_Pera*> propellers;                   /* 0x64 */
    Vector<Ygear*> ygears;                      /* 0x70 */
    Vector<Zgear*> zgears;                      /* 0x7C */
    BGA000_BigGear* bigGear;                        /* 0x88 the "BIGGEAR*" joint's gear (BGA000Info bigGear*): its speed turns
                                                 * the sub gear, the ygears and the zgears */
    BGA000_BigSubGear* bigSubGear;                     /* 0x8C the "BIGGEARSUB*" joint's gear (BGA000Info bigSubGearRatio) */
    u8 bladeBreakCount[4];                      /* 0x90 one per player (KirbyHandle::GetPlayer), ctor 0: OnWallHit__Q26BGA0005YgearFP9WallQuery counts up
                                                 * to 0xFF when that player's hit breaks a Ygear blade (over
                                                 * bladeBreakSpeed; bladeBreakHitStop); GameSession_Kirby_Update unlocks 0x57 at 0,
                                                 * 0x59 at 5 or more */
    u8 propellerToggleCount[4];                 /* 0x94 one per player (KirbyHandle::GetPlayer): OnGroundHit__11BGA000_PeraFP11GroundQuery counts up
                                                 * to 0xFF when that player's touch switches a propeller (state 1:
                                                 * idle -> start, state 20: running -> stop); GameSession_Kirby_Update unlocks 0x58
                                                 * at 10 */
};                                              /* 0x98 */

/* BGA000::Ygear (vtable __vt__Q26BGA0005Ygear, 0x2A4: the ctor's operator new): a Y-axis gear with four blades (BGA000Info
 * "Y軸ギア" / "ハネ" params), three of them ("YGEAR_A*".."YGEAR_C*"). ctor __ct__Q26BGA0005YgearFP8HSD_JObjlPf + Init__Q26BGA0005YgearFv,
 * reset Reset__Q26BGA0005YgearFv (BGA000 slot 9's PMF BGA000_Ygear_Reset_pmf), update Update__Q26BGA0005YgearFv (slot 1's PMF BGA000_Ygear_Update_pmf), wall hit
 * OnWallHit__Q26BGA0005YgearFP9WallQuery (BGA000 slot 6, OnWallHit__6BGA000FP9WallQuery), floor push OnSegmentHit__Q26BGA0005YgearFP12SegmentQuery / GetFloorVel__Q26BGA0005YgearCFRC3Vec (slot 8, OnSegmentHit__6BGA000FP12SegmentQuery). A blade that is
 * up and hit hard enough (bladeBreakSpeed) breaks: the update drops it, throws blade shards (shardDesc), plays effect
 * 0x2AFC / sound 0x80036 there and shakes the screen; blades grow back after bladeRespawnTime while the big gear turns. */
struct BGA000::Ygear {
    struct Blade {          /* one blade of StructWithStructs_8[kind], by joint name patterns */
        char* blade;        /* the blade joint (Init finds blades[i] with it) */
        char* wall;         /* its wall: OnWallHit matches the hit part's name against it */
    };
    ~Ygear() {}
    Ygear(struct HSD_JObj* jobj, s32 kind, f32* ratio);
    void Init();
    virtual void slot0() {}
    virtual void slot1(Vec v) { x38.x = v.x; x38.y = v.y; x38.z = v.z; }
    void Reset();
    void Update();
    void OnWallHit(WallQuery* q);
    void OnSegmentHit(SegmentQuery* q);
    Vec GetFloorVel(const Vec& p) const;
    struct HSD_JObj* jobj;                      /* 0x004 ctor argument 2 ("YGEAR_X*"): turned about y by the big gear's
                                                 * speed * *ratio each frame */
    struct HSD_JObj* blades[4];                 /* 0x008 the "YGEARHANE_X1*".. joints (StructWithStructs_8[kind][i]) */
    f32 bladeY[4];                              /* 0x018 each blade joint's translate.y at create: a blade that is down
                                                 * sits at bladeY - 5, one coming up rises 1/24 a frame back to it */
    Vec pos;                                   /* 0x028 jobj's translation (Init__Q26BGA0005YgearFv) */
    f32* ratio;                                 /* 0x034 ctor argument 4 (BGA000Info yGearARatio..) */
    Vec x38;                                   /* 0x038 ctor 0; slot 1 sets it */
    Vec hitNormal;                             /* 0x044 the wall normal of the last blade-wall hit (OnWallHit__Q26BGA0005YgearFP9WallQuery: WallQuery::nrm) */
    s32 kind;                                   /* 0x050 ctor argument 3: 0..2 (A..C), the StructWithStructs_8 row and
                                                 * the GROUND_YGEAR_A..C ground */
    u32 respawnTimer[4];                        /* 0x054 per blade slot: frames until a blade may come back (set to
                                                 * bladeRespawnTime while the slot is empty, counted down) */
    u32 bladeNum;                               /* 0x064 blades up, at most BGA000Info bladeCount */
    u8 bladeUp[4];                              /* 0x068 blade i is up */
    u8 x6C[4];                                  /* 0x06C reset 0 */
    u8 broken[4];                               /* 0x070 set by OnWallHit__Q26BGA0005YgearFP9WallQuery when a hit breaks blade i; the update then
                                                 * drops it */
    EffectHandle effects[4];                    /* 0x074 effect 0x2AFC where blade i broke */
    SoundHandle sounds[4];                      /* 0x1A4 sound 0x80036 there */
    Vec breakPos;                              /* 0x294 the breaking blade's world position (its matrix translation) */
    char* groundName;                           /* 0x2A0 "GROUND_YGEAR_A*".."C*": the toucher pattern of the floor push */
};                                              /* 0x2A4 */

/* BGA000::Zgear (vtable __vt__Q26BGA0005Zgear, 0x10: the ctor's operator new): a Z-axis gear ("ZGEAR_AA*".."ZGEAR_BC*",
 * BGA000Info zGear*), ctor __ct__Q26BGA0005ZgearFP8HSD_JObjPcPf, reset Reset__Q26BGA0005ZgearFv (empty), update Update__Q26BGA0005ZgearFv (turns jobj's
 * rotate.z by the big gear's speed * *ratio), floor push OnGroundHit__Q26BGA0005ZgearFP11GroundQuery (slot 7) / OnSegmentHit__Q26BGA0005ZgearFP12SegmentQuery (slot 8) with GetFloorVel__Q26BGA0005ZgearFv. */
struct BGA000::Zgear {
    Zgear(struct HSD_JObj* jobj, char* groundName, f32* ratio);
    ~Zgear() {}
    virtual void slot0() {}
    void Reset();                               /* empty */
    void Update();
    void OnGroundHit(GroundQuery* q);
    void OnSegmentHit(SegmentQuery* q);
    Vec GetFloorVel();
    struct HSD_JObj* jobj;                      /* 0x04 ctor argument 2 */
    char* groundName;                           /* 0x08 ctor argument 3 ("GROUND_ZGEAR_AA*"..): the toucher pattern */
    f32* ratio;                                 /* 0x0C ctor argument 4 (BGA000Info zGearAARatio..; its sign picks the
                                                 * floor push direction) */
};                                              /* 0x10 */

/* BGA000::Hahen (no RTTI; named after its archive items "HAHEN_A*".."HAHEN_D*", as the functions below are), 0x58: a blade shard,
 * the element of BGA000::shards: a model (shardDesc) with its drop shadow; the model is a member, not a base: the
 * copies store FL_JObj's vtable and no other. ctor BGA000::Hahen::Hahen, copy ctor inline
 * in the list's insert (std::list<BGA000::Hahen>::insert), update Update__Q26BGA0005HahenFv, draw Draw__Q26BGA0005HahenFv, remove_if predicate IsDead__Q26BGA0005HahenFv. */
struct BGA000::Hahen {
    FL_JObj model;                              /* 0x00 ctor argument 2, its desc */
    Vec pos;                                    /* 0x0C ctor argument 3 (Vec: the copies go through FPRs) */
    Vec vel;                                    /* 0x18 ctor: a random direction at BGA000Info bladeShardMinSpeedH .. */
    SimpleShadowMgr::Shadow shadow;             /* 0x24 */
    bool fallen;                                 /* 0x54 set once the shard drops below y -10 (Update__Q26BGA0005HahenFv) */
    Hahen(void* desc, const Vec& pos);
    void Update();
    bool IsDead();
    void Draw();
    Hahen(const Hahen& o) : model(o.model), pos(o.pos), vel(o.vel), fallen(o.fallen) {}
};                                              /* 0x58 */

/* BGA000_Pera (no RTTI; named after its joints): a propeller
 * of the BGA000 course, 0x14C bytes (BGA000's ctor __ct__6BGA000Fv news three on the "PERA_A".."PERA_C" items). Layout from
 * that ctor, the inline dtor BGA000's dtor BGA000::~BGA000 expands, its reset Reset__11BGA000_PeraFv and its update Update__11BGA000_PeraFv (the
 * AC_PERA_A/B/C_START / _LOOP / _END animations). */
struct BGA000_Pera {
    ~BGA000_Pera() {}
    FL_JObj* model;                             /* 0x000 ctor argument 1 */
    struct HSD_JObj* switchJoint;               /* 0x004 ctor argument 2, the "PERA_AS*".."PERA_CS*" joint: the switch
                                                 * (anim frames 1..16 off, 17..32 / 49..64 switching per state;
                                                 * switchSound plays at its translation) */
    struct HSD_JObj* x8;                        /* 0x008 FL_JObj_FindJoint(model, ctor argument 3) */
    char* groundName;                           /* 0x00C ctor argument 4 ("GROUND_PERA_A*".."C*"): the toucher pattern
                                                 * OnGroundHit__11BGA000_PeraFP11GroundQuery matches (FL_GlobMatch) */
    f32 timer;                                  /* 0x010 ctor 0.0f; counted down by Update__11BGA000_PeraFv */
    u32 state;                                  /* 0x014 Update__11BGA000_PeraFv's state (0, 1, 2, 10, 20, 21, 22, 30) */
    s32 kind;                                   /* 0x018 ctor argument 7: 0..2 picks AC_PERA_A / B / C */
    f32* radius;                                /* 0x01C ctor argument 5 (BGA000Info propellerARadius..) */
    f32* height;                                /* 0x020 ctor argument 6 (BGA000Info propellerAHeight..) */
    u8 trigger;                                 /* 0x024 set by OnGroundHit__11BGA000_PeraFP11GroundQuery; Update__11BGA000_PeraFv moves on from state 1 / 20 */
    EffectorBlowCylinder blow;                  /* 0x028 */
    AudienceHandle audience;                    /* 0x078 */
    SoundHandle startSound;                     /* 0x08C Update__11BGA000_PeraFv: 0x80030 with AC_PERA_*_START */
    SoundHandle loopSound;                      /* 0x0C8 Update__11BGA000_PeraFv: 0x80031 with AC_PERA_*_LOOP, stopped on trigger */
    SoundHandle switchSound;                    /* 0x104 Update__11BGA000_PeraFv: SFX_a2d_map_etc_switch at switchJoint's translation on trigger */
    Vec soundPos;                      /* 0x140: ctor: the model's root joint translation; startSound plays there */
    BGA000_Pera(FL_JObj* model, struct HSD_JObj* switchJoint, char* name, char* groundName, f32* radius, f32* height, s32 kind);
    void Reset();
    u32 SetAnim(s32 mode);
    void Update();
    void Draw();
    void OnGroundHit(GroundQuery* q);
};                                              /* 0x14C */

extern "C" BGA000* BGA000_instance;     /* set by the ctor, cleared by the dtor */
#endif
