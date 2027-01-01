/* EnemyMgr: the ctor, its route geometry (sector edges, wall corners, the band / quad tests over the route), the debug
 * draw, the sine pair and the vector helpers. The file's Vec has the zeroing default ctor; __ct__3VecFv is that ctor
 * emitted out of line for the __construct_array calls (EnemyMgr::seg[].v). */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os.h"
#include "dolphin/gx/GXVert.h"
#include "msl/float.h"
#include "msl/math.h"
#include "msl/trig_inline.h"
#include "game/kar_vec.h"
#include "game/singleton.h"
#include "msl/NMWException.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_base.h"
#include "game/a2d_sector.h"
#include "game/a2d_routeem.h"
#include "game/a2d_route.h"
#include "game/a2d_effector.h"
#include "game/a2d_bg0000.h"
#include "game/a2d_bg1000.h"
#include "game/a2d_bg3000.h"
#include "game/a2d_bg4000.h"
#include "game/a2d_bg5000.h"
#include "game/a2d_bg8000.h"
#include "game/a2d_bga000.h"
#include "dolphin/gx.h"
#include "game/a2d_color.h"

/* VecAngle is called out of line by SectorEM_Init below it */
#pragma auto_inline off

extern "C" {

Vec EnemyMgr_CalcLineCrossing(Vec* a, Vec* b, Vec* c, Vec* d);
}

inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline SectorEM* GetSectorEM(Sector* sector) { return dynamic_cast<SectorEM*>(sector); }
inline RouteEM* GetRouteEM() { return dynamic_cast<RouteEM*>(Singleton<Route>::instance); }
inline Route* GetRoute() { return dynamic_cast<Route*>(Singleton<Route>::instance); }
inline BG0000* AsBG0000(Course::ControlPolicy* policy) { return dynamic_cast<BG0000*>(policy); }
inline BG1000* AsBG1000(Course::ControlPolicy* policy) { return dynamic_cast<BG1000*>(policy); }
inline BG3000* AsBG3000(Course::ControlPolicy* policy) { return dynamic_cast<BG3000*>(policy); }
inline BG4000* AsBG4000(Course::ControlPolicy* policy) { return dynamic_cast<BG4000*>(policy); }
inline BG5000* AsBG5000(Course::ControlPolicy* policy) { return dynamic_cast<BG5000*>(policy); }
inline BG8000* AsBG8000(Course::ControlPolicy* policy) { return dynamic_cast<BG8000*>(policy); }
inline BGA000* AsBGA000(Course::ControlPolicy* policy) { return dynamic_cast<BGA000*>(policy); }
inline CourseFactory* GetCourseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }
inline CpuObstacleMgr* GetCpuObstacleMgr() { return dynamic_cast<CpuObstacleMgr*>(Singleton<CpuObstacleMgr>::instance); }
inline CpuObstacleMgr::CpuObstacle* FirstCpuObstacle() { return dynamic_cast<CpuObstacleMgr::CpuObstacle*>(ObjCollect<CpuObstacleMgr::CpuObstacle>::head); }
inline EnemyMgr* GetEnemyMgr() { return dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance); }

/* the file's vector operators */
static inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

static inline Vec cross(Vec a, const Vec& b)
{
    PSVECCrossProduct(&a, &b, &a);
    return a;
}

static inline void set(Vec& d, const Vec& o)
{
    d.x = o.x;
    d.y = o.y;
    d.z = o.z;
}

static inline f32 mag(const Vec& v) { return PSVECMag(&v); }
static inline f32 dv(f32 a, f32 b) { return a / b; }
static inline void dvr(f32& r, f32 a, f32 b) { r = a / b; }
static inline f32 dot(Vec a, const Vec& b) { return PSVECDotProduct(&a, &b); }

