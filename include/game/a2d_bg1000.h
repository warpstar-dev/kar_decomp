#ifndef _GAME_A2D_BG1000_H_
#define _GAME_A2D_BG1000_H_

/*
 * BG1000, the desert course's Course::ControlPolicy (RTTI __RTTI__6BG1000; vtable __vt__6BG1000 804E4D7C, 10 slots:
 * 0 the dtor __dt__6BG1000Fv, 1 BG1000::Update, 2 BG1000::Draw, 7 BG1000::OnGroundHit, 8 BG1000::OnSegmentHit,
 * 9 BG1000::Reset; ctor __ct__6BG1000Fv), and its bomb class BG1000::Bomb. Both live in game/a2d_bg1000.cpp (the BG1000 file),
 * The ctor publishes the object in BG1000_instance (the dtor clears it).
 *
 * The six gimmicks the ctor allocates and the dtor deletes are named after the file's own joint / object names: BG1000::Kuzhashi,
 *                    the five crumbling bridges, KuzhashiHit, their shared trigger, Kuzyuka, the crumbling floor, Kuziwa, the
 *                    crumbling rock, Sworm, the sand worm, and the cacti, Sabo (~BG1000
 *                    expands their FL_JObj dtor)
 * C++ only.
 */

#include "types.h"

#include "game/a2d_effector.h" /* CollSphere, EffectorSandSpin, KarObj */
#include "game/a2d_postdraw.h" /* PostDrawEffect */
#include "game/a2d_objlist.h"  /* ObjList */
#include "game/kar_vec.h"
#include "game/a2d_cpuobstaclehandle.h"
#include "game/a2d_coursepolicy.h"


/* EffectDesert : PostDrawEffect (RTTI __RTTI__12EffectDesert; vtable __vt__12EffectDesert 804E4DD0, dtor
 * __dt__12EffectDesertFv; slots 8..15 GetMaskTex, PostDrawEffect::GetIndTex, PostDrawEffect::GetTexMtx, GetIndTexMtx,
 * GetIndMtx, PostDrawEffect::GetUVScale, PostDrawEffect::Draw, PostDrawEffect::Update): the desert's screen effect,
 * BG1000::desert. Built inline by the BG1000 ctor (__ct__6BG1000Fv: width 660, height 480, type 1, x10 (330, 240, 0),
 * then x60 / x64 / x68). */
struct EffectDesert : PostDrawEffect {
    f32 scroll;                 /* 0x60 ctor 0; slot 11 (GetIndTexMtx) translates its matrix by it in y, then adds
                                 * scrollSpeed (wrapping at 2.0) */
    f32 scrollSpeed;            /* 0x64 ctor 0.005 */
    f32 var_indOffset;                    /* 0x68 ctor -0.43; slot 12 (GetIndMtx) puts it in both rows of its 2x3 matrix
                                 * (scale 0.5) */
    EffectDesert();
    virtual struct HSD_ImageDesc* GetMaskTex() { return 0; }
    virtual void GetIndTexMtx(Mtx m)
    {
        PSMTXTrans(m, 0.0f, scroll, 0.0f);
        scroll += scrollSpeed;
        if (scroll > 2.0f) {
            scroll -= 2.0f;
        }
    }
    virtual void GetIndMtx(f32 (*m)[3])
    {
        m[0][0] = 0.5f;
        m[0][1] = 0.0f;
        m[0][2] = var_indOffset;
        m[1][0] = 0.0f;
        m[1][1] = 0.5f;
        m[1][2] = var_indOffset;
    }
    virtual ~EffectDesert() {}
};                              /* 0x6C */

