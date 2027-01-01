#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/mpcoll.h"
#include "game/machine.h"
#include "game/grlib.h"
#include "game/grcoll.h"
#include "game/rddata.h"
#include "game/lbvector.h"
#include "game/mplib.h"
#include "game/vecinline.h"

void Rider_SnapToGround(RdWork* p) {
    if (Rider_ProbeGround(p, 0, 2.0f) != 0) {
        p->pos = p->ground_pos;
        p->ground_or_air = 0;
    } else {
        p->ground_or_air = 1;
    }
}

void Rider_InitEnvSphere(RdWork* p) {
    if (p->env_sphere != NULL) {
        RdSphereDesc* d = p->data->sphere;
        mpInitSphere(p->env_sphere, &p->pos, &p->forward, &p->up, &d->offset, 0, d->radius, p->weight);
    }
}

void Rider_InitEnvSphereFromMachine(RdWork* p, HSD_GObj* gobj) {
    Vec3 v;
    if (p->env_sphere != NULL) {
        RdSphereDesc* d = p->data->sphere;
        if (gobj != NULL) {
            MachineGObj_GetEnvSpherePos(gobj, &v);
            mpInitSphere(p->env_sphere, &p->pos, &p->forward, &p->up, &d->offset, 0, 0.01f, p->weight);
            Rider_SweepEnvSphereFrom(p, &v);
        }
    }
}

void Rider_UpdateCoursePos(RdWork* p) {
    CoursePos v;
    if (p->machine_gobj != NULL) {
        MachineGObj_GetCoursePos(p->machine_gobj, &p->course_pos);
    } else if (grIsCourse() != 0 && grFindCoursePosition(&p->pos, &v) != 0) {
        p->course_pos = v;
    }
}

void Rider_AllocCollData(RdWork* p) {
    p->env_sphere = mpAllocSphereHandle(p->gobj);
}

static inline BOOL check1(MpCollReport* in) {
    BOOL r = TRUE;
    if (in->bykind[MpCollKind_Under].n == 0 && in->bykind[MpCollKind_Wall].n == 0) {
        r = FALSE;
    }
    return r;
}

static inline BOOL check2(MpCollReport* in) {
    BOOL r = TRUE;
    if (!check1(in) && in->bykind[MpCollKind_Top].n == 0) {
        r = FALSE;
    }
    return r;
}

void Rider_AirEnvColl(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    s32 id;
    RdSphereDesc* d = p->data->sphere;

    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, p->weight, d->radius);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (check2(p->env_sphere->contacts.report) && Rider_HasUnderContact(p)) {
        Rider_GetUnderContactOfs(p, &c);
        if (Rider_IsGroundAngle(p, &p->up, &c)) {
            id = Rider_GetUnderContactFaceId(p);
            Rider_GetUnderContactPos(p, &a);
            Rider_GetEnvSpherePos(p, &b);
            p->cur_ground_tri = id;
            p->ground_material = grGetCollisionFaceMaterialId(id);
            p->ground_pos = a;
            p->ground_sphere_pos = b;
            p->ground_found = 1;
            grGetFaceNormal(id, &p->ground_normal);
        }
    }
    p->move_delta.x = p->pos.x - p->prev_pos.x;
    p->move_delta.y = p->pos.y - p->prev_pos.y;
    p->move_delta.z = p->pos.z - p->prev_pos.z;
}

static inline s32 chk(RdWork* p, Vec3* t) {
    if (Rider_HasUnderContact(p)) {
        Rider_GetUnderContactOfs(p, t);
        if (Rider_IsGroundAngle(p, &p->up, t)) {
            return 1;
        }
    }
    return 0;
}
void Rider_GroundEnvColl(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 t;
    Vec3 d;
    RdSphereDesc* f = p->data->sphere;
    s32 id;

    if (p->ground_or_air == 0) {
        Rider_GetGroundNormal(p, &d);
        {
        f32 k = -0.175f;
        f32 y = d.y * k;
        f32 x = d.x * k;
        f32 z = d.z * k;
        p->pos.x += x;
        p->pos.y += y;
        p->pos.z += z;
        }
    }
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, p->weight, f->radius);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (chk(p, &t)) {
        id = Rider_GetUnderContactFaceId(p);
        Rider_GetUnderContactPos(p, &a);
        Rider_GetEnvSpherePos(p, &b);
        p->cur_ground_tri = id;
        p->ground_material = grGetCollisionFaceMaterialId(id);
        p->ground_pos = a;
        p->ground_sphere_pos = b;
        p->ground_found = 1;
        grGetFaceNormal(id, &p->ground_normal);
    }
    {
    f32 dx = p->pos.x - p->prev_pos.x;
    f32 dy = p->pos.y - p->prev_pos.y;
    f32 dz = p->pos.z - p->prev_pos.z;
    p->move_delta.x = dx - p->ground_push.push.x;
    p->move_delta.y = dy - p->ground_push.push.y;
    p->move_delta.z = dz - p->ground_push.push.z;
    }
    p->move_delta.x -= p->conveyor_push.push.x;
    p->move_delta.y -= p->conveyor_push.push.y;
    p->move_delta.z -= p->conveyor_push.push.z;
}

