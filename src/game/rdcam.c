#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/rdwork.h"
#include "game/cmlib.h"
#include "game/rider.h"
#include "game/cmwork.h"
#include "game/machine.h"
#include "game/lbcamera.h"
#include "game/plclearchecker.h"
#include "game/mnlib.h"
#include "game/lbairride.h"

void Rider_CreateCam(RdWork* d) {
    d->cam = CmCam_Alloc();
    CmCam_SetPlayer(d->cam, d->player);
}

void Rider_FreeCam(RdWork* p) {
    CmCam_Free(p->cam);
}

void Rider_SetCamPose(RdWork* d) {
    CmCam_SetFront(d->cam, &d->forward);
    CmCam_SetUp(d->cam, &d->up);
    CmCam_SetBasePos(d->cam, &d->pos);
    CmCam_SetPos(d->cam, &d->center);
}

void Rider_UpdateCamFromRider(RdWork* p) {
    Vec3 v;

    v.x = v.y = v.z = 0.0f;
    CmCam_SetUpdated(p->cam, 1);
    CmCam_SetFront(p->cam, &p->forward);
    CmCam_SetUp(p->cam, &p->up);
    CmCam_SetBasePos(p->cam, &p->pos);
    CmCam_SetPos(p->cam, &p->center);
    CmCam_SetPosDelta(p->cam, &p->pos_delta);
    CmCam_AddMoveDelta(p->cam, &p->move_delta);
    CmCam_SetJumping(p->cam, Rider_IsJumping(p));
    CmCam_SetAirborne(p->cam, Rider_IsFlying(p));
    CmCam_SetLanding(p->cam, Rider_IsLanding(p));
    CmCam_SetFalling(p->cam, Rider_IsFalling(p));
    CmCam_SetSecondJumpCamZone(p->cam, 0);
    CmCam_SetJumpCamZone(p->cam, 0);
    CmCam_SetOnRail(p->cam, 0);
    CmCam_SetInGondola(p->cam, 0);
    CmCam_SetGondolaExit(p->cam, 0);
    CmCam_SetCannonCamZone(p->cam, 0);
    CmCam_SetInCannon(p->cam, 0);
    CmCam_SetFallDeath(p->cam, RiderGObj_IsFallDeath(p->gobj));
    CmCam_SetOnRough(p->cam, 0);
    CmCam_SetNoRoll(p->cam, 0);
    CmCam_SetCamSphereRadius(p->cam, p->cam_sphere_radius);
    CmCam_SetCharging(p->cam, 0);
    CmCam_SetMachineRoll(p->cam, 0.0f);
    CmCam_SetGrounded(p->cam, p->ground_or_air == 0);
    CmCam_SetDashAccel(p->cam, &v);
    CmCam_SetChargeBoost(p->cam, &v);
    CmCam_SetCopyKind(p->cam, p->copy_kind);
    CmCam_SetWheelSteer(p->cam, 0.0f);
    CmCam_SetCannonAnim(p->cam, 0);
    CmCam_SetAdhered(p->cam, 0);
    CmCam_SetBumpOffset(p->cam, &v);
    CmCam_SetCharge(p->cam, 0.0f);
}