struct BG1000 : Course::ControlPolicy {
    struct Bomb;
    struct Arijigoku;
    struct Kuzhashi;
    struct KuzhashiHit;
    struct Kuzyuka;
    struct Kuziwa;
    struct Sworm;
    struct Sabo;
    BG1000();
    virtual void Update();                          /* 1 */
    virtual ~BG1000();
    virtual void Draw();                            /* 2 */
    virtual void OnGroundHit(GroundQuery* c);       /* 7 */
    virtual void OnSegmentHit(SegmentQuery* hit);   /* 8 */
    virtual void Reset();                           /* 9 (the ctor's last call) */
    Vector<Kuzhashi*> kuzhashi;   /* 0x04 the five crumbling bridges */
    KuzhashiHit* kuzhashiHit;     /* 0x10 the bridges' trigger */
    Kuzyuka* kuzyuka;         /* 0x14 the crumbling floor */
    Kuziwa* kuziwa;          /* 0x18 the crumbling rock */
    Sworm* sworm;           /* 0x1C the sand worm */
    Arijigoku* arijigoku;       /* 0x20 BG1000::Arijigoku (BG1000::Arijigoku::Arijigoku, 0xB0; the dtor deletes it
                                 * through its table) */
    Vector<Sabo*> sabo;       /* 0x24 the cacti */
    typedef ObjList<Bomb, 32> BombList;
    BombList bombs;             /* 0x30 32 nodes (Sworm::Update throws a sand shot only while some are left) */
    void* bombDesc;             /* 0x44 the "SANDDAN*" course item's desc (ctor, Course_ControlPolicy_FindPart): the Bomb ctor's desc (Sworm::ThrowBomb) */
    void* saboDesc[3];          /* 0x48 the "SABO_A*" / "SABO_B*" / "SABO_C*" items' desc: the cactus ctor's desc (ctor) */
    u8 wormCatchCount[4];       /* 0x54 ctor 0; per player (KirbyHandle::GetPlayer()), the times the sand worm's bite
                                 * caught that rider (Sworm::Update), saturating at 0xFF; no reader in this file;
                                 * the GameSession check GameSession_Kirby_Update grants clear box 0x29 at 3 */
    u8 rockBreakCount;          /* 0x58 ctor 0; the rock breaks (Kuziwa::Update), saturating at 0xFF */
    u8 pad59[3];
    EffectDesert desert;        /* 0x5C */
};

/* BG1000::Bomb : CollSphere (RTTI __RTTI__Q26BG10004Bomb; vtable __vt__Q26BG10004Bomb, the CollSphere ObjCollect
 * part's vtable +0x28 in it): a bomb of the BG1000 stage, BG4000::Bomb's layout plus a second zeroed vector and a sand
 * spin. Layout from its ctor BG1000::Bomb::Bomb (CollSphere, own vtables, the model, life 90, the Shadow, two EffectHandle,
 * SoundHandle, crashPos / x17C zeroing and EffectorSandSpin inline ctors), its copy ctor
 * __ct__Q26BG10004BombFRCQ26BG10004Bomb and its dtor __dt__Q26BG10004BombFv. */
struct BG1000::Bomb : CollSphere {
    FL_JObj model;                  /* 0x054 */
    u32 life;                       /* 0x060 ctor 90; frames left once crashed (the sand spin is disarmed at 0x50, state
                                     * 0x63 at 0), zeroed when it falls below y -10 (Bomb::Update); the bomb list drops it
                                     * at 0 (Bomb::IsDead) */
    SimpleShadowMgr::Shadow shadow; /* 0x064 */
    EffectHandle effect0;           /* 0x094 */
    EffectHandle effect1;           /* 0x0E0 */
    SoundHandle sound;              /* 0x12C */
    Vec crashPos;                 /* 0x168 ctor 0.0f; where it crashed: the ray hit's point (Bomb::OnCourseHit) or its
                                     * center (Bomb::OnSphereHit); the crash sound plays there (Bomb::Crash) */
    u32 state;                       /* 0x174 ctor 0; a state (0 / 1 / 2) */
    u8 crashed;                     /* 0x178 ctor 0; set once by the crash (Bomb::Crash); until then it falls under gravity */
    Vec x17C;                     /* 0x17C ctor 0.0f */
    EffectorSandSpin spin;          /* 0x188 */
    Bomb(void* desc, const Vec& pos, f32 angle, f32 scale); /* BG1000::Bomb::Bomb */
    Bomb(const Bomb& o);            /* BG1000::Bomb::Bomb */
    void Update();
    bool IsDead();                  /* the bomb list's remove_if predicate */
    void Draw();
    void Crash();
    virtual void OnCourseHit(struct SegmentQuery* q);
    virtual void OnSphereHit(CollSphere* other);
};                                  /* 0x1CC */

class KirbyHandle;

