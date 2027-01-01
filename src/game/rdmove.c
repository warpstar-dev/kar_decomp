#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/rdwork.h"
#include "game/lbvector.h"
#include "game/rider.h"
#include "game/rddata.h"
#include "game/lbairride.h"
#include "game/grlib.h"
#include "game/plclearchecker.h"
#include "game/mpcoll.h"
#include "game/clobject.h"
#include "game/cpdata.h"
#include "game/vecinline.h"
#include "game/gmglobal.h"

/* Rider stick input and physics on foot, movement flags. */

void Rider_TurnTowardStickDir(RdWork* p, f32 a, f32 b) {
    Vec3 pos;
    Vec3 dir;
    Vec3 up;
    Vec3 out;
    f32 mag;
    f32 ang;
    f32 inv;
    f32 lim;
    pos = p->forward;
    dir = p->mv.co.last_stick_dir;
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    mag = PSVECMag(&dir);
    if (mag) {
        inv = 1.0f / mag;
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
        ang = lbvector_AngleBetween(&dir, &pos);
        if (ang >= 2.9670596f) {
            lbvector_CrossNormalize(&dir, &up, &dir);
            ang = lbvector_AngleBetween(&dir, &pos);
        }
        lim = 0.017453292f * a;
        if (ang > lim) {
            lbvector_Slerp(&pos, &dir, lim * b / ang, &out);
            lbvector_NormalizeWithAxisFallback(&out, &out);
        } else {
            out = pos = dir;
        }
        Rider_UpdateGroundedMovementVectors(p, &out, &up);
        p->mv.co.move_dir = p->forward;
        p->mv.co.move_dir.x = p->forward.x * mag;
        p->mv.co.move_dir.y = p->forward.y * mag;
        p->mv.co.move_dir.z = p->forward.z * mag;
    } else {
        p->mv.co.move_dir = p->forward;
    }
}

void Rider_UpdateStickDir(RdWork* p, f32 dead) {
    Vec3 fwd;
    Vec3 up;
    Vec3 side;
    Vec3 out;
    f32 sx = p->mv.co.move_stick_x;
    f32 sy = p->mv.co.move_stick_y;
    if (((sx < 0.0f) ? -sx : sx) < dead) {
        sx = 0.0f;
    }
    if (((sy < 0.0f) ? -sy : sy) < dead) {
        sy = 0.0f;
    }
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    RiderGObj_GetCameraDir(p->gobj, &fwd);
    lbvector_CrossNormalize(&fwd, &up, &side);
    lbvector_CrossNormalize(&up, &side, &fwd);
    vecScaleBy(&fwd, sy);
    vecScaleBy(&side, sx);
    vecAdd(&out, &fwd, &side);
    p->mv.co.stick_dir = out;
    {
        f32 m = PSVECMag(&out);
        if (m) {
            p->mv.co.last_stick_dir = out;
        }
    }
}

void Rider_UpdateMoveStick(RdWork* p) {
    Vec3 v;
    f32 d;
    v.x = p->nml_stickX;
    v.y = p->nml_stickY;
    if (v.x) {
        if (v.x < 0.0f) {
            d = stc_rdCommonParam->dzx;
        } else {
            d = -stc_rdCommonParam->dzx;
        }
        v.x = (v.x + d) / (stc_rdCommonParam->stick_max_x - stc_rdCommonParam->dzx);
    }
    if (v.y) {
        if (v.y < 0.0f) {
            d = stc_rdCommonParam->dzy;
        } else {
            d = -stc_rdCommonParam->dzy;
        }
        v.y = (v.y + d) / (stc_rdCommonParam->stick_max_y - stc_rdCommonParam->dzy);
    }
    v.z = 0.0f;
    lbvector_ClampLength(&v, 1.0f);
    p->mv.co.move_stick_x = v.x;
    p->mv.co.move_stick_y = v.y;
}

void Rider_ApplyFriction(RdWork* p, f32 max) {
    Vec3 v;
    f32 m;
    m = PSVECMag(&p->vel);
    if (m) {
        if (m > max) {
            m = m - max;
            lbvector_NormalizeWithAxisFallback(&p->vel, &v);
            v.x *= m;
            v.y *= m;
            v.z *= m;
            p->accel.x = v.x - p->vel.x;
            p->accel.y = v.y - p->vel.y;
            p->accel.z = v.z - p->vel.z;
        } else {
            f32 neg = -1.0f;
            p->accel.x = p->vel.x * neg;
            p->accel.y = p->vel.y * neg;
            p->accel.z = p->vel.z * neg;
        }
    }
}

