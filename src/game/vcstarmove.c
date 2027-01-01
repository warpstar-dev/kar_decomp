#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/vcwork.h"
#include "game/flagbits.h"
#include "game/vcdata.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/vecinline.h"

void vcStarApplyGrip(VcWork* p) {
    Vec3 v;
    Vec3 r;
    Vec3 n;
    f32 f;
    f32 dx;
    f32 dy;
    f32 dz;
    Vec3* a;

    f = vcCalcForwardDrag(p, &p->base_forward);
    a = &p->base_forward;
    v.x = a->x * f;
    v.y = a->y * f;
    v.z = a->z * f;
    f = vcCalcSideDrag(p, &p->base_side, p->ground_grip);
    if (f) {
        a = &p->base_side;
        v.x = a->x * f + v.x;
        v.y = a->y * f + v.y;
        v.z = a->z * f + v.z;
    }
    f = vcCalcAxisDrag(p, &p->base_up, p->air_grip);
    if (f) {
        a = &p->base_up;
        v.x = a->x * f + v.x;
        v.y = a->y * f + v.y;
        v.z = a->z * f + v.z;
    }
    vcStarGetAirRecoverRatio(p);
    if (lbvector_ProjectOntoPlane(&p->gravity_up, &v, &n) > 0.0f) {
        dx = v.x - n.x;
        dy = v.y - n.y;
        dz = v.z - n.z;
        f = vcStarGetAirRecoverRatio(p);
        dx *= f;
        dy *= f;
        dz *= f;
        r.x = n.x + dx;
        r.y = n.y + dy;
        r.z = n.z + dz;
    } else {
        r = v;
    }
    p->accel.x += r.x;
    p->accel.y += r.y;
    p->accel.z += r.z;
    vcApplyRiseDrag(p);
    p->star.air_noise_level = p->drag_sum;
}

static inline f32 dot_3(Vec3* a, Vec3* b) {
    return a->z * b->z + (a->x * b->x + a->y * b->y);
}

void vcStarApplyAirImpulse(VcWork* p, Vec3* n, Vec3* d, f32 s) {
    Vec3 v;
    f32 t;
    VcAttr* c;
    if (s) {
        vcGetRelativeAirflow(p, &v);
        if (PSVECMag(&v) > 1e-05f) {
            t = -dot_3(n, &v);
            if (!(t < 0.0f)) {
                c = p->attr;
                if (!(t < c->star.air_impulse_min)) {
                    t = s * (t * c->star.air_impulse);
                    p->accel.x = d->x * t + p->accel.x;
                    p->accel.y = d->y * t + p->accel.y;
                    p->accel.z = d->z * t + p->accel.z;
                }
            }
        }
    }
}

f32 vcStarGetAirRecoverRatio(VcWork* p) {
    f32 d;
    f32 t;
    if (!p->star.ceiling_hit) {
        d = p->attr->star.air_recover_len;
        if (d) {
            t = p->air_frames / d;
            if (t >= 1.0f) {
                return 0.0f;
            }
            return 1.0f - t;
        }
    }
    return 0.0f;
}

void vcStarApplyRoughSpeedLoss(VcWork* p) {
    f32 t;
    if (p->rough_ratio) {
        t = 1.0f - (1.0f - p->rough_scale) * p->param.rough_speed_loss;
        vcApplyDragBrake(p, vcCalcDragCoef(p, t * vcGetCurrentTopSpeed(p), p->attr->star.ground_accel) - p->thrust);
    }
}

void vcStarClampAccel(VcWork* p) {
    Vec3 v;
    v.x = p->vel.x + p->accel.x;
    v.y = p->vel.y + p->accel.y;
    v.z = p->vel.z + p->accel.z;
    if (lbvector_ClampLength(&v, p->attr->star.speed_max)) {
        p->accel.x = v.x - p->vel.x;
        p->accel.y = v.y - p->vel.y;
        p->accel.z = v.z - p->vel.z;
    }
}