/* BG1000::Arijigoku : Course::GimmickHandle (RTTI __RTTI__Q26BG10009Arijigoku; vtable __vt__Q26BG10009Arijigoku, slot 0
 * its dtor __dt__Q26BG10009ArijigokuFv, slot1 (empty)): the antlion pit (ありじごく: BG1000_PrintInfo's
 * antlion* labels), BG1000::arijigoku. ctor BG1000::Arijigoku::Arijigoku (from the BG1000 ctor with the "ANA" and "ANACENTER"
 * joints), reset Arijigoku::Reset (BG1000::Reset), update Arijigoku::Update (BG1000::Update), ground touch
 * Arijigoku::Touch (BG1000 slot 7), segment hit Arijigoku::OnSegmentHit (BG1000 slot 8), catch Arijigoku::Catch (also from the sand worm's
 * bite, Sworm::Update), in-pit test Arijigoku::IsInside, throw-out target Arijigoku::GetThrowPos, pull velocity Arijigoku::GetPull. The vtable word
 * is explicit: the vtable is data of the BG1000 file and the ctor / dtor store it themselves. */
struct BG1000::Arijigoku : Course::GimmickHandle {
    /* one caught rider per player (index KirbyHandle::GetPlayer()) */
    struct Ent {
        s32 state;              /* 0x00 Arijigoku::Catch's argument: 0 dragged to the worm's mouth (Sworm::attackJobj),
                                 * 1 pulled to pos, 2 sinking, 3 held for antlionHoldTime, then thrown out */
        KirbyHandle* kirby;     /* 0x04 NULL while free; Arijigoku::Catch puts it in KirbyDoodlebug (StartDoodlebug) */
        Vec pos;              /* 0x08 the rider's position, moved by the update (KirbyHandle::SetPos) */
        Ent() : state(0), kirby(0) {}
        ~Ent() {}
    };
    HSD_JObj* jobj;             /* 0x04 "ANA": its animations loop (ctor) */
    Vec pos;                  /* 0x08 the pit center: "ANACENTER"'s translation */
    u8 touched;                 /* 0x14 set by Arijigoku::Touch when a rider touches "GROUND_ANA*"; cleared by the reset */
    u8 pad15[3];
    Ent caught[4];              /* 0x18 */
    s32 holdTimer;              /* 0x68 antlionHoldTime, counted down in state 3 */
    CpuObstacleHandle cpuObstacle; /* 0x6C CpuObstacleHandle_SetPos registers a CpuObstacle at pos
                                 * (4 higher) with antlionCpuDangerRadius */
    char* groundName;           /* 0x70 "GROUND_ANA*", glob-matched against the touched ground (Arijigoku::Touch, Arijigoku::OnSegmentHit) */
    SoundHandle sound;          /* 0x74 */
    Arijigoku(HSD_JObj* jobj, HSD_JObj* center);
    virtual ~Arijigoku() {}
    virtual void slot1() {}
    void Reset();
    void Update();
    void Touch(GroundQuery* c);
    void Catch(KirbyHandle* obj, s32 state);
    bool IsInside(const Vec& v) const;
    Vec GetThrowPos();
    Vec GetPull(const Vec& target) const;
    void OnSegmentHit(SegmentQuery* hit);
};                              /* 0xB0 */

/* BG1000's 0x8C-byte KUZHASHI object, a crumbling bridge (崩れる橋: BG1000_PrintInfo's bridge* labels), five of them in
 * BG1000::kuzhashi: ctor BG1000::Kuzhashi::Kuzhashi (from the BG1000 ctor with "KUZHASHI_A".."_E", "GROUND_KUZHASHI_A1".., and the joints
 * "PTCL_KUZHASHI_HO_A".. / "PTCL_KUZHASHI_YO_A"..), reset Kuzhashi::Reset, update Kuzhashi::Update, ground touch Kuzhashi::Touch. */
