#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/spline.h"
#include "game/dbmap.h"
#include "game/lbvector.h"
#include "game/grairflow.h"
#include "game/dbmapgravity.h"
#include "msl/string.h"
#include "game/grlib.h"
#include "game/dbmapspline.h"
#include "game/plclearchecker.h"
#include "msl/runtime.h"
#include "game/grglobal.h"
#include "game/plwork.h"
#include "game/lbdebug.h"
#include "game/vecinline.h"

void dbMapSetupVertexRender(s32 mode, GXColor* c, u8 nrm) {
    Mtx m;
    GXColor mat;
    GXColor amb;

    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(9, 1);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    if (nrm) {
        GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
        GXSetVtxDesc(0xA, 1);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
    }
    GXSetCurrentMtx(0);
    dbMapSetupRender(mode);
    mat = *c;
    GXSetChanMatColor(4, mat);
    amb = *c;
    GXSetChanAmbColor(4, amb);
    GXSetCullMode(0);
}

/* The red / blue debug colour of a gravity or airflow range (blue for a non-negative minimum): shared by the range
 * drawers below. A plain static, compiled here, so its 0.0f opens the .sdata2 pool ahead of dbMapGravityDrawCylinder's
 * literals; auto-inlined into its callers, the unreferenced copy stripped by mwld. */
static void rangeColor(GXColor* c, f32 min) {
    c->r = 0;
    c->g = 0;
    c->b = 0;
    c->a = 0xC8;
    if (min >= 0.0f) {
        c->b = 0x80;
    } else {
        c->r = 0x80;
    }
}

static inline void GXPosition3v(Vec3* v) {
    GXWGFifo.f32 = v->x;
    GXWGFifo.f32 = v->y;
    GXWGFifo.f32 = v->z;
}

static inline void GXNormal3v(Vec3* v) {
    GXWGFifo.f32 = v->x;
    GXWGFifo.f32 = v->y;
    GXWGFifo.f32 = v->z;
}

void dbMapGravityDrawCylinder(Vec3* a, Vec3* b, f32 r) {
    Mtx m;
    Vec3 dir;
    Vec3 up = { 0.0f, 0.0f, 0.0f };
    Vec3 n;
    Vec3 posA[12];
    Vec3 posB[12];
    Vec3 nA[12];
    Vec3 nB[12];
    s32 i;

    dir.x = b->x - a->x;
    dir.y = b->y - a->y;
    dir.z = b->z - a->z;
    if (!lbEqZero(dir.x) || !lbEqZero(dir.y)) {
        up.y = dir.x;
        up.x = -dir.y;
        lbvector_NormalizeWithAxisFallback(&up, &n);
    } else {
        up.x = -dir.z;
        lbvector_NormalizeWithAxisFallback(&up, &n);
    }
    up.x = n.x * r;
    up.y = n.y * r;
    up.z = n.z * r;
    PSMTXRotAxisRad(m, &dir, 0.5235988f);
    for (i = 0; i < 12; i++) {
        PSMTXMultVec(m, &up, &up);
        PSMTXMultVec(m, &n, &n);
        posA[i].x = a->x + up.x;
        posA[i].y = a->y + up.y;
        posA[i].z = a->z + up.z;
        posB[i].x = b->x + up.x;
        posB[i].y = b->y + up.y;
        posB[i].z = b->z + up.z;
        lbvector_NormalizeWithAxisFallback(&n, &nA[i]);
        lbvector_NormalizeWithAxisFallback(&n, &nB[i]);
    }
    GXBegin(0x80, 0, 0x30);
    for (i = 0; i < 11; i++) {
        GXPosition3v(&posA[i]);
        GXNormal3v(&nA[i]);
        GXPosition3v(&posB[i]);
        GXNormal3v(&nB[i]);
        GXPosition3v(&posB[i + 1]);
        GXNormal3v(&nB[i + 1]);
        GXPosition3v(&posA[i + 1]);
        GXNormal3v(&nA[i + 1]);
    }
    GXPosition3v(&posA[i]);
    GXNormal3v(&nA[i]);
    GXPosition3v(&posB[i]);
    GXNormal3v(&nB[i]);
    GXPosition3v(&posB[0]);
    GXNormal3v(&nB[0]);
    GXPosition3v(&posA[0]);
    GXNormal3v(&nA[0]);
}

#define SetColFn SetColFn_p1

typedef void (*SetColFn)(s32, GXColor);

