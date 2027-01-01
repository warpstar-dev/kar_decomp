/* the sphere collisions' allocation and the queries on their contacts */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "game/mpcoll.h"
#include "sysdolphin/baselib/objalloc.h"
#include "dolphin/os/OSError.h"
#include "game/grglobal.h"
#include "game/grzonecover.h"
#include "game/grcommon.h"
#include "game/lbvector.h"
#include "game/gryakudownforcezone.h"
#include "game/gryakurecoveryzone.h"
#include "game/grcoll.h"
#include "game/grairflow.h"
#include "game/vecinline.h"
#include "game/grconveyer.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grlib.h"
#include "game/gryakubreakcoral.h"

extern HSD_ObjAllocData mpcoll_sphere_shape_pool;
extern HSD_ObjAllocData mpcoll_sphere_ctrl_seg_pool;
extern HSD_ObjAllocData mpcoll_sphere_rough_check_pool;

MpColl* mpAllocSphereHandle(struct HSD_GObj* owner)
{
    MpColl* p = mpAllocColl(owner);
    MpCollSphere* q;
    p->shape_kind = 0;
    p->shape = HSD_ObjAlloc(&mpcoll_sphere_shape_pool);
    q = mpCollGetSphere(p);
    q->ctrlSeg = NULL;
    q->rough = NULL;
    mpSetSphereFaceEnabled(p, 1);
    mpSetSphereZoneEnabled(p, 0);
    mpSetSphereRailEnabled(p, 0);
    mpSetSphereRoughCheckEnabled(p, 0);
    mpSetSphereCtrlSegEnabled(p, 0);
    mpSetSphereBreakJointEnabled(p, 0);
    return p;
}

void mpInitSphere(MpColl* p, Vec3* pos, Vec3* fwd, Vec3* up, Vec3* local_pos, s32 n, f32 radius, f32 weight)
{
    f32 m[3][4];
    MpCollSphere* q;
    q = mpCollGetSphere(p);
    q->radius_start = q->radius_end = radius;
    q->local_pos = *local_pos;

    q = mpCollGetSphere(p);
    q->cur.a = *fwd;
    q->cur.b = *up;
    q->prev = q->cur;
    mpBuildBasisMtx(pos, &q->cur.a, &q->cur.b, m);
    PSMTXMultVec(m, &q->local_pos, &p->pos);
    p->next_pos = p->pos;
    p->vel.z = p->vel.y = p->vel.x = 0.0f;
    mpcoll_UpdateSphereAabb(p);
    mpResetAllContacts(p);
    p->weight = weight;
    p->x348 = n;
}

void mpSetSpherePos(MpColl* p, struct Vec3* obj, Vec3* a, Vec3* b)
{
    f32 m[3][4];
    MpCollSphere* q;

    q = mpCollGetSphere(p);
    q->cur.a = *a;
    q->cur.b = *b;
    q->prev = q->cur;
    mpBuildBasisMtx(obj, &q->cur.a, &q->cur.b, m);
    PSMTXMultVec(m, &q->local_pos, &p->pos);
    p->next_pos = p->pos;
    p->vel.z = p->vel.y = p->vel.x = 0.0f;
    mpcoll_UpdateSphereAabb(p);
    mpResetAllContacts(p);
}

void mpFreeSphereHandle(MpColl* p)
{
    MpCollSphere* q;
    q = mpCollGetSphere(p);
    if (q->ctrlSeg != NULL) {
        HSD_ObjFree(&mpcoll_sphere_ctrl_seg_pool, q->ctrlSeg);
    }
    if (q->rough != NULL) {
        HSD_ObjFree(&mpcoll_sphere_rough_check_pool, q->rough);
    }
    HSD_ObjFree(&mpcoll_sphere_shape_pool, p->shape);
    mpFreeMpColl(p);
}

