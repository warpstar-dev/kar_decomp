#ifndef _GAME_A2D_BASE_H_
#define _GAME_A2D_BASE_H_

/*
 * Vtable-rooted a2d / scene base classes, named from their CW RTTI descriptors (vtable word 0 ->
 * {name, bases}). The vtables are data symbols (__vt__<mangled>,
 * or lbl_ for template instantiations whose mangled name C cannot spell), so the C views below
 * keep the vtable pointer as a plain member `vt` at 0. Usable from C and C++ units.
 *
 * Singleton<T>: the base at offset 0 of every manager (RomFont, WindowMgr, SheetTexMgr, KirbyMgr,
 *   ItemMgr, GameCamera*, ... 49 instantiations). One virtual slot (+0x08, the dtor), which stores
 *   the Singleton<T> vtable and clears the per-T static instance pointer (one .sbss word per T, e.g.
 *   Singleton<RomFont> 805DDBBC).
 *
 * FL_Texture<Base, Format> : Base: the texture wrapper template. Three bases (FL_Texture2DBase,
 *   SimpleShadowMgr::Texture, Stardust::Texture; one virtual slot each) x 14 formats
 *   (TexFormat<0..6, 14>, TexCIFormat<8..9, 0..2>); five virtual slots. Its dtor stores the
 *   instantiation's vtable, then the base's.
 */

#include "game/a2d_font.h"
#include "game/a2d_rumble.h"
#include "game/a2d_objlist.h"
#include "game/a2d_sound.h"
#include "game/fl_dvd.h"
#include "game/kar_vec.h"

struct ArcHdr;          /* game/fl_dvd.h */

struct RumbleListCalc;
struct FL_TextureBase;
struct BG5000_Takitubo;

#include "game/singleton.h"
#include "game/kar_cpp.h"
#include "msl/string.h"
#include "game/colldobjdesc.h"
extern "C" {
#include "game/collbox.h"   /* Route::bounds */
#include "dolphin/gxcolor.h"   /* GXColor */
}

typedef struct SingletonNode {
    void* vt;
} SingletonNode;


/* SimpleShadowMgr::Texture */
typedef struct SimpleShadowMgr_Texture {
    void* vt;
    u16 width;      /* 0x04: width__Q215SimpleShadowMgr7TextureCFv (FL_TextureBase slot +0x14) */
    u16 height;     /* 0x06: height__Q215SimpleShadowMgr7TextureCFv (slot +0x18) */
} SimpleShadowMgr_Texture;

/* Stardust::Texture */
typedef struct Stardust_Texture {
    void* vt;
    u16 width;      /* 0x04: width__Q28Stardust7TextureCFv (FL_TextureBase slot +0x14) */
    u16 height;     /* 0x06: height__Q28Stardust7TextureCFv (slot +0x18) */
} Stardust_Texture;

/* FL_Texture<Base, Format> (only the base's vtable word is recovered) */


/*
 * Classes whose recovered C view is the vtable word only (their dtors touch nothing else). RTTI base
 * lists (root first) in the comments; vtable address and slot count from the RTTI.
 */
#include "game/a2d_autorepeatbutton.h"

/* one pad's entry of AutoRepeat (game/a2d_autorepeat.h), stepped by Update */
typedef struct AutoRepeatPad {
    AutoRepeatPad() : fired(0) {}
    void Update(s32 port);
    AutoRepeatButton buttons[0x14];     /* 0x00 one per pad button, in var_autoRepeatButtonMasks's mask order */
    u32 fired;                          /* 0xF0 the masks of the buttons that fired this frame */
} AutoRepeatPad;                        /* 0xF4 */

/* CheckLine : Singleton<CheckLine> (vtable 804E2BE8, 2 slots; ctor __ct__9CheckLineFP7FL_JObj, dtor
   __dt__9CheckLineFv) */
extern "C++" {
struct CheckLine : Singleton<CheckLine> {
    struct HSD_JObj* jobj;  /* 0x4: the archive's check-line joint (FL_JObj_FindJoint) */
    s32 x8;
    u8 playing;             /* 0xC: its anim runs (CheckLine_Update clears it when the anim has ended) */
    u8 start;               /* 0xD: anim requested (CheckLine::Start); CheckLine_Update starts it */
    CheckLine(struct FL_JObj* arc);
    virtual void Start();   /* the first virtual declared: its file has the table */
    ~CheckLine() {}
};
}

/* CollSphereMgr : Singleton<CollSphereMgr> (vtable 804BE348, 1 slot; dtor __dt__13CollSphereMgrFv, which knows no member: the
   sound player behind it is a member of the game object, game/a2d_gameobj.h). Its ctor is inlined in the
   GameModeOperate_Component ctor (a2d_gamemodeoperate.cpp). */
extern "C++" {
struct CollSphereMgr : Singleton<CollSphereMgr> {
    CollSphereMgr() { }
    ~CollSphereMgr();
    void Update();
};
typedef struct CollSphereMgr CollSphereMgr;
}

/*
 * The Course's collision queries (a2d_course.cpp). Each runs
 * the CollHit ctor over Course::coll with one of the Course's CollJObj::Key filters and adds its own tail to that
 * query's CollHit; the Course::ControlPolicy slot of the query receives the whole result:
 *   WallQuery    WallQuery::WallQuery (0x48; its surface WallQuery_ApplyCourse, policy slot 6)
 *   GroundQuery  GroundQuery::GroundQuery (0x7C; its surface GroundQuery_ApplyCourse, policy slot 7)
 *   SegmentQuery SegmentQuery::SegmentQuery (0x44; policy slot 8)
 */
struct SceneDesc;        /* mnglobal.h: a scene archive's scene_data (Course.scene) */
struct SceneCameraDesc;  /* sctypes.h: its camera (GameCamera / FL_CObj desc) */
struct DynamicModelDesc; /* sctypes.h: a scene's model (the managers' data) */
/* the hit part as the result's users read it: a CollJObj::Node::DObjNode (game/colldobjdesc.h), whose
 * SharedCollDObjDesc handle points at a kar::list_node<SharedCollDObjDesc::Reference>; that Reference's
 * CollDObjDesc::src has the part's archive name in the word before it (the "GROUND_*" / "WALL*" names the
 * gimmicks and the CollKey filters glob-match) */
typedef struct CollHitDesc {
    void* next;
    void* prev;
    void* vt;                   /* 0x08 the Reference's vtable */
    char** src;                 /* 0x0C CollDObjDesc::src: src[-1] is the part's name */
} CollHitDesc;
typedef struct CollHitPart {
    void* vt;                   /* SharedCollDObjDesc */
    CollHitDesc* ref;           /* 0x04 SharedCollDObjDesc::ref */
} CollHitPart;
/* The CollHit ctor's result (0x2C): the nearest hit's node and part, the hit (the segment query's 0x20-byte result, MainHeap: the
 * owner frees it; NULL on a miss), the hit point and normal in world space, the query radius */