void Rider_ApplyMoveFriction(RdWork* p, f32 max) {
    Vec3 v;
    f32 m;
    v = p->move_vel;
    m = PSVECMag(&v);
    if (m > max) {
        m = m - max;
        lbvector_NormalizeWithAxisFallback(&v, &v);
        v.x *= m;
        v.y *= m;
        v.z *= m;
        p->move_accel.x = v.x - p->move_vel.x;
        p->move_accel.y = v.y - p->move_vel.y;
        p->move_accel.z = v.z - p->move_vel.z;
    } else {
        p->move_accel.x = -p->move_vel.x;
        p->move_accel.z = -p->move_vel.z;
    }
}

void Rider_ClampMoveAccel(RdWork* p) {
    Vec3 v;
    v.x = p->move_vel.x + p->move_accel.x;
    v.y = p->move_vel.y + p->move_accel.y;
    v.z = p->move_vel.z + p->move_accel.z;
    if (lbvector_ClampLength(&v, p->move_vel_max)) {
        p->move_accel.x = v.x - p->move_vel.x;
        p->move_accel.y = v.y - p->move_vel.y;
        p->move_accel.z = v.z - p->move_vel.z;
    }
}

void Rider_AirPhys(RdWork* p) {
    Vec3 v;
    Vec3 w;

    v = p->accel;
    {
    f32 k = 0.025f;
    f32 m = p->air_gravity;
    f32 x = p->gravity_dir.x;
    f32 y = p->gravity_dir.y;
    f32 z = p->gravity_dir.z;
    f32 a = x * k;
    f32 b = y * k;
    f32 c = z * k;
    f32 d = x * m;
    f32 e = y * m;
    f32 f = z * m;
    v.x = a + d;
    v.y = b + e;
    v.z = c + f;
    }
    if (Rider_CheckUnableAbility(p)) {
        f32 s = p->unable_gravity;
        f32 a = p->gravity_dir.x * s;
        f32 b = p->gravity_dir.y * s;
        f32 c = p->gravity_dir.z * s;
        v.x = a + v.x;
        v.y = b + v.y;
        v.z = c + v.z;
    }
    p->accel = v;
    w.x = p->vel.x + p->accel.x;
    w.y = p->vel.y + p->accel.y;
    w.z = p->vel.z + p->accel.z;
    if (lbvector_ClampLength(&w, p->air_vel_max)) {
        p->accel.x = w.x - p->vel.x;
        p->accel.y = w.y - p->vel.y;
        p->accel.z = w.z - p->vel.z;
    }
    p->move_vel.x = p->move_vel.x + p->move_accel.x;
    p->move_vel.y = p->move_vel.y + p->move_accel.y;
    p->move_vel.z = p->move_vel.z + p->move_accel.z;
    if (Rider_IsAirJump(p)) {
        p->vel.x = p->move_vel.x;
        p->vel.z = p->move_vel.z;
    } else {
        p->vel.x = p->vel.x + p->move_vel.x;
        p->vel.y = p->vel.y + p->move_vel.y;
        p->vel.z = p->vel.z + p->move_vel.z;
    }
}

void Rider_GroundPhys(RdWork* p) {
    Vec3 v;
    v.x = p->vel.x + p->accel.x;
    v.y = p->vel.y + p->accel.y;
    v.z = p->vel.z + p->accel.z;
    if (lbvector_ClampLength(&v, p->ground_vel_max)) {
        p->accel.x = v.x - p->vel.x;
        p->accel.y = v.y - p->vel.y;
        p->accel.z = v.z - p->vel.z;
    }
    Rider_UpdateGroundPush(p);
    Rider_UpdateConveyorPush(p);
}

void Rider_AirColl(RdWork* p, void (*cb)(RdWork*)) {
    Rider_AirEnvColl(p);
    if (Rider_IsGroundFound(p) != 0) {
        Rider_SetGrounded(p);
        if (cb != NULL) {
            cb(p);
        }
    }
}

