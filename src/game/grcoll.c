#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/grcolltypes.h"
#include "game/grglobal.h"
#include "game/mpcoll.h"
#include "msl/runtime.h"
#include "game/grcoll.h"
#include "game/gryaku.h"
#include "game/grwork.h"
#include "game/grzonecover.h"
#include "game/grfog.h"
#include "game/mplib.h"
#include "game/ground.h"
#include "game/grrough.h"

static inline void countRoughFaces(GrCollDesc * coll_desc, GrCollDescFace * face, s32 i, GrColl * total) {
    for ( i = 0 ; coll_desc -> faceNum > i ; i ++ )  {
        __typeof__(total) cxp_c338 = total;
        __typeof__(cxp_c338) cxp_c4190 = cxp_c338;
        if ((face->flags & 3) != 0) {
            cxp_c4190->roughNum++;
            if ((face->flags & 0x20) == 0x20) {
                __typeof__(cxp_c4190) cxp_c741 = cxp_c4190;
                cxp_c741->move_rough_num++;
            }
        }
        face++;
    }
}

void grcoll_CountTotals(GrColl* total, GrCollDesc* coll_desc)
{
    GrCollDescZoneFace* zfirst;
    GrCollDescFace* first;
    s32 move_flag;
    GrCollDescFace* face;
    GrCollDescJoint* joint;
    s32 i;
    s32 j;
    s32 i2;
    s32 j2;
    GrCollDescZoneFace* zone;
    s32 zmf;

    total->vtx_num += coll_desc->vtxNum;
    total->face_num += coll_desc->faceNum;
    total->joint_num += coll_desc->jointNum;
    total->zvtx_num += coll_desc->zvtxNum;
    total->zone_num += coll_desc->zoneNum;

    for (i = 0; i < coll_desc->jointNum; i++) {
        joint = &coll_desc->joint[i];
        first = &coll_desc->face[joint->faceStart];
        move_flag = (first->flags >> 5) & 1;
        face = first;
        { for ( j = 0 ; joint -> faceNum > j ; j ++ )  {
            if ( move_flag != ( s32 ) ( 1 & ( face -> flags >> 5 ) ) )  {
                OSReport("seg move flag!! joint %d face %d\n", i, j);
                __assert("grcoll.c", 0x50, "0");
            }
            face++;
        }
        if (move_flag != 0) total->move_joint_num++; }
    }
    i2 = 0;

    for ( ; coll_desc -> zoneNum > i2 ; i2 ++ )  {
        __typeof__(zfirst) cxp_s7438 = &coll_desc->zoneFace[coll_desc->zone[i2].faceStart];
        zmf = (cxp_s7438->flags >> 5) & 1;
        zone = cxp_s7438;
        for (j2 = 0; j2 < 12; j2++) {
            if (zmf != (s32)((zone->flags >> 5) & 1)) {
                OSReport("error!! zone %d face %d\n", i2, j2);
                __assert("grcoll.c", 0x68, "0");
            }
            zone += 1;
        }
        if (zmf != 0) {
            total->move_zone_num++;
        }
    }

    face = coll_desc->face;
    countRoughFaces(coll_desc, face, i, total);
}