void mpUpdateSweptSphereSegment(MpColl* p, Vec3* pos, Vec3* fwd, Vec3* up, s32 n, f32 weight, f32 radius)
{
    f32 m[3][4];
    MpCollSphere* q;
    q = mpCollGetSphere(p);
    q->prev = q->cur;
    q->cur.a = *fwd;
    q->cur.b = *up;
    mpBuildBasisMtx(pos, &q->cur.a, &q->cur.b, m);
    PSMTXMultVec(m, &q->local_pos, &p->next_pos);
    p->vel.x = p->next_pos.x - p->pos.x;
    p->vel.y = p->next_pos.y - p->pos.y;
    p->vel.z = p->next_pos.z - p->pos.z;
    p->weight = weight;
    p->x348 = n;
    if (-1.0f != radius) {
        q->radius_end = radius;
    }
    mpcoll_UpdateSphereAabb(p);
}

void mpRunDefaultCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x7, 0x0, 0x2f, 0xa, 0x1);
}

void mpRunUnderCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x1, 0x0, 0x2f, 0xa, 0x1);
}

void mpRunNoWallPushCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x1e7, 0x0, 0x2f, 0xa, 0x1);
}

void mpRunFirstContactCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x1e7, 0x0, 0x2f, 0x1, 0x1);
}

void mpRunPassThroughCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x0, 0x0, 0x0, 0xa, 0x1);
}

void fn_mpRunZoneOnlyCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x0, 0x0, 0x2, 0xa, 0x1);
}

void fn_mpRunTwoPassCollisionResponse(MpColl* p)
{
    mpresponse_RunSphereCollisionResponse(p, 0x0, 0x7, 0x0, 0x2f, 0xa, 0x2);
}

void mpGetSphereOwnerPos(MpColl* p, Vec3* out)
{
    f32 m[3][4];
    Vec3 v;
    MpCollSphere* q;
    f32 neg;
    q = mpCollGetSphere(p);
    neg = -1.0f;
    v.x = q->local_pos.x * neg;
    v.y = q->local_pos.y * neg;
    v.z = q->local_pos.z * neg;
    mpBuildBasisMtx(&p->pos, &q->cur.a, &q->cur.b, m);
    PSMTXMultVec(m, &v, out);
}

/* the strings of a function between these two that the link dropped (it allocated sphere->ctrlSeg) */
char String__already_alloc_sphere_ctrlSeg[0x24] = "already alloc sphere->ctrlSeg!!\n";
char String__mpCollChkCtrlSegChk_mcp_Mp_CollKind_All[0x2c] = "mpCollChkCtrlSegChk(mcp, Mp_CollKind_All)";
char String__ctrlSegId_d[0x10] = "ctrlSegId = %d\n";
char String__0_ctrlSegId_ctrlSegId_sphere_ctrlSeg_num[] = "0 <= ctrlSegId && ctrlSegId < sphere->ctrlSeg->num";

void mpAllocSphereRoughCheck(MpColl* p) {
    MpCollSphere* q;
    q = mpCollGetSphere(p);
    if (q->rough == NULL) {
        q->rough = HSD_ObjAlloc(&mpcoll_sphere_rough_check_pool);
        mpSetSphereRoughCheckEnabled(p, 1);
    } else {
        OSReport("already alloc sphere->rough!!\n");
        __assert("mplib.c", 0x1B8, "0");
    }
}

void mpSetSphereRoughCheckVectors(MpColl* mcp, Vec3* a, Vec3* b, Vec3* c)
{
    MpCollSphere* q;
    q = mpCollGetSphere(mcp);
    if (!mpCollChkRoughChk(mcp, Mp_CollKind_All)) {
        __assert("mplib.c", 0x1C3, "mpCollChkRoughChk(mcp, Mp_CollKind_All)");
    }
    q->rough[0].pos = *a;
    q->rough[1].pos = *b;
    q->rough[2].pos = *c;
}

static inline MpCollContacts* getContacts(MpColl* obj) { return &obj->contacts; }