struct BG1000::Kuzhashi {
    HSD_JObj* jobj;             /* 0x00 "KUZHASHI_X": the update moves and spins it */
    HSD_JObj* ptclHo;           /* 0x04 "PTCL_KUZHASHI_HO_X": effect 0x27A1 plays there when the bridge has fallen */
    HSD_JObj* ptclYo;           /* 0x08 "PTCL_KUZHASHI_YO_X": effect 0x279E while it sinks or shakes */
    Vec pos;                  /* 0x0C jobj's translation at create (the sink depth is measured from pos.y) */
    char* groundName;           /* 0x18 "GROUND_KUZHASHI_X1", glob-matched against the touched ground (Kuzhashi::Touch) */
    EffectHandle effect;        /* 0x1C */
    s32 state;                  /* 0x68 0 sinking under riders (shakes once bridgeDurability is nearly used up),
                                 * 10 falling, 11 fallen (until timer runs out), 99 gone */
    u8 touched;                 /* 0x6C set by Kuzhashi::Touch when its ground is touched; state 0 takes it */
    u8 dropRequest;             /* 0x6D set by the trigger (KuzhashiHit::Update) for the bridge it drops; state 0 then starts
                                 * the fall */
    u8 touchSoundPlayed;        /* 0x6E set when a touch plays the trigger's sound 0x80018 (once), cleared on a frame
                                 * without a touch and when the fall starts */
    u8 pad6F;
    u32 timer;                  /* 0x70 frames: counted down by the update (30 after a touch, 120 after the fall) */
    f32 fallSpeed;              /* 0x74 += bridgeFallAccel each falling frame */
    f32 landY;                  /* 0x78 the fall ends when jobj's translate.y reaches it */
    Vec spin;                 /* 0x7C added to jobj's rotation each falling frame */
    u8 shaking;                 /* 0x88 set when the shaking starts (effect 0x279E plays once) */
    ~Kuzhashi(); /* expanded in BG1000::~BG1000 */
    void Reset();
    void Update();
    void Touch(GroundQuery* q);
    Kuzhashi(HSD_JObj* j, char* ground, HSD_JObj* ho, HSD_JObj* yo);
};

/* BG1000's 0x70-byte KUZHASHIHIT object, the bridges' shared trigger (BG1000::kuzhashiHit): ctor BG1000::KuzhashiHit::KuzhashiHit (from the BG1000
 * ctor with "KUZHASHIHIT_MOVE*", "KUZHASHIHIT_STAY*", "KUZHASHIHIT_FALL*"), update KuzhashiHit::Update. Every bridge touch
 * counts in hitCount (Kuzhashi::Update); past bridgeDurability the update moves the first wall of the route sectors 0x13..0x1D, then moves
 * the joints and drops the bridges one by one. */
struct BG1000::KuzhashiHit {
    HSD_JObj* move;             /* 0x00 "KUZHASHIHIT_MOVE*": raised (state 10), then slid along x (state 11) */
    HSD_JObj* stay;             /* 0x04 "KUZHASHIHIT_STAY*": raised with it */
    HSD_JObj* fall;             /* 0x08 "KUZHASHIHIT_FALL*": lowered (state 12) */
    Vec movePos;              /* 0x0C move's translation at create; the bridge drops are spaced from movePos.x */
    Vec stayPos;              /* 0x18 stay's translation at create */
    s32 state;                  /* 0x24 0 counting touches, 10 / 11 / 12 the collapse steps, 99 done */
    u32 var_countdown;          /* 0x28 counted down while nonzero (KuzhashiHit::Update); nothing found sets it */
    u32 hitCount;               /* 0x2C bridge touches (Kuzhashi::Update counts them; state 0 starts the collapse once it
                                 * exceeds bridgeDurability) */
    u32 fallIndex;              /* 0x30 the next bridge (BG1000::kuzhashi) state 11 drops */
    SoundHandle sound;          /* 0x34 */
    ~KuzhashiHit(); /* expanded in BG1000::~BG1000 */
    void Update();
    KuzhashiHit(struct FL_JObj* root, char* move, char* stay, char* fall);
};

/* BG1000's 0x1C-byte SABO object, a cactus (the "SABO_A*".."SABO_C*" course items' models, BG1000::sabo): ctor
 * BG1000::Sabo::Sabo, start Sabo::Reset (from BG1000::Reset), update Sabo::Update (BG1000::Update), draw
 * Sabo::Draw (BG1000::Draw), each through a for_each over BG1000::sabo. */
