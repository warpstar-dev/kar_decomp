#include "types.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grlib.h"
#include "game/sfxid.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/efrequest.h"
#include "game/plclearcheckerlib.h"
#include "game/vcdata.h"
#include "game/cpdata.h"
#include "game/rider.h"
#include "game/mplib.h"
#include "game/vecinline.h"
#include "msl/math_inline.h"
#include "game/grcoll.h"

void vcClearGroundContact(VcWork* p) {
    p->ground_contact = 0;
    p->floor_contact = 0;
}

void vcSetGroundContact(VcWork* p, s32 face, Vec3* v) {
    p->ground_contact = 1;
    p->cur_ground_tri = face;
    p->ground_pos = *v;
    grGetFaceNormal(face, &p->ground_normal);
    p->ground_material = grGetCollisionFaceMaterialId(face);
    p->ground_traction = grGetCollisionFaceTraction(face);
    p->ground_reflect = grGetCollisionFaceReflectFactor(face);
    p->ground_friction = grGetCollisionFaceFriction(face);
}

static inline MpCollFace* getUnderFace(VcWork* p) {
    return p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0];
}

s32 vcCheckInitialGround(VcWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, p->data->sphere->solo_size);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (vcGetUnderContactNum(p) != 0) {
        s32 q;
        Vec3 w;
        Vec3 v;
        q = mpCollFaceGetUnderId(vcGetUnderContactFace(p), 0);
        v = *mpCollFaceGetUnderPos(vcGetUnderContactFace(p), 0);
        vcSetGroundContact(p, q, &v);
        vcGetUnderContactOfs(p, &w);
        if (vcIsSlopeWithinLimits(p, &w) != 0) {
            return 1;
        }
    } else {
        p->ground_contact = 0;
        p->floor_contact = 0;
    }
    return 0;
}

void vcInitEnvSpheres(VcWork* p) {
    f32 t;
    VcSphereDesc* d = p->data->sphere;
    if (p->rider_gobj != NULL) {
        t = RiderGObj_GetEnvSphereRadius(p->rider_gobj);
    } else {
        t = d->solo_size;
    }
    mpInitSphere(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, &d->offset, 0, t, p->param.weight);
    mpSetSphereRoughCheckVectors(p->env_sphere, &d->rough_pos[0], &d->rough_pos[1], &d->rough_pos[2]);
    if (p->env_sphere2 != NULL) {
        mpInitSphere(p->env_sphere2, &p->pos, &p->base_forward, &p->base_up, &d->offset, 0, d->solo_size, 0.0f);
    }
}

void vcAllocEnvSpheres(VcWork* p) {
    p->env_sphere = mpAllocSphereHandle(p->gobj);
    if (p->data->sphere->has_sphere2 != 0) {
        p->env_sphere2 = mpAllocSphereHandle(p->gobj);
    }
    mpSetSphereZoneEnabled(p->env_sphere, 1);
    mpAllocSphereRoughCheck(p->env_sphere);
    mpSetSphereRailEnabled(p->env_sphere, 1);
    mpSetSphereBreakJointEnabled(p->env_sphere, 1);
}

void vcFreeEnvSpheres(VcWork* p) {
    mpFreeSphereHandle(p->env_sphere);
    if (p->env_sphere2 != NULL) {
        mpFreeSphereHandle(p->env_sphere2);
    }
}

s32 vcGetUnderContactNum(VcWork* p) {
    return p->env_sphere->contacts.report->bykind[MpCollKind_Under].n;
}

MpCollFace* vcGetUnderContactFace(VcWork* p) {
    return getUnderFace(p);
}

void vcGetUnderContactOfs(VcWork* p, Vec3* out) {
    *out = *mpCollFaceGetUnderContactOfs(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0);
}

/* the cone test of vcIsInSlopeCone: a plain static helper, compiled (and its pi / 1e-5f / 1.0f pooled) here,
 * inlined into vcIsInSlopeCone and dead-stripped by the linker */
static s32 inCone(Vec3* dir, Vec3* a, Vec3* b, f32 lo, f32 hi) {
    Vec3 v;
    f32 len;
    f32 s;
    f32 ang;
    f32 dot;
    lbvector_ProjectOntoPlane(a, b, &v);
    len = PSVECMag(&v);
    ang = 3.141592653589793 - lbvector_AngleBetween(a, b);
    if (len < 0.00001f) {
        if (ang < hi && ang < lo) {
            return 1;
        }
    } else {
        s = 1.0f / len;
        v.x *= s;
        v.y *= s;
        v.z *= s;
        dot = __fabs(dir->x * v.x + dir->y * v.y + dir->z * v.z);
        if (ang < dot * (hi - lo) + lo) {
            return 1;
        }
    }
    return 0;
}

s32 vcIsInSlopeCone(VcWork* p, Vec3* dir, Vec3* a, Vec3* b, f32 scale) {
    f32 lo = scale * (0.017453292f * p->param.slope_limit_roll);
    f32 hi = scale * (0.017453292f * p->param.slope_limit_pitch);
    return inCone(dir, a, b, lo, hi);
}

BOOL vcIsSlopeWithinLimits(VcWork* p, Vec3* v) {
    Vec3 b;
    Vec3 a;

    a = mpCollGetSegmentStart(p->env_sphere);
    b = mpCollGetSegmentEnd(p->env_sphere);
    return vcIsInSlopeCone(p, &a, &b, v, 1.0f);
}

