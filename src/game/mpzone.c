#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "game/mpcoll.h"
#include "game/lbkdcoll.h"
#include "game/lbvector.h"
#include "game/grglobal.h"
#include "game/grzonecover.h"
#include "game/vecinline.h"
#include "game/lbkdtree.h"

void mpClearZoneContacts(MpColl* p) {
    p->contacts.zoneResultNum = 0;
    p->contacts.zoneFaceResultNum = 0;
}

static inline f32 inr(f32 t, f32 u) {
    if (-0.0f <= t && t <= u) {
        return 1.0f;
    }
    return 0.0f;
}

static s32 fn_mpzone_SolveSweptSphereGrzoneFace(Vec3* arg0, Vec3* vel, Vec3* arg2, GrColl* obj, s32 bi, s32 fi, f32* outT, Vec3* outP,
                f32 r0, f32 r1, f32 r2, Vec3* pos, f32* outD) {
    Vec3 quad[4];
    Vec3 hit;
    Vec3 p5c;
    Vec3 dir;
    Vec3 e44;
    Vec3 d;
    Vec3 b;
    Vec3 a;
    f32 t1c;
    f32 t18;
    f32 t14;
    f32 t10;
    f32 tc;
    f32 t8;
    Vec3* n;
    Vec3* q;
    f32 dot;
    f32 rad;
    f32 s;
    s32 mask;
    u8 flag;
    s32 i;

    quad[0] = *obj->zone[bi].face[fi].vtx[0];
    quad[1] = *obj->zone[bi].face[fi].vtx[1];
    quad[2] = *obj->zone[bi].face[fi].vtx[2];
    quad[3] = *obj->zone[bi].face[fi].vtx[3];
    n = &obj->zone[bi].face[fi].normal;
    q = quad;
    if (mpBuildSweptSphereFaceRay(arg0, vel, arg2, n, pos, &p5c, &dir, &t18, r0, r1, r2) == 0) {
        return 0;
    }
    dot = vlInner(n, &dir);
    if (dot > 0.0f) {
        return 0;
    }
    if (dot < 0.0f) {
        dot = -dot;
    }
    if (dot < 1e-5f) {
        return 0;
    }
    *outD = 0.0f;
    flag = 0;
    *outD = mpPlaneDistanceMinusRadius(arg0, q, n, r0);
    if (*outD > 0.0f) {
        mpSolveRayPlane(pos, &dir, q, n, &t1c);
        if (t1c < 0.0f) {
            t1c = 0.0f;
            *outD = 0.0f;
        }
        hit.x = dir.x * t1c + pos->x;
        hit.y = dir.y * t1c + pos->y;
        hit.z = dir.z * t1c + pos->z;
        *outP = hit;
    } else {
        flag = 1;
        if (*outD > -0.01f) {
            f32 nd = -*outD;
            hit.x = n->x * nd + pos->x;
            hit.y = n->y * nd + pos->y;
            hit.z = n->z * nd + pos->z;
            t1c = 0.0f;
            *outP = hit;
        } else {
            return 0;
        }
    }
    mask = mpGetQuadOutsideEdgeMask(quad, n, &hit);
    if (mask == 0) {
        if (!inr(t1c, t18)) {
            return 0;
        }
        *outT = t1c / t18;
        return 1;
    }
    if (flag) {
        mask = 7;
    }
    *outD = 0.0f;
    *outT = 3.4028235e38f;
    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            grzone_GetFaceEdgeVertices(obj, bi, fi, i, &a, &b);
            d.x = b.x - a.x;
            d.y = b.y - a.y;
            d.z = b.z - a.z;
            if (r0 > r1) {
                rad = r0;
            } else {
                rad = r1;
            }
            rad = (r2 + rad) / PSVECMag((Vec3*)&d);
            mpProjectPointOnLine(&a, &b, arg0, &t10, &e44);
            s = t10 + rad;
            if (s < 1.0f) {
                b.x = d.x * s + a.x;
                b.y = d.y * s + a.y;
                b.z = d.z * s + a.z;
            }
            s = t10 - rad;
            if (s > 0.0f) {
                a.x = d.x * s + a.x;
                a.y = d.y * s + a.y;
                a.z = d.z * s + a.z;
            }
            d.x = b.x - a.x;
            d.y = b.y - a.y;
            d.z = b.z - a.z;
            if (mpSolveSweptSphereVsEdge(&a, &d, arg0, vel, &t8, &tc, r2, r0, r1) &&
                0.0f <= tc && tc <= 1.0f) {
                mpUpdateBestSweptContact(arg0, vel, &a, &d, outT, outP, pos, t8, tc);
            } else if (mpSolveSweptSphereVsPoint(&a, arg0, vel, &t14, r2, r0, r1)) {
                mpUpdateBestSweptPointContact(arg0, vel, &a, outT, outP, pos, r0, t14);
            } else if (mpSolveSweptSphereVsPoint(&b, arg0, vel, &t14, r2, r0, r1)) {
                mpUpdateBestSweptPointContact(arg0, vel, &b, outT, outP, pos, r0, t14);
            }
        }
    }
    return 3.4028235e38f != *outT;
}