s32 mpGetDashZone(MpColl* obj)
{
    GrGlobal* g = grGetGlobalP();
    MpCollContacts* list = getContacts(obj);
    s32 i;
    s32 flags;

    for (i = 0; i < list->zoneResultNum; i++) {
        flags = grGetKindCZK(g->coll.zone[list->zones[i]].face[0].kind);
        if (flags == 0 || flags == 1) {
            return list->zones[i];
        }
    }
    for (i = 0; i < list->zoneFaceResultNum; i++) {
        flags = grGetKindCZK(g->coll.zone[list->faces[i].zoneId].face[list->faces[i].face].kind);
        if (flags == 0 || flags == 1) {
            return list->faces[i].zoneId;
        }
    }
    return -1;
}

static inline s32 findDashGateZone(MpColl* obj, GrColl* g) {
    MpCollContacts* s = &obj->contacts;
    Vec3 v;
    s32 i;
    s32 id;
    Vec3* r;
    for (i = 0; i < s->zoneFaceResultNum; i++) {
        id = s->faces[i].zoneId;
        if (g->zone[id].face[s->faces[i].face].kind == 0x2000004) {
            grcoll_GetZoneFaceCenter(g, id, s->faces[i].face, &v);
            r = grcoll_GetZoneScale(g, id);
            if (PSVECSquareDistance(&s->faces[i].pos, &v) < r->x * r->x) {
                return id;
            }
        }
    }
    return -1;
}

s32 mpGetDashGateZone(MpColl* obj) {
    MpCollContacts* s = getContacts(obj);
    GrColl* g = &grGlobalP->coll;
    s32 i;
    s32 t;
    for (i = 0; i < s->zoneResultNum; i++) {
        t = grGetKindCZK(g->zone[s->zones[i]].face[0].kind);
        if (t == 2 || t == 3) {
            return s->zones[i];
        }
    }
    for (i = 0; i < s->zoneFaceResultNum; i++) {
        t = grGetKindCZK(g->zone[s->faces[i].zoneId].face[s->faces[i].face].kind);
        if (t == 2 || t == 3) {
            return s->faces[i].zoneId;
        }
    }
    return findDashGateZone(obj, g);
}

static inline void play(MpColl* o, s32 k, s32 id, GrCollZoneFgm* q)
{
    u8* t;
    if (q != NULL && q->id >= 0) {
        t = NULL;
        mpFindZoneFaceContactByKind(o, k, &t);
        graudio_PlayZoneFgm(grGlobalP, id, q->id, 0, t);
    }
}

void mpPlayDashZoneFgm(MpColl* o, s32 id)
{
    GrCollZone* arr = grGlobalP->coll.zone;
    s32 k = grGetKindCZK(arr[id].face[0].kind);
    if (k == 2 || k == 3) {
        play(o, k, id, arr[id].fgm);
    } else if (k == 4) {
        play(o, k, id, arr[id].fgm);
    } else {
        __assert("mplib.c", 0x268, "0");
    }
}

static inline s32 find(MpColl* o, GrColl* g)
{
    MpCollContacts* b = &o->contacts;
    int i;
    for (i = 0; i < b->zoneResultNum; i++) {
        if (grGetKindCZK(g->zone[b->zones[i]].face[0].kind) == 7) {
            return b->zones[i];
        }
    }
    for (i = 0; i < b->zoneFaceResultNum; i++) {
        if (grGetKindCZK(g->zone[b->faces[i].zoneId].face[b->faces[i].face].kind) == 7) {
            return b->faces[i].zoneId;
        }
    }
    return -1;
}

s32 mpGetSuperJumpZone(MpColl* o, f32* out)
{
    GrColl* g = &grGlobalP->coll;
    s32 r = find(o, g);
    if (r != -1) {
        *out = grCalcSuperJumpZoneStartFrame(&o->pos, g, r);
        return r;
    }
    return -1;
}

