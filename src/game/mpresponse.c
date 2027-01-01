#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grcoll.h"
#include "game/grglobal.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/lbkdcoll.h"
#include "game/gryaku.h"
#include "dolphin/mtx.h"
#include "game/dbmap.h"
#include "game/mplib.h"
#include "game/vecinline.h"
#include "msl/runtime.h"

#define Mp_BreakJoint_Num 10
#define Mp_ChkCrush_Normal_Max 3

static inline f32 absf(f32 x) {
    if (x < 0.0f) x = -x;
    return x;
}

static inline void getContactNormal(GrColl* t, s32 i, s32 flag, Vec3* v, Vec3* out) {
    if (flag == 0) {
        *out = *grCollGetFaceNormal(t, i);
    } else {
        vecScale(out, v, -1.0f);
        lbvector_NormalizeWithAxisFallback(out, out);
    }
}

static inline void calcContactPos(GrColl* t, MpCollFaceHit* e, Vec3* base, Vec3* off, Vec3* res) {
    f32 tt;
    Vec3 dir;
    Vec3 dir2;
    Vec3 pos;
    s32 n;
    s32 flag;
    u32 fl;

    flag = e->on_edge;
    n = e->id;
    pos.x = base->x + off->x;
    pos.y = base->y + off->y;
    pos.z = base->z + off->z;
    getContactNormal(t, n, flag, off, &dir);
    fl = t->face[n].kind;
    dir2 = dir;
    if (fl & GrCFK_Wall) {
        if (absf(dir2.y) <= 0.9f) {
            dir2.y = 0.0f;
            lbvector_NormalizeWithAxisFallback(&dir2, &dir2);
        }
    }
    mpSolveRayPlane(&pos, &dir2, &e->pos, &dir, &tt);
    res->x = dir2.x * tt + pos.x;
    res->y = dir2.y * tt + pos.y;
    res->z = dir2.z * tt + pos.z;
    res->x = res->x - off->x;
    res->y = res->y - off->y;
    res->z = res->z - off->z;
}

void mpresponse_ComputeSphereContactResponseVector(MpColl* o, GrColl* t, s32 idx, Vec3* base, s32 norm, Vec3* out, f32 len) {
    Vec3 res;
    Vec3 off;
    MpCollFaceHit* e;
    u8* p;
    f32 f;
    f32 z;
    MpCollSphere* c;

    e = mpCollGetReportHits(o, idx);
    c = mpCollGetSphere(o);
    f = (f32)!(c->radius_start == c->radius_end);
    z = 0.0f;
    if (f != z) {
        c = mpCollGetSphere(o);
        off = e->contact_ofs;
        lbvector_SetLength(&off, c->radius_end);
        calcContactPos(t, e, base, &off, &res);
    } else {
        calcContactPos(t, e, base, &e->contact_ofs, &res);
        mpresponse_ResolveContactPushoutLoop(o, t, idx, &res);
    }
    out->x = res.x - o->pos.x;
    out->y = res.y - o->pos.y;
    out->z = res.z - o->pos.z;
    if (norm != 0 && out->x * out->x + out->y * out->y + out->z * out->z >= 0.010000001f) {
        lbvector_SetLength(out, len);
    }
}

static inline MpCollFace* getReportFace(MpColl* o, s32 idx) {
    MpCollFace* face = &o->contacts.report->faces[idx];
    return face;
}

static inline s32 hasCollInfo(MpCollFace* c, s32 m) { return c->coll_info & m; }