struct T_80385FA0;
extern "C" {
void __destroy_arr(void*, void*, s32, s32);
void __dt__14PObjDescVertexFv(void);
}
struct CollHit {
    JObjNode* node;             /* 0x00 the hit CollJObj::Node */
    CollHitPart* part;          /* 0x04 */
    struct T_80385FA0* hit;     /* 0x08 (game/colldobjdesc.h) */
    struct Face* tri;           /* 0x0C 0 from the query; the owner deletes it (game/pobjdesc.h) */
    Vec pos;                    /* 0x10 the hit point */
    Vec nrm;                    /* 0x1C the hit normal */
    f32 radius;                 /* 0x28 */
    CollHit(CollJObj* coll, const Vec& start, const Vec& end, CollJObj::Key* filter, f32 radius);
    bool found() const { return hit != 0; }
    const char* getName() const   /* the hit part's archive name */
    {
        char* nm = part->ref->src[-1];
        return nm ? nm : "";
    }
#ifdef _GAME_POBJDESC_H_
    static void deleteTri(Face* t) { delete t; }
#else
    static void deleteTri(void* t) /* sizeof(PObjDescVertex) = 0x70, game/pobjdesc.h */
    {
        if (t) {
            __destroy_arr(t, (void*)__dt__14PObjDescVertexFv, 0x70, 3);
            ::operator delete(t);
        }
    }
#endif
    ~CollHit()
    {
        if (hit) ::operator delete(hit);
        if (tri) deleteTri(tri);
    }
};
/* the argument of the CollJObj::Key filters' TestDObj slot: one word passed by value, the DObjDesc whose name is the
 * word before it (as CollHitDesc::src). A pointer argument schedules the stack store differently (2 / 6 lines). */
typedef struct T_803132CC {
    char* a;
} T_803132CC;
extern "C" u8 __vt__Q28CollJObj3Key[];
extern "C" u8 __vt__13CollKeyGround[];
/* the filters handed to the CollHit ctor (vtable word only): CollJObj::Key (its slots: game/colldobjdesc.h), the Course's own filters
 * derive from it too, and CollKeyGround, the ground filter of the shadows, the items and the grenades (not Course::CollKeyGround) */
struct CollJObjKey {
    void* vt;
    CollJObjKey() { vt = __vt__Q28CollJObj3Key; }
};
/* the wall query's result (WallQuery::WallQuery) */
typedef struct WallQuery : CollHit {
    WallQuery(struct KirbyHandle* kirby, const Vec& start, const Vec& end, f32 radius);
    ~WallQuery() {}
    struct KirbyHandle* kirby;  /* 0x2C the rider that asks (Kirby_CollideWalls) */
    s32 x30;                    /* 0x30 0 from the query */
    f32 bounce;                 /* 0x34 CoursePerform wallBounce on a hit (WallQuery_ApplyCourse), else 0 */
    f32 friction;               /* 0x38 CoursePerform wallFriction on a hit, else 0 */
    Vec dir;       /* 0x3C the segment: end - start */
} WallQuery;
/* the ground query's result (GroundQuery::GroundQuery): a ray from 4 * radius above the position down to y - 10000 */
typedef struct GroundQuery : CollHit {
    GroundQuery(struct KirbyHandle* kirby, const Vec& pos, u8 flag, f32 radius);
    struct KirbyHandle* kirby;  /* 0x2C the rider whose ground it is (BG1000::Arijigoku::Touch: its state kind, SetCarryVel) */
    s32 x30;                    /* 0x30 0 from the query */
    u8 pad34[0x38 - 0x34];
    s32 ground;                 /* 0x38 the CoursePerform ground[] row whose material matched the part's name (-1 on a
                                 * miss, the last row, 11, when none does) */
    f32 height;                 /* 0x3C the query position's height above the hit point (0 on a miss): the gimmicks pass
                                 * the touch on below 1.0 (BG1000::OnGroundHit, BGA000::OnGroundHit) */
    f32 friction[2];            /* 0x40 that row's friction; [KirbyWork::pushing] (Kirby_CollideGround: the ground drag) */
    f32 x48;
    u8 pad4C[0x58 - 0x4C];
    Vec bumpNormal[2]; /* 0x58 the hit normal tilted by that row's bumpHeight / bumpPeriod sine
                                     * bumps at the hit point, normalized; [KirbyWork::pushing] (Kirby_CollideGround) */
} GroundQuery;
/* the segment query's result (SegmentQuery::SegmentQuery) */
typedef struct SegmentQuery : CollHit {
    /* hitsWalls: the ground and the walls, with or without the water; else the ground alone. toPolicy: a hit goes to slot 8 */
    SegmentQuery(const Vec& start, const Vec& end, bool hitsWalls, u8 hitsWater, bool toPolicy, f32 radius);
    Vec dir;       /* 0x2C the segment: end - start */
    Vec push;      /* 0x38 0 from the query; the policy's slot 8 writes the gimmick's push back (the
                                 * BG1000 antlion pit's pull, the BG3000 belts, the BG5000 sea drag) */
} SegmentQuery;

/* Course::ControlPolicy (vtable 804BCE14, 9 slots): the per-course policy (BG0000..BGA000 derive from it and add
 * slot 9); Course keeps it at +0x60. The base slots (Course::ControlPolicy::~ControlPolicy, Update__Q26Course13ControlPolicyFv..OnSegmentHit__Q26Course13ControlPolicyFP12SegmentQuery): 0 the dtor, 1/2/6/7/8
 * empty, 3/4/5 read the Course instance. Slot 6..8 arguments from the callers (WallQuery_ApplyCourse, GroundQuery_ApplyCourse, SegmentQuery::SegmentQuery);
 * no slot has a name in the DOL. */
/* Course::ControlPolicy: below, in Course */
/* the Course part (an FL_JObj of the Course's parts list) whose joint matches `name`: the BGxxxx ctors find their
 * gimmick models with it (definer a2d_course.cpp) */
extern "C" {
struct FL_JObj* Course_ControlPolicy_FindPart(void* self, void* name);
void WallQuery_ApplyCourse(WallQuery* p);
void GroundQuery_ApplyCourse(GroundQuery* s, const Vec3* pos, u8 flag);
}

/* CpuControl : Kirby::ControlPolicy (vtable 804D8710, 4 slots: dtor CpuControl::~CpuControl, CpuControl::GetInput, CpuControl::IsHumanControlled, ReadInput__Q25Kirby13ControlPolicyFPfPf):
 * the policy that drives a CPU rider. 0x78 bytes: ctor __ct__10CpuControlFP5KirbyUl (a2d_cpu_kirby.cpp, "a2d_cpu_kirby.cpp"),
 * `new CpuControl(kirby, level)` in GameModeDemo / GameModeCountDown; TuningControl (0x94, __ct__13TuningControlFP5KirbyUl) embeds one at
 * 0x18 before its own byte at 0x90. Members from the ctor. */
class Kirby;
struct CpuControl;

/* Cylinder : CylinderBase (vtable 804BF3C0, 10 slots): game/a2d_effector.h */

/* EffectSlideBlurMgr : Singleton<EffectSlideBlurMgr> (vtable 804BD074, 1 slots) */
extern "C++" {
struct EffectSlideBlurMgr : Singleton<EffectSlideBlurMgr> {
    EffectSlideBlurMgr();   /* a2d_game_effect.cpp defines it inline (GameEffect's ctor expands it) */
    ~EffectSlideBlurMgr();
};
}

/* EffectMapFadeContainer : Singleton<EffectMapFadeContainer> (vtable 804BD01C, 1 slot; 8 bytes: its ctor is inline in the
 * GameEffect ctor, dtor __dt__22EffectMapFadeContainerFv): GameEffect's mapFade */
extern "C++" {
struct EffectMapFadeContainer : Singleton<EffectMapFadeContainer> {
    struct HSD_CObj* orthoCObj; /* 0x04 FL_CObjCreateOrtho(0x280, 0x1E0), released by the dtor */
    EffectMapFadeContainer();   /* a2d_game_effect.cpp defines these inline (GameEffect's functions expand them) */
    void update();
    ~EffectMapFadeContainer();
    void DrawAll();
};   /* 0x08 */
}