static inline BOOL checkUnder(VcWork* p, Vec3* v) {
    Vec3 c;
    Vec3 a;
    Vec3 b;
    f32 lo;
    f32 hi;
    f32 len;
    f32 inv;
    f32 d;
    f32 one = 1.0f;

    a = mpCollGetSegmentStart(p->env_sphere);
    b = mpCollGetSegmentEnd(p->env_sphere);
    hi = one * (0.017453292f * p->param.slope_limit_roll);
    lo = one * (0.017453292f * p->param.slope_limit_pitch);
    lbvector_ProjectOntoPlane(&b, v, &c);
    len = PSVECMag(&c);
    d = 3.141592653589793 - lbvector_AngleBetween(&b, v);
    if (len < 0.00001f) {
        if (d < lo && d < hi) {
            return TRUE;
        }
    } else {
        inv = 1.0f / len;
        c.x *= inv;
        c.y *= inv;
        c.z *= inv;
        inv = fabs(a.x * c.x + a.y * c.y + a.z * c.z);
        if (d < inv * (lo - hi) + hi) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 vcCollideGround(VcWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, p->data->sphere->solo_size);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0) {
        s32 q;
        MpCollFace* info;
        MpCollFace* info2;
        Vec3 w;
        Vec3 v;
        info = getUnderFace(p);
        if (!(info->coll_info & GrCFK_Under)) {
            __assert("mplib.h", 0x94, "cgf_all->coll_info & GrCFK_Under");
        }
        q = info->list[MpCollKind_Under].hits->id;
        info2 = p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0];
        v = *mpCollFaceGetUnderPos(info2, 0);
        vcSetGroundContact(p, q, &v);
        {
            MpCollFace* info3 = getUnderFace(p);
            w = *mpCollFaceGetUnderContactOfs(info3, 0);
        }
        if (checkUnder(p, &w) != 0) {
            return 1;
        }
    } else {
        p->ground_contact = 0;
        p->floor_contact = 0;
    }
    return 0;
}

s32 vcWheelCollideGround(VcWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, p->data->sphere->solo_size);
    p->env_vel = mpCollGetVel(p->env_sphere);
    fn_mpRunTwoPassCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0) {
        s32 q;
        MpCollFace* info;
        MpCollFace* info2;
        Vec3 w;
        Vec3 v;
        info = getUnderFace(p);
        if (!(info->coll_info & GrCFK_Under)) {
            __assert("mplib.h", 0x94, "cgf_all->coll_info & GrCFK_Under");
        }
        q = info->list[MpCollKind_Under].hits->id;
        info2 = p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0];
        v = *mpCollFaceGetUnderPos(info2, 0);
        vcSetGroundContact(p, q, &v);
        {
            MpCollFace* info3 = getUnderFace(p);
            w = *mpCollFaceGetUnderContactOfs(info3, 0);
        }
        if (checkUnder(p, &w) != 0) {
            return 1;
        }
    } else {
        p->ground_contact = 0;
        p->floor_contact = 0;
    }
    return 0;
}

s32 vcRunGroundCollision(VcWork* p) {
    return vcCollideGround(p);
}

s32 fn_vcWheelRunGroundCollision(VcWork* p) {
    return vcWheelCollideGround(p);
}

void vcGroundEnvColl(VcWork* p) {
    f32 x, y, z;
    if (vcRunGroundCollision(p) != 0) {
        p->floor_contact = 1;
    }
    x = p->pos.x - p->prev_pos.x;
    y = p->pos.y - p->prev_pos.y;
    z = p->pos.z - p->prev_pos.z;
    p->move_delta.x = x - p->ground_push.push.x;
    p->move_delta.y = y - p->ground_push.push.y;
    p->move_delta.z = z - p->ground_push.push.z;
    p->move_delta.x -= p->conveyor_push.push.x;
    p->move_delta.y -= p->conveyor_push.push.y;
    p->move_delta.z -= p->conveyor_push.push.z;
    vcUpdateCheerZone(p);
}

void vcWheelGroundEnvCollBase(VcWork* p) {
    f32 x, y, z;
    if (fn_vcWheelRunGroundCollision(p) != 0) {
        p->floor_contact = 1;
    }
    x = p->pos.x - p->prev_pos.x;
    y = p->pos.y - p->prev_pos.y;
    z = p->pos.z - p->prev_pos.z;
    p->move_delta.x = x - p->ground_push.push.x;
    p->move_delta.y = y - p->ground_push.push.y;
    p->move_delta.z = z - p->ground_push.push.z;
    p->move_delta.x -= p->conveyor_push.push.x;
    p->move_delta.y -= p->conveyor_push.push.y;
    p->move_delta.z -= p->conveyor_push.push.z;
}

s32 vcCollideAir(VcWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, p->data->sphere->solo_size);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0) {
        s32 q;
        MpCollFace* info;
        MpCollFace* info2;
        Vec3 w;
        Vec3 v;
        info = getUnderFace(p);
        if (!(info->coll_info & GrCFK_Under)) {
            __assert("mplib.h", 0x94, "cgf_all->coll_info & GrCFK_Under");
        }
        q = info->list[MpCollKind_Under].hits->id;
        info2 = p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0];
        v = *mpCollFaceGetUnderPos(info2, 0);
        vcSetGroundContact(p, q, &v);
        {
            MpCollFace* info3 = getUnderFace(p);
            w = *mpCollFaceGetUnderContactOfs(info3, 0);
        }
        if (checkUnder(p, &w) != 0) {
            return 1;
        }
    } else {
        p->ground_contact = 0;
        p->floor_contact = 0;
    }
    return 0;
}

s32 fn_vcRunAirCollision(VcWork* p) {
    return vcCollideAir(p);
}

void vcAirEnvColl(VcWork* p) {
    if (fn_vcRunAirCollision(p) != 0) {
        p->floor_contact = 1;
    }
    p->move_delta.x = p->pos.x - p->prev_pos.x;
    p->move_delta.y = p->pos.y - p->prev_pos.y;
    p->move_delta.z = p->pos.z - p->prev_pos.z;
}