void Rider_UpdateCamFromMachine(RdWork* p) {
    Vec3 v50;
    Vec3 v44;
    Vec3 v38;
    Vec3 v2C;
    Vec3 v20;
    Vec3 v14;
    Vec3 v08;
    f32 f;

    CmCam_SetUpdated(p->cam, 1);
    MachineGObj_GetCamFront(p->machine_gobj, &v44);
    MachineGObj_GetCamUp(p->machine_gobj, &v38);
    CmCam_SetFront(p->cam, &v44);
    CmCam_SetUp(p->cam, &v38);
    MachineGObj_GetPos(p->machine_gobj, &v14);
    CmCam_SetBasePos(p->cam, &v14);
    MachineGObj_GetSitPos(p->machine_gobj, &v14);
    CmCam_SetPos(p->cam, &v14);
    MachineGObj_GetPosDelta(p->machine_gobj, &v50);
    v50.x += p->vel.x;
    v50.y += p->vel.y;
    v50.z += p->vel.z;
    CmCam_SetPosDelta(p->cam, &v50);
    MachineGObj_GetMoveDelta(p->machine_gobj, &v50);
    v50.x += p->vel.x;
    v50.y += p->vel.y;
    v50.z += p->vel.z;
    CmCam_AddMoveDelta(p->cam, &v50);
    CmCam_SetCamSphereRadius(p->cam, MachineGObj_GetCamSphereRadius(p->machine_gobj));
    CmCam_SetCharging(p->cam, MachineGObj_IsCharging(p->machine_gobj));
    CmCam_SetMachineRoll(p->cam, MachineGObj_GetBodyRoll(p->machine_gobj));
    CmCam_SetGrounded(p->cam, MachineGObj_GetGroundOrAir(p->machine_gobj) == 0);
    MachineGObj_GetChargeBoost(p->machine_gobj, &v2C);
    MachineGObj_GetDashAccel(p->machine_gobj, &v20);
    CmCam_SetDashAccel(p->cam, &v20);
    CmCam_SetChargeBoost(p->cam, &v2C);
    CmCam_SetCopyKind(p->cam, p->copy_kind);
    CmCam_SetWheelSteer(p->cam, MachineGObj_GetWheelSteer(p->machine_gobj));
    CmCam_SetJumping(p->cam, 0);
    if (MachineGObj_IsFlying(p->machine_gobj) || MachineGObj_IsInSuperJump(p->machine_gobj) || MachineGObj_IsJumping(p->machine_gobj)) {
        CmCam_SetAirborne(p->cam, 1);
    } else {
        CmCam_SetAirborne(p->cam, 0);
    }
    CmCam_SetLanding(p->cam, MachineGObj_IsLanding(p->machine_gobj));
    CmCam_SetSecondJumpCamZone(p->cam, MachineGObj_IsInJumpCam(p->machine_gobj));
    CmCam_SetJumpCamZone(p->cam, MachineGObj_IsInJumpCam(p->machine_gobj));
    if (MachineGObj_IsOnRail(p->machine_gobj)) {
        CmCam_SetOnRail(p->cam, 1);
        f = MachineGObj_GetRailParam(p->machine_gobj);
        CmCam_SetRail(p->cam, MachineGObj_GetRailId(p->machine_gobj), f);
    } else {
        CmCam_SetOnRail(p->cam, 0);
    }
    CmCam_SetInGondola(p->cam, MachineGObj_IsInGondola(p->machine_gobj));
    CmCam_SetGondolaExit(p->cam, MachineGObj_IsGondolaExit(p->machine_gobj));
    CmCam_SetCannonCamZone(p->cam, MachineGObj_IsInCannonCamZone(p->machine_gobj));
    CmCam_SetInCannon(p->cam, MachineGObj_IsInCannon(p->machine_gobj));
    CmCam_SetCannonAnim(p->cam, MachineGObj_GetCannonAnim(p->machine_gobj));
    CmCam_SetFallDeath(p->cam, MachineGObj_IsFallDeath(p->machine_gobj));
    CmCam_SetAdhered(p->cam, MachineGObj_IsAdhered(p->machine_gobj));
    CmCam_SetOnRough(p->cam, MachineGObj_IsOnRough(p->machine_gobj));
    MachineGObj_GetBumpOffset(p->machine_gobj, &v08);
    CmCam_SetBumpOffset(p->cam, &v08);
    CmCam_SetCharge(p->cam, MachineGObj_GetCharge(p->machine_gobj));
    CmCam_SetFalling(p->cam, 0);
}

s32 Rider_GetDisplayChannel(RdWork* d, struct HSD_CObj* x) {
    s32 r;
    s32 t;
    f32 dist = camCalcProjectedSize(x, &d->center, d->cam_sphere_radius);
    if (dist > d->channel1_size) {
        r = 0;
    } else if (dist > d->channel2_size) {
        r = 1;
    } else {
        r = 2;
    }
    t = Rider_GetLod(d, x);
    if (r < t) {
        r = t;
    }
    return r;
}

s32 Rider_IsInView(RdWork* d, struct HSD_CObj* x) {
    if (Rider_IsOwnCObj(d, x) || lbcamera_IsSphereVisible(x, &d->center, d->cam_sphere_radius, 5.0f)) {
        return 1;
    }
    return 0;
}

s32 Rider_GetLod(RdWork* d, struct HSD_CObj* x) {
    if (x == camGetNodeCObj(d->cam)) {
        return plGetOwnLod(d->player);
    } else {
        return plGetOtherLod(d->player);
    }
}

void Rider_SetCameraOnFoot(RdWork* p, s32 v) {
    CmCam_SetOnFoot(p->cam, v);
}

void Rider_ApplyCamFlash(RdWork* d, s32 a, s32 b, s32 c) {
    if (c == 1) {
        camApplyFlashAll(a, b);
    } else {
        camApplyFlash(d->cam, a, b);
    }
}

void Rider_ResetCamFlash(RdWork* d, s32 a) {
    if (a == 1) {
        camResetFlashAll();
    } else {
        camResetFlash(d->cam);
    }
}

BOOL Rider_IsOwnCObj(RdWork* d, struct HSD_CObj* x) {
    if (camGetCObjPlayer(x) == d->player) {
        return TRUE;
    }
    return FALSE;
}

s32 Rider_UsesFullDetail(RdWork* rd, struct HSD_CObj* x) {
    if (rd->is_demo || rd->full_detail || (camCObjGetSplitCount(x) == 1 && Rider_IsOwnCObj(rd, x)) || camCObjIsAnimRestoring(x)) {
        return 1;
    }
    return 0;
}

s32 Rider_GetCamEye(RdWork* d, Vec3* out) {
    return camGetKindEye(d->player, out);
}