static inline s32 findJumpCamZone(MpColl* o, GrColl* g)
{
    MpCollContacts* b = &o->contacts;
    int i;
    for (i = 0; i < b->zoneResultNum; i++) {
        if (grGetKindCZK(g->zone[b->zones[i]].face[0].kind) == 8) {
            return b->zones[i];
        }
    }
    for (i = 0; i < b->zoneFaceResultNum; i++) {
        if (grGetKindCZK(g->zone[b->faces[i].zoneId].face[b->faces[i].face].kind) == 8) {
            return b->faces[i].zoneId;
        }
    }
    return -1;
}

s32 mpGetJumpCamZone(MpColl* o)
{
    GrColl* g = &grGlobalP->coll;
    return findJumpCamZone(o, g);
}

static inline s32 findJumpZone(MpColl* o, GrColl* g)
{
    MpCollContacts* b = &o->contacts;
    int i;
    for (i = 0; i < b->zoneResultNum; i++) {
        if (grGetKindCZK(g->zone[b->zones[i]].face[0].kind) == 9) {
            return b->zones[i];
        }
    }
    for (i = 0; i < b->zoneFaceResultNum; i++) {
        if (grGetKindCZK(g->zone[b->faces[i].zoneId].face[b->faces[i].face].kind) == 9) {
            return b->faces[i].zoneId;
        }
    }
    return -1;
}

s32 mpGetJumpZone(MpColl* o)
{
    GrColl* g = &grGlobalP->coll;
    return findJumpZone(o, g);
}

s32 mpGetSpinZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 10) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 10) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

static inline void vzero(Vec3* v)
{
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}

f32 mpComputeAirflowVector(struct HSD_GObj* gobj, MpColl* mcp, Vec3* out)
{
    GrGlobal* g;
    GrColl* coll;
    f32 d;

    g = grGlobalP;
    coll = &g->coll;
    vzero(out);
    grairflow_AddPosAirflow(g, &mcp->pos, out);
    grairflow_AddSplineAirflow(g, &mcp->pos, out);
    mpairflow_AccumulateReportZoneAirflow(g, coll, mcp, out);
    grairflow_ApplyExternalAirflow(gobj, &mcp->pos, out);
    if (!lbEqZeroVec(*out)) {
        d = PSVECMag(out);
        lbvector_NormalizeWithAxisFallback(out, out);
        return d;
    }
    return 0.0f;
}

f32 fn_mpGetBestStarSlipForce(struct HSD_GObj* gobj, MpColl* b, Vec3* c)
{
    return grairflow_GetBestStarSlipForce(gobj, &b->pos, c);
}

s32 mpGetFloorSwitchZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 12) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 12) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetSwitchZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 13) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 13) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

/* zone kind 14: only the test stage GrSimple2 has one, with a switch parameter block like kinds 12 and 13;
 * grSetSwitchZoneFuncs gives it no function */
s32 fn_mpGetTestSwitchZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 14) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 14) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetCopyWheelZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 15) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 15) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

static inline s32 findType(MpColl* obj)
{
    s32* ip;
    MpCollContacts* l = &obj->contacts;
    s32 i;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 16) {
            return l->zones[i];
        }
    }
    for (i = 0; i < l->zoneFaceResultNum; i++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[i].zoneId].face[l->faces[i].face].kind) == 16) {
            return l->faces[i].zoneId;
        }
    }
    return -1;
}

s32 mpGetRangeZoneId(MpColl* obj)
{
    if (grGlobalP->range.data != NULL) {
        return findType(obj);
    }
    return 0;
}

s32 mpGetDownforceZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 17) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 17) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

void fn_mpHandleDownforceZoneAudio(MpColl* obj, s32 idx) {
    gryakudownforcezone_CheckContactFgm(obj, idx);
}

s32 mpGetCatchZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 18) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 18) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 fn_80247284(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 21) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 21) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetCannonCamZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 22) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 22) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetGondolaExitZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 23) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 23) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetContactZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 24) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 24) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