/* Course : Singleton<Course> (vtable 804E0874) */
extern "C++" {
#include "msl/vector_t.h"
struct CollJObj;
struct FL_LObj;
extern "C" {
extern u8 __vt__Q26Course11CollMakeKey[];
extern u8 __vt__Q26Course11CollKeyWall[];
extern u8 __vt__Q26Course10CollKeyAll[];
extern u8 __vt__Q26Course13CollKeyGround[];
extern u8 __vt__Q26Course21CollKeyGroundForKirby[];
extern u8 __vt__Q26Course19CollKeyWithoutWater[];
}
#include "sysdolphin/baselib/dobj.h"
/* the class name in front of a joint or DObj desc, "" for none */
static inline const char* DescName(const void* desc)
{
    const char* n = ((const char**)desc)[-1];
    return n ? n : "";
}
static inline const char* DescName(const struct HSD_DObjDesc& desc) { return (&desc.class_name)[-1] ? (&desc.class_name)[-1] : ""; }
struct CollKeyGround : CollJObj::Key {
    virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj) { return strncmp("GROUND", DescName(desc), 1) == 0; }
};
extern "C" bool FL_GlobMatch(const char* pat, const char* str);
struct Course : Singleton<Course> {
    /* the collision filters (their RTTI names nest them here) */
    struct CollMakeKey : CollJObj::Key {
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj);
    };
    struct CollKeyWall : CollJObj::Key {
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj) { return strncmp("WALL", DescName(desc), 1) == 0; }
    };
    struct CollKeyAll : CollJObj::Key {
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj)
        {
            bool r = true;
            if (strncmp("GROUND", DescName(desc), 1) != 0 && strncmp("WALL", DescName(desc), 1) != 0) {
                r = false;
            }
            return r;
        }
    };
    struct CollKeyGround : CollJObj::Key {
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj) { return strncmp("GROUND", DescName(desc), 1) == 0; }
    };
    struct CollKeyGroundForKirby : CollJObj::Key {
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj) { return FL_GlobMatch("GROUND*", DescName(desc)); }
    };
    struct CollKeyWithoutWater : CollJObj::Key {
        static bool isSolid(const char* s)
        {
            bool res = false;
            if (strncmp("GROUND_NAGARE", s, 0xD) != 0 && strncmp("GROUND_SEA", s, 0xA) != 0) {
                if (strncmp("GROUND", s, 1) == 0 || strncmp("WALL", s, 1) == 0) {
                    res = true;
                }
            }
            return res;
        }
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj) { return isSolid(DescName(desc)); }
    };

    class ControlPolicy;
    const char* name;                   /* 0x04 */
    s32 yakumono;                       /* 0x08 Course::ControlPolicy slots 3 / 4 (member names: game/a2d_base.h's Course) */
    bool freeRun;                       /* 0x0C Course::ControlPolicy slot 5 */
    u32 seed;                           /* 0x10 Course_Update runs policy->Update() with HSD_RandSeedPtr = &seed */
    SceneDesc* scene;                   /* 0x14 the course scene archive's scene_data: the model, its parts and the lights */
    kar::auto_ptr<FL_JObj> model;       /* 0x18 the course model */
    Vector<FL_JObj*> parts;             /* 0x1C FL_JObjs (Course_ControlPolicy_FindPart finds one by name) */
    Vector<FL_LObj*> lights;            /* 0x28 the lights of the first scene archive */
    Vector<FL_LObj*> lights2;           /* 0x34 the lights of the second (Course_SetupKirbyLights makes them current) */
    kar::auto_ptr<CollJObj> coll;       /* 0x40 the collision joint tree the queries run on */
    kar::auto_ptr<CheckLine> checkLine; /* 0x44 */
    CollMakeKey keyMake;                /* 0x48 */
    CollKeyWall keyWall;                /* 0x4C the wall query's filter (WallQuery::WallQuery) */
    CollKeyAll keyAll;                  /* 0x50 the segment query's filters (SegmentQuery::SegmentQuery) */
    CollKeyGround keyGround;            /* 0x54 */
    CollKeyGroundForKirby keyKirby;     /* 0x58 the ground query's filter (GroundQuery::GroundQuery) */
    CollKeyWithoutWater keyNoWater;     /* 0x5C */
    ControlPolicy* policy;              /* 0x60 a BGxxxx; NULL-checked before slots 1 / 2 / 6..8 */
    Course(const char* nm, u32 sd, SceneDesc* a, SceneDesc* a2, s32 x8v, bool mode);
    virtual ~Course();
    struct GimmickHandle;               /* the gimmicks' base (vtable __vt__Q26Course13GimmickHandle 804E0EB8) */
};
typedef Course::ControlPolicy Course_ControlPolicy;     /* game/a2d_coursepolicy.h */
struct Course::GimmickHandle {
    virtual ~GimmickHandle() {}
    virtual void slot1() = 0;   /* DashBord's is empty */
};
}

/* EnemyMgr : Singleton<EnemyMgr> (vtable 804BDEE4, 1 slots; ctor __ct__8EnemyMgrFv, dtor
 * __dt__8EnemyMgrFv). The ctor keeps the Course's ControlPolicy (the BGxxxx kind it __dynamic_casts to pick
 * the per-course enemy setup), clears the 5 x 0x104 cell flags and the two 4-word tables, and constructs the two Vecs
 * (Vec::Vec) of each of its 5 debug segments (a2d_cpu_kirby.cpp reads cells[4] and writes the segments as {Vec, Vec, Color}).
 * 0x3DC4 bytes: a2d_cpu_kirby.cpp's CpuControl::UpdateState writes debugPoint / debugColor past the segments, EnemyMgr_Draw (a2d_enemymgr.cpp) reads them,
 * and KirbyMgr's next member after its EnemyMgr is at +0x3DC8 (game/a2d_kirbymgr.h). */
extern "C++" {
struct EnemyMgr : Singleton<EnemyMgr> {
    Course_ControlPolicy* policy;   /* 0x04 Course::policy */
    f32 drawPath;           /* ctor 0.0f; GameMenu::Enemy's row コースパス表示 sets 1.0f / 0.0f (Update__Q28GameMenu5EnemyFP6Windowll), the route
                               debug draw EnemyMgr_Draw runs only at 1.0f */
    f32 clearance;          /* 0x0C ctor 1.1f: the distance the straightened route line keeps from the sector edges: EnemyMgr_CrossesWalls tests a
                               band of half-width clearance * scale against them, EnemyMgr_KeepClearance keeps a
                               point 2 * clearance away from either end of its sector edge */
    s32 straightenIdx;      /* 0x10 ctor 0: the sector EnemyMgr_Update straightens next (EnemyMgr_StraightenSector), round-robin */
    u8 x14[4];
    u8 useWalls;            /* 0x18 ctor 1, EnemyMgr_Update sets it, CpuControl::UpdateState stores
                               EnemyMgr_IsInsideWalls's result: EnemyMgr_CrossesWalls tests the sectors' wall corners
                               (SectorEM_GetWalls) instead of their edges var_edge1 / var_edge0 (SectorEM_GetEdges) */
    u8 x19[3];
    struct { u8 flag; u8 push; u8 x2[2]; f32 angle; f32 offset; } cells[5][0x104];  /* 0x1C ctor flag 0 */
    s32 a[4];               /* 0x3D0C ctor 0 */
    s32 b[4];               /* 0x3D1C ctor 0 */
    s32 x3D2C;              /* ctor 0x7FFFFFFF */
    struct { Vec3 v[2]; GXColor col; } seg[5];         /* 0x3D30 two Vecs + a Color each (the ctor builds each v with
                                                      * __construct_array(Vec::Vec, 0xC, 2)); CpuControl::GetInput draws
                                                      * the CPU's steering line into seg[4]; EnemyMgr_Draw draws them */
    u32 debugPoint;         /* 0x3DBC CpuControl::UpdateState (debug only): the CPU's target route point; EnemyMgr_Draw
                               draws the line from it to the next point */
    GXColor debugColor;     /* 0x3DC0 CpuControl::UpdateState: the colour (0, 0, 255, 255) EnemyMgr_Draw passes to GXSetTevColor */
    EnemyMgr();
    ~EnemyMgr();
};
}