inline Vec sub2(Vec a, Vec b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

inline Vec Sub(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec Cross(Vec a, Vec b) { PSVECCrossProduct(&a, &b, &a); return a; }
inline f32 Dot(Vec a, const Vec& b) { return PSVECDotProduct(&a, &b); }
inline Vec Add(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec Scale(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
inline Vec SubV(Vec a, Vec b) { PSVECSubtract(&a, &b, &a); return a; }
inline f32 Len(Vec a) { return PSVECMag(&a); }

static inline Vec normalize(Vec v)
{
    if (!(PSVECMag(&v) <= 0.0f)) {
        PSVECNormalize(&v, &v);
    }
    return v;
}

static inline SectorEM* getSeg(RouteEM* t, u32 i)
{
    return dynamic_cast<SectorEM*>(t->sectors.data[i % t->sectors.size]);
}

inline RouteEM* GetT(void)
{
    return dynamic_cast<RouteEM*>(GetRoute());
}

EnemyMgr::EnemyMgr()
    : policy(GetCourse()->policy),
      drawPath(0.0f), clearance(1.1f), straightenIdx(0) {
    RouteEM* route;
    u32 i;
    u32 j;

    __construct_array(seg[0].v, __ct__3VecFv, 0, 0xc, 2);
    __construct_array(seg[1].v, __ct__3VecFv, 0, 0xc, 2);
    __construct_array(seg[2].v, __ct__3VecFv, 0, 0xc, 2);
    __construct_array(seg[3].v, __ct__3VecFv, 0, 0xc, 2);
    __construct_array(seg[4].v, __ct__3VecFv, 0, 0xc, 2);
    useWalls = 1;
    route = GetT();
    for (i = 0; i < route->sectors.size; i++) {
        Vec a;
        Vec b;
        SectorEM* src;
        src = getSeg(route, i + 1);
        set(a, src->var_edge1);
        set(b, src->var_edge0);
        SectorEM_Init(getSeg(route, i), i, &a, &b);
    }
    if (AsBG0000(policy)) {
    } else if (AsBG1000(policy)) {
        if (GetCourseFactory()->yakumono == 2) {
            SectorEM_SetFirstWall(getSeg(route, 4), 0.0f);
            SectorEM_SetFirstWall(getSeg(route, 5), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 6), 0.55f);
            SectorEM_SetFirstWall(getSeg(route, 7), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 8), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 9), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 10), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 11), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 12), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 13), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 14), 0.6f);
            SectorEM_SetFirstWall(getSeg(route, 15), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 16), 0.4f);
            SectorEM_SetFirstWall(getSeg(route, 17), 0.3f);
        } else {
            SectorEM_SetFirstWall(getSeg(route, 4), 0.0f);
            SectorEM_SetFirstWall(getSeg(route, 5), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 6), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 7), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 8), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 9), 0.5f);
            SectorEM_SetFirstWall(getSeg(route, 10), 0.4f);
            SectorEM_SetFirstWall(getSeg(route, 11), 0.4f);
            SectorEM_SetFirstWall(getSeg(route, 12), 0.3f);
            SectorEM_SetFirstWall(getSeg(route, 13), 0.3f);
            SectorEM_SetFirstWall(getSeg(route, 14), 0.3f);
            SectorEM_SetFirstWall(getSeg(route, 15), 0.2f);
            SectorEM_SetFirstWall(getSeg(route, 16), 0.2f);
            SectorEM_SetFirstWall(getSeg(route, 17), 0.1f);
        }
        SectorEM_SetMiddleWalls(getSeg(route, 0x18), 0.5f, 0.6f);
        SectorEM_SetMiddleWalls(getSeg(route, 0x19), 0.5f, 0.6f);
        SectorEM_SetMiddleWalls(getSeg(route, 0x1a), 0.5f, 0.6f);
        SectorEM_SetMiddleWalls(getSeg(route, 0x1b), 0.5f, 0.6f);
        SectorEM_SetMiddleWalls(getSeg(route, 0x1c), 0.5f, 0.6f);
        SectorEM_SetMiddleWalls(getSeg(route, 0x1d), 0.5f, 0.6f);
        getSeg(route, 0x16)->aimAtCenter = 1;
        getSeg(route, 0x17)->aimAtCenter = 1;
        getSeg(route, 0x18)->aimAtCenter = 1;
        getSeg(route, 0x19)->aimAtCenter = 1;
        getSeg(route, 0x1a)->aimAtCenter = 1;
        getSeg(route, 0x1b)->aimAtCenter = 1;
        getSeg(route, 0x1c)->aimAtCenter = 1;
        getSeg(route, 0x1d)->aimAtCenter = 1;
        getSeg(route, 0x21)->aimAtCenter = 1;
        getSeg(route, 0x22)->aimAtCenter = 1;
        getSeg(route, 0x23)->aimAtCenter = 1;
        getSeg(route, 0x24)->aimAtCenter = 1;
        getSeg(route, 0x25)->aimAtCenter = 1;
        getSeg(route, 0x26)->aimAtCenter = 1;
        getSeg(route, 0x27)->aimAtCenter = 1;
        getSeg(route, 0x28)->aimAtCenter = 1;
        getSeg(route, 0x29)->aimAtCenter = 1;
        getSeg(route, 0x2a)->aimAtCenter = 1;
        getSeg(route, 0x2b)->aimAtCenter = 1;
    } else if (AsBG3000(policy)) {
        getSeg(route, 4)->aimAtCenter = 1;
        getSeg(route, 5)->aimAtCenter = 1;
        getSeg(route, 6)->aimAtCenter = 1;
        getSeg(route, 7)->aimAtCenter = 1;
        getSeg(route, 8)->aimAtCenter = 1;
        getSeg(route, 9)->aimAtCenter = 1;
        SectorEM_SetSecondWall(getSeg(route, 0xf), 0.0f);
        SectorEM_SetSecondWall(getSeg(route, 0x10), 0.2f);
        SectorEM_SetSecondWall(getSeg(route, 0x11), 0.2f);
        if (GetCourseFactory()->yakumono == 0) {
            SectorEM_SetSecondWall(getSeg(route, 0x12), 0.6f);
        }
        getSeg(route, 0xf)->aimAtCenter = 1;
        getSeg(route, 0x10)->aimAtCenter = 1;
        getSeg(route, 0x11)->aimAtCenter = 1;
        getSeg(route, 0x12)->aimAtCenter = 1;
        getSeg(route, 0x13)->aimAtCenter = 1;
        getSeg(route, 0x14)->aimAtCenter = 1;
    } else if (AsBG4000(policy)) {
    } else if (AsBG5000(policy)) {
        SectorEM_SetFirstWall(getSeg(route, 0x1e), 0.0f);
        SectorEM_SetFirstWall(getSeg(route, 0x1f), 0.4f);
        SectorEM_SetFirstWall(getSeg(route, 0x20), 0.4f);
        SectorEM_SetFirstWall(getSeg(route, 0x21), 0.0f);
        SectorEM_SetFirstWall(getSeg(route, 0x3d), 0.0f);
        SectorEM_SetFirstWall(getSeg(route, 0x3e), 0.3f);
        SectorEM_SetFirstWall(getSeg(route, 0x3f), 0.5f);
        SectorEM_SetFirstWall(getSeg(route, 0x40), 0.5f);
        SectorEM_SetFirstWall(getSeg(route, 0x41), 0.3f);
        SectorEM_SetFirstWall(getSeg(route, 0x42), 0.0f);
    } else if (AsBG8000(policy)) {
    } else if (AsBGA000(policy)) {
    }
    OSGetTick();
    EnemyMgr_ShiftRouteInside(this);
    EnemyMgr_StraightenRoute(this);
    OSGetTick();
    for (i = 0; i < route->sectors.size; i++) {
        getSeg(route, i);
    }
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 0x104; j++) {
            cells[i][j].flag = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        a[i] = 0;
        b[i] = 0;
    }
    x3D2C = 0x7fffffff;
}