void fn_mpTouchContactZone(struct MpColl* arg, s32 idx) {
    grYakuContactZone_Touch(arg, idx);
}

s32 mpGetNoTakeoffZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 27) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 27) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 fn_80247678(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 28) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 28) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetFgmZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 31) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 31) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpGetCastleChamberZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 35) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 35) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

static inline GroundYakuFgm* getZoneFgm(GrGlobal* g, s32 id)
{
    GrFgmAll* all = &g->fgmAll;
    return &all->zoneFgm[id];
}

void mpPlayZoneFgm(MpColl* obj, s32 blk)
{
    GrGlobal* g = grGlobalP;
    GrCollZoneFgm* fgm = g->coll.zone[blk].fgm;
    GrFgmParam* d;
    GroundYakuFgm* t;
    MpCollContacts* list;
    Vec3* found;
    s32 j;

    if (fgm == NULL) {
        return;
    }
    if (fgm->id < 0) {
        return;
    }
    if (PSVECMag(&obj->vel) > fgm->radius) {
        t = getZoneFgm(g, fgm->id);
        d = g->data->fgm->zoneData[fgm->id];
        if (d->position != NULL) {
            graudio_ConfigureEmitterMode(d->mode, t->emitter, d->scale, d->position);
        } else {
            list = getContacts(obj);
            for (j = 0; j < list->zoneFaceResultNum; j++) {
                if (grGetKindCZK(g->coll.zone[list->faces[j].zoneId].face[list->faces[j].face].kind) == 0x1F) {
                    found = &list->faces[j].pos;
                }
            }
            graudio_ConfigureEmitterMode(1, t->emitter, d->scale, found);
        }
        graudio_PlayFgmEntryId(t, 0);
    }
}

static inline void rej(Vec3* v, Vec3* n)
{
    f32 d = v->x * n->x + v->y * n->y + v->z * n->z;
    n->x *= d;
    n->y *= d;
    n->z *= d;
    v->x -= n->x;
    v->y -= n->y;
    v->z -= n->z;
}

static inline BOOL inRad(GrColl* g, s32 b, Vec3* v)
{
    Vec3* r = grcoll_GetZoneScale(g, b);
    if (PSVECMag(v) < r->x) {
        return TRUE;
    }
    return FALSE;
}

s32 mpGetHealZone(MpColl* obj)
{
    GrColl* g;
    MpCollContacts* list;
    s32 id;
    
    s32 blk;
    s32 i;
    Vec3 d1;
    Vec3 p1;
    Vec3 ep;
    Vec3 d;
    Vec3 n;
    Vec3 p;
    BOOL hit;
    s32 j;
    f32 t;

    list = &obj->contacts;
    g = &grGlobalP->coll;
    for (i = 0; i < list->zoneResultNum; i++) {
        id = list->zones[i];
        if (grGetKindCZK(g->zone[id].face[0].kind) == 0x21) {
            grcoll_GetZoneTranslate(g, id, &p1);
            d1.x = obj->pos.x - p1.x;
            d1.y = obj->pos.y - p1.y;
            d1.z = obj->pos.z - p1.z;
            grcoll_GetZoneAxisY(g, id, &p1);
            lbvector_NormalizeWithAxisFallback(&p1, &p1);
            rej(&d1, &p1);
            if (inRad(g, id, &d1)) {
                return list->zones[i];
            }
        }
    }
    for (j = 0; j < list->zoneFaceResultNum; j++) {
        blk = list->faces[j].zoneId;
        if (grGetKindCZK(g->zone[blk].face[list->faces[j].face].kind) == 0x21) {
            grcoll_GetZoneTranslate(g, blk, &p);
            grcoll_GetZoneAxisY(g, blk, &n);
            lbvector_NormalizeWithAxisFallback(&n, &n);
            d.x = obj->pos.x - p.x;
            d.y = obj->pos.y - p.y;
            d.z = obj->pos.z - p.z;
            rej(&d, &n);
            lbvector_NormalizeWithAxisFallback(&n, &n);
            ep.x = list->faces[j].pos.x - p.x;
            ep.y = list->faces[j].pos.y - p.y;
            ep.z = list->faces[j].pos.z - p.z;
            rej(&ep, &n);
            n.z = n.y = n.x = 0.0f;
            t = grProjectPointOnLine(&ep, &d, &n, &p);
            if (t >= 0.0f && t <= 1.0f) {
                hit = inRad(g, blk, &p);
            } else {
                hit = FALSE;
            }
            if (hit) {
                return list->faces[j].zoneId;
            }
        }
    }
    return -1;
}