void fn_801EC114(VcWork* p)
{
}

static inline f32 approach(VcWork* const p, f32 cur, f32 target) {
    VcAttr* q = p->attr;
    f32 diff = target - cur;
    f32 d = diff * q->star.lean_approach;
    f32 m;
    if (target) {
        m = 0.017453292f * q->star.lean_step_max;
    } else {
        m = 0.017453292f * q->star.lean_step_max_0;
    }
    if (d > m) {
        d = m;
    } else if (d < -m) {
        d = -m;
    }
    return cur + d;
}

static inline void updateRoll(VcWork* p, f32 lim) {
    f32 cur = HSD_JObjGetRotationZ(p->joints[1].jobj);

    vcSetJointRotZ(p, 1, approach(p, cur, p->nml_stickY * -lim));
}

static inline void updatePitch(VcWork* p, f32 lo, f32 hi) {
    f32 cur = HSD_JObjGetRotationX(p->joints[1].jobj);
    f32 x = vcGetForwardAccel(p);

    x = -x * p->attr->star.accel_pitch;
    if (x > hi) {
        x = hi;
    } else if (x < -lo) {
        x = -lo;
    }
    vcSetJointRotX(p, 1, approach(p, cur, x));
}

void vcStarUpdateAccelPitch(VcWork* p) {
    updatePitch(p, 0.017453292f * p->attr->star.pitch_max_down, 0.017453292f * p->attr->star.pitch_max_up);
}

void vcStarUpdateRoll(VcWork* p) {
    updateRoll(p, 0.017453292f * p->attr->star.roll_max);
}

void vcStarUpdatePushRoll(VcWork* p) {
    updateRoll(p, 0.017453292f * p->attr->star.roll_max * p->attr->star.push_roll_scale);
}

void vcStarLevelBody(VcWork* p) {
    updatePitch(p, 0.0f, 0.0f);
    updateRoll(p, 0.0f);
}

void vcRotateDuringCharge(VcWork* p) {
    Vec3 v;
    Vec3 d;
    f32 spd;
    f32 a;
    f32 lim;
    VcAttr* q;
    if (p->ground_contact) {
        spd = PSVECMag(&p->vel);
        q = p->attr;
        if (spd <= q->star.ground_turn_slow_speed) {
            a = q->star.ground_turn_slow;
        } else {
            spd = vcCalcRatio(spd - q->star.ground_turn_slow_speed, p->top_speed_current);
            q = p->attr;
            a = floatLerp(q->star.ground_turn_lo, q->star.ground_turn_hi, spd);
        }
        a *= -p->nml_stickY;
        a *= floatLerp(1.0f, p->attr->star.ground_turn_traction, p->ground_traction);
    } else {
        spd = vcGetSpeedRatio(p);
        q = p->attr;
        a = -p->nml_stickY * floatLerp(q->star.air_turn_lo, q->star.air_turn_hi, spd);
        lim = vcGetSlipAngle(p);
        if (lim >= 0.017453292f * p->attr->star.air_slip_angle) {
            v = p->forward;
            lbvector_RotateAboutAxis(&v, &p->up, a);
            lbvector_ProjectOntoPlane(&p->up, &p->vel, &d);
            if (lbvector_AngleBetween(&d, &v) > lim) {
                a *= p->attr->star.air_slip_turn_scale;
            }
        }
    }
    if (p->rough_ratio) {
        a *= p->rough_scale * p->param.rough_turn_scale;
    }
    v = p->forward;
    lbvector_RotateAboutAxis(&v, &p->up, a);
    vcSetOrientation(p, &v, &p->up);
}

void vcStarTurnDownhill(VcWork* p) {
    Vec3 v;
    if (!p->ground_contact && vcGetProbeNormal(p, &v) != 0) {
        vcTurnDownhill(p, &v);
    }
}