BOOL vcProbeRideHeight(VcWork* p, Vec3* off, f32* outf, Vec3* outv) {
    Vec3 v;
    Vec3 s;
    Vec3 b;
    Vec3 a;
    Vec3 tmp;
    s32 n;
    MpCollReport* in;
    MpCollFace* info;
    f32 f;
    mpSetSpherePos(p->env_sphere2, &p->prev_pos, &p->forward, &p->up);
    vecScale(&s, &p->up, p->lift_offset);
    vecAdd(&v, &p->pos, &s);
    mpUpdateSweptSphereSegment(p->env_sphere2, &v, &p->forward, &p->up, 0, 0.0f, -1.0f);
    mpRunDefaultCollisionResponse(p->env_sphere2);
    mpGetSphereOwnerPos(p->env_sphere2, off);
    in = p->env_sphere2->contacts.report;
    n = in->bykind[MpCollKind_Under].n;
    if (n != 0) {
        n--;
        info = in->bykind[MpCollKind_Under].face[n];
        a = *mpCollFaceGetUnderPos(info, 0);
        grGetFaceNormal(mpCollFaceGetUnderId(info, 0), &b);
        f = lbvector_ProjectOntoPlaneAtPoint(&a, &b, &v, &tmp);
        if (f < 0.0f) {
            *outf = -f;
            *outv = b;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL vcProbeUnderContact(VcWork* p, Vec3* off) {
    Vec3 v;
    Vec3 s;
    mpSetSpherePos(p->env_sphere2, &p->prev_pos, &p->forward, &p->up);
    vecScale(&s, &p->up, p->lift_offset);
    vecAdd(&v, &p->pos, &s);
    mpUpdateSweptSphereSegment(p->env_sphere2, &v, &p->forward, &p->up, 0, 0.0f, -1.0f);
    fn_mpRunTwoPassCollisionResponse(p->env_sphere2);
    mpGetSphereOwnerPos(p->env_sphere2, off);
    if (p->env_sphere2->contacts.report->bykind[MpCollKind_Under].n != 0) return TRUE; return FALSE;
}

s32 vcGetWallContactNum(VcWork* p) {
    p->wall_idx = 0;
    return p->env_sphere->contacts.report->bykind[MpCollKind_Wall].n;
}

s32 vcGetWallContactFaceId(VcWork* p) {
    return mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0);
}

void vcGetWallContactPos(VcWork* p, Vec3* out) {
    *out = *mpCollFaceGetWallPos(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0);
}

/* mplib.h top-contact accessor: its assert string takes the pool slot after GrCFK_Wall (plain static helper) */
static MpCollFaceHit* getE2(VcWork* p, s32 line) {
    MpCollFace* info = p->env_sphere->contacts.report->bykind[MpCollKind_Top].face[0];
    if (!(info->coll_info & GrCFK_Top)) {
        __assert("mplib.h", line, "cgf_all->coll_info & GrCFK_Top");
    }
    return info->list[MpCollKind_Top].hits;
}

static inline s32 entryGet_w1(MpColl* m, s32 i) { return mpCollGetRoughChkFaceId(m, i); }

static inline void body(VcWork* p) {
    f32 sumA;
    f32 sumB;
    f32 f;
    s32 i;
    s32 found;
    s32 e;
    Vec3 v;
    Vec3 w;
    s32 r;

    sumA = 0.0f;
    sumB = sumA;
    r = 0; found = 0;
    for (i = 0; i < 3; i++) {
        if (mpCollIsRoughChkHit(p->env_sphere, i)) {
            e = entryGet_w1(p->env_sphere, i);
            if (p->ground_contact) {
                f = grGetRoughScaleGround(e);
            } else {
                f = grGetRoughScaleAir(e);
            }
            r = grGetRoughGroundType(e);
            grGetRoughNormal(e, &v);
            sumA += f;
            found = 1;
            sumB += 1.0f;
        } else {
            sumA += 1.0f;
        }
    }
    p->rough_ratio = sumB / 3.0f;
    p->rough_scale = sumA / 3.0f;
    p->rough_material = r;
    w = v;
    if (found) {
        vcAddSurfaceEffectDist(p, p->rough_material, &w, p->rough_scale * stc_vcCommonParam->rough_ef_dist_scale);
    }
}

void vcUpdateRough(VcWork* p) { body(p); }

void vcUpdateCoursePos(VcWork* p) {
    CoursePos b;
    Vec3 a;
    if (p->wait_stop) {
        return;
    }
    if (grIsCourse() == 0) {
        return;
    }
    p->prev_course_pos = p->course_pos;
    vcGetEnvSpherePos(p, &a);
    if (grFindCoursePosition(&a, &b) != 0) {
        p->course_pos = b;
        if (p->off_course) {
            p->prev_course_pos = p->course_pos;
            p->off_course = 0;
        }
    } else {
        if (!p->off_course) {
            p->last_course_pos = p->prev_course_pos;
            p->off_course = 1;
        }
    }
}

void vcInitCoursePos(VcWork* p) {
    Vec3 pos;
    CoursePos h;

    p->course_pos.id = -1;
    p->course_pos.rate = 0.0f;
    p->course_pos.t = 0.0f;
    p->off_course = 0;
    if (!p->wait_stop && grIsCourse() != 0) {
        p->prev_course_pos = p->course_pos;
        vcGetEnvSpherePos(p, &pos);
        if (grFindCoursePosition(&pos, &h) != 0) {
            p->course_pos = h;
            if (p->off_course) {
                p->prev_course_pos = p->course_pos;
                p->off_course = 0;
            }
        } else if (!p->off_course) {
            p->last_course_pos = p->prev_course_pos;
            p->off_course = 1;
        }
    }
    p->prev_course_pos = p->course_pos;
}

void vcUpdateFloorSwitchZone(VcWork* p) {
    s32 v;
    if (p->ground_contact && (v = mpGetFloorSwitchZone(p->env_sphere), grIsInvalidZone(v) == 0)) {
        if (v != p->floor_switch_zone) {
            fn_grTriggerFloorSwitch(p->gobj, v);
            p->floor_switch_zone = v;
            vcSetPanelHitlag(p);
        }
    } else {
        p->floor_switch_zone = -1;
    }
}

void vcUpdateSwitchZone(VcWork* p) {
    s32 v = mpGetSwitchZone(p->env_sphere);
    if (grIsInvalidZone(v) == 0) {
        if (v != p->switch_zone) {
            p->switch_zone = v;
            fn_grTriggerSwitch(p->gobj, v);
        }
    } else {
        p->switch_zone = -1;
    }
}

s32 vcGetRangeZoneId(VcWork* p) {
    return mpGetRangeZoneId(p->env_sphere);
}

void vcGondolaEnvColl(VcWork* p) {
    p->ground_contact = 0;
    p->floor_contact = 0;
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, -1.0f);
    fn_mpRunZoneOnlyCollisionResponse(p->env_sphere);
    p->move_delta.x = p->pos.x - p->prev_pos.x;
    p->move_delta.y = p->pos.y - p->prev_pos.y;
    p->move_delta.z = p->pos.z - p->prev_pos.z;
}

void vcAttachedEnvColl(VcWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, -1.0f);
    mpRunPassThroughCollisionResponse(p->env_sphere);
    p->move_delta.x = p->pos.x - p->prev_pos.x;
    p->move_delta.y = p->pos.y - p->prev_pos.y;
    p->move_delta.z = p->pos.z - p->prev_pos.z;
}