struct BG1000::Sabo {
    FL_JObj model;              /* 0x00 */
    Vec pos;                  /* 0x0C the root joint's world position at create; the update adds the course model's
                                 * root translation */
    f32 rate;                   /* 0x18 the animation rate, 0.9..1.1 at random (Sabo::Reset); three times faster while
                                 * the sand worm rampages (Sworm::state 14) */
    Sabo(void* desc, HSD_JObj* j);
    ~Sabo() {}
    void Reset();
    void Update();
    void Draw();
};

/* BG1000's 0x19C-byte SWORM object, the sand worm (サンドワーム: BG1000_PrintInfo's worm* labels; BG1000::sworm): ctor
 * BG1000::Sworm::Sworm (from the BG1000 ctor with the "SWORM*" course item's model), reset Sworm::Reset, update Sworm::Update,
 * sand shot Sworm::ThrowBomb, effects Sworm::SetPtcl. The bridges, the floor, the rock and Arijigoku::Touch set `wake`. */
struct BG1000::Sworm {
    FL_JObj* model;             /* 0x000 the worm model (the update runs its anim() and AC_SWORM_* animations) */
    HSD_JObj* shotJobj;         /* 0x004 "SANDDAN_N": Sworm::ThrowBomb throws the sand shot from its world position */
    HSD_JObj* attackJobj;       /* 0x008 "ATTACK_N": the bite's suction center (state 12) */
    Vec pos;                  /* 0x00C the model root's translation at create */
    EffectHandle shotEffect;    /* 0x018 effect 0x2788 at shotJobj (Sworm::ThrowBomb) */
    EffectHandle ptclEffect;    /* 0x064 the "PTCL_SWORM" effects (Sworm::SetPtcl) */
    SoundHandle sound0;         /* 0x0B0 */
    SoundHandle sound1;         /* 0x0EC the sand shot */
    SoundHandle sound2;         /* 0x128 state 13 */
    f32 timer;                  /* 0x164 frames, counted down to 0 (animation lengths, wormIdle* / wormBurrow* times) */
    f32 animFrame;              /* 0x168 frames since the current animation started */
    f32 yaw;                    /* 0x16C the model's rotation y */
    u32 state;                  /* 0x170 0 hidden until woken, 1..4 surfacing, 5..8 idle / turning to a target,
                                 * 9 / 10 sand shot, 11 / 12 bite, 13 / 14 rampage (14: Kuzyuka / Kuziwa / bridges
                                 * check it), 15 / 16 burrowing */
    KirbyHandle* target;        /* 0x174 the rider within reach at the smallest signed angle from yaw (search) */
    f32 turnSpeed;              /* 0x178 radians per frame */
    f32 targetDist;             /* 0x17C */
    f32 turnDir;                /* 0x180 1.0f / -1.0f: the idle turn direction */
    AudienceHandle audience;    /* 0x184 state 13: AudienceHandle_Play */
    u8 wake;                    /* 0x198 set by the gimmicks a rider touches; state 0 surfaces then */
    ~Sworm(); /* expanded in BG1000::~BG1000 */
    void Reset();
    void Update();
    void ThrowBomb(f32 t);
    void SetPtcl(s32 k);
    Sworm(FL_JObj* model);
};

/* BG1000's 0x234-byte KUZYUKA object, the crumbling floor (崩れる床: BG1000_PrintInfo's floor* labels; ctor
 * BG1000::Kuzyuka::Kuzyuka, called from the BG1000 ctor with the joint names "KUZYUKA*", "KUZYUKAHIT*", "KUZYUKAHIT_FALL*" and the
 * ground name "GROUND_KUZYUKA*"; reset Kuzyuka::Reset, update Kuzyuka::Update). */