static inline f32 getSlipRatio(VcWork* const p) {
    f32 r = vcGetSlipAngle(p) / (0.017453292f * p->attr->star.air_slip_angle);
    if (r > 1.0f) {
        r = 1.0f;
    }
    return r;
}

void vcStarApplyAirSideBrake(VcWork* p) {
    Vec3 sum;
    Vec3 proj;
    Vec3 perp;
    Vec3 res;
    Vec3 v;
    Vec3* n;
    VcAttr* q;
    f32 dot;
    f32 len;
    f32 r;
    f32 lim;
    f32 s;
    f32 dx;
    f32 dy;
    f32 dz;
    if (!p->ground_contact) {
        sum.x = p->vel.x + p->accel.x;
        sum.y = p->vel.y + p->accel.y;
        sum.z = p->vel.z + p->accel.z;
        if (PSVECMag(&sum) > 1e-05f) {
            n = &p->forward;
            dot = n->x * sum.x + n->y * sum.y + n->z * sum.z;
            if (dot < 0.0f) {
                dot = 0.0f;
            }
            proj.x = n->x * dot;
            proj.y = n->y * dot;
            proj.z = n->z * dot;
            perp.x = sum.x - proj.x;
            perp.y = sum.y - proj.y;
            perp.z = sum.z - proj.z;
            len = PSVECMag(&perp);
            r = getSlipRatio(p);
            q = p->attr;
            lim = q->star.air_side_brake;
            lim *= floatLerp(1.0f, q->star.air_side_brake_slip, r);
            vcGetProbeNormal(p, &v);
            dot = v.x * p->gravity_up.x + v.y * p->gravity_up.y + v.z * p->gravity_up.z;
            if (dot < 0.0f) {
                dot = 0.0f;
            }
            lim *= dot;
            if (len > lim) {
                s = (len - lim) / len;
                res.x = perp.x * s + proj.x;
                res.y = perp.y * s + proj.y;
                res.z = perp.z * s + proj.z;
            } else {
                res = proj;
            }
            dx = res.x - sum.x;
            dy = res.y - sum.y;
            dz = res.z - sum.z;
            p->accel.x += dx;
            p->accel.y += dy;
            p->accel.z += dz;
        }
    }
}

/* accelerate along forward by the ground thrust, scaled by the slip angle and changed by a slope; with ground_contact set the contact
 * table gives the acceleration instead. The pool has its pi/2, 0.25f and 2.0f ahead of vcStarCalcGroundThrust's 0.5f */
static void addGroundThrust(VcWork* p, f32 thrust) {
    Vec3 n;
    f32 v;
    f32 d;
    f32 ratio = vcGetSlipAngle(p) / 1.5707963267948966;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    if (p->ground_contact) {
        d = lbvector_LerpFloatTableSample(p->attr->star.contact_accel, 0.25f, vcGetSpeedRatio(p));
        v = ratio * (p->attr->star.contact_accel_slip - d) + d;
    } else {
        v = thrust * (ratio * (p->attr->star.slip_accel_scale - 1.0f) + 1.0f);
        if (vcStarGetSlopeGravity(p, &n) != 0) {
            d = p->forward.x * n.x + p->forward.y * n.y + p->forward.z * n.z;
            d = -d;
            if (d > 0.0f) {
                v += d * p->param.slope_speed_up;
            } else if (d < 0.0f) {
                v += d * (2.0f - p->param.slope_speed_down);
            }
        }
    }
    if (v > 0.0f) {
        vcStarAddAccel(p, v);
    }
    p->accel.x = p->forward.x * v + p->accel.x;
    p->accel.y = p->forward.y * v + p->accel.y;
    p->accel.z = p->forward.z * v + p->accel.z;
}