void vcRailEnvColl(VcWork* p) {
    Vec3 v;
    f32 a, b, c;
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, -1.0f);
    fn_mpRunZoneOnlyCollisionResponse(p->env_sphere);
    grGetRailMoveDelta(p->mv.rail.rail_id, &v, p->mv.rail.param);
    a = p->pos.x - p->prev_pos.x;
    b = p->pos.y - p->prev_pos.y;
    c = p->pos.z - p->prev_pos.z;
    p->move_delta.x = a - v.x;
    p->move_delta.y = b - v.y;
    p->move_delta.z = c - v.z;
}

void vcSetRailGroundContact(VcWork* p) {
    Vec3 v;
    p->ground_contact = 1;
    p->cur_ground_tri = -1;
    grGetRailPoint(p->mv.rail.rail_id, p->mv.rail.param, &p->ground_pos, &v, &p->ground_normal);
    p->ground_material = grGetRailGroundType(p->mv.rail.rail_id, p->mv.rail.param);
    p->ground_traction = grGetRailTraction(p->mv.rail.rail_id, p->mv.rail.param);
    p->ground_reflect = grGetRailReflect(p->mv.rail.rail_id, p->mv.rail.param);
    p->ground_friction = grGetRailFriction(p->mv.rail.rail_id, p->mv.rail.param);
}

void vcApplyBreakSpeedLoss(VcWork* p) {
    MpColl* m;
    f32 r;
    f32 len;
    f32 s;
    if (p->wait_stop) {
        return;
    }
    m = p->env_sphere;
    if (!m->var_broke_yaku) {
        return;
    }
    r = m->break_speed_loss;
    len = PSVECMag(&p->vel);
    if (len >= 0.00001f) {
        if (r > len) {
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
        } else {
            vecScaleBy(&p->vel, (len - r) / len);
        }
        vcRequestQuakeEffect(p, 1);
        plIncrementYakuBreakNumTotal(vcGetRiderPly(p));
    }
}

f32 vcGetEnvSphereRadius(VcWork* p) {
    MpColl* m = p->env_sphere;
    return mpCollGetRadius(m);
}

void vcGetEnvSpherePos(VcWork* p, Vec3* out) {
    MpColl* m = p->env_sphere;
    mpCollGetPos(m, out);
}

s32 vcIsAdhereFace(VcWork* a, s32 b) {
    return fn_grIsAdhereFace(b);
}

void vcUpdateCheerZone(VcWork* p) {
    cpCheerUpdateZone(vcGetRiderPly(p), p->probe_tri);
}

s32 fn_vcIsAirWallFace(VcWork* a, s32 b) {
    return grIsAirWallFace(b);
}

s32 fn_vcIsNoStuckFace(VcWork* a, s32 b) {
    return fn_grIsNoStuckFace(b);
}

void vcUpdateWallPush(VcWork* o)
{
  f32 mag;
  f32 step;
  f32 rest;
  f32 d;
  f32 tx;
  f32 ty;
  f32 tz;
  if (o->wall_push_frames != 0)
  {
    mag = PSVECMag(&o->wall_push);
    step = mag / o->wall_push_frames;
    o->wall_push_frames--;
    rest = mag - step;
    if ((o->wall_push_frames == 0) || (mag < 0.00001f))
    {
      if (o->var_wall_push_stop_vel)
      {
        d = ((o->vel.x * o->wall_normal.x) + (o->vel.y * o->wall_normal.y)) + (o->vel.z * o->wall_normal.z);
        d = -d;
        tx = o->wall_normal.x * d;
        ty = o->wall_normal.y * d;
        tz = o->wall_normal.z * d;
        o->vel.x = o->vel.x + tx;
        o->vel.y += ty;
        o->vel.z += tz;
      }
      o->wall_push.x = (o->wall_push.y = (o->wall_push.z = 0.0f));
    }
    else
    {
      f32 sc = rest / mag;
      o->wall_push.x *= sc;
      o->wall_push.y *= sc;
      o->wall_push.z *= sc;
    }
  }
}

void vcAlignToGroundNormal(VcWork* o)
{
    Vec3 n = o->ground_normal;
    f32 m;

    if (1.0 - fabs(vlInner(&o->forward, &n)) > 0.00001f) {
        vcSetOrientation(o, &o->forward, &n);
    }
    m = PSVECMag(&o->vel);
    if (m > 0.00001f) {
        Vec3 t;
        f32 tm;
        lbvector_ProjectOntoPlane(&n, &o->vel, &t);
        tm = PSVECMag(&t);
        if (tm > 0.00001f) {
            f32 s = m / tm;
            f32 d;
            t.x *= s;
            t.y *= s;
            t.z *= s;
            d = o->forward.x * t.x + o->forward.y * t.y + o->forward.z * t.z;
            if (d < 0.0f) {
                d = -d;
                o->vel.x = o->forward.x * d + t.x;
                o->vel.y = o->forward.y * d + t.y;
                o->vel.z = o->forward.z * d + t.z;
            } else {
                o->vel = t;
            }
        } else {
            o->vel.x = o->vel.y = o->vel.z = 0.0f;
        }
    }
}