f32 mpGetFaceMoveDelta(Vec3* pos, s32 i, Vec3* out, Vec3* a, Vec3* b, Vec3* c, Vec3* d)
{
    return grGetFaceMoveDelta(&grGlobalP->coll, pos, i, out, a, b, c, d);
}

f32 mpGetConveyorSpeed(struct Vec3* pos, s32 idx, struct Vec3* out) {
    return grGetConveyorSpeed(pos, idx, out);
}

s32 mpGetSavedRailContact(MpColl* p, f32* a, f32* b)
{
    if (p->saved_face != -1) {
        *a = p->saved_rail_t;
        *b = p->saved_sweep_t;
        return p->saved_face;
    }
    return -1;
}

void mpSetSphereFaceEnabled(MpColl* p, s32 on)
{
    p->var_face_enabled = on;
    mpClearContacts(p);
}

void mpSetSphereBreakJointEnabled(MpColl* p, s32 on)
{
    p->break_joint_enabled = on;
    mpClearContacts(p);
}

void mpSetSphereZoneEnabled(MpColl* p, s32 on)
{
    p->zone_enabled = on;
    mpClearZoneContacts(p);
}

void mpSetSphereRailEnabled(MpColl* p, s32 on)
{
    p->rail_enabled = on;
    mpClearSavedRailContact(p);
}

void mpSetSphereRoughCheckEnabled(MpColl* p, s32 on)
{
    p->rough_enabled = on;
    mpClearSphereRoughCheckHits(p);
}

void mpSetSphereCtrlSegEnabled(MpColl* p, s32 on)
{
    p->ctrl_seg_enabled = on;
    mpClearCtrlSegHits(p);
}

void mpPushSwingFloor(s32 i, Vec3* a, Vec3* b)
{
    HSD_GObj* p;

    if (grIsSwingFloorFace(i) != 0) {
        p = grGlobalP->face[i].joint->param;
        if (p != NULL) {
            grYakuSwingFloor_AddPush(p, a, b);
        }
    }
}

s32 mpGetLocalDeadZone(MpColl* obj)
{
    MpCollContacts* l = &obj->contacts;
    s32 i;
    s32* ip;
    s32 j;

    for (ip = (s32*)l, i = 0; i < l->zoneResultNum; ip++, i++) {
        if (grGetKindCZK(grGlobalP->zone[ip[1]].face[0].kind) == 25) {
            return l->zones[i];
        }
    }
    for (j = 0; j < l->zoneFaceResultNum; j++) {
        if (grGetKindCZK(grGlobalP->zone[l->faces[j].zoneId].face[l->faces[j].face].kind) == 25) {
            return l->faces[j].zoneId;
        }
    }
    return -1;
}

s32 mpFindZoneFaceContactByKind(MpColl* obj, s32 type, u8** out)
{
    GrGlobal* g = grGetGlobalP();
    MpCollContacts* l = getContacts(obj);
    s32 i;

    for (i = 0; i < l->zoneFaceResultNum; i++) {
        if (grGetKindCZK(g->zone[l->faces[i].zoneId].face[l->faces[i].face].kind) == type) {
            *out = (u8*)&l->faces[i].pos;
            return 1;
        }
    }
    return 0;
}