#undef SetColFn
typedef void (*GXChanColorPtrFn)(s32 chan, void* c);  /* the by-address view */
GravityAndAirFlowFuncs dbMapGravityModeTable[2] = {
    { (void*)grGetGravityposNum, (void*)grGetGravitypos, (void*)dbMapGravityDrawGravitySpline, (void*)dbMapGravityDrawGravityRange, (void*)dbMapGravityDrawPlayerGravity },
    { (void*)grGetAirflowposNum, (void*)grGetAirflowpos, (void*)dbMapGravityDrawAirflowSpline, (void*)dbMapGravityDrawAirflowRange, (void*)fn_dbMapGravityDrawPlayerAirflow },
};
static char String__dbmapgravity_c[] = "dbmapgravity.c";
static char String__lbEqZeroVec_d0[] = "!lbEqZeroVec(d0)";
static char String__lbEqZeroVec_d1[] = "!lbEqZeroVec(d1)";
static char String__lbEqZeroVec_arrowS_and_lbEqZero_vlInner_dir_arrowS[] = "!lbEqZeroVec(arrowS) && lbEqZero(vlInner(&dir, &arrowS))";
static char String__lbEqZeroVec_arrowF_and_lbEqZero_vlInner_dir_arrowF[] = "!lbEqZeroVec(arrowF) && lbEqZero(vlInner(&dir, &arrowF))";
static char String__HSD_GObjGetId_gobj_Gm_GObj_Id_Airflow[] = "HSD_GObjGetId(gobj) == Gm_GObj_Id_Airflow";

#define Ring Ring_p0
#define GXPosition3v GXPosition3v_p0
#define GXNormal3v GXNormal3v_p0
#define vadd vadd_p0
#define __ir37 __ir37_p0
#define lit_file String__dbmapgravity_c
#define lit_d0 String__lbEqZeroVec_d0
#define lit_d1 String__lbEqZeroVec_d1

typedef f32 Mtx[3][4];
typedef struct Ring {
    Vec3 v[12];
} Ring;
/* the pointer-macro form over GXVert.h's PPCWGPipe: these fragments match with it */
#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)
#define ASSERT(line, cond, str) ((cond) ? (void)0 : __assert(lit_file, line, str))

static inline void GXPosition3v(Vec3* v)
{
    GXWGFifo.f32 = v->x;
    GXWGFifo.f32 = v->y;
    GXWGFifo.f32 = v->z;
}

static inline void GXNormal3v(Vec3* v)
{
    GXWGFifo.f32 = v->x;
    GXWGFifo.f32 = v->y;
    GXWGFifo.f32 = v->z;
}

static inline void vadd(Vec3* a, Vec3* b, Vec3* out)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static inline f32 __ir37(f32 v) { return v; }