static inline MpCollSphere* getSphere(MpColl* o) { return mpCollGetSphere(o); }
void fn_mpresponse_ResolveSphereMotionRecursive(MpColl* o, GrColl* t, s32 idx, s32 max, s32 norm, s32 a5, s32 mask, s32 flags,
                 s32 s8, s32 depth, s32 maxdepth, s32 s11) {
    MpCollSphere* c2;
    Vec3 tgt;
    MpCollFaceHit* e;
    f32 f31;
    struct LbKdtree* g700;
    Vec3 v;
    MpCollSphere* c;
    f32 f29;
    f32 f30;

    __typeof__(c) cxp_s2765 = mpCollGetSphere(o);
    mpCollGetSphere(o);
    o->contacts.report->nFaces = idx;
    g700 = grGlobalP->tree;
    fn_KdCollect_Start();
    lbKdCollCollectNodes(mpcollKdColl, g700, &o->aabb);
    fn_KdCollect_End();
    if (idx != 0) {
        __typeof__(idx) cxp_c1312 = idx;
        __typeof__(o) cxp_c7902 = o;
        { s11 = mpresponse_CheckCrushContactNormals(cxp_c7902, t, cxp_c1312 - 1, s11); }
    }
    mpTestSweptSphereVsColl(o, t, idx, a5, flags, depth, s11);
    if (mpCollGetReportHits(o, idx) == NULL) {
        f31 = cxp_s2765->radius_end;
        f30 = cxp_s2765->radius_start;
        mpzone_ScanSweptSphereZones(o, t, &o->pos, &o->vel, flags, f30, f31);
        mpUpdateSavedRailContact(o, &grGlobalP->rail_all, &o->pos, &o->vel, flags, f30, f31);
        mpUpdateSphereRoughCheckHits(o, t, &o->pos, &o->vel, flags);
        o->pos.x = o->pos.x + o->vel.x;
        o->pos.y = o->pos.y + o->vel.y;
        o->pos.z = o->pos.z + o->vel.z;
        cxp_s2765->radius_start = cxp_s2765->radius_end;
        if (idx != 0 && idx + 1 < max && depth + 1 < maxdepth && getReportFace(o, idx - 1)->kind == 1) {
            o->vel.x = o->next_pos.x - o->pos.x;
            o->vel.y = o->next_pos.y - o->pos.y;
            o->vel.z = o->next_pos.z - o->pos.z;
            mpcoll_UpdateSphereAabb(o);
            if (PSVECMag((Vec3*)&o->vel) < 1e-05f) return;
            fn_mpresponse_ResolveSphereMotionRecursive(o, t, idx + 1, max, norm, a5, mask, flags, s8, depth + 1, maxdepth, s11);
        }
    } else if (s8 != 0 && mpresponse_ProcessBreakJoints(o, t, idx) == 0) {
        fn_mpresponse_ResolveSphereMotionRecursive(o, t, idx, max, norm, a5, mask, flags, s8, depth, maxdepth, s11);
    } else {
        tgt.x = o->pos.x + o->vel.x;
        tgt.y = o->pos.y + o->vel.y;
        tgt.z = o->pos.z + o->vel.z;
        c2 = getSphere(o);
        e = mpCollGetReportHits(o, idx);
        if (e->plane_dist < 0.0f) {
            o->pos.x = e->pos.x - e->contact_ofs.x;
            o->pos.y = e->pos.y - e->contact_ofs.y;
            o->pos.z = e->pos.z - e->contact_ofs.z;
        }
        if (norm != 0) {
            f31 = PSVECMag((Vec3*)&o->vel);
        }
        if (norm != 0) f30 = f31;
        { f32 k = e->time; v.x = o->vel.x * k;
        v.y = o->vel.y * e->time;
        v.z = o->vel.z * k; }
        f31 = mpcoll_GetSphereRadius(o, e->time);
        f29 = c2->radius_start;
        mpzone_ScanSweptSphereZones(o, t, &o->pos, &v, flags, f29, f31);
        mpUpdateSavedRailContact ( o , &grGlobalP->rail_all , & o -> pos , & v , flags , f29 , f31 ) ;
        mpUpdateSphereRoughCheckHits(o, t, &o->pos, &v, flags);
        { o->pos.x = o->pos.x + v.x;
        o->pos.y = o->pos.y + v.y; }
        o->pos.z = o->pos.z + v.z;
        { c2->radius_start = f31; }
        if (norm != 0) {
            maxdepth = maxdepth;
    f30 = f30 - PSVECMag((Vec3*)&v);
        }
        if (idx < max - 1 && !hasCollInfo(getReportFace(o, idx), mask)) {
            mpresponse_ComputeSphereContactResponseVector(o, t, idx, &tgt, norm, &o->vel, f30);
            mpcoll_UpdateSphereAabb(o);
            cxp_s2765->prev = cxp_s2765->cur;
            if (PSVECMag((Vec3*)&o->vel) < 1e-05f) return;
            fn_mpresponse_ResolveSphereMotionRecursive(o, t, idx + 1, max, norm, a5, mask, flags, s8, depth, maxdepth, s11);
        }
    }
}

static inline s32 isJointInList(GrCollJoint** arr, s32 n, GrCollJoint* j) {
    s32 k;
    for (k = 0; k < n; k++) {
        if (j == arr[k]) return 1;
    }
    return 0;
}

