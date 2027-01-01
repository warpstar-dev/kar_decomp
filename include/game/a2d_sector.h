#ifndef _GAME_A2D_SECTOR_H_
#define _GAME_A2D_SECTOR_H_

/*
 * The course route's sectors and the camera quake (RTTI names). Kept out of
 * game/a2d_base.h because their members are vectors: C units get the SDK Vec3 / Vec2 (dolphin/mtxtypes.h), C++
 * units use the a2d value class Vec (game/kar_vec.h, or the unit's own copy of it), which must be declared
 * before this include.
 *
 * Sector (vtable 804BCE40; 0x24): built by the SectorEM ctor (NewSector__7RouteEMFRC3VecRC3Vecff, `new SectorEM(a, b,
 * c, d)`); Route.sectors
 *   holds the course's sectors in order (__ct__11ResultRouteFff interpolates var_edge1 / var_edge0 across them).
 * SectorEM : Sector (vtable 804E0790; 0x88): one point of the course Route (Route.sectors, each __dynamic_cast to
 *   SectorEM): the ctor leaves the vectors from normal to wall3 zero, slope = FLT_MAX, aimAtCenter = 0.
 * Quake : Singleton<Quake> (vtable 804BCDF0; 0x34): ctor Quake::Quake (x28 = 0x14, x2C = 1.0, x30 = -0.02),
 *   reset Quake_Reset, update Quake_Update (each frame while count runs: off = random jitter of amplitude amp,
 *   amp += decay), start Quake_Start (count, amp, decay; only when amp >= the current one), Quake_GetDelta (off - prev).
 * ResultRoute (__vt__11ResultRoute 804C4B00, RTTI, no bases; 0x38): one point of the course Route, built on the
 *   stack by __ct__11ResultRouteFRC3Vec (__ct__11ResultRouteFRC3Vec: project a world position onto the route) or
 *   __ct__11ResultRouteFff (__ct__11ResultRouteFff: the point at (lateral offset, distance); its stores give the layout) and
 *   read by value. The dtor only stores the vtable (__dt__11ResultRouteFv); it is not declared here: the
 *   units that build one write that store themselves (EnemyMgr_Draw's loop would get an out-of-line weak copy).
 */

#include "types.h"
#include "msl/float.h"
#include "game/singleton.h"

struct Sector {
    Sector(const Vec& a, const Vec& b, f32 s, f32 l) : var_edge1(a), var_edge0(b), start(s), length(l) {}
    virtual ~Sector() {}
    Vec var_edge1;                      /* 0x04: ctor arg a: the sector's end on the GOAL1 joint's side (RouteEM_Build orients every sector by the "*GOAL0*" / "*GOAL1*" joints, then takes goal1 from sector 0's) */
    Vec var_edge0;                      /* 0x10: ctor arg b: ... on the GOAL0 joint's side */
    f32 start;              /* ctor arg c: the route distance where the sector starts */
    f32 length;             /* ctor arg d: its length (Route_FindSector: the sector holding t has start + length > t) */
};                          /* 0x24 */

struct SectorEM : Sector {
    SectorEM(const Vec& a, const Vec& b, f32 s, f32 l);     /* inline in NewSector__7RouteEMFRC3VecRC3Vecff (a2d_coursefactory.cpp) */
    ~SectorEM() {}
    s32 idx;                /* 0x24 the sector's index in Route.sectors (SectorEM_Init, from the EnemyMgr ctor) */
    Vec normal;         /* 0x28 the sector's plane normal: cross(var_edge1 - var_edge0, the longer of the two edges to the next
                               sector's var_edge1 / var_edge0), normalized (SectorEM_Init) */
    Vec normalXZ;       /* 0x34 normal with y = 0 (not renormalized) */
    Vec pos;            /* 0x40 the route point */
    Vec wall0;          /* 0x4C the four wall corners around pos (four members: NewSector__7RouteEMFRC3VecRC3Vecff zeroes them one by */
    Vec wall1;          /* 0x58 one, an array would be built by __construct_array) */
    Vec wall2;          /* 0x64 */
    Vec wall3;          /* 0x70 */
    f32 slope[2];           /* 0x7C a Vec2 (ctor FLT_MAX): acos(up . v) - pi/2 for v = var_edge1 - var_edge0 (across)
                               and for the edge to the next sector (along the route) (SectorEM_Init) */
    u8 aimAtCenter;                     /* 0x84: 1 (EnemyMgr sets it per course): the missile item without a target heads for this sector's pos, else for a point of the road ahead (MissileMgr_Missile_Fly) */
};                          /* 0x88 */