void dbMapGravityDrawTube(HSD_Spline* spl, s32 closed, f32 r)
{
    Ring posA;
    Ring posB;
    Ring posA0;
    Ring nA;
    Ring nB;
    Ring nA0;
    Mtx m;
    Vec3 d0;
    Vec3 up;
    Vec3 n;
    Vec3 d1;
    s32 i;
    s32 k;
    
    for (i = 0; i < spl->numcv - 1; i++) {
        Vec3* p;
        Vec3 zero = { 0.0f, 0.0f, 0.0f };
        up = zero;
        vecSubTo(&spl->cv[i + 1], &spl->cv[i], &d0);
        ASSERT(0x13C, !lbEqZeroVec(d0), lit_d0);
        lbvector_NormalizeWithAxisFallback(&d0, &d0);
        if (i == 0) {
            if (!lbEqZero(d0.x) || !lbEqZero(d0.y)) {
                up.y = d0.x;
                up.x = -d0.y;
                lbvector_NormalizeWithAxisFallback(&up, &n);
            } else {
                up.x = -d0.z;
                lbvector_NormalizeWithAxisFallback(&up, &n);
            }
            up.x = n.x * r;
            up.y = n.y * r;
            up.z = n.z * r;
            PSMTXRotAxisRad(m, &d0, 0.5235988f);
            vadd(&spl->cv[i], &up, &posA.v[0]);
            memcpy(&nA.v[0], &n, sizeof(Vec3));
            for (k = 1; k < 12; k++) {
                PSMTXMultVec(m, &up, &up);
                PSMTXMultVec(m, &n, &n);
                vadd(&spl->cv[i], &up, &posA.v[k]);
                memcpy(&nA.v[k], &n, sizeof(Vec3));
            }
            posA0 = posA;
            nA0 = nA;
        }
        if (i + 1 == spl->numcv - 1) {
            if ((u8)closed) {
                posB = posA0;
                nB = nA0;
            } else {
                for (k = 0; k < 12; k++) {
                    f32 t;
                    p = &spl->cv[i + 1];
                    {
                        f32 num = d0.x * (posA.v[k].x - p->x) + d0.y * (posA.v[k].y - p->y) + d0.z * (posA.v[k].z - p->z);
                        t = -num / (d0.x * d0.x + d0.y * d0.y + d0.z * d0.z);
                    }
                    posB.v[k].x = t * d0.x + posA.v[k].x;
                    posB.v[k].y = t * d0.y + posA.v[k].y;
                    posB.v[k].z = t * d0.z + posA.v[k].z;
                    p = &spl->cv[i + 1];
                    up.x = posB.v[k].x - p->x;
                    up.y = posB.v[k].y - p->y;
                    up.z = posB.v[k].z - p->z;
                    lbvector_NormalizeWithAxisFallback(&up, &nB.v[k]);
                }
            }
        } else {
            vecSubTo(&spl->cv[i + 2], &spl->cv[i + 1], &d1);
            ASSERT(0x18F, !lbEqZeroVec(d1), lit_d1);
            lbvector_NormalizeWithAxisFallback(&d1, &d1);
            d1.x = d0.x + d1.x;
            d1.y = d0.y + d1.y;
            d1.z = d0.z + d1.z;
            ASSERT(0x194, !lbEqZeroVec(d1), lit_d1);
            lbvector_NormalizeWithAxisFallback(&d1, &d1);
            for (k = 0; k < 12; k++) {
                f32 t;
                p = &spl->cv[i + 1];
                {
                    f32 num = d1.x * (posA.v[k].x - p->x) + d1.y * (posA.v[k].y - p->y) + d1.z * (posA.v[k].z - p->z);
                    t = -num / (d1.x * d0.x + d1.y * d0.y + d1.z * d0.z);
                }
                posB.v[k].x = t * __ir37(d0.x) + posA.v[k].x;
                posB.v[k].y = t * d0.y + posA.v[k].y;
                posB.v[k].z = t * d0.z + posA.v[k].z;
                p = &spl->cv[i + 1];
                up.x = posB.v[k].x - p->x;
                up.y = posB.v[k].y - p->y;
                up.z = posB.v[k].z - p->z;
                lbvector_NormalizeWithAxisFallback(&up, &nB.v[k]);
            }
        }
        GXBegin(0x80, 0, 0x30);
        for (k = 0; k < 11; k++) {
            GXPosition3v(&posA.v[k]);
            GXNormal3v(&nA.v[k]);
            GXPosition3v(&posB.v[k]);
            GXNormal3v(&nB.v[k]);
            GXPosition3v(&posB.v[k + 1]);
            GXNormal3v(&nB.v[k + 1]);
            GXPosition3v(&posA.v[k + 1]);
            GXNormal3v(&nA.v[k + 1]);
        }
        GXPosition3v(&posA.v[k]);
        GXNormal3v(&nA.v[k]);
        GXPosition3v(&posB.v[k]);
        GXNormal3v(&nB.v[k]);
        GXPosition3v(&posB.v[0]);
        GXNormal3v(&nB.v[0]);
        GXPosition3v(&posA.v[0]);
        GXNormal3v(&nA.v[0]);
        posA = posB;
        nA = nB;
    }
}

#undef lit_file
#undef GXWGFifo
#undef ASSERT
#define SetColFn SetColFn_p1
#define lit_arrowF String__lbEqZeroVec_arrowF_and_lbEqZero_vlInner_dir_arrowF
#define lit_arrowS String__lbEqZeroVec_arrowS_and_lbEqZero_vlInner_dir_arrowS
#define lit_file String__dbmapgravity_c
#define setMat setMat_p1

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

#define ASSERT(line, cond, str) ((cond) ? (void)0 : __assert(lit_file, line, str))

static inline void setMat(GXColor* c) { ((SetColFn)GXSetChanMatColor)(4, *c); }