f32 vcStarCalcGroundThrust(VcWork* p, f32 a, f32 b, f32 c) {
    f32 base;
    f32 add;
    f32 max;
    f32 m;
    f32 r;
    f32 t;
    add = c + p->param.top_speed_ground;
    base = p->var_top_speed_range;
    max = base + add;
    t = a / max;
    if (t > 1.0f) {
        t = 1.0f;
    }
    if (t > 0.5f) {
        t = (t - 0.5f) / 0.5f;
        r = vcCalcDrag(base * t + add, b);
    }
    m = p->attr->star.ground_accel;
    if (r < m) {
        r = m;
    }
    if (r > max) {
        r = max;
    }
    r = p->var_low_speed_accel * (1.0f - t) + r;
    return r;
}

void vcStarApplyGroundThrust(VcWork* p) {
    addGroundThrust(p, vcStarCalcGroundThrust(p, PSVECMag(&p->vel), p->thrust, p->var_top_speed_add + p->trail_force));
}

void vcStarAddBoostAccel(VcWork* p) {
    f32 v;
    f32 t = p->charge_value;
    if (vcUpdateBoostGain(p, &v) != 0) {
        p->engine_boost_frames = p->sound.star->engine_boost_frames;
        p->engine_boost_charge = t;
    }
    vcStarAddAccel(p, v);
}

void vcStarAddDashAccel(VcWork* p) {
    vcStarAddAccel(p, vcApplyDash(p));
}

void vcStarAddAccelBonus(VcWork* p) {
    vcStarAddAccel(p, vcApplyAccelBonus(p));
}

s32 vcStarGetSlopeGravity(VcWork* p, Vec3* out) {
    Vec3 v;
    vcGetGravityAccel(p, out);
    vcGetProbeNormal(p, &v);
    if (p->gravity_dir.x * v.x + p->gravity_dir.y * v.y + p->gravity_dir.z * v.z <= 0.0f) {
        lbvector_ProjectOntoPlane(&v, out, out);
        return 1;
    }
    return 0;
}

void vcStarApplySlopeGravity(VcWork* p) {
    Vec3 v;
    Vec3 n;
    vcGetGravityAccel(p, &v);
    vcGetProbeNormal(p, &n);
    if (p->gravity_dir.x * n.x + p->gravity_dir.y * n.y + p->gravity_dir.z * n.z <= 0.0f) {
        lbvector_ProjectOntoPlane(&n, &v, &v);
    }
    p->accel.x += v.x;
    p->accel.y += v.y;
    p->accel.z += v.z;
}

void vcStarApplyFriction(VcWork* p) {
    Vec3 sum;
    Vec3 d;
    Vec3 pos;
    f32 len;
    f32 lim;
    f32 t;
    f32 lo;
    f32 s;
    if (p->ground_contact) {
        sum.x = p->vel.x + p->accel.x;
        sum.y = p->vel.y + p->accel.y;
        sum.z = p->vel.z + p->accel.z;
        t = vcCalcRatio(PSVECMag(&sum), p->top_speed_current);
        lo = lbvector_LerpFloatTableSample(&p->attr->star.friction_slick[0], 0.25f, t);
        lim = lbvector_LerpFloatTableSample(&p->attr->star.friction[0], 0.25f, t);
        lim = p->ground_traction * (lim - lo) + lo;
        s = vcGetSlipAngle(p) / 1.5707963267948966;
        if (s > 1.0f) {
            s = 1.0f;
        }
        lim *= s * (p->attr->star.friction_slip_scale - 1.0f) + 1.0f;
        if (PSVECMag(&p->vel) >= p->param.top_speed_ground) {
            lim *= p->attr->star.friction_top_scale;
        }
        if (p->star.frame < p->attr->star.land_frames) {
            lim *= p->attr->star.land_friction_scale;
        }
        pos = p->ground_normal;
        lbvector_ProjectOntoPlane(&pos, &sum, &d);
        len = PSVECMag(&d);
        if (len > 1e-05f) {
            if (lim > len) {
                lbvector_ProjectOntoPlane(&pos, &p->vel, &d);
                p->accel.x = -d.x;
                p->accel.y = -d.y;
                p->accel.z = -d.z;
            } else {
                vecScaleBy(&d, (len - lim) / len);
                p->accel.x = d.x - p->vel.x;
                p->accel.y = d.y - p->vel.y;
                p->accel.z = d.z - p->vel.z;
            }
        }
        p->star.frame++;
        return;
    }
    p->star.frame = 0;
}

