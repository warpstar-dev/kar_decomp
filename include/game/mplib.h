#ifndef _GAME_MPLIB_H_
#define _GAME_MPLIB_H_

/*
 * mplib.h: the MpColl accessors that the riders, machines, enemies and the collision response inline. The file, the line of
 * each accessor and the parameter names cgf_all / mcp are the ones of their asserts; the accessors are in line order.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "game/mpcolltypes.h"
#include "game/mpcoll.h"

#define Mp_SphereRough_Num 3

/* one hit of a face's under / wall / top list */
static inline s32 mpCollFaceGetUnderId(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Under)) {
        __assert("mplib.h", 0x94, "cgf_all->coll_info & GrCFK_Under");
    }
    return cgf_all->list[MpCollKind_Under].hits[i].id;
}

static inline Vec3* mpCollFaceGetUnderPos(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Under)) {
        __assert("mplib.h", 0xA9, "cgf_all->coll_info & GrCFK_Under");
    }
    return &cgf_all->list[MpCollKind_Under].hits[i].pos;
}

static inline Vec3* mpCollFaceGetUnderContactOfs(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Under)) {
        __assert("mplib.h", 0xBE, "cgf_all->coll_info & GrCFK_Under");
    }
    return &cgf_all->list[MpCollKind_Under].hits[i].contact_ofs;
}

static inline s32 mpCollFaceGetUnderOnEdge(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Under)) {
        __assert("mplib.h", 0xD3, "cgf_all->coll_info & GrCFK_Under");
    }
    return cgf_all->list[MpCollKind_Under].hits[i].on_edge;
}

static inline s32 mpCollFaceGetWallId(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Wall)) {
        __assert("mplib.h", 0x107, "cgf_all->coll_info & GrCFK_Wall");
    }
    return cgf_all->list[MpCollKind_Wall].hits[i].id;
}

static inline Vec3* mpCollFaceGetWallPos(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Wall)) {
        __assert("mplib.h", 0x11C, "cgf_all->coll_info & GrCFK_Wall");
    }
    return &cgf_all->list[MpCollKind_Wall].hits[i].pos;
}

static inline Vec3* mpCollFaceGetWallContactOfs(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Wall)) {
        __assert("mplib.h", 0x131, "cgf_all->coll_info & GrCFK_Wall");
    }
    return &cgf_all->list[MpCollKind_Wall].hits[i].contact_ofs;
}

static inline s32 mpCollFaceGetWallOnEdge(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Wall)) {
        __assert("mplib.h", 0x146, "cgf_all->coll_info & GrCFK_Wall");
    }
    return cgf_all->list[MpCollKind_Wall].hits[i].on_edge;
}

static inline BOOL mpCollFaceGetWallDepth(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Wall)) {
        __assert("mplib.h", 0x15B, "cgf_all->coll_info & GrCFK_Wall");
    }
    return cgf_all->list[MpCollKind_Wall].hits[i].depth;
}

static inline s32 mpCollFaceGetTopId(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Top)) {
        __assert("mplib.h", 0x17A, "cgf_all->coll_info & GrCFK_Top");
    }
    return cgf_all->list[MpCollKind_Top].hits[i].id;
}

static inline Vec3* mpCollFaceGetTopPos(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Top)) {
        __assert("mplib.h", 0x18F, "cgf_all->coll_info & GrCFK_Top");
    }
    return &cgf_all->list[MpCollKind_Top].hits[i].pos;
}

static inline Vec3* mpCollFaceGetTopContactOfs(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Top)) {
        __assert("mplib.h", 0x1A4, "cgf_all->coll_info & GrCFK_Top");
    }
    return &cgf_all->list[MpCollKind_Top].hits[i].contact_ofs;
}