void vcAlignToGroundKeepSpeed(VcWork* p) {
    Vec3 v;
    Vec3 o;
    f32 len;
    f32 l2;
    f32 s;
    v = p->ground_normal;
    if (1.0 - fabs(vlInner(&p->forward, &v)) > 0.00001f) {
        vcSetOrientation(p, &p->forward, &v);
    }
    len = PSVECMag(&p->vel);
    if (len > 0.00001f) {
        lbvector_ProjectOntoPlane(&v, &p->vel, &o);
        l2 = PSVECMag(&o);
        if (l2 > 0.00001f) {
            s = len / l2;
            p->vel.x = o.x * s;
            p->vel.y = o.y * s;
            p->vel.z = o.z * s;
        } else {
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
        }
    }
}

void vcProjectVelOntoGround(VcWork* p) {
    Vec3 o;
    Vec3 v;
    f32 one = 1.0f;
    v = p->vel;
    if (PSVECMag(&v) > 0.00001f) {
        lbvector_ProjectOntoPlane(&p->ground_normal, &v, &o);
        p->vel.x = o.x * one;
        p->vel.y = o.y * one;
        p->vel.z = o.z * one;
    }
}

void vcBounceOffGround(VcWork* p, f32 f) {
    Vec3 v;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    f32 len;
    f32 l2;
    v = p->vel;
    len = PSVECMag(&v);
    if (len > 0.00001f) {
        a = p->ground_normal;
        PSVECReflect(&v, &a, &b);
        vecScaleBy(&b, len);
        lbvector_ProjectOntoPlane(&a, &b, &c);
        vecSub(&d, &b, &c);
        l2 = PSVECMag(&d);
        if (l2 > 0.00001f) {
            vecScaleBy(&d, f / l2);
            vecAdd(&p->vel, &d, &c);
        } else {
            p->vel = c;
        }
    }
}

s32 vcUpdateProbeHit(VcWork* p, Vec3* dir, f32 f) {
    Vec3 pos;
    Vec3 b;
    Vec3 a;
    Vec3 t;
    s32 id;

    mpCollGetPos(p->env_sphere, &pos);
    t.x = dir->x * -f;
    t.y = dir->y * -f;
    t.z = dir->z * -f;
    t.x = t.x + pos.x;
    t.y = t.y + pos.y;
    t.z = t.z + pos.z;
    id = grCastSphereGround(&pos, &t, &a, &b, mpCollGetRadius(p->env_sphere));
    if (grIsFaceIdInvalid(id) == 0) {
        p->probe_tri = id;
        p->probe_pos = a;
        p->probe_center = b;
        return 1;
    }
    p->probe_tri = -1;
    return 0;
}

s32 vcProbeGround(VcWork* p, f32 f) {
    Vec3 pos;
    Vec3 b;
    Vec3 a;
    Vec3 t;
    s32 id;

    mpCollGetPos(p->env_sphere, &pos);
    t.x = p->up.x * -f;
    t.y = p->up.y * -f;
    t.z = p->up.z * -f;
    t.x = t.x + pos.x;
    t.y = t.y + pos.y;
    t.z = t.z + pos.z;
    id = grCastSphereGround(&pos, &t, &a, &b, mpCollGetRadius(p->env_sphere));
    if (grIsFaceIdInvalid(id) == 0) {
        p->probe_tri = id;
        p->probe_pos = a;
        p->probe_center = b;
        return 1;
    }
    p->probe_tri = -1;
    return 0;
}

s32 vcGetProbeNormal(VcWork* p, Vec3* nrm) {
    s32 h = p->probe_tri;
    if (h != -1) {
        grGetFaceNormal(h, nrm);
        return 1;
    }
    return 0;
}

static inline f32 lerp(f32 a, f32 b, f32 t)
{
    return (b - a) * t + a;
}

s32 vcIsLandableSlope(VcWork* o, f32 f)
{
    MpCollFace* h = o->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0];
    Vec3 pos;
    Vec3 b;
    Vec3 a;
    Vec3 d;
    f32 lo;
    f32 hi;
    f32 len;
    f32 t;
    s32 r;

    pos = *mpCollFaceGetUnderContactOfs(h, 0);
    a = mpCollGetSegmentStart(o->env_sphere);
    b = mpCollGetSegmentEnd(o->env_sphere);
    hi = f * (0.017453292f * o->param.slope_limit_roll);
    lo = f * (0.017453292f * o->param.slope_limit_pitch);
    lbvector_ProjectOntoPlane(&b, &pos, &d);
    len = PSVECMag(&d);
    t = 3.141592653589793 - lbvector_AngleBetween(&b, &pos);
    if (len < 0.00001f) {
        if (t < lo && t < hi) {
            r = 1;
            goto done;
        }
    } else {
        f32 k = 1.0f / len;
        d.x *= k;
        d.y *= k;
        d.z *= k;
        if (t < lerp(hi, lo, (f32)__fabs(vlInner(&a, &d)))) {
            r = 1;
            goto done;
        }
    }
    r = 0;
done:
    return r != 0;
}

void vcResetProbe(VcWork* p) {
    p->probe_tri = p->cur_ground_tri;
    p->probe_pos = p->ground_pos;
    p->probe_center = p->pos;
}