void grcoll_InitJoint(GrColl* gcp, GrColl* total, GrColl* root, GrCollDesc* desc, GrPartsAll* partsAll, s32 index)
{
    Vec3* sv;
    s32 j;
    s32 vs;
    s32 fs;
    GrCollJoint* joint;
    GrCollDescFace* sf;
    s32 i;

    joint = &root->joint[index];
    vs = desc->joint[index].vtxStart;
    fs = desc->joint[index].faceStart;
    sv = &desc->vtx[vs];
    sf = &desc->face[fs];
    joint->jobj = partsAll->parts[desc->joint[index].part].jobj;
    joint->vtx = &root->vtx[vs];
    joint->vtxNum = desc->joint[index].vtxNum;
    joint->face = &root->face[fs];
    joint->faceNum = desc->joint[index].faceNum;
    joint->type = desc->joint[index].type;
    joint->param = desc->joint[index].param;

    for (i = 0; i < joint->vtxNum; i++) {
        joint->vtx[i].pos = sv[i];
    }

    for (j = 0; j < joint->faceNum; j++) {
        joint->face[j].vtx[0] = &root->vtx[sf[j].vtx[0]];
        joint->face[j].vtx[1] = &root->vtx[sf[j].vtx[1]];
        joint->face[j].vtx[2] = &root->vtx[sf[j].vtx[2]];
        joint->face[j].kind = sf[j].kind;
        joint->face[j].flags = sf[j].flags;
        joint->face[j].collidable = 1;
        joint->face[j].forced_reflect = 1;
        joint->face[j].joint = joint;
    }

    if ((joint->face->flags & 0x20) == 0x20) {
        if (gcp->move_joint_num > total->move_joint_num) {
            OSReport("gcp %d: total %d\n", gcp->move_joint_num, total->move_joint_num);
            __assert("grcoll.c", 0xC9, "gcp->move_joint_num <= total->move_joint_num");
        }
        root->moveJoint[root->move_joint_num] = &root->joint[index];
        root->move_joint_num++;
        gcp->move_joint_num++;
    }
}

/* clears every list and count of a GrColl (gryakuanim_InitCollisionRecords: a yaku's own collision) */
void grcoll_Clear(GrColl* p)
{
    p->vtx = NULL;
    p->face = NULL;
    p->joint = NULL;
    p->zvtx = NULL;
    p->zone = NULL;
    p->rough = NULL;
    p->moveJoint = NULL;
    p->moveZone = NULL;
    p->moveRough = NULL;
    p->vtx_num = 0;
    p->face_num = 0;
    p->joint_num = 0;
    p->zvtx_num = 0;
    p->zone_num = 0;
    p->roughNum = 0;
    p->move_joint_num = 0;
    p->move_zone_num = 0;
    p->move_rough_num = 0;
}

#define ALLOC(p, n, sn, line, msg)                                       \
    dst->p = &gcp->p[gcp->n];                                        \
    dst->n = c->sn;                                                    \
    gcp->n += c->sn;                                                  \
    if (gcp->n > total->n) {                                            \
        OSReport("gcp %d: total %d\n", gcp->n, total->n);                         \
        __assert("grcoll.c", line, msg);                            \
    }

static void grcoll_Build(GrColl* gcp, GrColl* total, GrColl* dst, GrCollDesc* c, GrPartsAll* partsAll)
{
    s32 i;

    ALLOC(vtx, vtx_num, vtxNum, 0x181, "gcp->vtx_num <= total->vtx_num")
    ALLOC(face, face_num, faceNum, 0x186, "gcp->face_num <= total->face_num")
    ALLOC(joint, joint_num, jointNum, 0x18B, "gcp->joint_num <= total->joint_num")
    ALLOC(zvtx, zvtx_num, zvtxNum, 0x190, "gcp->zvtx_num <= total->zvtx_num")
    ALLOC(zone, zone_num, zoneNum, 0x195, "gcp->zone_num <= total->zone_num")
    dst->rough = &gcp->rough[gcp->roughNum];
    dst->roughNum = 0;
    dst->moveJoint = &gcp->moveJoint[gcp->move_joint_num];
    dst->move_joint_num = 0;
    dst->moveZone = &gcp->moveZone[gcp->move_zone_num];
    dst->move_zone_num = 0;
    dst->moveRough = &gcp->moveRough[gcp->move_rough_num];
    dst->move_rough_num = 0;
    for (i = 0; i < c->jointNum; i++) {
        grcoll_InitJoint(gcp, total, dst, c, partsAll, i);
    }
    for (i = 0; i < c->zoneNum; i++) {
        grzone_BuildZoneFromZjoint(gcp, total, dst, c, partsAll, i);
    }
    for (i = 0; i < dst->face_num; i++) {
        grrough_Add(gcp, total, dst, c, i);
    }
}