extern "C" {

void __ct__3VecFv(f32* p)
{
    p[0] = p[1] = p[2] = 0.0f;
}

/* an EnemyMgr route test (the EnemyMgr ctor's EnemyMgr_StraightenRoute -> EnemyMgr_StraightenSector and a2d_cpu_kirby.cpp pass the EnemyMgr
 * singleton): does the band of half-width clearance * scale around the segment a..b cross the route's sector edges
 * (EnemyMgr_SegmentsCross) anywhere between sectors i and end? */
u8 EnemyMgr_CrossesWalls(EnemyMgr* self, const Vec* __restrict a, const Vec* __restrict b, u32 i, u32 end, f32 scale)
{
    u32 j;
    RouteEM* trk = dynamic_cast<RouteEM*>(GetRoute());
    Vec q0;
    Vec q1;
    Vec r0;
    Vec r1;
    Vec p1;
    Vec p2;
    Vec p3;
    Vec p4;
    Vec dir;
    Vec perp;

    dir = *b - *a;
    PSVECNormalize(&dir, &dir);
    perp = cross(Vec(0.0f, 1.0f, 0.0f), dir);
    if (!(PSVECMag(&perp) <= 0.0f)) {
        PSVECNormalize(&perp, &perp);
    }
    PSVECScale(&perp, &perp, self->clearance * scale);
    p1 = *a + perp;
    p2 = *a - perp;
    p3 = *b + perp;
    p4 = *b - perp;
    j = i;
    for (; j <= end; j++) {
        if (self->useWalls) {
            SectorEM_GetWalls(getSeg(trk, j), &q0, &q1);
            SectorEM_GetWalls(getSeg(trk, j + 1), &r0, &r1);
        } else {
            SectorEM_GetEdges(getSeg(trk, j), &q0, &q1);
            SectorEM_GetEdges(getSeg(trk, j + 1), &r0, &r1);
        }
        if (EnemyMgr_SegmentsCross(&r0, &q0, &p3, &p1) == 1) break;
        if (EnemyMgr_SegmentsCross(&r0, &q0, &p4, &p2) == 1) break;
        if (EnemyMgr_SegmentsCross(&r1, &q1, &p3, &p1) == 1) break;
        if (EnemyMgr_SegmentsCross(&r1, &q1, &p4, &p2) == 1) break;
        {
            SectorEM* s = getSeg(trk, j);
            set(q0, s->wall2);
            set(r0, s->wall3);
            s = getSeg(trk, j + 1);
            set(q1, s->wall2);
            set(r1, s->wall3);
        }
        if (q0.x == FLT_MAX || q1.x == FLT_MAX) continue;
        if (EnemyMgr_SegmentsCross(&q1, &q0, &p3, &p1) == 1) break;
        if (EnemyMgr_SegmentsCross(&q1, &q0, &p4, &p2) == 1) break;
        if (EnemyMgr_SegmentsCross(&r1, &r0, &p3, &p1) == 1) break;
        if (EnemyMgr_SegmentsCross(&r1, &r0, &p4, &p2) == 1) break;
        if (EnemyMgr_SegmentsCross(&r0, &q0, &p3, &p1) == 1) break;
        if (EnemyMgr_SegmentsCross(&r1, &q1, &p4, &p2) == 1) break;
    }
    return j <= end;
}

/* point-in-quad test over the track segments. dv(a, b) evaluates its args right to left (den first); dvr() writes
 * h0 straight into the named local; (h2 - K) in a block temp. */
bool EnemyMgr_FindSector(EnemyMgr* self, Vec* pos, u32* idx, f32* routePos, f32* side, f32* width)
{
    u32 j;
    f32 best;
    RouteEM* trk = dynamic_cast<RouteEM*>(GetRoute());

    best = FLT_MAX;
    for (j = 0; j < trk->sectors.size; j++) {
        Vec q[4];
        Vec n;
        u32 i;
        SectorEM_GetEdges(getSeg(trk, j), &q[1], &q[0]);
        SectorEM_GetEdges(getSeg(trk, j + 1), &q[2], &q[3]);
        for (i = 0; i < 4; i++) {
            n = cross(Vec(0.0f, 1.0f, 0.0f), q[(i + 1) & 3] - q[i]);
            if (dot(*pos - q[i], n) < 0.0f) break;
        }
        if (i == 4) {
            f32 h0, h1, h2, h3, s, w;
            *idx = j;
            dvr(h0, mag(cross(q[0] - *pos, q[1] - *pos)), mag(q[1] - q[0]));
            h1 = dv(mag(cross(q[2] - *pos, q[3] - *pos)), mag(q[3] - q[2]));
            h0 = h0 / (h1 + h0);
            h2 = dv(mag(cross(q[1] - *pos, q[2] - *pos)), mag(q[2] - q[1]));
            h3 = dv(mag(cross(q[3] - *pos, q[0] - *pos)), mag(q[3] - q[0]));
            h2 = h2 / (h3 + h2);
            s = h0 * getSeg(trk, j)->length;
            w = (1.0f - h0) * mag(q[1] - q[0]) + h0 * mag(q[2] - q[3]);
            if (routePos) *routePos = s + getSeg(trk, j)->start;
            if (side) { f32 t = h2 - 0.5f; *side = t * w; }
            if (width) *width = w;
            return 1;
        }
        for (i = 0; i < 4; i++) {
            f32 m = mag(*pos - q[i]);
            if (best > m) {
                best = m;
                *idx = j;
            }
        }
    }
    return 0;
}

Vec EnemyMgr_KeepClearance(EnemyMgr* obj, Vec* a, Vec* b, Vec* c)
{
    Vec result = *c;
    Vec dir = *b - *a;

    if (!(PSVECMag(&dir) <= 0.0f)) {
        PSVECNormalize(&dir, &dir);
    }
    if (mag(*c - *a) < 2.0f * obj->clearance) {
        result = *a + dir * (2.0f * obj->clearance);
    } else {
        if (mag(*c - *b) < 2.0f * obj->clearance) {
            result = sub2(*b, dir * (2.0f * obj->clearance));
        }
    }
    return result;
}

s8 EnemyMgr_IsInsideWalls(EnemyMgr* self, Vec* pos, u32 idx)
{
    RouteEM* t = dynamic_cast<RouteEM*>(GetRoute());
    Vec c[4];
    Vec n;
    u32 i;

    SectorEM_GetWalls(dynamic_cast<SectorEM*>(t->sectors.data[idx % t->sectors.size]), &c[1], &c[0]);
    SectorEM_GetWalls(dynamic_cast<SectorEM*>(t->sectors.data[(idx + 1) % t->sectors.size]), &c[2], &c[3]);
    for (i = 0; i < 4; i++) {
        n = Cross(Vec(0.0f, 1.0f, 0.0f), Sub(c[(i + 1) & 3], c[i]));
        if (Dot(Sub(*pos, c[i]), n) < 0.0f) {
            break;
        }
    }
    if (i == 4) {
        return 1;
    }
    return 0;
}

/* the EnemyMgr ctor (EnemyMgr::EnemyMgr -> EnemyMgr_StraightenRoute) runs it for every sector of the route */
void EnemyMgr_StraightenSector(EnemyMgr* self, u32 idx)
{
    RouteEM* t = GetT();
    u32 n;
    u8 found = 0;
    Vec v0;
    Vec v1;
    Vec v2;
    Vec v3;
    Vec v4;
    u32 i;
    u32 j;
    u32 k;

    for (n = 11; n >= 2; n--) {
        f32 sum = 0.0f;
        for (i = 0; i < n; i++) {
            sum += Len(SubV(getSeg(GetT(), idx + i + 1)->pos, getSeg(GetT(), idx + i)->pos));
        }
        {
            if (sum > Len(SubV(getSeg(GetT(), idx + n)->pos, getSeg(GetT(), idx)->pos))) {
                v2 = Vec(getSeg(GetT(), idx + n)->pos);
                v3 = Vec(getSeg(GetT(), idx)->pos);
                if (!EnemyMgr_CrossesWalls(self, &v2, &v3, idx, idx + n, 1.0f)) {
                    for (i = 1; i < n; i++) {
                        k = idx + i;
                        SectorEM_GetWalls(getSeg(t, k), &v0, &v1);
                        v4 = EnemyMgr_CalcLineCrossing(&v2, &v3, &v0, &v1);
                        v4 = EnemyMgr_KeepClearance(self, &v0, &v1, &v4);
                        getSeg(t, k)->pos = Vec(v4);
                        found = 1;
                    }
                    break;
                }
            }
        }
    }
    if (!found) {
        v0 = Vec(getSeg(GetT(), idx)->pos);
        SectorEM_GetWalls(getSeg(t, idx + 1), &v1, &v2);
        v3 = Scale(Add(v1, v2), 0.5f);
        if (!EnemyMgr_CrossesWalls(self, &v0, &v3, idx, idx + 1, 1.0f)) {
            getSeg(t, idx + 1)->pos = Vec(v3);
        }
    }
}

void EnemyMgr_StraightenRoute(EnemyMgr* self)
{
    RouteEM* t = dynamic_cast<RouteEM*>(GetRoute());
    u32 i;
    for (i = 0; i < t->sectors.size; i++) {
        EnemyMgr_StraightenSector(self, i);
    }
}

void EnemyMgr_ShiftSectorInside(EnemyMgr* self, u32 idx)
{
    RouteEM* t = dynamic_cast<RouteEM*>(GetRoute());
    Vec p0;
    Vec q0;
    Vec p1;
    Vec q1;
    Vec mid;
    f32 l0;
    f32 l1;
    f32 sum;

    SectorEM_GetWalls(dynamic_cast<SectorEM*>(t->sectors.data[idx % t->sectors.size]), &p0, &q0);
    SectorEM_GetWalls(dynamic_cast<SectorEM*>(t->sectors.data[(idx + 1) % t->sectors.size]), &p1, &q1);
    l0 = Len(Sub(p1, p0));
    l1 = Len(Sub(q1, q0));
    mid = Add(Scale(p0, l1 / (l0 + l1)), Scale(q0, l0 / (l0 + l1)));
    mid = EnemyMgr_KeepClearance(self, &p0, &q0, &mid);
    (dynamic_cast<SectorEM*>(t->sectors.data[idx % t->sectors.size]))->pos = Vec(mid);
}

void EnemyMgr_ShiftRouteInside(EnemyMgr* self)
{
    RouteEM* t = dynamic_cast<RouteEM*>(GetRoute());
    u32 i;
    for (i = 0; i < t->sectors.size; i++) {
        EnemyMgr_ShiftSectorInside(self, i);
    }
}

void EnemyMgr_Update(EnemyMgr* self)
{
    RouteEM* x;
    u32 r;
    CpuObstacleMgr_Update(GetCpuObstacleMgr());
    self->useWalls = 1;
    x = dynamic_cast<RouteEM*>(GetRoute());
    r = self->straightenIdx % x->sectors.size;
    EnemyMgr_StraightenSector(self, (r < 2) ? x->sectors.size - r - 1 : r);
    if (++self->straightenIdx >= x->sectors.size) {
        self->straightenIdx = 0;
    }
}

}