void dbMapGravityDrawArrow(Vec3* tip, Vec3* tail, GXColor* color, u32 mode, f32 len, f32 width)
{
    Mtx m;
    Vec3 arrowF;
    Vec3 arrowS;
    Vec3 dir;
    f32 bx, by, bz;
    f32 Z4, Y4, X4, Z3, Y3, X3, Y2, X2, Z2, SZ, PZ, MZ, MX, PX, MY, PY, xa, ya, za;
    f32 z4, y4, x4, z3, y3, x3, z2, y2, x2, pz, sz, mz, x1, y1, z1, fz, py, sy, fy, my;

    if (mode != 0) {
        return;
    }
    dir.x = tip->x - tail->x;
    dir.y = tip->y - tail->y;
    dir.z = tip->z - tail->z;
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    if (mode == 0) {
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXClearVtxDesc();
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(9, 1);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(mode);
        setMat(color);
        ((SetColFn)GXSetChanAmbColor)(4, *color);
        GXSetCullMode(0);
        GXSetLineWidth(0x18, 0);
        GXBegin(0xA8, 0, 2);
        GXPosition3f32(tip->x, tip->y, tip->z);
        GXPosition3f32(tail->x, tail->y, tail->z);
    }
    dir.x *= len;
    dir.y *= len;
    dir.z *= len;
    bx = tip->x - dir.x;
    by = tip->y - dir.y;
    bz = tip->z - dir.z;
    plGetForwardAndUpVector(0, &arrowF, &arrowS);
    lbvector_NormalizeWithAxisFallback(&arrowF, &arrowF);
    lbvector_NormalizeWithAxisFallback(&arrowS, &arrowS);
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    {
        f32 d = vlInner(&dir, &arrowF);
        if (d < 1.0f && d > -1.0f) {
            arrowS = vecCross(&dir, &arrowF);
            ASSERT(0x206, !lbEqZeroVec(arrowS) && lbEqZero(vlInner(&dir, &arrowS)), lit_arrowS);
            lbvector_NormalizeWithAxisFallback(&arrowS, &arrowS);
            arrowF = vecCross(&arrowS, &dir);
            ASSERT(0x20A, !lbEqZeroVec(arrowF) && lbEqZero(vlInner(&dir, &arrowF)), lit_arrowF);
            lbvector_NormalizeWithAxisFallback(&arrowF, &arrowF);
        } else {
            arrowF = vecCross(&dir, &arrowS);
            ASSERT(0x210, !lbEqZeroVec(arrowF) && lbEqZero(vlInner(&dir, &arrowF)), lit_arrowF);
            lbvector_NormalizeWithAxisFallback(&arrowF, &arrowF);
            arrowS = vecCross(&arrowF, &dir);
            ASSERT(0x214, !lbEqZeroVec(arrowS) && lbEqZero(vlInner(&dir, &arrowS)), lit_arrowS);
            lbvector_NormalizeWithAxisFallback(&arrowS, &arrowS);
        }
    }
    arrowF.x *= width;
    arrowF.y *= width;
    arrowF.z *= width;
    arrowS.x *= width;
    arrowS.y *= width;
    arrowS.z *= width;
    GXBegin(0xA0, 0, 6);
    GXPosition3f32(tip->x, tip->y, tip->z);
    x2 = (bx + arrowF.x) - arrowS.x;
    x1 = arrowS.x + (bx + arrowF.x);
    z3 = bx - arrowF.x;
    x3 = z3 - arrowS.x;
    x4 = arrowS.x + (bx - arrowF.x);
    GXWGFifo.f32 = x1;
    sy = arrowS.y;
    fy = arrowF.y;
    py = by + fy;
    my = by - fy;
    y1 = sy + py;
    y2 = py - sy;
    y3 = my - sy;
    y4 = sy + my;
    GXWGFifo.f32 = y1;
    sz = arrowS.z;
    fz = arrowF.z;
    pz = bz + fz;
    mz = bz - fz;
    z1 = sz + pz;
    z2 = pz - sz;
    z3 = mz - sz;
    z4 = sz + mz;
    GXWGFifo.f32 = z1;
    GXPosition3f32(x2, y2, z2);
    GXPosition3f32(x3, y3, z3);
    GXPosition3f32(x4, y4, z4);
    GXPosition3f32(x1, y1, z1);
    GXBegin(0x80, 0, 4);
    PX = bx + arrowF.x;
    MX = bx - arrowF.x;
    xa = arrowS.x + PX;
    X2 = arrowS.x + MX;
    X3 = MX - arrowS.x;
    X4 = PX - arrowS.x;
    GXWGFifo.f32 = xa;
    PY = by + arrowF.y;
    MY = by - arrowF.y;
    ya = arrowS.y + PY;
    Y2 = arrowS.y + MY;
    Y3 = MY - arrowS.y;
    Y4 = PY - arrowS.y;
    GXWGFifo.f32 = ya;
    SZ = arrowS.z;
    PZ = bz + arrowF.z;
    MZ = bz - arrowF.z;
    za = SZ + PZ;
    Z2 = SZ + MZ;
    Z3 = MZ - SZ;
    Z4 = PZ - SZ;
    GXWGFifo.f32 = za;
    GXPosition3f32(X2, Y2, Z2);
    GXPosition3f32(X3, Y3, Z3);
    GXPosition3f32(X4, Y4, Z4);
}

#undef SetColFn
#undef lit_file
#undef GXWGFifo
#undef ASSERT

s32 var_dbMapGravitySplineKinds[2] = { 4, 5 };

void dbMapGravityDrawGravitySpline(s32 mode, s32 idx, s32 pass) {
    Mtx m;
    GXColor amb;
    GXColor mat;
    GXColor* c;

    c = dbMapSplineGetColor(var_dbMapGravitySplineKinds[mode]);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(9, 1);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    GXSetCurrentMtx(0);
    dbMapSetupRender(pass);
    mat = *c;
    ((GXChanColorPtrFn) GXSetChanMatColor)(4, &mat);
    amb = *c;
    ((GXChanColorPtrFn) GXSetChanAmbColor)(4, &amb);
    GXSetCullMode(0);
    dbMapSplineDraw(grGlobalP, 6, idx, pass);
}