BOOL Rider_HasUnderContact(RdWork* p) {
    return p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0;
}

/* angleFromOpposite is a plain static ahead of Rider_IsGroundAngle: inlined there, its pi and 0.0f open the literal pool. */

s32 Rider_GetUnderContactFaceId(RdWork* p) {
    return mpCollFaceGetUnderId(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0);
}

void Rider_GetUnderContactPos(RdWork* p, Vec3* out) {
    *out = *mpCollFaceGetUnderPos(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0);
}

void Rider_GetUnderContactOfs(RdWork* p, Vec3* out) {
    *out = *mpCollFaceGetUnderContactOfs(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0);
}

void Rider_GetUnderContactNormal(RdWork* p, Vec3* out) {
    grGetFaceNormal(mpCollFaceGetUnderId(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0), out);
}

void Rider_GetGroundNormal(RdWork* p, Vec3* out) {
    grGetFaceNormal(p->cur_ground_tri, out);
}

BOOL Rider_IsOnWaterFace(RdWork* p) {
    return p->ground_material == 0x1D;
}

/* |pi - the angle between a and b|: a plain static helper, inlined into its caller; defined here it opens the .sdata2
 * pool with pi and 0.0f */
static f32 angleFromOpposite(Vec3* a, Vec3* b)
{
    f32 d = 3.141592653589793 - lbvector_AngleBetween(a, b);
    if (d < 0.0f) {
        d = -d;
    }
    return d;
}

BOOL Rider_IsGroundAngle(RdWork* p, Vec3* a, Vec3* b) {
    f32 lim = 0.017453292f * stc_rdCommonParam->ground_angle_max;
    if (angleFromOpposite(a, b) < lim) {
        return TRUE;
    }
    return FALSE;
}

void Rider_SetGrounded(RdWork* p) {
    p->ground_or_air = 0;
}

void Rider_SetAirborne(RdWork* p) {
    p->ground_found = 0;
    p->ground_or_air = 1;
}

static inline s32 probeGround(RdWork* p, s32 arg1, f32 f) {
    Vec3 pos;
    Vec3 t;
    Vec3 a;
    Vec3 b;
    Vec3 dir;
    s32 id;

    if (arg1 != 0 && p->ground_or_air == 0) {
        grGetFaceNormal(p->cur_ground_tri, &dir);
    } else {
        dir = p->up;
    }
    mpCollGetPos(p->env_sphere, &pos);
    t.x = dir.x * -f;
    t.y = dir.y * -f;
    t.z = dir.z * -f;
    t.x = t.x + pos.x;
    t.y = t.y + pos.y;
    t.z = t.z + pos.z;
    id = grCastSphereGround(&pos, &t, &a, &b, mpCollGetRadius(p->env_sphere));
    if (grIsFaceIdInvalid(id) == 0) {
        p->cur_ground_tri = id;
        p->ground_material = grGetCollisionFaceMaterialId(id);
        p->ground_pos = a;
        p->ground_sphere_pos = b;
        p->ground_found = 1;
        grGetFaceNormal(id, &p->ground_normal);
        return 1;
    }
    p->cur_ground_tri = -1;
    p->ground_material = 0x2F;
    return 0;
}

s32 Rider_ProbeGround(RdWork* p, s32 arg1, f32 f)
{
    return probeGround(p, arg1, f);
}

BOOL Rider_IsGroundLost(RdWork* p) {
    if (!probeGround(p, 1, p->ground_probe_dist)) {
        return TRUE;
    }
    return FALSE;
}

BOOL Rider_IsGroundFound(RdWork* p) {
    return p->ground_found != 0;
}

s32 Rider_IsPathClearToMachine(RdWork* p, struct HSD_GObj* gobj, f32 f) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    MachineGObj_GetEnvSpherePos(gobj, &b);
    Rider_GetEnvSpherePos(p, &a);
    return grIsFaceIdInvalid(grCastSphereAll(&a, &b, &d, &c, f));
}

void Rider_SweepEnvSphereFrom(RdWork* p, Vec3* v) {
    MpColl* m = p->env_sphere;
    RdSphereDesc* d = p->data->sphere;
    mpCollSetPos(m, v);
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, p->weight, d->radius);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
}