f32 vcUpdateDashZone(VcWork* p) {
    s32 id;
    s32 mode;
    f32 s;
    f32 f;
    Vec3 n;
    Vec3 t;

    mode = 0;
    id = mpGetDashGateZone(p->env_sphere);
    if (grIsInvalidZone(id) != 0) {
        if (p->ground_contact) {
            id = mpGetDashZone(p->env_sphere);
            if (grIsInvalidZone(id) == 0) {
                mode = 2;
            }
        }
    } else {
        mode = 1;
    }
    if (mode != 0) {
        s = 0.0f;
        if (id != p->dash_zone_id) {
            if (mode == 1) {
                grQueryDashZone(id, &p->dash_dir, &p->dash_amount, &s, &p->dash_frame);
                mpPlayDashZoneFgm(p->env_sphere, id);
                plRecordDashZone(vcGetRiderPly(p), id);
                if (grIsDashRingZone(id) == 1) {
                    s32 ply = vcGetRiderPly(p);
                    if (ply != 5) {
                        cpCheerDashRing(ply);
                    }
                }
                plRecordLift(vcGetRiderPly(p), id);
            } else {
                grGetDashZoneParam(id, &p->dash_dir, &p->dash_amount, &s, &p->dash_frame);
                vcSetPanelHitlag(p);
                vcPlaySFX(p, SFX_stg_dashyuka, 1.0f);
                f = 1.0f;
                efRequest(((void*)p->gobj), EfKind_Paneleffect, p->ef_group[0], 0xD5, p->joints[0].jobj, &f);
                plIncrementDashPanelNum(vcGetRiderPly(p));
                plRecordLift(vcGetRiderPly(p), id);
            }
            if (0.0f == p->dash_dir.x && 0.0f == p->dash_dir.y &&
                0.0f == p->dash_dir.z) {
                n = p->forward;
            } else {
                n = p->dash_dir;
            }
            vecScale(&t, &n, s);
            p->vel.x = t.x + p->vel.x;
            p->vel.y = t.y + p->vel.y;
            p->vel.z = t.z + p->vel.z;
            p->dash_zone_id = id;
        }
        return s;
    }
    p->dash_zone_id = -1;
    return 0.0f;
}

s32 vcIsGroundOverhead(VcWork* p) {
    return p->gravity_dir.x * p->ground_normal.x + p->gravity_dir.y * p->ground_normal.y + p->gravity_dir.z * p->ground_normal.z > 0.0f;
}

static inline void vaddscale(Vec3* d, Vec3* a, f32 k) {
    Vec3 s;
    s.x = a->x * k;
    s.y = a->y * k;
    s.z = a->z * k;
    d->x += s.x;
    d->y += s.y;
    d->z += s.z;
}

static inline void hitWallEffects(VcWork* p, f32 impact)
{
    if (!p->prev_wall_hit) {
        if (impact >= stc_vcCommonParam->wall_colanim_speed) {
            vcStartRumble(p, 0, 0);
            vcApplyColAnim(p, 0x15, 0);
        }
        if (impact >= stc_vcCommonParam->wall_effect_speed) {
            vcRequestQuakeEffect(p, 0);
        }
        vcPlayImpactSFX(p, vcSoundKindParam[p->kind].oneshot, impact);
    }
    p->wall_hit = 1;
}

static inline void loseSpeedOnWall(VcWork* p)
{
    f32 loss = p->param.wall_speed_loss;

    if (grIsNoSpeedLossFace(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0)) == 0) {
        vcReduceSpeed(p, loss);
    }
}

static inline void scaleVec(Vec3* v, f32 s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

static inline void scaleTo(Vec3* out, Vec3* v, f32 s)
{
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

static inline void pushOffWall(VcWork* p, Vec3* n, f32 f, f32 zero)
{
    f32 k = f + grGetCollisionFaceForcedReflectFactor(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0));

    if (k != zero) {
        vaddscale(&p->vel, n, k);
    }
}

void vcUpdateWallTurn(VcWork* p, f32 f) {
    Vec3 vel;
    Vec3 n;
    Vec3 t;
    f32 speed;
    f32 len;
    f32 inv;
    f32 ang;
    f32 v;
    f32 dot;
    f32 k;
    f32 zero = 0.0f;

    vel = p->vel;
    speed = PSVECMag(&vel);
    if (speed > 0.00001f) {
        grGetFaceNormal(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0), &n);
        lbvector_ProjectOntoPlane(&p->gravity_dir, &n, &n);
        len = PSVECMag(&n);
        if (len < 0.00001f) {
            lbvector_GetNonParallel(&p->gravity_dir, &n);
        } else {
            inv = 1.0f / len;
            scaleVec(&n, inv);
        }
        dot = -vlInner(&vel, &n);
        if (speed > stc_vcCommonParam->wall_turn_min_speed) {
            lbvector_ProjectOntoPlane(&p->up, &n, &t);
            len = PSVECMag(&t);
            if (len >= 0.00001f) {
                inv = 1.0f / len;
                scaleVec(&t, inv);
                ang = lbvector_AngleBetweenUnit(&p->forward, &t) - 1.5707963267948966;
                if (ang > 0.0f &&
                    ang < 0.017453292f * stc_vcCommonParam->wall_turn_max_angle) {
                    if (p->side.x * t.x + p->side.y * t.y + p->side.z * t.z < 0.0f) {
                        ang = -ang;
                    }
                    p->wall_turn = ang;
                }
            }
        }
        lbvector_ProjectOntoPlane(&n, &vel, &p->vel);
        loseSpeedOnWall(p);
        pushOffWall(p, &n, f, zero);
        hitWallEffects(p, dot);
    }
}