static inline s32 callFaceCollFunc(MpColl* o, GrColl* t, s32 id, Vec3* pos, GrCollJoint** arr, s32* joint_num) {
    GrCollJoint* j = t->face[id].joint;
    if (!t->face[id].collidable) return 1;
    if (mpIsBreakJointFace(o, t, id) != 0 && id != o->contacts.report->history.cur.id) {
        if (!isJointInList(arr, *joint_num, j)) {
            if (*joint_num >= Mp_BreakJoint_Num) __assert("mpresponse.c", 0xE8, "*joint_num < Mp_BreakJoint_Num");
            arr[(*joint_num)++] = j;
            if (grYakuCallCollFunc(t->face[id].joint->param, o, t, id, pos) != 0) return 1;
        }
    }
    return 0;
}

s32 mpresponse_ProcessBreakJoints(MpColl* o, GrColl* t, s32 idx) {
    MpCollFace* c;
    GrCollJoint* arr[Mp_BreakJoint_Num];
    s32 i;
    Vec3 pos;
    s32 n;
    s32 id;

    c = getReportFace(o, idx);
    n = 0;

    for (i = 0; i < c->list[MpCollKind_Under].num; i++) {
        id = mpCollFaceGetUnderId(c, i);
        pos = *mpCollFaceGetUnderPos(c, i);
        if (callFaceCollFunc(o, t, id, &pos, arr, &n)) {
            mpcollreport_RemoveFaceHit(o->contacts.report, idx, 1, i);
            i--;
        }
    }

    for (i = 0; i < c->list[MpCollKind_Wall].num; i++) {
        id = mpCollFaceGetWallId(c, i);
        pos = *mpCollFaceGetWallPos(c, i);
        if (callFaceCollFunc(o, t, id, &pos, arr, &n)) {
            mpcollreport_RemoveFaceHit(o->contacts.report, idx, 2, i);
            i--;
        }
    }

    for (i = 0; i < c->list[MpCollKind_Top].num; i++) {
        id = mpCollFaceGetTopId(c, i);
        pos = *mpCollFaceGetTopPos(c, i);
        if (callFaceCollFunc(o, t, id, &pos, arr, &n)) {
            mpcollreport_RemoveFaceHit(o->contacts.report, idx, 4, i);
            i--;
        }
    }

    if (mpCollGetReportHits(o, idx) != NULL) return 1;
    return 0;
}

static inline s32 isOpposedByAny(Vec3* nrm, s32 n, Vec3* d) {
    s32 k;
    for (k = 0; k < n; k++) {
        if (vlInner(&nrm[k], d) < -0.01f) {
            return 1;
        }
    }
    return 0;
}

s32 mpresponse_CheckCrushContactNormals(MpColl* o, GrColl* t, s32 idx, s32 d) {
    s32 j;
    Vec3 nrm[3];
    Vec3 v;
    Vec3 out;
    MpCollFace* c;
    s32 num;
    s32 i;
    s32 id;
    s32 fl;

    num = 0;
    if (d != 0) {
        return 1;
    }
    c = getReportFace(o, idx);
    if (c->kind == 0) {
        return 0;
    }
    for (i = 0; i < c->list[MpCollKind_Under].num; i++) {
        id = mpCollFaceGetUnderId(c, i);
        fl = mpCollFaceGetUnderOnEdge(c, i);
        v = *mpCollFaceGetUnderContactOfs(c, i);
        mpresponse_GetContactNormal(t, id, fl, &v, &out);
        if (isOpposedByAny(nrm, num, &out)) {
            return 1;
        }
        if (num >= Mp_ChkCrush_Normal_Max) __assert("mpresponse.c", 0x175, "num < Mp_ChkCrush_Normal_Max\0\0\0");
        nrm[num++] = out;
    }
    for (i = 0; i < c->list[MpCollKind_Wall].num; i++) {
        id = mpCollFaceGetWallId(c, i);
        fl = mpCollFaceGetWallOnEdge(c, i);
        v = *mpCollFaceGetWallContactOfs(c, i);
        mpresponse_GetContactNormal(t, id, fl, &v, &out);
        if (isOpposedByAny(nrm, num, &out)) {
            return 1;
        }
        if (num >= Mp_ChkCrush_Normal_Max) __assert("mpresponse.c", 0x183, "num < Mp_ChkCrush_Normal_Max\0\0\0");
        nrm[num++] = out;
    }
    for (i = 0; i < c->list[MpCollKind_Top].num; i++) {
        id = mpCollFaceGetTopId(c, i);
        fl = mpCollFaceGetTopOnEdge(c, i);
        v = *mpCollFaceGetTopContactOfs(c, i);
        mpresponse_GetContactNormal(t, id, fl, &v, &out);
        if (isOpposedByAny(nrm, num, &out)) {
            return 1;
        }
        if (num >= Mp_ChkCrush_Normal_Max) __assert("mpresponse.c", 0x191, "num < Mp_ChkCrush_Normal_Max\0\0\0");
        nrm[num++] = out;
    }
    for (j = idx - 1; j >= 0; j--) {
        c = getReportFace(o, j);
        if (c->kind == 0) {
            return 0;
        }
        for (i = 0; i < c->list[MpCollKind_Under].num; i++) {
            id = mpCollFaceGetUnderId(c, i);
            fl = mpCollFaceGetUnderOnEdge(c, i);
            v = *mpCollFaceGetUnderContactOfs(c, i);
            mpresponse_GetContactNormal(t, id, fl, &v, &out);
            if (isOpposedByAny(nrm, num, &out)) {
                return 1;
            }
        }
        for (i = 0; i < c->list[MpCollKind_Wall].num; i++) {
            id = mpCollFaceGetWallId(c, i);
            fl = mpCollFaceGetWallOnEdge(c, i);
            v = *mpCollFaceGetWallContactOfs(c, i);
            mpresponse_GetContactNormal(t, id, fl, &v, &out);
            if (isOpposedByAny(nrm, num, &out)) {
                return 1;
            }
        }
        for (i = 0; i < c->list[MpCollKind_Top].num; i++) {
            id = mpCollFaceGetTopId(c, i);
            fl = mpCollFaceGetTopOnEdge(c, i);
            v = *mpCollFaceGetTopContactOfs(c, i);
            mpresponse_GetContactNormal(t, id, fl, &v, &out);
            if (isOpposedByAny(nrm, num, &out)) {
                return 1;
            }
        }
    }
    return 0;
}