void vcStarApplyPushForwardBrake(VcWork* p) {
    Vec3 sum;
    Vec3 pos;
    Vec3 d;
    f32 len;
    f32 lim;
    f32 s;
    lim = stc_vcCommonParam->push_forward_brake;
    sum.x = p->vel.x + p->accel.x;
    sum.y = p->vel.y + p->accel.y;
    sum.z = p->vel.z + p->accel.z;
    pos = p->ground_normal;
    lbvector_ProjectOntoPlane(&pos, &sum, &d);
    len = PSVECMag(&d);
    if (len > 1e-05f) {
        if (lim > len) {
            lbvector_ProjectOntoPlane(&pos, (Vec3*)(&p->vel), &d);
            p->accel.x = -d.x;
            p->accel.y = -d.y;
            p->accel.z = -d.z;
            return;
        }
        vecScaleBy(&d, (len - lim) / len);
        p->accel.x = d.x - p->vel.x;
        p->accel.y = d.y - p->vel.y;
        p->accel.z = d.z - p->vel.z;
    }
}

void vcStarApplyStopBrake(VcWork* p) {
    VcAttr* q;
    if (!p->prev_fwd_accel_sum) {
        q = p->attr;
        if (!q->star.ground_accel && PSVECMag(&p->vel) < q->star.stop_speed) {
            vcApplyBrake(p, p->attr->star.stop_brake);
        }
    }
}

void vcStarAlignUp(VcWork* p) {
    Vec3 v;
    if (vcGetProbeNormal(p, &v) == 0) {
        v = p->gravity_up;
    }
    lbvector_Slerp(&p->up, &v, p->attr->star.up_align_rate, &v);
    vcSetOrientation(p, &p->forward, &v);
}

void vcApplyLiftPush(VcWork* p, f32 v) {
    f32 n;
    f32 cur;
    f32 max;
    if (v > 0.0f) {
        if (p->lift_accum < 0.0f) {
            p->lift_accum = 0.0f;
        }
        cur = p->lift_accum;
        max = p->lift_max;
        n = cur + v;
        if (n > max) {
            v = max - cur;
            p->lift_accum = max;
        } else {
            p->lift_accum = n;
        }
    } else {
        p->lift_accum += v;
        if (p->lift_accum < 0.0f) {
            p->lift_accum = 0.0f;
        }
    }
    p->push_vel.x = p->up.x * v;
    p->push_vel.y = p->up.y * v;
    p->push_vel.z = p->up.z * v;
    p->lift_offset = -p->lift_accum;
}

void vcStarApplyLiftRise(VcWork* p) {
    f32 n;
    f32 cur;
    f32 v;
    f32 max;
    v = p->attr->star.lift_rise;

    if (v > 0.0f) {
        if (p->lift_accum < 0.0f) {
            p->lift_accum = 0.0f;
        }
        cur = p->lift_accum;
        max = p->lift_max;
        n = cur + v;
        if (n > max) {
            v = max - cur;
            p->lift_accum = max;
        } else {
            p->lift_accum = n;
        }
    } else {
        p->lift_accum += v;
        if (p->lift_accum < 0.0f) {
            p->lift_accum = 0.0f;
        }
    }
    p->push_vel.x = p->up.x * v;
    p->push_vel.y = p->up.y * v;
    p->push_vel.z = p->up.z * v;
    p->lift_offset = -p->lift_accum;
}