void vcCalcWallTurnDir(VcWork* p, Vec3* a, Vec3* b, s32 flag1, s32 flag2, Vec3* out, f32 f) {
    Vec3 t;
    Vec3 hit;
    Vec3 pos;
    Vec3 n;
    Vec3 c;
    Vec3 e;
    Vec3 d;
    f32 len;
    f32 inv;
    f32 ang;

    lbvector_ProjectOntoPlane(&p->up, a, &t);
    len = PSVECMag(&t);
    if (len >= 0.00001f) {
        inv = 1.0f / len;
        t.x *= inv;
        t.y *= inv;
        t.z *= inv;
        if (vlInner(&p->base_forward, &t) < 0.0f) {
            pos = *mpCollFaceGetWallPos(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0);
            if (vcGetCourseDirAndPos(p, &pos, &c, &hit) != 0) {
                if ((f32)fabs(lbvector_ProjectOntoPlane(a, &c, &n)) >= 0.94f) {
                    d.x = hit.x - pos.x;
                    d.y = hit.y - pos.y;
                    d.z = hit.z - pos.z;
                    lbvector_ProjectOntoPlane(a, &d, &n);
                    len = PSVECMag(&n);
                } else {
                    len = PSVECMag(&n);
                }
                inv = 1.0f / len;
                n.x *= inv;
                n.y *= inv;
                n.z *= inv;
                lbvector_ProjectOntoPlane(&p->gravity_dir, b, &e);
                len = PSVECMag(&e);
                if (len < 0.00001f) {
                    e = p->base_forward;
                } else {
                    inv = 1.0f / len;
                    e.x *= inv;
                    e.y *= inv;
                    e.z *= inv;
                }
                if (lbvector_AngleBetweenUnit(&n, &e) >= 0.017453292f * stc_vcCommonParam->wall_turn_flip_angle) {
                    n.x = -n.x;
                    n.y = -n.y;
                    n.z = -n.z;
                }
                lbvector_ProjectOntoPlane(&p->up, &n, out);
                if (flag1 == 0 || f > stc_vcCommonParam->wall_turn_min_speed) {
                    len = PSVECMag(out);
                    if (len >= 0.00001f) {
                        vecScaleBy(out, 1.0f / len);
                        ang = lbvector_AngleBetweenUnit(out, &p->base_forward);
                        if (vlInner(&p->base_side, out) < 0.0f) {
                            ang = -ang;
                        }
                        if (flag2 != 0) {
                            if (ang < 0.0f && p->stick_down_frames > stc_vcCommonParam->wall_turn_hold_frames) {
                                return;
                            }
                            if (ang > 0.0f && p->stick_up_frames > stc_vcCommonParam->wall_turn_hold_frames) {
                                return;
                            }
                        }
                        p->wall_turn = ang;
                    }
                }
            }
        }
    }
}

void vcBounceOffWallOnCourse(VcWork* p, f32 f) {
    Vec3 vel;
    Vec3 n;
    Vec3 o;
    f32 speed;
    f32 len;
    f32 inv;
    f32 v;
    f32 dot;
    f32 k;
    s32 id;
    f32 zero = 0.0f;

    vel = p->vel;
    speed = PSVECMag(&vel);
    if (speed > 0.00001f) {
        id = mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0);
        grGetFaceNormal(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0), &n);
        lbvector_ProjectOntoPlane(&p->gravity_dir, &n, &n);
        len = PSVECMag(&n);
        if (len < 0.00001f) {
            lbvector_GetNonParallel(&p->gravity_dir, &n);
        } else {
            inv = 1.0f / len;
            scaleVec(&n, inv);
        }
        dot = -vlInner(&vel, &n);
        o.x = o.y = o.z = 0.0f;
        if (fn_grIsNoBounceFace(id) == 0) {
            vcCalcWallTurnDir(p, &n, &vel, 1, 1, &o, speed);
        }
        if (fn_grIsWallLaunchFace(id) != 0) {
            if (o.x != zero || o.y != zero ||
                o.z != zero) {
                scaleTo(&p->vel, &o, speed);
            }
            loseSpeedOnWall(p);
            p->wall_turn = 0.0f;
            p->var_wall_launched = 1;
            return;
        }
        lbvector_ProjectOntoPlane(&n, &vel, &p->vel);
        loseSpeedOnWall(p);
        pushOffWall(p, &n, f, zero);
        hitWallEffects(p, dot);
    }
}

void vcHitWall(VcWork* p, f32 f) {
    if (vcIsOnCourse(p) != 0) {
        vcBounceOffWallOnCourse(p, f);
    } else {
        vcUpdateWallTurn(p, f);
    }
    if (p->rider_gobj != NULL) {
        plSetGotWallStuck(vcGetRiderPly(p));
    }
}

void vcCheckWallHit(VcWork* p) {
    p->wall_idx = 0;
    if (p->env_sphere->contacts.report->bykind[MpCollKind_Wall].n != 0) {
        vcHitWall(p, p->wall_reflect);
    }
}

static inline BOOL checkWall(VcWork* p) {
    s32 n = p->env_sphere->contacts.report->bykind[MpCollKind_Wall].n;
    s32 i;
    Vec3 v;
    for (i = 0; i < n; i++) {
        MpCollFace* cgf_all = p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[i];
        if (mpCollFaceGetWallDepth(cgf_all, 0) == 0) {
            p->wall_idx = i;
            return TRUE;
        }
        grGetFaceNormal(mpCollFaceGetWallId(cgf_all, 0), &v);
        if (v.x * p->env_vel.x + v.y * p->env_vel.y + v.z * p->env_vel.z < 0.0f) {
            p->wall_idx = i;
            return TRUE;
        }
    }
    return FALSE;
}

void vcCheckNewWallHit(VcWork* p) {
    if (checkWall(p)) {
        vcHitWall(p, p->wall_reflect);
    }
}