static inline void update(GrColl* root, GrCollDesc* desc, s32 index)
{
    GrCollJoint* j;
    Vec3* v;
    f32 (*m)[4];
    s32 i;

    j = &root->joint[index];
    v = &desc->vtx[desc->joint[index].vtxStart];
    m = HSD_JObjGetMtxPtr(j->jobj);
    PSMTXCopy(m, j->mtx);
    for (i = 0; i < j->vtxNum; i++) {
        PSMTXMultVec(m, &v[i], &j->vtx[i].pos);
    }
    for (i = 0; i < j->faceNum; i++) {
        GrCollFace* t = &j->face[i];
        j->face[i].illegal = mpCalcTriangleNormal(&t->vtx[0]->pos, &t->vtx[1]->pos, &t->vtx[2]->pos, &t->normal) == 0;
    }
}

/* update() two wrapper levels deep numbers its m above its loop counter (target r27 / r23) */
static inline void update_w0(GrColl* root, GrCollDesc* desc, s32 index) { update(root, desc, index); }
static inline void update_w1(GrColl* root, GrCollDesc* desc, s32 index) { update_w0(root, desc, index); }
/* the per-joint tail of grcoll_UpdateAll (savePrev loop, inverse matrix, face boxes); its loop counter as an inline
 * temp gives the target li j / mr IV pairs */
static inline void refreshJoint(GrCollJoint* joint, Vec3* pmn, Vec3* pmx, Vec3* ptmin, Vec3* ptmax)
{
    s32 j;
    for (j = 0; j < joint->vtxNum; j++) {
        joint->vtx[j].prevPos = joint->vtx[j].pos;
    }
    PSMTXCopy(joint->mtx, joint->invMtx);
    HSD_MtxInverse(joint->invMtx, joint->invMtx);
    joint->moved = 0;
    for (j = 0; j < joint->faceNum; j++) {
        GrCollFace* t = &joint->face[j];
        *pmn = t->vtx[0]->pos;
        *pmx = *pmn;
        mpresponse_ExpandAabbWithPoint(pmn, pmx, &t->vtx[1]->pos);
        mpresponse_ExpandAabbWithPoint(pmn, pmx, &t->vtx[2]->pos);
        mpresponse_BuildAabbCenterExtents(&t->aabb, pmn, pmx);
        if (j == 0) {
            *ptmin = *pmn;
            *ptmax = *pmx;
        } else {
            mpresponse_VecMin(ptmin, pmn);
            mpresponse_VecMax(ptmax, pmx);
        }
    }
    mpresponse_BuildAabbCenterExtents(&joint->aabb, ptmin, ptmax);
}
void grcoll_UpdateAll(GrColl* root, GrCollDesc* desc)
{
    Vec3 mx;
    Vec3 mn;
    Vec3 tmax;
    Vec3 tmin;
    s32 i;

    for (i = 0; i < root->joint_num; i++) {
        GrCollJoint* joint = &root->joint[i];

        update_w1(root, desc, i);
        refreshJoint(joint, &mn, &mx, &tmin, &tmax);
    }
    for (i = 0; i < root->zone_num; i++) {
        grzone_UpdateZoneWorldTransform(root, desc, i);
    }
    for (i = 0; i < root->roughNum; i++) {
        grrough_UpdateAabb(root, desc, i);
    }
}

/* grcoll_Init's five arguments */
void grcoll_Setup(GrColl* pool, GrColl* lim, GrColl* dst, GrCollDesc* c, GrPartsAll* partsAll)
{
    grcoll_Build(pool, lim, dst, c, partsAll);
    grcoll_UpdateAll(dst, c);
}