void Rider_GroundColl(RdWork* p, void (*cb)(RdWork*)) {
    Vec3 u;
    Vec3 w;
    Vec3 v;
    f32 m;
    f32 n;
    Rider_GroundEnvColl(p);
    if (Rider_IsGroundLost(p) != 0) {
        Rider_SetAirborne(p);
        if (cb != NULL) {
            cb(p);
        }
        return;
    }
    v.x = p->ground_pos.x - p->ground_sphere_pos.x;
    v.y = p->ground_pos.y - p->ground_sphere_pos.y;
    v.z = p->ground_pos.z - p->ground_sphere_pos.z;
    lbvector_NormalizeWithAxisFallback(&v, &v);
    Rider_IsGroundAngle(p, &p->up, &v);
    Rider_GetGroundNormal(p, &u);
    m = PSVECMag(&p->vel);
    lbvector_ProjectOntoPlane(&u, &p->vel, &w);
    n = PSVECMag(&w);
    if (n) {
        lbvector_NormalizeWithAxisFallback(&w, &w);
        p->vel.x = w.x * m;
        p->vel.y = w.y * m;
        p->vel.z = w.z * m;
    }
    Rider_UpdateCheerZone(p);
    if (Rider_CheckWaterChange(p) != 0) {
        return;
    }
}

s32 Rider_CheckWaterChange(RdWork* p) {
    if (Rider_IsInWater(p) != 0) {
        if (Rider_IsSwimming(p) == 0 && p->mv.co.water_enter_cb != NULL) {
            p->mv.co.water_enter_cb(p);
            return 1;
        }
    } else {
        if (Rider_IsSwimming(p) != 0 && p->mv.co.water_exit_cb != NULL) {
            p->mv.co.water_exit_cb(p);
            return 1;
        }
    }
    return 0;
}

s32 Rider_IsInWater(RdWork* p) {
    return Rider_IsOnWaterFace(p);
}

void Rider_UpdateCheerZone(RdWork* p) {
    s32 v;
    if (Rider_HasUnderContact(p) != 0) {
        v = Rider_GetUnderContactFaceId(p);
        cpCheerUpdateZone(p->player, v);
    }
}

void fn_rdGetOff_UpdateCam(RdWork* p) {
    Rider_UpdateCamFromRider(p);
}

void fn_Rider_NullThink(RdWork* p)
{
}

void fn_Rider_NullLateCallback(RdWork* p)
{
}

void Rider_SetNullCallbacks(RdWork* p) {
    p->think = fn_Rider_NullThink;
    p->var_late_cb = fn_Rider_NullLateCallback;
}

void Rider_ResetMoveState(RdWork* p) {
    Rider_ResetGroundVelMax(p);
    Rider_ResetAirVelMax(p);
    Rider_ClearMoveVel(p);
    Rider_ClearPush(p);
}

void Rider_ClearAllMotion(RdWork* r) {
    Rider_ClearAllVel(r);
    Rider_ResetMoveState(r);
    r->ground_push.prev_push.x = r->ground_push.prev_push.y = r->ground_push.prev_push.z = 0.0f;
    r->conveyor_push.prev_push.x = r->conveyor_push.prev_push.y = r->conveyor_push.prev_push.z = 0.0f;
    r->x5DC.x = r->x5DC.y = r->x5DC.z = 0.0f;
    r->move_delta.x = r->move_delta.y = r->move_delta.z = 0.0f;
    r->x5F4.x = r->x5F4.y = r->x5F4.z = 0.0f;
    r->mv.co.move_stick_x = r->mv.co.move_stick_y = 0.0f;
    Rider_ClearMoveDirs(r);
}

void Rider_ClearMoveDirs(RdWork* p) {
    p->mv.co.move_dir.x = p->mv.co.move_dir.y = p->mv.co.move_dir.z = 0.0f;
    p->mv.co.stick_dir.x = p->mv.co.stick_dir.y = p->mv.co.stick_dir.z = 0.0f;
    p->mv.co.last_stick_dir = p->mv.co.stick_dir;
}

void Rider_ResetUpVector(RdWork* p) {
    p->up.x = p->up.z = 0.0f;
    p->up.y = 1.0f;
    Rider_UpdateGroundedMovementVectors(p, &p->forward, &p->up);
}

void Rider_ClearOnFootFlags(RdWork* p) {
    if (Rider_IsOnMachine(p) == 0) {
        p->mv.co.jumping = 0;
        p->mv.co.landing = 0;
        p->mv.co.falling = 0;
        p->mv.co.flying = 0;
        p->mv.co.swimming = 0;
        p->mv.co.air_jump = 0;
        p->mv.co.water_enter_cb = 0;
        p->mv.co.water_exit_cb = 0;
    }
}