/* FL_Card (vtable 804F1318, 1 slots): the C view; the C++ class is game/fl_card.h's (include it first) */
#ifndef _GAME_FL_CARD_H_
typedef struct FL_Card {
    void* vt;
} FL_Card;
#endif

/* FL_JObjAnimSubTreeFind (vtable 804BD614, 1 slots): both ctors store
 * vt, name (the ctor's joint-name argument) and clear 0x08..0x18, then FL_JObjAnimSubTreeFind_Search(self, FL_JObj_FindJoint(fl, 0), ..) fills them;
 * its users run HSD_ForeachAnim over jobj (KirbyWork::chargeAnim .. boostNormalAnim). The dtor only stores the
 * vtable and is inline in the units that keep one on the stack: a2d_kirbyoperate.cpp defines it so. Here it is only declared, an inline body
 * would add a copy of the vtable to every file that includes this and builds or destroys one. a2d_racepanel.cpp still takes the flat view
 * (A2D_SUBTREEFIND_FLAT): its copy of the vtable lies at 804D0E68, in data that no unit owns. */
#ifndef A2D_SUBTREEFIND_FLAT
class FL_JObj;
struct FL_JObjAnimSubTreeFind {
    FL_JObjAnimSubTreeFind(const FL_JObj* fl, char* pattern, char* anim);   /* the anim set found by name */
    FL_JObjAnimSubTreeFind(const FL_JObj* fl, char* pattern, s32 idx);      /* the idx-th anim set */
    virtual ~FL_JObjAnimSubTreeFind();
#else
typedef struct FL_JObjAnimSubTreeFind {
    void* vt;
#endif
    char* name;             /* 0x04 the joint-name pattern ("StarLOD1M*", "cursor"): FL_JObjAnimSubTreeFind_Search FL_GlobMatch-es it against each joint */
    struct HSD_JObj* jobj;  /* 0x08 the matched joint's HSD_JObj */
    struct HSD_Joint* joint; /* 0x0C the matched joint desc */
    struct HSD_AnimJoint* ajoint;           /* 0x10..0x18 the matched anim-joint subtrees (FL_JObjAnimSubTreeFind_Search walks them with the */
    struct HSD_MatAnimJoint* mjoint;        /* joint tree); its users hand them to HSD_JObjAddAnimAll(jobj, ajoint, mjoint, */
    struct HSD_ShapeAnimJoint* sjoint;      /* sjoint), the melee jobj.c parameter names */
#ifndef A2D_SUBTREEFIND_FLAT
};                          /* 0x1C */
#else
} FL_JObjAnimSubTreeFind;   /* 0x1C */
#endif

extern "C" {
/* the joint-tree walk of the ctors: the first joint (with its jobj and anim subtrees, the four trees walked in step)
 * whose name matches self->name */
void FL_JObjAnimSubTreeFind_Search(FL_JObjAnimSubTreeFind* self, struct HSD_JObj* jobj, struct HSD_Joint* joint, struct HSD_AnimJoint* aj,
                 struct HSD_MatAnimJoint* maj, struct HSD_ShapeAnimJoint* saj);
}

/* FontHandle (vtable 804BC430, 7 slots): game/a2d_font.h */

/* GameModeHandle / GameModeMgr / GameModeOperate and its modes: game/a2d_gamemode.h */

/* GameScriptMgr : Singleton<GameScriptMgr> (vtable 804BE2F8, 1 slots; dtor __dt__13GameScriptMgrFv; ctor
   inlined in the GameModeOperate_Component ctor, a2d_gamemodeoperate.cpp) */
extern "C++" {
struct GameScriptMgr : Singleton<GameScriptMgr> {
    GameScriptMgr() { }
    ~GameScriptMgr();
};
typedef struct GameScriptMgr GameScriptMgr;
}

/* GameSession::Kirby (vtable 804BE14C, 1 slots): the per-player race record, 0x3C bytes
 * (GameModeOperate_Component::GameModeOperate_Component: __nw__FUl(0x3C) per player, ctor GameSession::Kirby::Kirby(p,
 * kirby) at 0x802B87DC). The ctor stores the Kirby, kirby->GetStateKind() and clears lastLap, wallHit..grinds, items[]
 * and x38; GameSession_Kirby_Update (its per-frame update) reads the Kirby's slots, counts events and unlocks clear
 * checker entries. */

/* KirbyEffector : Singleton<KirbyEffector> (vtable 804BE0A0, 1 slots); KirbyEffector::Effector: game/a2d_effector.h */
extern "C++" {
struct KirbyEffector : Singleton<KirbyEffector> {
    struct Effector;
    KirbyEffector();        /* inline in the KirbyMgr ctor (a2d_kirbymgr.cpp) */
    ~KirbyEffector();
};
}

/* KirbyOperate (vtable 804D1A98): see game/a2d_kirby.h (with the KirbyWork block it points to). */

/* Kirby::ControlPolicy (vtable 804BD254, 0x18: the dtor Kirby::ControlPolicy::~ControlPolicy, two zero words, so slots
 * 1 and 2 are pure virtual, and ReadInput): what drives a Kirby (Kirby::policy, game/a2d_kirby.h). Implemented by Kirby::KeyPlayControlPolicy,
 * Kirby::RecordControlPolicy / PlayerControlPolicy, TuningControl and CpuControl; signatures from those definitions:
 * GetInput: GetInput__Q25Kirby20KeyPlayControlPolicyFPfPf / GetInput__13TuningControlFPfPf / CpuControl::GetInput (the input byte for the x/y pair), IsHumanControlled: IsHumanControlled__Q25Kirby20KeyPlayControlPolicyFv (1),
 * CpuControl::IsHumanControlled (0), IsHumanControlled__13TuningControlFv (useCpu == 0) (KirbyHandle::IsHumanControlled returns it), ReadInput: ReadInput__Q25Kirby13ControlPolicyFPfPf (shared). */
struct Kirby_ControlPolicy;
struct Kirby_KeyPlayControlPolicy;
struct Kirby_RecordControlPolicy;
struct TuningControl;

/* the policies' 16-bit key (a2d_stickinput.cpp: the stick x / y in 7 bits each and the push flag): pack, unpack */
extern "C" {
u16 TopRide_PackStickInput(u8 push, f32 fx, f32 fy);
void TopRide_UnpackStickInput(u16 key, f32* x, f32* y, u8* push);
}