struct BG1000::Kuzyuka {
    HSD_JObj* jobj;             /* 0x000: "KUZYUKA*", the floor: lowered (states 20 / 21) and raised again (state 40) */
    HSD_JObj* hit;              /* 0x004: "KUZYUKAHIT*" */
    HSD_JObj* hitFall;          /* 0x008: "KUZYUKAHIT_FALL*" */
    Vec pos;                  /* 0x00C: jobj's translation at create */
    f32 hitFallY;               /* 0x018: hitFall's translate.y (Kuzyuka::Reset), restored in state 40 */
    char* groundName;           /* 0x01C: "GROUND_KUZYUKA*", glob-matched against the touched ground (Kuzyuka::Touch) */
    u8 touched;                 /* 0x020: set when that ground is touched; the update takes it */
    u8 pad21[3];
    u32 reactCount;             /* 0x024: touches counted every floorReactInterval frames; past floorStartCount the
                                 * floor collapses, below floorWarnCount the warning effects stop */
    u32 timer;                  /* 0x028: frames (floorReactInterval, then yakuRecoverTime * 60 in state 30) */
    u32 state;                  /* 0x02C: 0 / 10 waiting for touches, 20 / 21 / 22 collapsing, 30 / 31 down, 40 rising */
    EffectHandle ptclYo[5];     /* 0x030: "PTCL_KUZYUKA_YO_A".."_E" (Kuzyuka::SetPtclYo) */
    EffectHandle ptclHo;        /* 0x1AC: "PTCL_KUZYUKA_HO" (Kuzyuka::SetPtclHo) */
    SoundHandle sound;          /* 0x1F8 */
    ~Kuzyuka(); /* expanded in BG1000::~BG1000 */
    void Reset();
    void Update();
    void Touch(GroundQuery* q);
    void SetPtclYo(u8 on);
    void SetPtclHo(u8 on);
    Kuzyuka(struct FL_JObj* root, char* body, char* hit, char* hitFall, char* ground);
};

/* BG1000's 0x254-byte KUZIWA object, the crumbling rock (崩れる岩: BG1000_PrintInfo's rock* labels; ctor BG1000::Kuziwa::Kuziwa,
 * called from the BG1000 ctor with "KUZIWA*", "KUZIWAHIT*" and the ground name "GROUND_KUZIWA*"; reset Kuziwa::Reset,
 * update Kuziwa::Update, ground touch Kuziwa::Touch). */
struct BG1000::Kuziwa {
    HSD_JObj* jobj;             /* 0x000: "KUZIWA*": its animation plays the break (frames 100..170) and the rebuild
                                 * (200..310) */
    HSD_JObj* hit;              /* 0x004: "KUZIWAHIT*": moved by hitVel while broken, back to hitPos.x after */
    kar::auto_ptr<FL_JObjAnimSubTreeFind> x8;   /* 0x008..0x013: never made here; the dtor deletes them */
    kar::auto_ptr<FL_JObjAnimSubTreeFind> xC;
    kar::auto_ptr<FL_JObjAnimSubTreeFind> x10;
    Vec pos;                  /* 0x014: jobj's translation at create */
    Vec hitPos;               /* 0x020: hit's translation at create */
    Vec hitVel;               /* 0x02C: hitPos's direction at rockHitSpeed (the update sets it every frame) */
    char* groundName;           /* 0x038: "GROUND_KUZIWA*" */
    u8 touched;                 /* 0x03C: set when that ground is touched (Kuziwa::Touch); the update takes it */
    u8 pad3D[3];
    f32 timer;                  /* 0x040: frames, counted down to 0 (rockReactInterval; 70 / 110 for the break /
                                 * rebuild animations; yakuRecoverTime * 60 while down) */
    f32 animLength;             /* 0x044 the length of the break (70) / recover (110) animation the timer started from;
                                 * state 20 swaps the model 15 frames into it */
    s32 state;                  /* 0x048: 0 reset, 10 waiting for touches, 20 breaking, 30 / 31 down, 40 rebuilding */
    u32 reactCount;             /* 0x04C: touches counted every rockReactInterval frames; past rockBreakCount the rock
                                 * breaks, below rockWarnCount the warning effects stop */
    EffectHandle ptclYo[3];     /* 0x050: "PTCL_KUZIWA_YO_A".."_C" (Kuziwa::SetPtclYo) */
    EffectHandle ptclHo[3];     /* 0x134: "PTCL_KUZIWA_HO_A".."_C" (Kuziwa::SetPtclHo) */
    SoundHandle sound;          /* 0x218 */
    ~Kuziwa(); /* expanded in BG1000::~BG1000 */
    void Reset();
    void Update();
    void Touch(GroundQuery* q);
    bool IsDown();              /* state 30: the floor's update tests it */
    void SetPtclYo(u8 on);
    void SetPtclHo(u8 on);
    Kuziwa(struct FL_JObj* root, char* a, char* b, char* c);
};

#endif