void mpresponse_GetContactNormal(GrColl* gcp, s32 id, s32 flag, Vec3* v, Vec3* out) {
    if (flag == 0) {
        *out = *grCollGetFaceNormal(gcp, id);
    } else {
        vecScale(out, v, -1.0f);
        lbvector_NormalizeWithAxisFallback(out, out);
    }
}

/* the push that moves a sphere at pos (radius r) out of one face hit: 1 and the push in *out, or 0 */
static inline s32 pushOutOfHit(GrColl* gcp, Vec3* pos, s32 id, s32 onFace, Vec3 p, Vec3* n, f32 r, Vec3* out)
{
    Vec3 q;
    Vec3 nrm;
    f32 d;

    if (gcp->face[id].illegal) {
        return 0;
    }
    if (onFace == 0) {
        Vec3 v[3];
        grcoll_GetFaceVertices((struct GrColl*)gcp, id, (Vec3*)&v[0], (Vec3*)&v[1], (Vec3*)&v[2]);
        q = v[0];
    } else {
        q = p;
    }
    getContactNormal(gcp, id, onFace, n, &nrm);
    d = mpPlaneDistanceMinusRadius(pos, &q, &nrm, r);
    if (mpGetFacePushOutLimit(gcp, id, r) < d && d < 0.0f) {
        out->x = nrm.x * -d;
        out->y = nrm.y * -d;
        out->z = nrm.z * -d;
        return 1;
    }
    return 0;
}