/* TuningControl : Kirby::ControlPolicy (vtable __vt__13TuningControl 804C0544, 4 slots: dtor __dt__13TuningControlFv
 * TuningControl::~TuningControl, GetInput__13TuningControlFPfPf, IsHumanControlled__13TuningControlFv, ...; 0x94, GameModeTuning's operator new(0x94)): the tuning mode's policy. Layout
 * from its ctor __ct__13TuningControlFP5KirbyUl(self, kirby, level): the ControlPolicy base, a Kirby::PlayerControlPolicy at 0x08 (built
 * through its RecordControlPolicy level, 0xC bytes), a CpuControl at 0x18 (__ct__10CpuControlFP5KirbyUl), useCpu = 0.
 * Slot 1 (GetInput__13TuningControlFPfPf) asks the CpuControl's slot 1 while useCpu is set, else the player policy's; slot 2 (IsHumanControlled__13TuningControlFv)
 * returns useCpu == 0. */

/* MString (vtable 804F4DB8, 1 slot): a position in a Shift-JIS string, stepped a character at a time (FontLayout_GetChar) */
class MString {
public:
    MString(char* s) : p(s) {}
    virtual ~MString() {}
    u16 get();              /* the character at p */
    void next();            /* p past it */

    char* p;                /* 0x04 the next character (FL_GetFontCode reads it) */
};

/* the character at cur; conv: an ASCII character as its two-byte form */
extern "C" u16 FL_GetFontCode(const MString& cur, u8 conv);

/* ModelEffectContainer : Singleton<ModelEffectContainer> (vtable 804BD1E8, 1 slots): game/a2d_modeleffect.h */

/* Quake : Singleton<Quake> (vtable 804BCDF0, 1 slots): game/a2d_sector.h */

/* RomFont : Singleton<RomFont> (vtable 804BB7CC, 1 slots): game/a2d_font.h */

/* RumbleInfo : Singleton<RumbleInfo> (vtable 804BE260, 1 slots): game/a2d_rumbleinfo.h */


/* one (kind, frames) item of a rumble command list */
typedef struct T_80395B04 {
    u32 kind;               /* PutCommand__17RumbleListFactoryFP10T_80395B04's case: 0 RcOn, 1 RcOffN, 2 RcOffH */
    u32 frames;
    T_80395B04();           /* zeroes it */
    T_80395B04(const u32& k, const u32& n) { kind = k; frames = n; }
} T_80395B04;

/* RumbleListFactory (vtable 804F5598, 4 slots): builds a rumble command list (an HSD_PadRumbleList) from (kind, frames) items.
 * Its own Put slots print the list as source text ("RcOn(%d)," / "RcOffN(%d)," / "RcOffH(%d)," by kind, "RcLoop(%d),", "RcPool,") */
class RumbleListFactory {
public:
    RumbleListFactory();
    virtual ~RumbleListFactory();
    virtual void PutCommand(T_80395B04* item);
    virtual void PutLoop(u32 n);
    virtual void PutPool();
    T_80395B04 items[2];    /* 0x04 the last two items, by count & 1 */
    u32 count;              /* 0x14 items collected and not yet put out */
};                          /* 0x18 */

/* RumbleListCalc : RumbleListFactory (vtable 804F5580): its Put slots count the words instead */
class RumbleListCalc : public RumbleListFactory {
public:
    RumbleListCalc() { total = 0; }
    virtual ~RumbleListCalc() {}
    virtual void PutCommand(T_80395B04* item) { total += 2; }
    virtual void PutLoop(u32 n) { total += 2; }
    virtual void PutPool() { total += 2; }
    u32 total;              /* 0x18 ctor 0; the Put slots add two words each: the list size RumbleCurve_GetListSize returns */
};                          /* 0x1C */

/* Sector (vtable 804BCE40, 1 slots), SectorEM : Sector (vtable 804E0790, 1 slots): game/a2d_sector.h */

/* Sphere : SphereBase (vtable 804BDB74, 8 slots): game/a2d_effector.h */

/* WinFontLayout : FontLayout (vtable 804E0D60, 6 slots): game/a2d_font.h */

/*
 * Manager singletons whose members are read through __dynamic_cast(Singleton_<T>_instance, 0, <T RTTI>, ..):
 * every member below is one that all of those casts' users agree on (offset, size, class); the rest stays pad.
 */

/* CourseFactory : Singleton<CourseFactory> (vtable 804BCE9C; ctor CourseFactory::CourseFactory, from its Memento) */
extern "C++" {
struct RaceInfo;
struct CourseFactory : Singleton<CourseFactory> {
    struct Memento;
    Memento* arg;           /* the ctor's argument: the game object's memento.course (the accessors CourseFactory_Get* of a2d_coursefactory.cpp read its info) */
    kar::auto_ptr<Course> course;
    kar::auto_ptr<struct Route> route;
    kar::auto_ptr<Course::ControlPolicy> policy;
    u32 yakumono;           /* ctor: RaceInfo::yakumono (the debug rule menu's やくもの row: 0 none, 1 normal, 2 intense), 1
                             * in modes 1 / 2; the Course ctor's level; the BGxxxx units pick their normal-level tuning
                             * rows when it is 1 */
    CourseFactory(Memento* arg);
    virtual ~CourseFactory();
};
/* CourseFactory::Memento (vtable __vt__Q213CourseFactory7Memento; 0x14): what a CourseFactory is built from. Ctor
 * __ct__Q213CourseFactory7MementoFP8RaceInfo (a2d_coursefactory.cpp), dtor __dt__Q213CourseFactory7MementoFv; GameModeOperate::Component::Memento
 * .course holds it (GameModeOperate::Component::Memento's ctor). The course's a2dBG archive and the scene descs built from its entries 0 and 1, which the
 * CourseFactory ctor hands to the Course ctor (CourseFactory::CourseFactory: info, scenes). */
struct CourseFactory::Memento {
    virtual ~Memento() {}
    Memento(RaceInfo* info);
    RaceInfo* info;                 /* 0x04 the ctor argument */
    kar::auto_ptr<struct DVDData> archive;  /* 0x08 the course row's bg_file (CourseBgDesc, CourseBgDescTable) */
    struct SceneDesc* scenes[2];    /* 0x0C the archive's entries 0 / 1 (FL_ArchiveGetData) */
};
}

/* GameCamera (vtable 804F1010; its Singleton<GameCamera> base sits at +0xC) */
/* Ctor __ct__10GameCameraFP15SceneCameraDesc(o, desc): cobj = HSD_CObjLoadDesc(*desc), pose.eye / dir / up = (0,0,0)
   (0,0,1) (0,1,0), pose.fov = 30 [deg] in radians (deg-to-rad times UnitPow<0>(1)^3, the unit-conversion powers: x^0 =
   1), pose.aspect = 1.33, targets reserved to 0x28 entries, shake = 1. */
/* One element of GameCamera::targets: a point the camera frames */
typedef struct GameCameraTarget {
    Vec pos;
    Vec dir;
    Vec vel;
    s32 type;               /* 0 / 1: a Kirby's hidden flag (KirbyMgr_Update); 2: a grind-rail sphere's point */
    GameCameraTarget(f32 x, f32 y, f32 z, const Vec3& d, const Vec3& v, s32 t) : pos(x, y, z), dir(d), vel(v), type(t) {}
    GameCameraTarget& operator=(const GameCameraTarget& o)
    {
        GameCameraTarget* p = this; /* through `this` itself the vector's insert steps its pointer ahead of the last two stores */
        p->pos = o.pos;
        p->dir = o.dir;
        p->vel = o.vel;
        p->type = o.type;
        return *this;
    }
} GameCameraTarget;         /* 0x28 */
typedef Vector<GameCameraTarget> GameCameraTargets;