u32 Rider_IsJumping(RdWork* d) {
    return d->mv.co.jumping;
}

u32 Rider_IsFalling(RdWork* d) {
    return d->mv.co.falling;
}

u32 Rider_IsLanding(RdWork* d) {
    return d->mv.co.landing;
}

u32 Rider_IsFlying(RdWork* d) {
    return d->mv.co.flying;
}

s32 Rider_IsAirJump(RdWork* d) {
    return d->mv.co.air_jump;
}

s32 Rider_IsSwimming(RdWork* d) {
    return d->mv.co.swimming;
}

void Rider_SetJumping(RdWork* d) {
    d->mv.co.jumping = 1;
}

void Rider_SetFalling(RdWork* d) {
    d->mv.co.falling = 1;
}

void Rider_SetLanding(RdWork* p) {
    p->mv.co.landing = 1;
}

void Rider_SetFlying(RdWork* d) {
    d->mv.co.flying = 1;
}

void Rider_SetAirJump(RdWork* d) {
    d->mv.co.air_jump = 1;
}

void Rider_SetSwimming(RdWork* d) {
    d->mv.co.swimming = 1;
}

void Rider_SetFreeAbilityGObj(RdWork* d) {
    d->free_ability_gobj = 1;
}

void Rider_SetWaterEnterCb(RdWork* p, RdWorkFn water_enter_cb) {
    p->mv.co.water_enter_cb = water_enter_cb;
}

void Rider_SetWaterExitCb(RdWork* p, RdWorkFn water_exit_cb) {
    p->mv.co.water_exit_cb = water_exit_cb;
}

s32 Rider_CheckFallDeath(RdWork* p) {
    s32 r;
    if (!p->fall_death) {
        r = mpGetLocalDeadZone(p->env_sphere);
        if (grIsInvalidZone(r) == 0) {
            rdGetOffFallDeath_Enter(p, r, &p->course_pos);
            return 1;
        }
        if (grGetDistToBounds(&p->pos) < 0.0f) {
            rdGetOffFallDeath_Enter(p, r, &p->course_pos);
            return 1;
        }
    }
    return 0;
}

s32 Rider_CheckRebirth(RdWork* p) {
    if (plGetRebirthReq(p->player) != 0) {
        if (Rider_CanWalk(p) != 0) {
            rdKirbyWkRebirth_Enter(p);
            return 1;
        }
        if (gmIsDestructionDerby() != 0) {
            Rider_StartDerbyRebirth(p);
        } else {
            rdGetOffFallDeathWait_Enter(p);
        }
        return 1;
    }
    return 0;
}

void Rider_SetRebirthReq(RdWork* d, u8 v) {
    plSetRebirthReq(d->player, v);
}

void Rider_SetRebirthPos(RdWork* r, Vec3* pos, Vec3* a, Vec3* b) {
    r->pos = *pos;
    r->prev_pos = r->pos;
    Rider_ApplyModelMatrix(r);
    Rider_UpdateGravity(r);
    JObj_GetWorldPosition(r->parts[2].jobj, NULL, &r->center);
    Rider_UpdateGroundedMovementVectors(r, a, b);
    clobject_RefreshSegmentsAndSlots(r->coll);
    Rider_UpdateCoursePos(r);
    Rider_ActivateAndUpdateHitTrigger(r);
    r->pos_delta.x = r->pos_delta.y = r->pos_delta.z = 0.0f;
    r->prev_pos_delta.x = r->prev_pos_delta.y = r->prev_pos_delta.z = 0.0f;
}

void Rider_DieOnMachine(RdWork* p) {
    p->ko = 1;
    Rider_SetFreeAbilityGObj(p);
    Rider_RunInterruptCallbacks(p);
    Rider_LeaveMachine(p);
    Rider_LaunchOnKo(p);
    Rider_SetNullCallbacks(p);
    Rider_SetFlying(p);
    Rider_ResetMoveState(p);
    plSetRiderKONum(p->player, plGetRiderKONum(p->player) + 1);
    plStoreHp(p->player, 0.0f);
    plSetHpMax(p->player, 0.0f);
    Rider_DropPatches(p, p->stats.a, 2);
    cpCheerRiderKO(p->player);
    Rider_AbilityClearQueued(p);
    p->mv.co.ko_timer = stc_rdCommonParam->ko_frames;
    p->no_bump = 1;
    Rider_StopTempEffectSfx(p);
}