void grcoll_Init(GrGlobal* o)
{
    GrColl* p = &o->coll;
    GrColl* total = &o->total;
    s32 i;
    GroundYakuData* it;

    total->vtx = NULL;
    total->face = NULL;
    total->joint = NULL;
    total->zvtx = NULL;
    total->zone = NULL;
    total->rough = NULL;
    total->moveJoint = NULL;
    total->moveZone = NULL;
    total->moveRough = NULL;
    total->vtx_num = 0;
    total->face_num = 0;
    total->joint_num = 0;
    total->zvtx_num = 0;
    total->zone_num = 0;
    total->roughNum = 0;
    total->move_joint_num = 0;
    total->move_zone_num = 0;
    total->move_rough_num = 0;
    grcoll_CountTotals(total, o->data->coll);
    for (i = 0; i < grGetYakuStaticDataNum(o); i++) {
        it = grGetYakuStaticData(o, i);
        if (it->localCollData != NULL) {
            grcoll_CountTotals(total, it->localCollData);
        }
    }
    for (i = 0; i < grGetYakuCommonDataNum(o); i++) {
        it = gryaku_GetCommonKindData(grGetYakuCommonData(o, i)->kind);
        if (it->localCollData != NULL) {
            grcoll_CountTotals(total, it->localCollData);
        }
    }
    if (total->zone_num >= Gr_CollZone_NumMax) {
        OSReport("total->zone_num = %d\n", total->zone_num);
        __assert("grcoll.c", 0x225, "total->zone_num < Gr_CollZone_NumMax");
    }
    p->vtx = HSD_Alloc(total->vtx_num * sizeof(GrCollVtx));
    p->face = HSD_Alloc(total->face_num * sizeof(GrCollFace));
    p->joint = HSD_Alloc(total->joint_num * sizeof(GrCollJoint));
    p->zvtx = HSD_Alloc(total->zvtx_num * sizeof(Vec3));
    p->zone = HSD_Alloc(total->zone_num * sizeof(GrCollZone));
    p->rough = HSD_Alloc(total->roughNum * sizeof(GrCollRough));
    p->moveJoint = HSD_Alloc(total->move_joint_num * sizeof(GrCollJoint*));
    p->moveZone = HSD_Alloc(total->move_zone_num * sizeof(GrCollZone*));
    p->moveRough = HSD_Alloc(total->move_rough_num * sizeof(GrCollRough*));
    p->vtx_num = 0;
    p->face_num = 0;
    p->joint_num = 0;
    p->zvtx_num = 0;
    p->zone_num = 0;
    p->roughNum = 0;
    p->move_joint_num = 0;
    p->move_zone_num = 0;
    p->move_rough_num = 0;
    grcoll_Setup(p, total, &o->stage_coll, o->data->coll, &o->partsAll);
}

void grcoll_Free(GrGlobal* gp)
{
    if (gp->coll.vtx != NULL) {
        HSD_Free(gp->coll.vtx);
    }
    if (gp->coll.face != NULL) {
        HSD_Free(gp->coll.face);
    }
    if (gp->coll.joint != NULL) {
        HSD_Free(gp->coll.joint);
    }
    if (gp->coll.zone != NULL) {
        HSD_Free(gp->coll.zone);
    }
    if (gp->coll.zone != NULL) {
        HSD_Free(gp->coll.zone);
    }
    if (gp->coll.rough != NULL) {
        HSD_Free(gp->coll.rough);
    }
    if (gp->coll.moveJoint != NULL) {
        HSD_Free(gp->coll.moveJoint);
    }
    if (gp->coll.moveRough != NULL) {
        HSD_Free(gp->coll.moveRough);
    }
    if (gp->coll.moveRough != NULL) {
        HSD_Free(gp->coll.moveRough);
    }
}

/* the three corners of face i */
void grcoll_GetFaceVertices(GrColl* p, s32 i, Vec3* a, Vec3* b, Vec3* c)
{
    GrCollFace* e = &p->face[i];
    *a = e->vtx[0]->pos;
    *b = e->vtx[1]->pos;
    *c = e->vtx[2]->pos;
}