s32 vcBounceOffWallInAir(VcWork* p, f32 f) {
    Vec3 vel;
    Vec3 n;
    Vec3 proj;
    Vec3 cv;
    Vec3 out;
    Vec3 d;
    Vec3 t8;
    Vec3 sc;
    f32 speed;
    f32 len;
    f32 inv;
    f32 dot;
    f32 k;
    f32 r;
    s32 flag;
    s32 mode;
    f32 zero = 0.0f;

    p->wall_idx = 0;
    if (p->env_sphere->contacts.report->bykind[MpCollKind_Wall].n != 0) {
    vel = p->vel;
    speed = PSVECMag(&vel);
    if (speed > 0.00001f) {
        grGetFaceNormal(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0), &n);
        lbvector_ProjectOntoPlane(&p->gravity_dir, &n, &n);
        len = PSVECMag(&n);
        if (len < 0.00001f) {
            lbvector_GetNonParallel(&p->gravity_dir, &n);
        } else {
            inv = 1.0f / len;
            n.x *= inv;
            n.y *= inv;
            n.z *= inv;
        }
        dot = -vlInner(&vel, &n);
        sc.x = n.x * dot;
        sc.y = n.y * dot;
        sc.z = n.z * dot;
        proj.x = p->vel.x + sc.x;
        proj.y = p->vel.y + sc.y;
        proj.z = p->vel.z + sc.z;
        if (grIsAirWallFace(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0)) && dot > stc_vcCommonParam->wall_push_min_speed) {
            flag = 1;
        } else {
            flag = 0;
        }
        if (flag) {
            mode = 0;
            d.x = vel.x - proj.x;
            d.y = vel.y - proj.y;
            d.z = vel.z - proj.z;
            lbvector_ClampLength(&d, stc_vcCommonParam->wall_push_max);
            if (p->wall_push_frames == 0) {
                mode = 1;
                p->wall_push = d;
                p->wall_push_frames = stc_vcCommonParam->wall_push_frames;
            } else {
                r = stc_vcCommonParam->wall_push_blend * ((f32)p->wall_push_frames / (f32)stc_vcCommonParam->wall_push_frames);
                p->wall_push.x = d.x * r + p->wall_push.x;
                p->wall_push.y = d.y * r + p->wall_push.y;
                p->wall_push.z = d.z * r + p->wall_push.z;
            }
            p->var_wall_push_stop_vel = 1;
            p->wall_normal = n;
            mode = mode ? 1 : 2;
        } else {
            p->var_wall_push_stop_vel = 0;
            mode = 0;
        }
        if (mode != 0) {
            vcReduceSpeed(p, p->param.wall_push_speed_loss);
            if (mode == 1) {
                vcCalcWallTurnDir(p, &n, &vel, 0, 0, &out, speed);
                cv = *mpCollFaceGetWallPos(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0);
                if (dot >= stc_vcCommonParam->wall_push_effect_speed) {
                    vcStartRumble(p, 0, 0);
                    vcApplyColAnim(p, 0x16, 0);
                    lbvector_GetNonParallel(&n, &t8);
                    efRequest(p->gobj, EfKind_Airwallhit, p->ef_group[0], 0x6E, &cv, &t8, &n, &proj);
                }
                vcPlayImpactSFX(p, SFX_char_kabehit_air, dot);
            }
        } else {
            p->vel = proj;
            vcReduceSpeed(p, p->param.wall_push_speed_loss);
            k = f + grGetCollisionFaceForcedReflectFactor(mpCollFaceGetWallId(p->env_sphere->contacts.report->bykind[MpCollKind_Wall].face[p->wall_idx], 0));
            if (k != zero) {
                vaddscale(&p->vel, &n, k);
            }
            if (!p->prev_wall_hit) {
                if (dot >= stc_vcCommonParam->wall_colanim_speed) {
                    vcStartRumble(p, 0, 0);
                    vcApplyColAnim(p, 0x15, 0);
                }
                if (dot >= stc_vcCommonParam->wall_effect_speed) {
                    vcRequestQuakeEffect(p, 0);
                }
                vcPlayImpactSFX(p, vcSoundKindParam[p->kind].oneshot, dot);
            }
            p->wall_hit = 1;
        }
    }
    if (p->rider_gobj != NULL) {
        plSetGotWallStuck(vcGetRiderPly(p));
    }
    return 1;
    }
    return 0;
}

void fn_vcAirBounceOffWall(VcWork* p) {
    vcBounceOffWallInAir(p, p->wall_reflect);
}

static inline BOOL isHard(VcWork* p, f32 dot) {
    if (grIsAirWallFace(getE2(p, 0x17A)->id) != 0 && dot > stc_vcCommonParam->wall_push_min_speed) {
        return TRUE;
    }
    return FALSE;
}

s32 vcBounceOffCeiling(VcWork* p) {
    Vec3 vel;
    Vec3 n;
    Vec3 pos;
    Vec3 t;
    f32 dot;

    if (p->env_sphere->contacts.report->bykind[MpCollKind_Top].n != 0) {
        vel = p->vel;
        if (PSVECMag(&vel) > 0.00001f) {
            grGetFaceNormal(getE2(p, 0x17A)->id, &n);
            dot = -vlInner(&vel, &n);
            vaddscale(&p->vel, &n, dot);
            if (isHard(p, dot)) {
                pos = getE2(p, 0x18F)->pos;
                if (dot >= stc_vcCommonParam->wall_push_effect_speed) {
                    vcStartRumble(p, 0, 0);
                    vcApplyColAnim(p, 0x16, 0);
                    lbvector_GetNonParallel(&n, &t);
                    efRequest(p->gobj, EfKind_Airwallhit, p->ef_group[0], 0x6E, &pos, &t, &n, &p->vel);
                }
                vcPlayImpactSFX(p, SFX_char_kabehit_air, dot);
            } else {
                if (!p->prev_wall_hit) {
                    if (dot >= stc_vcCommonParam->wall_colanim_speed) {
                        vcStartRumble(p, 0, 0);
                        vcApplyColAnim(p, 0x15, 0);
                    }
                    if (dot >= stc_vcCommonParam->wall_effect_speed) {
                        vcRequestQuakeEffect(p, 0);
                    }
                    vcPlayImpactSFX(p, vcSoundKindParam[p->kind].oneshot, dot);
                }
                p->wall_hit = 1;
            }
        }
    return 1;
    }
    return 0;
}

void fn_vcSnapEnvSphere(VcWork* p, Vec3* v) {
    MpColl* m = p->env_sphere;
    VcSphereDesc* d = p->data->sphere;
    mpCollSetRadius(m, 0.01f);
    mpCollSetPos(p->env_sphere, v);
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->base_forward, &p->base_up, 0, p->param.weight, d->solo_size);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
}