/* a point of the route */
struct ResultRoute {
    ResultRoute(const Vec& pos);            /* the point pos projects to */
    ResultRoute(f32 offset, f32 dist);
    virtual ~ResultRoute() {}

    Vec pos;                /* 0x04 the route point */
    f32 offset;             /* 0x10 the query: lateral offset */
    f32 route_dist;         /* 0x14 the query: distance along the route */
    f32 height;             /* 0x18 */
    Vec dir;                /* 0x1C */
    f32 width;              /* 0x28 */
    f32 bank;               /* 0x2C */
    u32 idx;                /* 0x30 the sector index */
    Sector* pt;             /* 0x34 the sector */
};

typedef struct Quake : Singleton<Quake> {
    u32 count;              /* frames left to shake (Quake_Update: cmplwi) */
    f32 amp;                /* jitter amplitude */
    f32 decay;              /* added to amp each frame */
    Vec3 off;           /* 0x10 this frame's offset */
    Vec3 prev;          /* 0x1C last frame's offset */
    u32 testCount;          /* testCount / testAmp / testDecay: a default (count, amp, decay) for start (a2d_gamemodetuning.cpp);
                               GameMenu::QuakeMenu's rows 地震テスト：時間 / 振幅 / 加算 (quake test: time / amplitude /
                               add) edit them, testCount through u32 <-> f32 conversions */
    f32 testAmp;
    f32 testDecay;
    Quake();                /* Quake::Quake */
    ~Quake();               /* __dt__5QuakeFv */
} Quake;                    /* 0x34 */

extern "C" {
/* SectorEM_GetEdges: a = the sector's var_edge1, b = its var_edge0 (callers pass the __dynamic_cast SectorEM;
 * the definition reads it through a restrict pointer: its loads are scheduled ahead of the stores) */
void SectorEM_GetEdges(SectorEM* s, Vec* a, Vec* b);
/* the EnemyMgr file's (a2d_enemymgr.cpp) other SectorEM helpers: */
/* set idx, normal / normalXZ, slope[], pos from the sector's edge and the next sector's a / b; walls unset (FLT_MAX) */
void SectorEM_Init(SectorEM* t, s32 idx, Vec* __restrict a, Vec* __restrict b);
f32 VecAngle(Vec3* a, Vec3* b);
/* o1 / o2 = wall0 / wall1, or var_edge1 / var_edge0 while that wall corner is unset */
void SectorEM_GetWalls(SectorEM* __restrict s, Vec* o1, Vec* o2);
/* wall0 = var_edge1 + (var_edge0 - var_edge1) * t / wall1 = var_edge0 + (var_edge1 - var_edge0) * t / wall2, wall3 = var_edge1 * t + var_edge0 * (1 - t) */
void SectorEM_SetFirstWall(SectorEM* self, f32 t);
void SectorEM_SetSecondWall(SectorEM* self, f32 t);
void SectorEM_SetMiddleWalls(SectorEM* self, f32 t1, f32 t2);
}


extern "C" {
/* functions on this header's classes */
void Quake_Reset(Quake* p);
void Quake_Start(Quake* p, s32 count, f32 amp, f32 decay);
void Quake_StartMid(Quake* p);
struct Quake;
void Quake_Update(struct Quake* p);
Vec3 Quake_GetDelta(const struct Quake* p);     /* off - prev: how far the last update moved it */
void Quake_StartSmall(struct Quake* p);

bool SectorEM_HasMiddleWalls(struct SectorEM* sector);
}

inline SectorEM::SectorEM(const Vec& a, const Vec& b, f32 s, f32 l) : Sector(a, b, s, l), normal(0.0f, 0.0f, 0.0f)
{
    slope[0] = FLT_MAX;
    slope[1] = FLT_MAX;
    aimAtCenter = 0;
}

#endif