/* edge edgeId of face i (corners edgeId, edgeId + 1 mod 3), lower address first */
void grcoll_GetFaceEdge(GrColl* p, s32 i, s32 edgeId, Vec3* a, Vec3* b)
{
    GrCollFace* e;
    GrCollVtx* va;
    GrCollVtx* vb;
    GrCollVtx* t;
    s32 ok = 0;
    if (edgeId >= 0 && edgeId <= 2) {
        ok = 1;
    }
    if (!ok) {
        __assert("grcoll.c", 0x26E, "0 <= edgeId && edgeId <= 2");
    }
    e = &p->face[i];
    va = e->vtx[edgeId];
    vb = e->vtx[edgeId == 2 ? 0 : edgeId + 1];
    if (va > vb) {
        t = va;
        va = vb;
        vb = t;
    }
    *a = va->pos;
    *b = vb->pos;
}

void grcoll_UpdateJoint(GrColl* root, GrCollDesc* desc, s32 index)
{
    GrCollJoint* joint = &root->joint[index];
    s32 i;

    if (mpIsMtxEqual(joint->mtx, HSD_JObjGetMtxPtr(joint->jobj)) == 0) {
        Vec3 tmin;
        Vec3 tmax;
        for (i = 0; i < joint->vtxNum; i++) {
            joint->vtx[i].prevPos = joint->vtx[i].pos;
        }
        PSMTXCopy(joint->mtx, joint->invMtx);
        HSD_MtxInverse(joint->invMtx, joint->invMtx);
        update(root, desc, index);
        for (i = 0; i < joint->faceNum; i++) {
            GrCollFace* t = &joint->face[i];
            Vec3 mn;
            Vec3 mx;
            mx = t->vtx[0]->prevPos;
            mn = mx;
            mpresponse_ExpandAabbWithPoint(&mn, &mx, &t->vtx[1]->prevPos);
            mpresponse_ExpandAabbWithPoint(&mn, &mx, &t->vtx[2]->prevPos);
            mpresponse_ExpandAabbWithPoint(&mn, &mx, &t->vtx[0]->pos);
            mpresponse_ExpandAabbWithPoint(&mn, &mx, &t->vtx[1]->pos);
            mpresponse_ExpandAabbWithPoint(&mn, &mx, &t->vtx[2]->pos);
            mpresponse_BuildAabbCenterExtents(&t->aabb, &mn, &mx);
            if (i == 0) {
                tmin = mn;
                tmax = mx;
            } else {
                mpresponse_VecMin(&tmin, &mn);
                mpresponse_VecMax(&tmax, &mx);
            }
        }
        mpresponse_BuildAabbCenterExtents(&joint->aabb, &tmin, &tmax);
        joint->moved = 1;
    } else if (joint->moved) {
        for (i = 0; i < joint->vtxNum; i++) {
            joint->vtx[i].prevPos = joint->vtx[i].pos;
        }
        PSMTXCopy(joint->mtx, joint->invMtx);
        HSD_MtxInverse(joint->invMtx, joint->invMtx);
        joint->moved = 0;
    }
}

void grcoll_UpdateMoving(GrColl* p, struct GrCollDesc* desc)
{
    s32 i;
    for (i = 0; i < p->move_joint_num; i++) {
        grcoll_UpdateJoint(p, desc, p->moveJoint[i] - p->joint);
    }
    for (i = 0; i < p->move_zone_num; i++) {
        grzone_UpdateZoneWorldTransform(p, desc, p->moveZone[i] - p->zone);
    }
    for (i = 0; i < p->move_rough_num; i++) {
        grrough_UpdateAabb(p, desc, p->moveRough[i] - p->rough);
    }
}

void grcoll_Update(GrGlobal* gp)
{
    grcoll_UpdateMoving(&gp->stage_coll, gp->data->coll);
}

void grcoll_GetZoneAxisZ(GrColl* p, s32 i, Vec3* out)
{
    f32 (*m)[4] = p->zone[i].mtx;
    out->x = m[0][2];
    out->y = m[1][2];
    out->z = m[2][2];
}

void grcoll_GetZoneAxisY(GrColl* p, s32 i, Vec3* out)
{
    f32 (*m)[4] = p->zone[i].mtx;
    out->x = m[0][1];
    out->y = m[1][1];
    out->z = m[2][1];
}