/* with the rate as a parameter the `k * 1.0f` stays in the code; written out in Rider_UpdateGroundPush it is folded */
static inline void setPush(Vec3* out, Vec3* v, f32 k, f32 rate) {
    vecScale(out, v, k * rate);
}

void Rider_UpdateGroundPush(RdWork* p) {
    Vec3 v38;
    Vec3 v2C;
    Vec3 v20;
    Vec3 v14;
    Vec3 v8;
    s32 id = p->cur_ground_tri;
    f32 r;

    v38 = p->ground_pos;
    if (id != -1 && grIsMoveFace(id)) {
        r = mpGetFaceMoveDelta(&v38, id, &v2C, &p->forward, &p->up, &v20, &v14);
        if (r) {
            setPush(&p->ground_push.push, &v2C, r, 1.0f);
        }
        v8 = v20;
        lbvector_Slerp(&p->forward, &v20, 1.0f, &v20);
        Rider_UpdateGroundedMovementVectors(p, &v20, &v14);
        r = PSVECMag(&p->mv.co.last_stick_dir);
        if (r) {
            lbvector_Slerp(&p->mv.co.last_stick_dir, &v8, 1.0f, &p->mv.co.last_stick_dir);
        }
    }
    p->ground_push.id = id;
    if (p->ground_push.prev_id != -1 && fn_grIsConveyorFace(p->ground_push.prev_id)) {
        if (p->ground_push.id == -1 || grIsConveyorFaceChanged(p->ground_push.id, p->ground_push.prev_id)) {
            f32 dx = p->ground_push.prev_push.x - p->ground_push.push.x;
            f32 dy = p->ground_push.prev_push.y - p->ground_push.push.y;
            f32 dz = p->ground_push.prev_push.z - p->ground_push.push.z;
            p->accel.x += dx;
            p->accel.y += dy;
            p->accel.z += dz;
        }
    }
}

void Rider_UpdateConveyorPush(RdWork* p) {
    Vec3 v;
    Vec3 out;
    Vec3 d;
    s32 id;
    f32 f;
    f32 s;

    id = p->cur_ground_tri;
    v = p->ground_pos;
    if (id != -1) {
        f = mpGetConveyorSpeed(&v, id, &out);
        if (f) {
            setPush(&p->conveyor_push.push, &out, f, 1.0f);
        }
    }
    p->conveyor_push.id = id;
    if (p->conveyor_push.prev_id != -1 && fn_grIsConveyorFace(p->conveyor_push.prev_id) != 0) {
        if (p->conveyor_push.id == -1 || grIsConveyorFaceChanged(p->conveyor_push.id, p->conveyor_push.prev_id) != 0) {
            d.x = p->conveyor_push.prev_push.x - p->conveyor_push.push.x;
            d.y = p->conveyor_push.prev_push.y - p->conveyor_push.push.y;
            d.z = p->conveyor_push.prev_push.z - p->conveyor_push.push.z;
            p->accel.x += d.x;
            p->accel.y += d.y;
            p->accel.z += d.z;
        }
    }
}

f32 Rider_GetEnvSphereRadius(RdWork* p) {
    MpColl* m = p->env_sphere;
    return mpCollGetRadius(m);
}

void Rider_GetEnvSpherePos(RdWork* p, Vec3* out) {
    MpColl* m = p->env_sphere;
    mpCollGetPos(m, out);
}

void Rider_UpdateHealZoneCamFlash(RdWork* p) {
    Vec3 v;
    f32 x;

    if (Rider_GetCamEye(p, &v) != 0) {
        if (grGetLighthouseHeal(&v, &x, 0.0f) != 0) {
            if (!p->var_in_heal_zone) {
                p->var_in_heal_zone = 1;
                Rider_ApplyCamFlash(p, 0x12, 0, 0);
            }
        } else {
            if (p->var_in_heal_zone) {
                Rider_ResetCamFlash(p, 0);
            }
            p->var_in_heal_zone = 0;
        }
    }
}

void Rider_UpdateUfoCamFlash(RdWork* p) {
    Vec3 v;

    if (Rider_GetCamEye(p, &v) != 0) {
        if (grIsPointInUFO(&v) != 0) {
            if (!p->var_in_ufo_volume) {
                p->var_in_ufo_volume = 1;
                Rider_ApplyCamFlash(p, 0x13, 0, 0);
            }
        } else {
            if (p->var_in_ufo_volume) {
                Rider_ResetCamFlash(p, 0);
            }
            p->var_in_ufo_volume = 0;
        }
    }
}