static inline const f32& max(const f32& a, const f32& b) { return (a < b) ? b : a; }

static inline void vtx(const Vec& p)
{
    Vec n;
    GXPosition3f32(p.x, p.y, p.z);
    GXNormal3f32(n.x, n.y, n.z);
}

static inline void setupTev(void)
{
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xFF, 0x100, 0xFF);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xF, 0xF, 0xC, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
}

static inline void setupVtx(void)
{
    GXSetTevAlphaIn(0, 7, 7, 7, 6);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetLineWidth(0x10, 0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
}

static inline void drawLine(Vec& a, const Vec3* v, f32 h)
{
    GXBegin(0xB0, 0, 2);
    for (u32 i = 0; i < 2; i++) {
        a = v[i];
        a.y += h;
        vtx(a);
    }
}

extern "C" {
void EnemyMgr_Draw(EnemyMgr* self)
{
    Vec a, b;

    if (1.0f != self->drawPath) {
        return;
    }
    RGBA c0(0, 0, 0xFF, 0xFF);
    setupTev();
    GXSetTevColor(1, c0);
    setupVtx();
    GXBegin(0xB0, 0, 5);
    {
        Vec mn = GetRoute()->bounds.min;
        Vec mx = GetRoute()->bounds.max;
        f32 y = max(mn.y, mx.y);
        vtx(Vec(mn.x, y, mn.z));
        vtx(Vec(mx.x, y, mn.z));
        vtx(Vec(mx.x, y, mx.z));
        vtx(Vec(mn.x, y, mx.z));
        vtx(Vec(mn.x, y, mn.z));
    }
    RGBA c1(0xFF, 0, 0xFF, 0xFF);
    setupTev();
    GXSetTevColor(1, c1);
    setupVtx();
    RouteEM* route = GetT();
    {
        u32 i;
        GXBegin(0xB0, 0, route->sectors.size + 1);
        for (i = 0; i < route->sectors.size + 1; i++) {
            SectorEM* p = getSeg(route, i);
            a = Vec(p->pos);
            a.y += 2.0f;
            vtx(a);
        }
    }
    GXSetTevColor(1, self->debugColor);
    GXBegin(0xB0, 0, 2);
    {
        u32 i;
        for (i = self->debugPoint; i < self->debugPoint + 2; i++) {
            SectorEM* p = getSeg(route, i);
            a = Vec(p->pos);
            a.y += 2.1f;
            vtx(a);
        }
    }
    GXSetTevColor(1, self->seg[2].col);
    drawLine(a, self->seg[2].v, 2.2f);
    GXSetTevColor(1, self->seg[3].col);
    drawLine(a, self->seg[3].v, 2.2f);
    GXSetTevColor(1, self->seg[0].col);
    drawLine(a, self->seg[0].v, 2.3f);
    GXSetTevColor(1, self->seg[1].col);
    drawLine(a, self->seg[1].v, 2.3f);
    GXSetTevColor(1, self->seg[4].col);
    drawLine(a, self->seg[4].v, 2.3f);
    GXSetTevColor(1, RGBA(0xFF, 0xFF, 0, 0xFF));
    {
        u32 i;
        for (i = 0; i < route->sectors.size + 1; i++) {
            u32 j;
            for (j = 0; j < 4; j++) {
                switch (j) {
                case 0:
                    a = getSeg(route, i)->wall0;
                    b = getSeg(route, i + 1)->wall0;
                    break;
                case 1:
                    a = getSeg(route, i)->wall1;
                    b = getSeg(route, i + 1)->wall1;
                    break;
                case 2:
                    a = getSeg(route, i)->wall2;
                    b = getSeg(route, i + 1)->wall2;
                    break;
                case 3:
                    a = getSeg(route, i)->wall3;
                    b = getSeg(route, i + 1)->wall3;
                    break;
                }
                if (a.x != FLT_MAX && b.x != FLT_MAX) {
                    GXBegin(0xB0, 0, 4);
                    vtx(a);
                    a.y += 5.0f;
                    vtx(a);
                    b.y += 5.0f;
                    vtx(b);
                    b.y -= 10.0f;
                    vtx(b);
                }
            }
        }
    }
    GXSetTevColor(1, RGBA(0, 0, 0xFF, 0xFF));
    {
        CpuObstacleMgr::CpuObstacle* m;
        for (m = FirstCpuObstacle(); m;
             m = m->nextT()) {
            if (m->active) {
                u32 k;
                Vec c = m->pos;
                f32 r = m->GetRadius();
                GXBegin(0xB0, 0, 13);
                {
                    f32 x, t;
                    for (k = 0, t = 0.0f; k < 13; k++) {
                        x = r * EnemyMgr_sin(t) + c.x;
                        f32 z = r * EnemyMgr_cos(t) + c.z;
                        vtx(Vec(x, c.y, z));
                        t += 0.5235987755982988;
                    }
                }
                GXBegin(0xB0, 0, 13);
                {
                    f32 x, t;
                    for (k = 0, t = 0.0f; k < 13; k++) {
                        x = r * EnemyMgr_sin(t) + c.x;
                        f32 y = r * EnemyMgr_cos(t) + c.y;
                        vtx(Vec(x, y, c.z));
                        t += 0.5235987755982988;
                    }
                }
                GXBegin(0xB0, 0, 13);
                {
                    f32 z, t;
                    for (k = 0, t = 0.0f; k < 13; k++) {
                        z = r * EnemyMgr_sin(t) + c.z;
                        f32 y = r * EnemyMgr_cos(t) + c.y;
                        vtx(Vec(c.x, y, z));
                        t += 0.5235987755982988;
                    }
                }
            }
        }
    }
    u32 count = 0;
    GXSetTevColor(1, RGBA(0xFF, 0xFF, 0, 0xFF));
    {
        u32 j;
        u32 i;
        u32 c;
        for (c = 0; c < 0x104; c++) {
            if (self->cells[4][c].flag) {
                count++;
            }
        }
        if (count > 1) {
            GXBegin(0xB0, 0, count + 1);
            for (j = 0; j < 2; j++) {
                for (i = 0; i < 0x104; i++) {
                    if (self->cells[4][i].flag) {
                        ResultRoute rr(self->cells[4][i].offset, (f32)i);
                        Vec p;
                        p = rr.pos;
                        p.y += 1.0f;
                        vtx(p);
                        if (j == 1) {
                            break;
                        }
                    }
                }
            }
        }
    }
}
}

/* the sine pair (EnemyMgr_cos = cos, EnemyMgr_sin = sin) */
extern "C" {

f32 EnemyMgr_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 EnemyMgr_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

}

extern "C" {

static inline f32 crossXZ(const f32& bz, const f32& az, const f32& bx, const f32& ax) { return ax * bz - az * bx; }

/* on which side of the line p -> q does r lie in the xz plane? */
static inline s32 side(const Vec3* p, const Vec3* q, const Vec3* r)
{
    f32 v = crossXZ(r->z - p->z, q->z - p->z, r->x - p->x, q->x - p->x);
    if (v > 0.0f) return 1;
    if (v < 0.0f) return -1;
    return 0;
}

/* EnemyMgr_CrossesWalls: do the segments a-b and c-d cross in the xz plane (each pair on opposite sides of the other)? */
u8 EnemyMgr_SegmentsCross(Vec3* a, Vec3* b, Vec3* c, Vec3* d)
{
    if (side(a, b, c) != side(a, b, d)) {
        return side(c, d, a) != side(c, d, b);
    }
    return 0;
}

/* (b - a) x ((b - a) x (c - a)): the in-plane normal of the edge a -> b (EnemyMgr_DistToLine) */
Vec EnemyMgr_CalcLineNormal(Vec* a, Vec* b, Vec* c)
{
    Vec ab = *b - *a;
    Vec ac = *c - *a;
    Vec n = cross(ab, ac);
    Vec r = cross(ab, n);
    return r;
}

f32 EnemyMgr_DistToLine(Vec* a, Vec* b, Vec* c)
{
    Vec d = EnemyMgr_CalcLineNormal(a, b, c);
    if (!(PSVECMag(&d) <= 0.0f)) {
        PSVECNormalize(&d, &d);
    }
    Vec e = *a - *c;
    return PSVECDotProduct(&d, &e);
}

Vec EnemyMgr_CalcLineCrossing(Vec* a, Vec* b, Vec* c, Vec* d)
{
    f32 t = EnemyMgr_DistToLine(a, b, c);
    Vec n = normalize(*d - *c);
    Vec s = n * t;
    Vec r = s + *c;
    return r;
}

f32 VecAngle(Vec3* a, Vec3* b)
{
    f32 len = PSVECMag(a) * PSVECMag(b);
    f32 c = 0.0f;
    if (len) {
        c = a->x * b->x + a->y * b->y + a->z * b->z;
        c = c / len;
        if (c > 1.0f) {
            c = 1.0f;
        }
        if (c < -1.0f) {
            c = -1.0f;
        }
        c = (f32)acos(c);
    }
    return c;
}

static inline f32 angle(Vec a, Vec b)
{
    GetEnemyMgr();
    return VecAngle(&a, &b);
}

void SectorEM_Init(SectorEM* t, s32 idx, Vec* __restrict a, Vec* __restrict b)
{
    t->idx = idx;
    Vec d1 = *a - t->var_edge1;
    Vec d2 = *b - t->var_edge0;
    Vec d3 = t->var_edge1 - t->var_edge0;
    Vec sel = mag(d1) > mag(d2) ? d1 : d2;
    t->normal = cross(d3, sel);
    PSVECNormalize(&t->normal, &t->normal);
    t->normalXZ.x = t->normal.x;
    t->normalXZ.z = t->normal.z;
    t->normalXZ.y = 0.0f;
    t->slope[0] = angle(Vec(0.0f, 1.0f, 0.0f), d3) - 1.5707964f;
    t->slope[1] = angle(Vec(0.0f, 1.0f, 0.0f), sel) - 1.5707964f;
    t->pos = (t->var_edge1 + t->var_edge0) * 0.5f;
    {
        f32 v = FLT_MAX;
        t->wall3.x = v;
        t->wall3.y = v;
        t->wall3.z = v;
    }
    set(t->wall2, t->wall3);
    set(t->wall0, t->wall2);
    set(t->wall1, t->wall0);
}

/* a = the sector's var_edge1, b = its var_edge0. The six loads are scheduled ahead of the stores, so the sector cannot
 * alias a / b: a restrict pointer */
void SectorEM_GetEdges(SectorEM* __restrict s, Vec* a, Vec* b)
{
    a->x = s->var_edge1.x;
    a->y = s->var_edge1.y;
    a->z = s->var_edge1.z;
    b->x = s->var_edge0.x;
    b->y = s->var_edge0.y;
    b->z = s->var_edge0.z;
}

/* EnemyMgr_CrossesWalls / EnemyMgr_IsInsideWalls / ... (the sector of a route point): o1 / o2 = the sector's wall0 /
 * wall1, or var_edge1 / var_edge0 while that wall corner is unset (FLT_MAX) */
void SectorEM_GetWalls(SectorEM* __restrict s, Vec* o1, Vec* o2)
{
    *o1 = (s->wall0.x == FLT_MAX) ? s->var_edge1 : s->wall0;
    *o2 = (s->wall1.x == FLT_MAX) ? s->var_edge0 : s->wall1;
}

/* EnemyMgr ctor (SETF): wall0 = var_edge1 + (var_edge0 - var_edge1) * t, a point on the sector edge var_edge1 -> var_edge0 */
void SectorEM_SetFirstWall(SectorEM* self, f32 t)
{
    self->wall0 = self->var_edge1 + (self->var_edge0 - self->var_edge1) * t;
}

/* EnemyMgr ctor (SETG): wall1 = var_edge0 + (var_edge1 - var_edge0) * t */
void SectorEM_SetSecondWall(SectorEM* self, f32 t)
{
    self->wall1 = self->var_edge0 + (self->var_edge1 - self->var_edge0) * t;
}

/* EnemyMgr ctor (SETH, t1 = 0.5, t2 = 0.6): wall2 / wall3 = var_edge1 * t + var_edge0 * (1 - t) */
void SectorEM_SetMiddleWalls(SectorEM* self, f32 t1, f32 t2)
{
    self->wall2 = self->var_edge1 * t1 + self->var_edge0 * (1.0f - t1);
    self->wall3 = self->var_edge1 * t2 + self->var_edge0 * (1.0f - t2);
}

bool SectorEM_HasMiddleWalls(SectorEM* sector)
{
    return sector->wall2.x == FLT_MAX ? false : true;
}

}