void grcoll_GetZoneTranslate(GrColl* p, s32 i, Vec3* out)
{
    HSD_MtxGetTranslate(p->zone[i].mtx, out);
}

Vec3* grcoll_GetZoneScale(GrColl* p, s32 i)
{
    return &p->zone[i].scale;
}

/* the collision joint of jobj (asserts when there is none) */
GrCollJoint* grcoll_FindJoint(GrColl* p, struct HSD_JObj* jobj)
{
    s32 i;
    for (i = 0; i < p->joint_num; i++) {
        GrCollJoint* e = &p->joint[i];
        if (e->jobj == jobj) {
            return e;
        }
    }
    __assert("grcoll.c", 0x332, "0");
    return NULL;
}

GrCollZone* grcoll_FindZone(GrColl* p, struct HSD_JObj* jobj, s32* out)
{
    s32 i;
    for (i = 0; i < p->zone_num; i++) {
        GrCollZone* e = &p->zone[i];
        if (e->jobj == jobj) {
            if (out != NULL) {
                *out = i;
            }
            return e;
        }
    }
    __assert("grcoll.c", 0x34E, "0");
    return NULL;
}

GrCollZone* grcoll_FindZoneByKind(GrColl* p, struct HSD_JObj* jobj, s32 kind, s32* out)
{
    GrCollZone* e;
    s32 i;
    for (i = 0; i < p->zone_num; i++) {
        e = &p->zone[i];
        if (e->jobj == jobj && kind == grGetKindCZK(e->face[0].kind)) {
            if (out != NULL) {
                *out = i;
            }
            return e;
        }
    }
    __assert("grcoll.c", 0x36C, "0");
    return NULL;
}

void grcoll_SetJointColl(GrCollJoint* p, s32 collidable)
{
    s32 i;
    for (i = 0; i < p->faceNum; i++) {
        p->face[i].collidable = collidable;
    }
}

s32 grcoll_IsJointCollAll(GrCollJoint* p, s32 v)
{
    s32 i;
    for (i = 0; i < p->faceNum; i++) {
        if (v != p->face[i].collidable) {
            return 0;
        }
    }
    return 1;
}

void grcoll_SetJointForcedReflect(GrCollJoint* p, s32 forced_reflect)
{
    s32 i;
    for (i = 0; i < p->faceNum; i++) {
        p->face[i].forced_reflect = forced_reflect;
    }
}

BOOL mpIsTouchingJoint(MpColl* o, GrColl* p, GrCollJoint* id)
{
    MpCollReport* d = o->contacts.report;
    MpCollFace* g;
    s32 i;
    s32 idx;
    s32 bad;

    if (d->nFaces != 0) {
        g = &d->faces[d->nFaces - 1];
    } else {
        g = &d->best;
    }
    for (i = 0; i < g->list[MpCollKind_Under].num; i++) {
        if (id == p->face[mpCollFaceGetUnderId(g, i)].joint) {
            return TRUE;
        }
    }
    for (i = 0; i < g->list[MpCollKind_Wall].num; i++) {
        if (id == p->face[mpCollFaceGetWallId(g, i)].joint) {
            return TRUE;
        }
    }
    for (i = 0; i < g->list[MpCollKind_Top].num; i++) {
        if (id == p->face[mpCollFaceGetTopId(g, i)].joint) {
            return TRUE;
        }
    }
    idx = o->contacts.report->history.prev.id;
    if (idx > -1 && idx < p->face_num) {
        bad = 0;
    } else {
        bad = 1;
    }
    if (!bad && id == p->face[idx].joint) {
        return TRUE;
    }
    return FALSE;
}

/* sets collidable on every face of every joint of the collision (cf. grcoll_SetJointColl, one joint) */
void grcoll_SetAllJointsColl(GrColl* coll, s32 v)
{
    s32 i;
    for (i = 0; i < coll->joint_num; i++) {
        grcoll_SetJointColl(&coll->joint[i], v);
    }
}