#include "game/fl_cobj.h"
extern "C++" {
struct GameCamera : private FL_CObj, Singleton<GameCamera> {
    virtual ~GameCamera() {}
    virtual void anim();
    virtual bool setCurrent();
    virtual void endCurrent();
    using FL_CObj::desc;    /* the ctor argument: the course scene's camera (SceneDesc.cameras); desc->desc is the CObj desc */
    using FL_CObj::cobj;    /* HSD_CObjGetEyePosition / HSD_CObjGetInterest */
    const FL_CObj* view() const { return this; }    /* for FL_CObj_ProjectPos */
    struct ControlPolicy;
    ControlPolicy* policy;  /* the active mode (the GameModeOperate_Component ctor stores its GameCameraStd; ctor 0; the
                             * camera menu (a2d_gamemenu.cpp) and GameModeRace's replay views (GameModeRace::Update)
                             * switch it) */
    struct Pose {           /* what the policies write */
        Vec eye;            /* ctor (0, 0, 0) */
        Vec dir;            /* eye to interest: the CObj's interest is eye + dir; ctor (0, 0, 1) */
        Vec up;             /* ctor (0, 1, 0) */
        F32ValueOut fov;        /* field of view in radians: 30 [deg] (ctor) */
        f32 aspect;         /* 1.33 */
    };
    Pose pose;
    GameCameraTargets targets;   /* reserved to 0x28 entries by the ctor: the points the camera frames this frame: every Kirby pushes its position (+1.5 up), its
                             * dir, vel and a hidden flag (KirbyMgr_Update, which clears the list first),
                             * every rail its control points (GrindElem_Update);
                             * the policy's control(targets, pose) places the eye */
    bool shake;             /* カメラ振動: camera shake on (ctor 1; GameMenu::QuakeMenu toggle) */
    GameCamera(struct SceneCameraDesc* desc);
};
/* GameCamera::ControlPolicy (RTTI "GameCamera::ControlPolicy" 805DBA18, vtable 804F1004: one slot, 0 (pure)): the camera mode,
 * places the eye from the targets, once a frame. The policy base of GameCameraStd / FPV / Closeup / Fix (each RTTI lists it at +0
 * and Singleton<T> at +4); every derived ctor stores its vtable first. Slot 0 is called by GameCamera::anim. */
struct GameCamera::ControlPolicy {
    typedef GameCamera::Pose Pose;
    virtual void control(const GameCameraTargets& targets, Pose& pose) = 0;
};
}

/* GameCameraStd : Singleton<GameCameraStd>@4, GameCamera::ControlPolicy@0 (vtable 804F0FE8; 0x3C): the standard chase
   camera's tuning. __ct__13GameCameraStdFv sets followBlend..shakeRate from the .sdata2 pool (pitch..zoomOutFollow1P
   converted from their authored units: deg-to-rad / percent times UnitPow<0>(1)^3, the unit-conversion powers x^0 = 1),
   var_look_ahead = facingBack = 0; __dt__13GameCameraStdFv. */
extern "C++" {
/* one of GameCameraStd::control's framing points (position, extra distance), GameCameraStd::FrameTargets's input */
struct GameCameraFramePoint {
    Vec p;
    f32 w;
    GameCameraFramePoint(f32 a, f32 b, f32 c, f32 d) : p(a, c, b), w(d) {}
    GameCameraFramePoint(Vec v, f32 d) : p(v), w(d) {}
};

struct GameCameraStd : GameCamera::ControlPolicy, Singleton<GameCameraStd> {
    f32 followBlend;        /* the policy slot GameCameraStd::control frames Vec3_Lerp(the course's fixed-camera box,
                             * the players) by it: 0 = the fixed course view (GameMenu::Camera 固定カメラ on), 1 = follow the
                             * players (ctor); GameModeCameraMove eases it 0 -> 1 over 80 frames, the replay views set 1
                             * / 0, the Kurakko (KurakkoMgr_Kurakko_Update) and the party ball
                             * (TopRideItem_PartyBallUpdate) fade it */
    f32 frontDist;      /* 前方距離[m] (GameMenu::Camera row; ctor __ct__Q28GameMenu6CameraFv) */
    f32 frontDist1P;    /* １人プレイ前方距離[m] */
    f32 extraDist;      /* 余分に写す距離[m] */
    f32 extraRouteWidth; /* 余分に写すルート幅[m] */
    f32 pitch;          /* ふ角[deg] (unit-converted to radians by the ctor, like the next five rows to their units) */
    f32 fov;            /* 画角[deg] */
    f32 followSpeedH;   /* 水平追従速度[%/f] */
    f32 followSpeedV;   /* 垂直追従速度[%/f] */
    f32 zoomInFollow1P; /* １人プレイ拡大追従率[%] */
    f32 zoomOutFollow1P; /* １人プレイ縮小追従率[%] */
    f32 shakeRate;      /* カメラ振動レート (GameMenu::QuakeMenu row) */
    u8 var_look_ahead;
    u8 facingBack;          /* the 1P look-ahead flips behind the Kirby: set while dot(route dir, the target's dir) is below
                               -0.6, cleared above -0.3 (GameCameraStd::control, the hysteresis picks the threshold by it) */
    GameCameraStd();
    virtual void control(const GameCameraTargets& targets, Pose& pose);
    Vec FrameTargets(const Vec* up, const Vec* dir, const Vector<GameCameraFramePoint>& points, F32ValueOut fov, f32 aspect);
    ~GameCameraStd() {}
};                          /* 0x3C */
}

extern "C++" {
/* GameCameraFix : GameCamera::ControlPolicy, Singleton<GameCameraFix> (+4) (RTTI 804F0ECC): ctor
 * __ct__13GameCameraFixFv (GameCameraFix::GameCameraFix: shakeRate 0.6), dtor __dt__13GameCameraFixFv. */
struct GameCameraFix : GameCamera::ControlPolicy, Singleton<GameCameraFix> {
    f32 shakeRate;          /* 0x08 ctor 0.6: the policy slot GameCameraFix::control adds the Quake delta times it to the eye while
                               GameCamera.shake is on (GameCameraStd.shakeRate's role) */
    GameCameraFix();
    virtual void control(const GameCameraTargets& targets, Pose& pose);
    ~GameCameraFix() {}
};                          /* 0x0C */

/* GameCameraFPV : GameCamera::ControlPolicy, Singleton<GameCameraFPV> (+4) (RTTI 804F0F28): ctor __ct__13GameCameraFPVFv
 * (GameCameraFPV::GameCameraFPV: the ControlPolicy and Singleton levels, own vtables, targetKirby 0, pitch a pool word converted from
 * degrees (deg-to-rad times UnitPow<0>(1)^3), kirbyDist / shakeRate pool words), dtor __dt__13GameCameraFPVFv. */
struct GameCameraFPV : GameCamera::ControlPolicy, Singleton<GameCameraFPV> {
    u32 targetKirby;        /* 0x08 ctor 0; the GameMenu::Camera row 写すカービィ番号 sets it with GameCameraCloseup.targetKirby
                               (a2d_gamemenu.cpp); GameCameraFPV::control indexes GameCamera.targets's 0x28-byte entries
                               with it */
    f32 pitch;              /* the ふ角[deg] row (Closeup.pitch's); GameCameraFPV::control's elevation */
    f32 kirbyDist;          /* the カービィ間距離[m] row (Closeup.kirbyDist's); GameCameraFPV::control's distance from that entry */
    f32 shakeRate;          /* ctor 0.6: the Quake offset scale while GameCamera.shake is on (GameCameraStd.shakeRate's role) */
    GameCameraFPV();
    virtual void control(const GameCameraTargets& targets, Pose& pose);
    ~GameCameraFPV() {}
};                          /* 0x18 */

/* GameCameraCloseup : GameCamera::ControlPolicy, Singleton<GameCameraCloseup> (+4) (RTTI 804F0F8C): ctor
 * __ct__17GameCameraCloseupFv (GameCameraCloseup::GameCameraCloseup: targetKirby 0, pitch / azimuth pool words converted
 * from degrees (deg-to-rad times UnitPow<0>(1)^3), azimuthSpeed..shakeRate pool words; field names from the GameMenu::Camera rows), dtor __dt__17GameCameraCloseupFv. */
struct GameCameraCloseup : GameCamera::ControlPolicy, Singleton<GameCameraCloseup> {
    u32 targetKirby;        /* 0x08 ctor 0; 写すカービィ番号 row */
    f32 pitch;              /* 0x0C ふ角 */
    f32 azimuth;            /* 0x10 方位角 */
    f32 azimuthSpeed;       /* 0x14 方位角変化速度 */
    f32 kirbyDist;          /* 0x18 カービィ間距離 */
    f32 shakeRate;          /* 0x1C ctor 0.6: the Quake offset scale while GameCamera.shake is on (GameCameraStd.shakeRate's role) */
    GameCameraCloseup();
    virtual void control(const GameCameraTargets& targets, Pose& pose);
    ~GameCameraCloseup() {}
};                          /* 0x20 */
}