static inline MpCollFace* __ir2(MpCollFace* v) { return v; }
static inline void mpGetUnderX20(MpCollFace* cgf_all, s32 i, s32* out)
{
    if (!(cgf_all->coll_info & GrCFK_Under)) __assert("mplib.h", 0xD3, "cgf_all->coll_info & GrCFK_Under");
    *out = cgf_all->list[MpCollKind_Under].hits[i].on_edge;
}
static inline void mpGetWallX20(MpCollFace* cgf_all, s32 i, s32* out)
{
    if (!(cgf_all->coll_info & GrCFK_Wall)) __assert("mplib.h", 0x146, "cgf_all->coll_info & GrCFK_Wall");
    *out = cgf_all->list[MpCollKind_Wall].hits[i].on_edge;
}
static inline void mpGetTopX20(MpCollFace* cgf_all, s32 i, s32* out)
{
    if (!(cgf_all->coll_info & GrCFK_Top)) __assert("mplib.h", 0x1B9, "cgf_all->coll_info & GrCFK_Top");
    *out = cgf_all->list[MpCollKind_Top].hits[i].on_edge;
}
s32 mpresponse_PushOutSphereFromContacts(MpColl* mcp, GrColl* gcp, s32 idx, Vec3* pos)
{
    MpCollSphere* sp = mpCollGetSphere(mcp);
    Vec3 p;
    Vec3 n;
    s32 fl;
    Vec3 v;
    MpCollFace* f;
    s32 i;
    s32 id;
    s32 hit;

    hit = 0;

    for (; idx >= 0; idx--) {
        f = __ir2(&mcp->contacts.report->faces[idx]);
        if (f->kind == 0) {
            break;
        }
        for (i = 0; i < f->list[MpCollKind_Under].num; i++) {
            id = mpCollFaceGetUnderId(f, i);
            mpGetUnderX20(f, i, &fl);
            p = *mpCollFaceGetUnderPos(f, i);
            if (pushOutOfHit(gcp, pos, id, fl, p, (n = *mpCollFaceGetUnderContactOfs(f, i), &n), sp->radius_start, &v)) {
                hit = 1;
                pos->x += v.x;
                pos->y += v.y;
                pos->z += v.z;
            }
        }
        for (i = 0; i < f->list[MpCollKind_Wall].num; i++) {
            id = mpCollFaceGetWallId(f, i);
            mpGetWallX20(f, i, &fl);
            p = *mpCollFaceGetWallPos(f, i);
            if (pushOutOfHit(gcp, pos, id, fl, p, (n = *mpCollFaceGetWallContactOfs(f, i), &n), sp->radius_start, &v)) {
                hit = 1;
                pos->x += v.x;
                pos->y += v.y;
                pos->z += v.z;
            }
        }
        for (i = 0; i < f->list[MpCollKind_Top].num; i++) {
            id = mpCollFaceGetTopId(f, i);
            p = *mpCollFaceGetTopPos(f, i);
            mpGetTopX20(f, i, &fl);
            if (pushOutOfHit(gcp, pos, id, fl, p, (n = *mpCollFaceGetTopContactOfs(f, i), &n), sp->radius_start, &v)) {
                hit = 1;
                pos->x += v.x;
                pos->y += v.y;
                pos->z += v.z;
            }
        }
    }
    return hit;
}

void mpresponse_ResolveContactPushoutLoop(MpColl* a, GrColl* b, s32 c, Vec3* d) {
    s32 i;
    for (i = 0; i < 10; i++) {
        if (mpresponse_PushOutSphereFromContacts(a, b, c, d) == 0) break;
    }
}

static inline GrColl* getGrColl(void) {
    GrColl* gp = &grGlobalP->coll;
    return gp;
}

void mpresponse_RunSphereCollisionResponse(MpColl* o, s32 norm, s32 a2, s32 mask, s32 flags, s32 max, s32 maxdepth) {
    GrColl* g;
    MpCollSphere* c;
    f32 f;
    f32 z;
    f32 s34;
    f32 s30;
    Vec3 p1;
    Vec3 p0;

    g = getGrColl();
    c = mpCollGetSphere(o);
    fn_SphereResponse_Start();
    mpRollContacts(o);
    mpResolveMovingJointCollision(o, g, norm, a2, mask, flags, max, maxdepth, &o->pos, &c->radius_start, &o->vel, &o->aabb);
    c = mpCollGetSphere(o);
    f = (f32)!(c->radius_start == c->radius_end);
    z = 0.0f;
    if (f == z) {
        fn_mpresponse_ResolveSphereMotionRecursive(o, g, 0, max, norm, a2, mask, flags, 1, 0, maxdepth, 0);
    } else {
        MpCollSphere* c2;
        c2 = mpCollGetSphere(o);
        s30 = c2->radius_start;
        s34 = c2->radius_end;
        p0 = o->pos;
        p1 = o->vel;
        fn_mpresponse_ResolveSphereMotionRecursive(o, g, 0, 4, norm, a2, mask, flags, 0, 0, 1, 0);
        if (__fabs(s30 - c2->radius_start) < 0.01f) {
            c2->radius_end = s30;
        }
        o->pos = p0;
        o->vel = p1;
        c2->radius_start = s30;
        mpClearContactLists(o);
        fn_mpresponse_ResolveSphereMotionRecursive(o, g, 0, max, norm, a2, mask, flags, 1, 0, maxdepth, 0);
        c2->radius_end = s34;
    }
    mpUpdateCtrlSegHits(o, g, flags);
    fn_SphereResponse_End();
}

/* The linker strips this weak stand-in, which only fixes the order of the strings (the first four are pooled by
   mpresponse_ComputeSphereContactResponseVector). */
__declspec(weak) void mpresponse_strpool(void) {
    __assert("cgf_all->coll_info & GrCFK_Under", 0, "mpresponse.c");
    __assert("*joint_num < Mp_BreakJoint_Num", 0, "cgf_all->coll_info & GrCFK_Wall");
    __assert("cgf_all->coll_info & GrCFK_Top", 0, "num < Mp_ChkCrush_Normal_Max\0\0\0"); /* + pool tail pad */
}