static inline s32 mpCollFaceGetTopOnEdge(MpCollFace* cgf_all, s32 i)
{
    if (!(cgf_all->coll_info & GrCFK_Top)) {
        __assert("mplib.h", 0x1B9, "cgf_all->coll_info & GrCFK_Top");
    }
    return cgf_all->list[MpCollKind_Top].hits[i].on_edge;
}

/* a sphere's position, radius, the two ends of its current segment and its velocity */
static inline void mpCollGetPos(MpColl* mcp, Vec3* out)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x1E3, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    *out = mcp->pos;
}

static inline void mpCollSetPos(MpColl* mcp, Vec3* pos)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x1EE, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    mcp->pos = *pos;
}

static inline f32 mpCollGetRadius(MpColl* mcp)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x1F9, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    return mpCollGetSphere(mcp)->radius_start;
}

static inline void mpCollSetRadius(MpColl* mcp, f32 radius)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x204, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    mpCollGetSphere(mcp)->radius_start = radius;
}

static inline Vec3 mpCollGetSegmentStart(MpColl* mcp)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x21A, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    return mpCollGetSphere(mcp)->cur.a;
}

static inline Vec3 mpCollGetSegmentEnd(MpColl* mcp)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x225, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    return mpCollGetSphere(mcp)->cur.b;
}

static inline Vec3 mpCollGetVel(MpColl* mcp)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mplib.h", 0x230, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    return mcp->vel;
}

/* the rough-check point roughChkId of a sphere: whether it touches a face, and the face it touches */
static inline void mpCollChkRoughChkId(s32 roughChkId, s32 line)
{
    BOOL ok = 0 <= roughChkId && roughChkId < Mp_SphereRough_Num;
    if (!ok) {
        OSReport("roughChkId = %d\n", roughChkId);
        __assert("mplib.h", line, "0 <= roughChkId && roughChkId < Mp_SphereRough_Num");
    }
}

static inline BOOL mpCollIsRoughChkHit(MpColl* mcp, s32 roughChkId)
{
    MpCollSphere* sphere = mpCollGetSphere(mcp);
    mpCollChkRoughChkId(roughChkId, 0x268);
    if (mpCollChkRoughChk(mcp, Mp_CollKind_All)) {
        return sphere->rough[roughChkId].id != -1;
    }
    return FALSE;
}

static inline s32 mpCollGetRoughChkFaceId(MpColl* mcp, s32 roughChkId)
{
    MpCollSphere* sphere = mpCollGetSphere(mcp);
    if (!mpCollChkRoughChk(mcp, Mp_CollKind_All)) {
        __assert("mplib.h", 0x278, "mpCollChkRoughChk(mcp, Mp_CollKind_All)");
    }
    mpCollChkRoughChkId(roughChkId, 0x279);
    return sphere->rough[roughChkId].id;
}

/* the hits of a report face's own kind, NULL for a face of no kind */
static inline MpCollFaceHit* mpCollGetReportHits(MpColl* mcp, s32 idx)
{
    MpCollFace* face = &mcp->contacts.report->faces[idx];
    if (face->kind == 1) return face->list[MpCollKind_Under].hits;
    if (face->kind == 2) return face->list[MpCollKind_Wall].hits;
    if (face->kind == 4) return face->list[MpCollKind_Top].hits;
    return NULL;
}

/* 1 when the ray parameter t lies in 0..hi (0.01 of play below) */
static inline f32 mpInRayRange(f32 t, f32 hi)
{
    if (-0.01f <= t && t <= hi) {
        return 1.0f;
    }
    return 0.0f;
}

/* whether the report has a hit of any kind */
static inline s32 mpCollReportHasHit(MpCollReport* report)
{
    s32 t;
    s32 r = 1;
    t = r;
    if (report->bykind[MpCollKind_Under].n == 0 && report->bykind[MpCollKind_Wall].n == 0) {
        t = 0;
    }
    if (t == 0 && report->bykind[MpCollKind_Top].n == 0) {
        r = 0;
    }
    return r;
}

#endif