#include "game/a2d_itemmgr.h"    /* ItemMgr */
extern "C++" {
struct GrenadeMgr : Singleton<GrenadeMgr> {
    struct Grenade;
    typedef ObjList<Grenade, 64> List;
    List list;
    struct DynamicModelDesc* data; /* +0x18: the ctor's archive scene's models[0] (getB), the model FL_JObj desc */
    s32 hitTotal;                       /* 0x1C: the hits of the dead Grenades (~Grenade); GameSession_Update unlocks box 0x18 at 3 */
    struct Grenade;         /* GrenadeMgr::Grenade (its ctor GrenadeMgr::Grenade::Grenade) */
    GrenadeMgr(ArcHdr* arc);
    ~GrenadeMgr();
};

struct MineMgr : Singleton<MineMgr> {
    struct Mine;            /* MineMgr::Mine (game/a2d_effector.h) */
    typedef ObjList<Mine, 32> List;
    List list;
    struct DynamicModelDesc* data; /* +0x18: models[0] of the archive scene its ctor loads (inlined in KirbyMgr::KirbyMgr) */
    MineMgr(ArcHdr* arc);              /* inline in the KirbyMgr ctor (a2d_kirbymgr.cpp) */
    ~MineMgr();
};

struct EmberMgr : Singleton<EmberMgr> {
    struct Ember;           /* EmberMgr::Ember (game/a2d_effector.h) */
    typedef ObjList<Ember, 64> List;
    List list;
    u32 hitMax;                         /* 0x18: the most other players one fire has hit (EmberMgr_Update); GameSession_Update unlocks box 0x16 at 3 */
    EmberMgr();              /* inline in the KirbyMgr ctor (a2d_kirbymgr.cpp) */
    ~EmberMgr();
};

struct SmokeMgr : Singleton<SmokeMgr> {
    struct Smoke;           /* SmokeMgr::Smoke (game/a2d_effector.h) */
    typedef ObjList<Smoke, 64> List;
    List list;
    SmokeMgr();              /* inline in the KirbyMgr ctor (a2d_kirbymgr.cpp) */
    ~SmokeMgr();
};

struct MissileMgr : Singleton<MissileMgr> {
    struct Missile;         /* MissileMgr::Missile (game/a2d_effector.h) */
    typedef ObjList<Missile, 64> List;
    List list;
    struct DynamicModelDesc* data; /* +0x18: models[0] of the archive scene its ctor loads (inlined in KirbyMgr::KirbyMgr) */
    MissileMgr(ArcHdr* arc);              /* inline in the KirbyMgr ctor (a2d_kirbymgr.cpp) */
    ~MissileMgr();
};

struct KurakkoMgr : Singleton<KurakkoMgr> {
    struct Kurakko;         /* KurakkoMgr::Kurakko (game/a2d_kurakko.h) */
    typedef ObjList<Kurakko, 4> List;
    List list;
    struct DynamicModelDesc* data; /* +0x18: models[0] of the archive scene its ctor loads (inlined in KirbyMgr::KirbyMgr) */
    s8 cameraKind;                 /* ctor argument: KirbyMgr's race info +0x46 */
    KurakkoMgr(ArcHdr* arc, s32 cameraKind);              /* inline in the KirbyMgr ctor (a2d_kirbymgr.cpp) */
    ~KurakkoMgr();
};

struct ChickMgr : Singleton<ChickMgr> {
    struct Chick;
    typedef ObjList<Chick, 6> List;
    List list;
    struct DynamicModelDesc* data; /* +0x18: the ctor's archive scene's models[0] (getB), the model FL_JObj desc */
    struct Chick;           /* ChickMgr::Chick (game/a2d_effector.h) */
    ChickMgr(ArcHdr* arc);
    ~ChickMgr();
    void Update();
    void Draw();
    void AddChick(KirbyHandle* owner, KirbyHandle* target, u8 x2C);
};

struct CpuObstacleMgr : Singleton<CpuObstacleMgr> {
    struct CpuObstacle;
    inline CpuObstacleMgr();
    ObjList<CpuObstacle, 32> list;
    ~CpuObstacleMgr();
    struct CpuObstacle;     /* CpuObstacleMgr::CpuObstacle (game/a2d_effector.h) */
};

}

/* GameSession : Singleton<GameSession> (vtable __vt__11GameSession; ctor GameSession::GameSession (mode, course,
   lapNum, xA from its arguments, whirlpoolTotal..grindTotal = 0, recordPlayer = -1, var_anyNonHuman / multiPlayer from
   the four player entries), dtor __dt__11GameSessionFv) */