s32 mpzone_face_kind_flags[36] = {
    8, 8, 0, 0, 2, 2, 1, 0, 0, 8, 8, 0, 8, 2, 4, 0, 0, 0,
    0, 0, 0, 2, 0, 0, 0, 0, 1, 0, 2, 1, 1, 2, 1, 0, 1, 0,
};

static inline s32 ovl(GrCollZone* z, MpCollAabb* b) {
    f32 d;
    d = z->aabb.center.x - b->center.x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + (z->aabb.extents.x + b->extents.x)) {
        d = z->aabb.center.y - b->center.y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + (z->aabb.extents.y + b->extents.y)) {
            d = z->aabb.center.z - b->center.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + (z->aabb.extents.z + b->extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}

static inline s32 getFaceKind(GrCollZone* z) { return grGetKindCZK(z->face[0].kind); }
static void fn_mpzone_ScanOneZoneCandidate(Vec3* pos, Vec3* vel, Vec3* end, Vec3* dir, MpCollAabb* box, GrColl* c, s32 id, s32* ids,
                 s32* zoneResultNum, MpCollFaceContact* items, f32* ts, s32* zoneFaceResultNum, f32 r1, f32 r2, f32 len) {
    Vec3 hit;
    Vec3 tmp;
    f32 t;
    f32 dd;
    GrCollZone* z;
    s32 kind;
    s32 i;
    s32 j;
    s32 at;
    s32 n;
    f32 tv;
    MpCollFaceContact* it;

    z = &c->zone[id];
    kind = getFaceKind(z);
    if ((mpzone_face_kind_flags[kind] & 1) || !z->enabled) {
        return;
    }
    if (!ovl(z, box)) {
        return;
    }
    if (!(mpzone_face_kind_flags[kind] & 2)) {
        for (i = 0; i < 6; i++) {
            Vec3* nn = &c->zone[id].face[i].normal;
            Vec3 s;
            Vec3* vv;
            vv = c->zone[id].face[i].vtx[0];
            s.x = nn->x * r2;
            s.y = nn->y * r2;
            s.z = nn->z * r2;
            tmp.x = end->x - s.x;
            tmp.y = end->y - s.y;
            tmp.z = end->z - s.z;
            if (mpcollreport_SignedPlaneDistance(&tmp, vv, nn) > 0.0f) {
                break;
            }
        }
        if (i == 6) {
            if (*zoneResultNum >= MpCollResult_ZoneId_Max) {
                __assert("mpzone.c", 0x22B, "(*zoneResultNum) < MpCollResult_ZoneId_Max");
            }
            ids[*zoneResultNum] = id;
            (*zoneResultNum)++;
        }
    }
    if (!(mpzone_face_kind_flags[kind] & 4) && (len >= 1e-5f || r1 != r2)) {
        for (i = 0; i < 6; i++) {
            if (fn_mpzone_SolveSweptSphereGrzoneFace(pos, vel, dir, c, id, i, &t, &hit, r1, r2, len, &tmp, &dd)) {
                n = *zoneFaceResultNum;
                at = n;
                if (n >= MpCollResult_ZoneFaceId_Max) {
                    __assert("mpzone.c", 0x23E, "(*zoneFaceResultNum) < MpCollResult_ZoneFaceId_Max");
                }
                n = *zoneFaceResultNum;
                for (j = 0; j < n; j++) {
                    u32 info = c->zone[items[j].zoneId].face[items[j].face].kind;
                    if (kind == grGetKindCZK(info) &&
                        (s32)((info >> 25) & 7) == (s32)((c->zone[id].face[i].kind_lo >> 25) & 7) && t < ts[j]) {
                        at = j;
                        break;
                    }
                }
                for (j = n; j > at; j--) {
                    items[j] = items[j - 1];
                    ts[j] = ts[j - 1];
                }
                it = &items[at];
                it->zoneId = id;
                it->face = i;
                it->pos = hit;
                mpCalcContactOffset(pos, vel, t, &hit, &it->contact_ofs);
                ts[at] = t;
                (*zoneFaceResultNum)++;
            }
        }
    }
}

static inline s32 isOn(MpColl* o, s32 flags) {
    s32 r = 0;
    if ((flags & 2) && o->zone_enabled) {
        r = 1;
    }
    return r;
}

void mpzone_ScanSweptSphereZones(MpColl* o, GrColl* c, Vec3* pos, Vec3* vel, s32 flags, f32 r1, f32 r2)
{
    MpCollFaceContact items[20];
    s32 ids[20];
    f32 x50[20];
    MpCollAabb box;
    Vec3 end;
    Vec3 dir;
    s32 nIds;
    s32 nItems;
    MpCollContacts* result;
    LbKdtree* tree;
    LbKdColl* query;
    f32 len;
    s32 i;
    s32 n;
    f32 tv;
    s32 k;
    s32 id;

    mpCollGetSphere(o);
    query = mpcollKdColl;
    result = &o->contacts;
    tree = grGlobalP->tree;
    if (isOn(o, flags)) {
        nIds = 0;
        nItems = 0;
        len = PSVECMag(vel);
        if (len >= 1e-5f) {
            lbvector_NormalizeWithAxisFallback(vel, &dir);
        }
        end.x = pos->x + vel->x;
        end.y = pos->y + vel->y;
        end.z = pos->z + vel->z;
        mpresponse_BuildSweptSphereAabbCenterExtents(pos, &end, &box, r1, r2);
        for (i = 0; i < c->move_zone_num; i++) {
            fn_mpzone_ScanOneZoneCandidate(pos, vel, &end, &dir, &box, c, c->moveZone[i] - c->zone, ids, &nIds, items, x50, &nItems, r1, r2, len);
        }
        lbKdCollReset(query, tree);
        while ((id = lbKdCollGetNextObjId(query, tree, 1)) != -1) {
            fn_mpzone_ScanOneZoneCandidate(pos, vel, &end, &dir, &box, c, id, ids, &nIds, items, x50, &nItems, r1, r2, len);
        }
        for (i = 0; i < nIds; i++) {
            n = result->zoneResultNum;
            for (k = 0; k < n; k++) {
                if (result->zones[k] == ids[i]) {
                    break;
                }
            }
            if (k == n) {
                if (n >= MpCollResult_ZoneId_Max) {
                    OSReport("pos = %f, %f, %f, velocity = %f, %f, %f\n", pos->x, pos->y, pos->z, vel->x, vel->y, vel->z);
                    __assert("mpzone.c", 0x2C2, "result->zoneResultNum < MpCollResult_ZoneId_Max");
                }
                {
                    s32* t = &result->zones[result->zoneResultNum++];
                    *t = ids[i];
                }
            }
        }
        for (i = 0; i < nItems; i++) {
            if (result->zoneFaceResultNum >= MpCollResult_ZoneFaceId_Max) {
                __assert("mpzone.c", 0x2C8, "result->zoneFaceResultNum < MpCollResult_ZoneFaceId_Max");
            }
            result->faces[result->zoneFaceResultNum++] = items[i];
        }
    }
}