static inline f32 calcAirThrust(VcWork* p, f32 a, f32 b, f32 c) {
    f32 max;
    f32 t;
    max = c + p->param.top_speed_air;
    t = a / max;
    if (t > 1.0f) {
        t = 1.0f;
    }
    if (t > 0.5f) {
        return vcCalcDrag(max, b);
    }
    return p->attr->star.air_accel;
}

static inline f32 getAirRecoverWeight(VcWork* p) {
    f32 t;
    if (!p->star.ceiling_hit && p->attr->star.air_recover_len) {
        t = p->air_frames / p->attr->star.air_recover_len;
        if (t >= 1.0f) {
            return 0.0f;
        }
        return 1.0f - t;
    }
    return 0.0f;
}

void vcStarApplyAirThrust(VcWork* p) {
    Vec3 a;
    Vec3 res;
    Vec3 o;
    Vec3 dv;
    f32 v;
    f32 d;
    f32 w;
    f32 k;
    f32 t;
    v = calcAirThrust(p, PSVECMag((Vec3*)(&p->vel)), p->thrust, p->var_top_speed_add + p->trail_force);
    d = p->gravity_up.x * p->base_forward.x + p->gravity_up.y * p->base_forward.y + p->gravity_up.z * p->base_forward.z;
    if (d > 0.0f) {
        v *= d * (p->attr->star.air_accel_fwd - 1.0f) + 1.0f;
    } else if (d < 0.0f) {
        v *= -d * (p->attr->star.air_accel_back - 1.0f) + 1.0f;
    }
    p->fwd_accel_sum += v;
    a.x = p->base_forward.x * v;
    a.y = p->base_forward.y * v;
    a.z = p->base_forward.z * v;
    if (lbvector_ProjectOntoPlane((Vec3*)(&p->gravity_up), &a, &o) > 0.0f) {
        dv.x = a.x - o.x;
        dv.y = a.y - o.y;
        dv.z = a.z - o.z;
        w = getAirRecoverWeight(p);
        dv.x *= w;
        dv.y *= w;
        dv.z *= w;
        res.x = o.x + dv.x;
        res.y = o.y + dv.y;
        res.z = o.z + dv.z;
    } else {
        res = a;
    }
    p->accel.x += res.x;
    p->accel.y += res.y;
    p->accel.z += res.z;
}

void vcStarSetPushAlongGravity(VcWork* p, f32 s) {
    p->push_vel.x = p->gravity_dir.x * s;
    p->push_vel.y = p->gravity_dir.y * s;
    p->push_vel.z = p->gravity_dir.z * s;
}

void fn_801ED748(VcWork* p)
{
}

static inline void addPushDelta(VcWork* p, Vec3* a, Vec3* b) {
    Vec3 d;
    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    p->accel.x += d.x;
    p->accel.y += d.y;
    p->accel.z += d.z;
}