void dbMapGravityDrawAirflowSpline(s32 mode, s32 idx, s32 pass) {
    Mtx m;
    GXColor amb;
    GXColor mat;
    GXColor* c;

    c = dbMapSplineGetColor(var_dbMapGravitySplineKinds[mode]);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(9, 1);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    GXSetCurrentMtx(0);
    dbMapSetupRender(pass);
    mat = *c;
    ((GXChanColorPtrFn) GXSetChanMatColor)(4, &mat);
    amb = *c;
    ((GXChanColorPtrFn) GXSetChanAmbColor)(4, &amb);
    GXSetCullMode(0);
    dbMapSplineDraw(grGlobalP, 7, idx, pass);
}

void dbMapGravityDrawGravityRange(s32 idx, u32 pass) {
    GXColor col;
    GrDistRange* ents;
    Mtx m;
    f32 val;
    struct HSD_Spline* spl;
    s32 flag;
    GXColor amb;
    GrSplData* sub;
    GXColor mat;
    f32 scale;
    ents = grGlobalP->data->stage_node->gravity_spline_range;
    sub = grGlobalP->data->spline_data->gravity;
    flag = sub->wrap;
    val = ents[idx].min;
    scale = ents[idx].dist;
    spl = sub->list->data[idx];

    if (pass == 2) {
        rangeColor(&col, val);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXClearVtxDesc();
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(9, 1);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
        GXSetVtxDesc(0xA, 1);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        mat = col;
        ((GXChanColorPtrFn) GXSetChanMatColor)(4, &mat);
        amb = col;
        ((GXChanColorPtrFn) GXSetChanAmbColor)(4, &amb);
        GXSetCullMode(0);
        dbMapGravityDrawTube(spl, flag, scale);
    }
}

void dbMapGravityDrawAirflowRange(s32 idx, u32 pass) {
    GXColor col;
    GrDistRange* ents;
    Mtx m;
    f32 val;
    struct HSD_Spline* spl;
    s32 flag;
    GXColor amb;
    GrSplData* sub;
    GXColor mat;
    f32 scale;
    ents = grGlobalP->data->stage_node->airflow_spline_range;
    sub = grGlobalP->data->spline_data->airflow;
    flag = sub->wrap;
    val = ents[idx].min;
    scale = ents[idx].dist;
    spl = sub->list->data[idx];

    if (pass == 2) {
        rangeColor(&col, val);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXClearVtxDesc();
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(9, 1);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
        GXSetVtxDesc(0xA, 1);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        mat = col;
        ((GXChanColorPtrFn) GXSetChanMatColor)(4, &mat);
        amb = col;
        ((GXChanColorPtrFn) GXSetChanAmbColor)(4, &amb);
        GXSetCullMode(0);
        dbMapGravityDrawTube(spl, flag, scale);
    }
}

#define drawLine drawLine_p6
#define drawSphere drawSphere_p6
#define setup setup_p6
#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

static inline void drawLine(AirflowData* h, u32 mode, GXColor* c) {
    dbMapSetupVertexRender(mode, c, 0);
    GXSetLineWidth(0x18, 0);
    GXBegin(0xA8, 0, 2);
    GXPosition3f32(h->v0.x, h->v0.y, h->v0.z);
    GXPosition3f32(h->v1.x, h->v1.y, h->v1.z);
}

static inline void drawSphere(AirflowData* h, u32 mode) {
    Mtx view;
    Mtx sm;
    Mtx tm;
    Mtx m;
    GXColor c0;
    f32 val = h->min;
    f32 scale = h->dist;

    if (mode == 2) {
        rangeColor(&c0, val);
        dbMapSetupVertexRender(mode, &c0, 1);
        PSMTXScale(sm, scale, scale, scale);
        PSMTXTrans(tm, h->v0.x, h->v0.y, h->v0.z);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), view);
        PSMTXConcat(tm, sm, m);
        PSMTXConcat(view, m, m);
        GXLoadPosMtxImm(m, 0);
        HSD_MtxInverse(m, m);
        PSMTXTranspose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(0xA, 1);
        GXDrawSphere(8, 0x10);
    }
}

static inline void setColor(GXColor* color, u8 r, u8 g, u8 b, u8 a)
{
    color->r = r;
    color->g = g;
    color->b = b;
    color->a = a;
}