extern "C++" {
struct GameSession : Singleton<GameSession> {
    u8 mode;                /* 0x04: ctor arg 1: 0 race, 1 time attack (bestTime is the record), 2 free run (bestLap is
                             * the record) (GameModeOperate_Component::GameModeOperate_Component maps RaceInfo.mode to
                             * it; GameSession_Kirby_Update / TopRide_CheckSessionFinalizeObjectives /
                             * GameSession_Update) */
    u8 var_anyNonHuman;                 /* 0x05: ctor: 1 when any of the four player entries has kind != 0 (1 CPU, 2 empty); never read */
    u8 multiPlayer;                     /* 0x06: ctor: 1 with two or more human entries; a race then counts as a multiplayer race (GmTopRideCounters.multi_race_total) */
    u8 anyFinished;         /* 0x07: set when the first Kirby finishes (GameSession_Kirby_Update) */
    u8 course;              /* 0x08: ctor arg 2: RaceInfo.course, the ByteArray_1 row of the clear checks */
    u8 lapNum;              /* 0x09: ctor arg 3: RaceInfo.lapNum (GameSession_Kirby_Update compares it with the course's lap count) */
    u8 xA;
    u8 whirlpoolTotal;      /* 0x0B: changes into KirbyWhirlpool, all human players, capped at 0xFF */
    u8 doodlebugTotal;      /* 0x0C: changes into KirbyDoodlebug */
    u8 grindTotal;          /* 0x0D: changes into KirbyGrind */
    u8 itemKinds;           /* 0x0E: item kinds picked so far: the ctor counts the kinds whose counter (GmTopRideCounters.items) is not 0, each first pick adds one; box 0x19 at 18 */
    u8 xF;
    u16 itemTotal;          /* 0x10: items picked, from the counters' sum on (ctor), capped at 0xFFFF: box 11 at 500 (GameSession_Update) */
    u8 x12[2];
    u32 bestTime;           /* 0x14: ctor 0x7FFFFFFF; the lowest kirby->GetRaceFrames() (race frames) of a finished player */
    u32 bestLap;            /* 0x18: ctor 0x7FFFFFFF; the lowest kirby->GetLastLapFrames() (last lap frames) */
    SoundHandle sound;      /* 0x1C (dtor: A2D_DT_SOUNDHANDLE) */
    s8 recordPlayer;        /* 0x58 ctor -1; the player (kirby->GetPlayer()) who set the new course record */
    GameSession(s32 mode, s32 course, s32 lapNum, s32 xA);
    struct Kirby;
    ~GameSession() {}
};
}
struct GameSession::Kirby {
    Kirby(::Kirby* kirby);
    virtual ~Kirby() {}
    struct KirbyHandle* kirby;  /* 0x04 ctor arg */
    u32 lastState;              /* 0x08 kirby->GetStateKind() (state kind) at the last update; a change into kind 1
                                 * (KirbyQuickSpin) / 9 (KirbyWhirlpool) / 13 (KirbyDoodlebug) / 14 (KirbyGrind) is
                                 * counted */
    s32 lastLap;                /* 0x0C 0; kirby->GetLap() (lap) at the last update */
    /* GameSession_Kirby_Update's flags, named from the clear checker boxes they gate (box N = ClearChecker kind 1 entry N) */
    u8 wallHit;                 /* 0x10 set when kirby->IsWallHit() before the finish: box 7 needs it clear */
    u8 lapWallHit;              /* 0x11 the same, cleared at each new lap: a lap with it clear sets the counters' no_wall_lap_mask bit */
    u8 pushed;                  /* 0x12 set when kirby->IsPushing() before the finish: box ByteArray_1[course].id + 1
                                 * needs it clear */
    u8 x13;
    u8 x14;
    u8 finished;                /* 0x15 set at the first update with kirby->IsFinished(): the finish checks run once */
    u8 pickedItem;              /* 0x16 set when kirby->PopPickedItem() returns an item before the finish: box
                                 * ByteArray_1[course].id needs it clear */
    u8 quickSpins;              /* 0x17 changes into state kind 1 (KirbyQuickSpin), capped at 0xFF: box 8 at 20 */
    u8 x18[5];
    u8 whirlpools;              /* 0x1D changes into state kind 9 (KirbyWhirlpool): box 0x45 at 5 (course 5) */
    u8 grinds;                  /* 0x1E changes into state kind 14 (KirbyGrind): box 0x4E at 5 (course 4) */
    u8 items[22];               /* 0x1F per item kind (kirby->PopPickedItem()): pickups, capped at 0xFF; box 0xE at 3 of one kind */
    u8 x35[3];
    u32 x38;                    /* 0x38 0 */
};
typedef GameSession::Kirby GameSession_Kirby;

/* RumbleMgr : Singleton<RumbleMgr>: game/a2d_rumble.h (with RumbleMgr::Handle / CurveRumbleHandle) */


/* Route : Singleton<Route> (vtable 804E0B08; 0x50): ctor inlined in __ct__7RouteEMFP7FL_JObj (a2d_coursefactory.cpp: model =
   the ctor argument, goal0 / goal1 zeroed, sectors empty, root = 0, then bounds' inline Box(): valid = 0 and the two
   zeroed corners); the dtor deletes every entry of sectors */
extern "C++" {
struct Route : Singleton<Route> {
    struct FL_JObj* model;              /* 0x04: the ctor argument: the course model (RouteEM_Build finds its "*GOAL0*" / "*GOAL1*"
                               joints (Route_GetGoalPos) and its "ROUTE" DObj (Route_FindRouteModel) in it) */
    Vec goal0;             /* 0x08: the goal line's ends: RouteEM_Build reads the "*GOAL0*" / "*GOAL1*"
                             * joints' positions into them (Route_GetGoalPos), orients the route by them, then stores
                             * sector 0's ends; Route_CrossGoalLine tests a move against the line goal0 -> goal1 (the
                             * lap line) */
    Vec goal1;             /* 0x14 */
    Vector<struct Sector*> sectors;     /* 0x20 the sectors in order (game/a2d_sector.h; RouteEM users __dynamic_cast them to SectorEM) */
    f32 length;             /* the course length: positions wrap with fmod(pos, length) */
    Box bounds;             /* 0x30: the course bounds (game/collbox.h): RouteEM_Build grows it by every sector's ends
                             * (Box_AddPoint); EnemyMgr_Draw draws it, the Kurakko and the audio listener read it by
                             * value through the Route cast alone */
    Route(struct FL_JObj* m) : model(m), root(0) {}
    virtual void Draw();                /* slot 1: declared ahead of the dtor (the table stands with it) */
    virtual ~Route();
    virtual struct Sector* NewSector(const struct Vec& a, const struct Vec& b, f32 start, f32 length);     /* slot 2 */
    struct Node;                        /* game/a2d_routeem.h */
    Node* root;                         /* 0x4C the sector search tree (the dtor frees it) */
};                          /* 0x50 */
}

/* RouteEM : Route (vtable 804E077C; 0x50): game/a2d_routeem.h */

#include "game/a2d_mgrobjlist.h"    /* MgrObjList, the managers' list dtors */
#include "game/a2d_objlist.h"

/* ChickMgr : Singleton<ChickMgr> (vtable 804BD5BC; instance 805DDB48; ctor __ct__8ChickMgrFP6ArcHdr) */
extern "C++" {
}

/* GrenadeMgr : Singleton<GrenadeMgr> (vtable 804BD578; ctor __ct__10GrenadeMgrFP6ArcHdr) */
extern "C++" {
}

/* MineMgr : Singleton<MineMgr> (vtable 804BD560) */
extern "C++" {
}

/* EmberMgr : Singleton<EmberMgr> (vtable 804BD528; ctor inlined in KirbyMgr's KirbyMgr::KirbyMgr) */
extern "C++" {
}

/* SmokeMgr : Singleton<SmokeMgr> (vtable 804BD4E4) */
extern "C++" {
}

/* MissileMgr : Singleton<MissileMgr> (vtable 804BD4A0) */
extern "C++" {
}

/* KurakkoMgr : Singleton<KurakkoMgr> (vtable 804BD458) */
extern "C++" {
}

/* CpuObstacleMgr : Singleton<CpuObstacleMgr> (vtable 804BE400; dtor __dt__14CpuObstacleMgrFv): up to 32
   CpuObstacleMgr::CpuObstacle entries, each node {prev, next} followed by the element (CpuObstacleHandle_SetPos) */
extern "C++" {
typedef struct CpuObstacleMgr CpuObstacleMgr;
}


extern "C" {
/* TuningControl's slots (a2d_gamemodetuning.cpp) and Kirby::ControlPolicy's ReadInput slot (a2d_gamemodeoperate.cpp), as their vtables
 * list them */
}

/* vtable slots (definitions: a2d_gamemodenormal.cpp, a2d_gamemodetuning.cpp, a2d_gamemenu.cpp, a2d_gamemodeoperate.cpp) */
extern "C" {
void BG5000_Takitubo_Update(struct BG5000_Takitubo* self);


void KirbyEffector_Draw(struct KirbyEffector* self);
void EnemyMgr_Draw(struct EnemyMgr* self);
}


#endif