void vcStarApplyGroundPush(VcWork* p) {
    Vec3 e;
    Vec3 d;
    Vec3 out1;
    Vec3 pos1;
    Vec3 out2;
    Vec3 pos2;
    s32 id;
    f32 r;
    f32 s;
    f32 f;
    f32 s2;
    if (p->ground_contact) {
        id = p->cur_ground_tri;
        s = r = 1.0f;
        pos1 = p->ground_pos;
    } else {
        id = p->probe_tri;
        s = p->attr->star.probe_part_push;
        r = p->attr->star.probe_part_align;
        pos1 = p->probe_pos;
    }
    if (id != -1 && grIsMoveFace(id) != 0) {
        f = mpGetFaceMoveDelta(&pos1, id, &out1, &p->forward, &p->up, &d, &e);
        if (f) {
            f *= s;
            p->ground_push.push.x = out1.x * f;
            p->ground_push.push.y = out1.y * f;
            p->ground_push.push.z = out1.z * f;
        }
        lbvector_Slerp(&p->forward, &d, r, &d);
        vcSetOrientation(p, &d, &e);
    }
    p->ground_push.id = id;
    if (p->ground_push.prev_id != -1 && fn_grIsConveyorFace(p->ground_push.prev_id) != 0 && (p->ground_push.id == -1 || grIsConveyorFaceChanged(p->ground_push.id, p->ground_push.prev_id) != 0)) {
        addPushDelta(p, &p->ground_push.prev_push, &p->ground_push.push);
    }
    if (p->ground_contact) {
        id = p->cur_ground_tri;
        s2 = 1.0f;
        pos2 = p->ground_pos;
    } else {
        id = p->probe_tri;
        s2 = p->attr->star.probe_conveyor_push;
        pos2 = p->probe_pos;
    }
    if (id != -1) {
        f = mpGetConveyorSpeed(&pos2, id, &out2);
        if (f) {
            f *= s2;
            p->conveyor_push.push.x = out2.x * f;
            p->conveyor_push.push.y = out2.y * f;
            p->conveyor_push.push.z = out2.z * f;
        }
    }
    p->conveyor_push.id = id;
    if (p->conveyor_push.prev_id != -1 && fn_grIsConveyorFace(p->conveyor_push.prev_id) != 0 && (p->conveyor_push.id == -1 || grIsConveyorFaceChanged(p->conveyor_push.id, p->conveyor_push.prev_id) != 0)) {
        addPushDelta(p, &p->conveyor_push.prev_push, &p->conveyor_push.push);
    }
}

void vcAddLift(VcWork* p, f32 v) {
    f32 a;
    f32 m;
    p->lift_accum += v;
    a = p->lift_accum;
    m = p->lift_max;
    if (a > m) {
        p->lift_accum = m;
        return;
    }
    if (a < 0.0f) {
        p->lift_accum = 0.0f;
    }
}

void vcStarApplyRailFriction(VcWork* p) {
    f32 t;
    f32 lo;
    f32 v;
    f32 cur;
    if (p->ground_contact) {
        t = vcGetRailSpeedRatio(p);
        lo = lbvector_LerpFloatTableSample(&p->attr->star.friction_slick[0], 0.25f, t);
        v = lbvector_LerpFloatTableSample(&p->attr->star.friction[0], 0.25f, t);
        v = p->ground_traction * (v - lo) + lo;
        cur = p->mv.rail.speed;
        if (cur >= p->param.top_speed_ground) {
            v *= p->attr->star.friction_top_scale;
        }
        if (cur < v) {
            p->mv.rail.speed = 0.0f;
            return;
        }
        if (cur > 0.0f) {
            v = -v;
        }
        p->mv.rail.speed += v;
    }
}

void vcStarAddRailBoostAccel(VcWork* p) {
    f32 v;
    f32 t = p->charge_value;
    if (vcApplyChargeBoost(p, &v) != 0) {
        p->engine_boost_frames = p->sound.star->engine_boost_frames;
        p->engine_boost_charge = t;
    }
    vcStarAddAccel(p, v);
}

void vcStarAddRailDash(VcWork* p) {
    if (vcApplyRailDash(p) != 0) {
        vcStarAddAccel(p, p->dash_amount);
    }
}

void vcStarAddRailAccelBonus(VcWork* p) {
    f32 f;
    if (vcApplyRailAccelBonus(p, &f)) {
        vcStarAddAccel(p, f);
    }
}

void vcStarAddRailThrust(VcWork* p) {
    vcStarAddAccel(p, vcApplyRailThrust(p));
}

void vcStarUpdateSkidLevel(VcWork* p) {
    if (!p->ground_contact) {
        VcAttr* d = p->attr;
        vcSetSkidLevel(p, 0.017453292f * d->star.air_skid_angle, 0.017453292f * d->star.air_slip_angle, d->star.air_skid_level, d->star.air_skid_speed_scale);
    } else {
        vcUpdateSkidLevel(p);
    }
}

void vcStarUpdateDashZone(VcWork* p) {
    f32 f = vcUpdateDashZone(p);
    p->star.var_thrust_sum += f;
}