void dbMapGravityDrawAirflow(AirflowData* h, u32 mode) {
    GXColor col;
    GXColor lc = { 0xFF, 0xFF, 0xFF, 0xFF };

    switch (h->kind) {
    case GrAirflowExKind_Point:
        drawSphere(h, mode);
        break;
    case GrAirflowExKind_LineSpread:
        if (mode == 0) {
            drawLine(h, mode, &lc);
        }
        if (mode == 2) {
            setColor(&col, 0, 0, 0, 0xC8);
            if (h->min >= 0.0f) {
                col.b = 0x80;
            } else {
                col.r = 0x80;
            }
            dbMapSetupVertexRender(mode, &col, 1);
            dbMapGravityDrawCylinder(&h->v0, &h->v1, h->dist);
        }
        break;
    case GrAirflowExKind_LineParallel:
        if (mode == 0) {
            drawLine(h, mode, &lc);
        }
        if (mode == 2) {
            setColor(&col, 0xFF, 0xFF, 0, 0xC8);
            dbMapSetupVertexRender(mode, &col, 1);
            dbMapGravityDrawCylinder(&h->v0, &h->v1, h->dist);
        }
        break;
    case GrAirflowExKind_StarSlip:
        if (mode == 0) {
            drawLine(h, mode, &lc);
        }
        if (mode == 2) {
            setColor(&col, 0, 0xA8, 0, 0xC8);
            dbMapSetupVertexRender(mode, &col, 1);
            dbMapGravityDrawCylinder(&h->v0, &h->v1, h->dist);
        }
        break;
    }
}

#undef GXWGFifo

extern char String__HSD_GObjGetId_gobj_Gm_GObj_Id_Airflow[];

void dbMapGravityDrawAirflowObj(s32 mode, s32 idx, s32 pass) {
    HSD_GObj* gobj;
    s32 i;

    if (mode == 1) {
        i = 0;
        for (gobj = HSD_GObjPLinkHead[6]; gobj != NULL; gobj = gobj->next) {
            if (HSD_GObjGetId(gobj) != Gm_GObj_Id_Airflow) {
                __assert(String__dbmapgravity_c, 0x374, String__HSD_GObjGetId_gobj_Gm_GObj_Id_Airflow);
            }
            if (i == idx) {
                dbMapGravityDrawAirflow(gobj->user_data, pass);
                return;
            }
            i++;
        }
    }
}

void dbMapGravityDrawAirflowObjs(s32 arg0, s32 pass) {
    HSD_GObj* gobj;
    u32 mode = pass;

    if (arg0 == 1) {
        for (gobj = HSD_GObjPLinkHead[6]; gobj != NULL; gobj = gobj->next) {
            if (HSD_GObjGetId(gobj) != Gm_GObj_Id_Airflow) {
                __assert(String__dbmapgravity_c, 0x395, String__HSD_GObjGetId_gobj_Gm_GObj_Id_Airflow);
            }
            dbMapGravityDrawAirflow(gobj->user_data, mode);
        }
    }
}

void dbMapGravityDrawPlayerGravity(s32 pass)
{
    Vec3 a;
    Vec3 c;
    Vec3 b;

    plGetPosition(0, &a);
    grGetGravity(&a, &b);
    vecSub(&a, &a, &b);
    vecScale(&b, &b, 10.0f);
    vecSub(&c, &a, &b);
    dbMapGravityDrawArrow(&a, &c, dbMapSplineGetColor(var_dbMapGravitySplineKinds[0]), pass, 2.0f, 0.6f);
}

void fn_dbMapGravityDrawPlayerAirflow(void)
{
}

#define drawItem drawItem_p11
#define setupGX setupGX_p11

s32 var_dbMapGravityZones[10]; /* the zones of the shown kind that exist, -1 ends the list */

static inline s32 getCount1(s32 mode)
{
    GrGlobal* g = grGlobalP;
    switch (mode) {
    case 0:
        return g->data->spline_data->gravity->list->num;
    case 1:
        return g->data->spline_data->airflow->list->num;
    default:
        return 0;
    }
}

static inline s32 getCount3(s32 mode)
{
    switch (mode) {
    case 0:
        return 0;
    case 1:
        return grairflow_CountExternalGobjs();
    default:
        return 0;
    }
}

static inline BOOL avail0(s32 mode, s32 k)
{
    GrGlobal* g = grGlobalP;
    s32 b;
    s32 a;

    switch (k) {
    case 0:
        return g->data->postbl->gravity != NULL;
    case 1:
        return g->data->spline_data->gravity != NULL;
    case 2:
        return var_dbMapGravityZones[0] != -1;
    case 3:
        return getCount3(mode) > 0;
    case 4:
        a = 1;
        b = a;
        if (g->data->postbl->gravity == NULL && g->data->spline_data->gravity == NULL) {
            b = 0;
        }
        if (b == 0 && var_dbMapGravityZones[0] == -1) {
            a = 0;
        }
        return a != 0;
    default:
        return 0;
    }
}

static inline BOOL avail1(s32 mode, s32 k)
{
    GrGlobal* g = grGlobalP;
    s32 b;
    s32 a;

    switch (k) {
    case 0:
        return g->data->postbl->airflow != NULL;
    case 1:
        return g->data->spline_data->airflow != NULL;
    case 2:
        return var_dbMapGravityZones[0] != -1;
    case 3:
        return getCount3(mode) > 0;
    case 4:
        a = 1;
        b = a;
        if (g->data->postbl->airflow == NULL && g->data->spline_data->airflow == NULL) {
            b = 0;
        }
        if (b == 0 && var_dbMapGravityZones[0] == -1) {
            a = 0;
        }
        return a != 0;
    default:
        return 0;
    }
}

static inline BOOL isAvailable(s32 mode, s32 k)
{
    switch (mode) {
    case 0:
        return avail0(mode, k);
    case 1:
        return avail1(mode, k);
    default:
        return 0;
    }
}

static inline void setupGX(s32 pass, GXColor* col)
{
    Mtx m;
    GXColor mat;
    GXColor amb;

    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(9, 1);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
    GXSetVtxDesc(0xA, 1);
    PSMTXInvXpose(m, m);
    GXLoadNrmMtxImm(m, 0);
    GXSetCurrentMtx(0);
    dbMapSetupRender(pass);
    mat = *col;
    ((GXChanColorPtrFn) GXSetChanMatColor)(4, &mat);
    amb = *col;
    ((GXChanColorPtrFn) GXSetChanAmbColor)(4, &amb);
    GXSetCullMode(0);
}

static inline f32 getPosRangeDist(GrData4* inner, s32 idx) { return inner->gravity_pos_range[idx].dist; }

static inline void drawItem(DbMap* p, s32 idx, s32 pass, Vec3* pos)
{
    f32 val;
    f32 scale;
    GrData4* inner;
    GXColor col;
    Mtx mv;
    Mtx ms;
    Mtx mt;
    Mtx mr;

    inner = grGlobalP->data->stage_node;
    switch (p->gravityMode) {
    case 0:
        scale = getPosRangeDist(inner, idx);
        val = inner->gravity_pos_range[idx].min;
        break;
    case 1:
        scale = inner->airflow_pos_range[idx].dist;
        val = inner->airflow_pos_range[idx].min;
        break;
    }
    if ((u32)pass == 2) {
        rangeColor(&col, val);
        setupGX(pass, &col);
        PSMTXScale(ms, scale, scale, scale);
        PSMTXTrans(mt, pos->x, pos->y, pos->z);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mv);
        PSMTXConcat(mt, ms, mr);
        PSMTXConcat(mv, mr, mr);
        GXLoadPosMtxImm(mr, 0);
        HSD_MtxInverse(mr, mr);
        PSMTXTranspose(mr, mr);
        GXLoadNrmMtxImm(mr, 0);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(0xA, 1);
        GXDrawSphere(8, 0x10);
    }
}

#define MODES dbMapGravityModeTable

static inline void drawSelItem(DbMap* p, s32 idx, s32 pass, Vec3* pos)
{
    f32 val;
    f32 scale;
    GrData4* inner;
    GXColor col;
    Mtx mv;
    Mtx ms;
    Mtx mt;
    Mtx mr;

    inner = grGlobalP->data->stage_node;
    switch (p->gravityMode) {
    case 0:
        scale = inner->gravity_pos_range[idx].dist;
        val = inner->gravity_pos_range[idx].min;
        break;
    case 1:
        scale = inner->airflow_pos_range[idx].dist;
        val = inner->airflow_pos_range[idx].min;
        break;
    }
    if ((u32)pass == 2) {
        rangeColor(&col, val);
        setupGX(pass, &col);
        PSMTXScale(ms, scale, scale, scale);
        PSMTXTrans(mt, pos->x, pos->y, pos->z);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mv);
        PSMTXConcat(mt, ms, mr);
        PSMTXConcat(mv, mr, mr);
        GXLoadPosMtxImm(mr, 0);
        HSD_MtxInverse(mr, mr);
        PSMTXTranspose(mr, mr);
        GXLoadNrmMtxImm(mr, 0);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(0xA, 1);
        GXDrawSphere(8, 0x10);
    }
}

void dbMapGravityDraw(HSD_GObj* gobj, s32 pass)
{
    Vec3 a;
    Vec3 b;
    s32 j;
    DbMap* p = &dbMap;
    s32 i;
    Vec3 c;
    s32* q;
    s32 v;

    switch (var_dbMapGravityItems[p->gravityIdx]) {
    case 0:
        MODES[p->gravityMode].get(p->gravityTimer, &a, &b, &c);
        dbMapDrawAxes(pass, &a, &b, &c);
        drawSelItem(p, p->gravityTimer, pass, &a);
        break;
    case 1:
        MODES[p->gravityMode].drawSpline(p->gravityMode, p->gravityTimer, pass);
        MODES[p->gravityMode].drawRange(p->gravityTimer, pass);
        break;
    case 2:
        dbMapZoneDrawTranslucent(gobj, var_dbMapGravityZones[p->gravityTimer], pass);
        break;
    case 3:
        dbMapGravityDrawAirflowObj(p->gravityMode, p->gravityTimer, pass);
        break;
    case 4:
        if (isAvailable(p->gravityMode, 0)) {
            for (i = 0; i < MODES[p->gravityMode].count(); i++) {
                MODES[p->gravityMode].get(i, &a, &b, &c);
                dbMapDrawAxes(pass, &a, &b, &c);
                drawItem(p, i, pass, &a);
            }
        }
        if (isAvailable(p->gravityMode, 1)) {
            for (j = 0; j < getCount1(p->gravityMode); j++) {
                DbMap* const q = p;
                MODES[q->gravityMode].drawSpline(p->gravityMode, j, pass);
                MODES[p->gravityMode].drawRange(j, pass);
            }
        }
        if (isAvailable(p->gravityMode, 2)) {
            for (i = 0; (v = var_dbMapGravityZones[i]) != -1; i++) {
                dbMapZoneDrawTranslucent(gobj, v, pass);
            }
        }
        if (isAvailable(p->gravityMode, 3)) {
            dbMapGravityDrawAirflowObjs(p->gravityMode, pass);
        }
        break;
    }
    MODES[dbMap.gravityMode].drawExtra(pass);
}

void dbMapGravityInit(void)
{
    DbMap* p = &dbMap;
    p->gravityTimer = 0;
    p->gravityIdx = 0;
    p->gravityMode = 1;
}

static inline s32 keep(s32 v) { return v; }

s32 var_dbMapGravityZoneKinds[2] = { -1, 11 };

s32 var_dbMapGravityItems[6];  /* the menu rows shown now, 5 ends the list */

static inline s32 collect(s32 mode)
{
    s32 n;
    s32 i;
    GrGlobal* g;

    n = 0;
    g = grGlobalP;
    if (var_dbMapGravityZoneKinds[mode] != -1) {
        for (i = 0; i < g->coll.zone_num; i++) {
            if (var_dbMapGravityZoneKinds[mode] == grGetKindCZK(g->zone[i].face[0].kind)) {
                var_dbMapGravityZones[n++] = i;
            }
        }
    }
    return n;
}

static inline void buildList(s32 mode)
{
    s32 k;
    s32 count;

    count = 0;
    var_dbMapGravityItems[count++] = 4;
    for (k = 0; k < 4; k++) {
        if (isAvailable(mode, k)) {
            var_dbMapGravityItems[count++] = k;
        }
    }
    var_dbMapGravityItems[count] = 5;
}

void dbMapGravityInput(s32 port)
{
    DbMap* b;
    s32 mode;

    if (db_ButtonsPressed(port) & 0x20) {
        b = &dbMap;
        b->gravityTimer++;
        switch (var_dbMapGravityItems[b->gravityIdx]) {
        case 0:
            if (b->gravityTimer >= dbMapGravityModeTable[b->gravityMode].count()) {
                b->gravityTimer = 0;
                b->gravityIdx++;
            }
            break;
        case 1:
            if (b->gravityTimer >= getCount1(b->gravityMode)) {
                b->gravityTimer = 0;
                b->gravityIdx++;
            }
            break;
        case 2:
            if (var_dbMapGravityZones[b->gravityTimer] == -1) {
                b->gravityTimer = 0;
                b->gravityIdx++;
            }
            break;
        case 3:
            if (b->gravityTimer >= getCount3(b->gravityMode)) {
                b->gravityTimer = 0;
                b->gravityIdx++;
            }
            break;
        case 4:
            b->gravityTimer = 0;
            b->gravityIdx++;
            break;
        }
        if (var_dbMapGravityItems[b->gravityIdx] == 5) {
            b->gravityIdx = 0;
        }
    }
    if (db_ButtonsPressed(port) & 0x40) {
        dbMap.gravityMode++;
        if (dbMap.gravityMode >= 2) {
            dbMap.gravityMode = 0;
        }
        dbMap.gravityTimer = 0;
        dbMap.gravityIdx = 0;
    }
    mode = keep(dbMap.gravityMode);
    var_dbMapGravityZones[collect(mode)] = -1;
    buildList(mode);
}
