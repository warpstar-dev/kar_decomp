#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/flagbits.h"
#include "game/vcdata.h"
#include "game/vcwork.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/vecinline.h"

static inline f32 lerp(f32 t, f32 a, f32 b) { return t * (b - a) + a; }

static inline f32 getDot(VcWork* p) {
    Vec3 v;
    f32 f;
    lbvector_ProjectOntoPlane(&p->base_forward, &p->ground_normal, &v);
    f = PSVECMag(&v);
    if (f > 0.00001f) {
        f32 inv = 1.0f / f;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
        f = lbvector_AngleBetweenUnit(&p->base_up, &v);
    } else {
        f = 0.0f;
    }
    return f;
}

static inline void apply_(VcWork* p, f32 old, f32 acc) {
    p->wheel.steer += acc;
    if (old * p->wheel.steer < 0.0f) {
        p->wheel.steer = 0.0f;
    }
}

static inline f32 getLim(VcWork* p, f32 v) {
    f32 lim = 0.017453292f * p->attr->wheel.steer_max * fabs(v);
    if (p->charge_held != 0) {
        lim *= p->attr->wheel.steer_charge_scale;
    }
    return lim;
}

static inline void applyBlk(VcWork* p, MpContactPush* blk) {
    Vec3 d;
    if (blk->prev_id != -1 && fn_grIsConveyorFace(blk->prev_id) != 0 &&
        (blk->id == -1 || grIsConveyorFaceChanged(blk->id, blk->prev_id) != 0)) {
        d.x = blk->prev_push.x - blk->push.x;
        d.y = blk->prev_push.y - blk->push.y;
        d.z = blk->prev_push.z - blk->push.z;
        p->accel.x = p->accel.x + d.x;
        p->accel.y = p->accel.y + d.y;
        p->accel.z = p->accel.z + d.z;
    }
}

s32 vcWheelUpdateLandUpright(VcWork* p) {
    Vec3 v;
    if (p->wheel.ground_impact > 0.0405f) {
        f32 d = lbvector_AngleBetweenUnit(&p->up, &p->ground_normal);
        if (d) {
            VcAttr* q = p->attr;
            f32 a = d * q->wheel.land_upright_rate;
            f32 m = 0.017453292f * q->wheel.land_upright_step;
            f32 t;
            if (a > m) {
                t = m / d;
            } else {
                t = a / d;
            }
            lbvector_Slerp(&p->up, &p->ground_normal, t, &v);
            vcSetOrientation(p, &p->forward, &v);
        }
        p->wheel.ground_impact = p->wheel.ground_impact - p->attr->wheel.ground_impact_decay;
        return 1;
    }
    return 0;
}

void vcWheelUpdateSteer(VcWork* p) {
    f32 t = vcGetSpeedRatio(p);
    f32 v;
    f32 old;
    f32 c;
    f32 x;
    f32 acc;
    f32 lim;
    VcAttr* q;
    if (p->wheel.steer) {
        c = fabs((f32)(p->wheel.steer / 1.5707963267948966));
        if (c > 1.0f) {
            c = 1.0f;
        }
        q = p->attr;
        x = 0.017453292f * (c * q->wheel.steer_return_angle + lerp(t, q->wheel.steer_return_lo, q->wheel.steer_return_hi));
        old = p->wheel.steer;
        apply_(p, old, old > 0.0f ? -x : x);
    }
    v = p->nml_stickY;
    if (v) {
        q = p->attr;
        acc = 0.017453292f * lerp(t, q->wheel.steer_rate_lo, q->wheel.steer_rate_hi);
        if (v < 0.0f) {
            acc = -acc;
        }
        lim = getLim(p, v);
        if (acc > 0.0f) {
            if (p->wheel.steer < lim) {
                p->wheel.steer = p->wheel.steer + acc;
                if (p->wheel.steer > lim) {
                    p->wheel.steer = lim;
                }
            }
        } else {
            lim = -lim;
            if (p->wheel.steer > lim) {
                p->wheel.steer = p->wheel.steer + acc;
                if (p->wheel.steer < lim) {
                    p->wheel.steer = lim;
                }
            }
        }
    }
    vcSetJointRotZ(p, 1, p->wheel.steer);
}

void vcWheelTurnDownhill(VcWork* p) {
    vcTurnDownhill(p, &p->ground_normal);
}

void vcWheelApplySteerTurn(VcWork* p) {
    Vec3 v;
    f32 s;
    f32 k;
    VcAttr* q;
    if (p->wheel.steer) {
        v = p->forward;
        if (PSVECMag(&p->vel) <= (q = p->attr)->wheel.turn_slow_speed) {
            s = q->wheel.turn_scale_slow;
        } else {
            s = vcGetSpeedRatio(p);
            q = p->attr;
            s = lerp(s, q->wheel.turn_scale_lo, q->wheel.turn_scale_hi);
            if (p->charge_held != 0) {
                s *= q->wheel.turn_scale_charge;
            }
            k = vcGetSlipAngle(p) / 1.5707963267948966;
            if (k > 1.0f) {
                k = 1.0f;
            }
            s *= k * (p->attr->wheel.turn_scale_slip - 1.0f) + 1.0f;
            if (p->rough_ratio) {
                s *= p->rough_scale * p->param.rough_turn_scale;
            }
        }
        lbvector_RotateAboutAxis(&v, &p->up, -p->wheel.steer * s);
        vcSetOrientation(p, &v, &p->up);
    }
}

void vcWheelCalcTireGrip(VcWork* p, f32* outA, f32* outB, f32 a, f32 b, f32 c, f32 d) {
    f32 r = 0.0f;
    f32 ab = fabs(b);
    f32 lim;
    f32 x;
    f32 y;
    f32 e;
    f32 m;
    f32 z;
    VcAttr* q;
    VcAttr* q2;
    if (ab < 0.00001f) {
        *outA = r;
        *outB = r;
    } else {
        if (p->charge_held != 0) {
            lim = p->attr->wheel.grip_charge;
        } else {
            lim = p->attr->wheel.grip;
        }
        lim *= d * vcWheelGetTraction(p);
        if (ab > lim) {
            q = p->attr;
            x = d * (q->wheel.slide_grip * vcWheelGetTraction(p));
            q2 = p->attr;
            m = q2->wheel.skid_max;
            r = ab - x;
            if (r > m) {
                x = ab - m;
                r = m;
                if (x > lim) {
                    x = lim;
                }
            }
            y = x;
            if (b < 0.0f) {
                y = -x;
                e = y;
            } else if (c > 0.0f && b > c) {
                e = x * q2->wheel.var_skid_spin_scale;
                if (e > b - c) {
                    e = b - c;
                }
            }
            z = (c - e) / (f32)(3.141592653589793 * (2.0f * q2->wheel.wheel_radius));
        } else {
            y = b;
            z = (a + b) / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius)) - p->wheel.spin;
        }
        *outB = z;
        *outA = y;
    }
    p->wheel.skid_level = r;
    p->slip = r;
}

f32 vcWheelCalcGroundThrust(VcWork* p, f32 lo, f32 dist, f32 speed, f32 add) {
    f32 sp;
    f32 b = p->param.top_speed_ground;
    f32 a;
    f32 hi;
    f32 t;
    b = add + b;
    a = p->var_top_speed_range;
    hi = a + b;
    t = dist / hi;
    if (t > 1.0f) {
        t = 1.0f;
    }
    if (t > 0.5f) {
        t = (t - 0.5f) / 0.5f;
        sp = vcCalcDrag(a * t + b, speed);
    }
    if (sp < lo) {
        sp = lo;
    }
    if (sp > hi) {
        sp = hi;
    }
    return p->var_low_speed_accel * (1.0f - t) + sp;
}

static inline s32 getDir(VcWork* p, Vec3* v) {
    if (vcIsGroundOverhead(p) == 0) {
        lbvector_ProjectOntoPlane(&p->ground_normal, v, v);
        return 1;
    }
    return 0;
}

static inline f32 __ir1(f32 v) { return v; }
void vcWheelApplyGroundThrust(VcWork* p, f32 x) {
    Vec3 n;
    Vec3 v;
    f32 r;
    f32 t;
    f32 hi;
    f32 lo;
    f32 m;
    f32 b2;
    f32 b;
    f32 w;
    f32 d;
    f32 sp;
    f32 dv;
    f32 dp;
    f32 f;
    f32 a;
    VcAttr* q;
    f32 base;
    vcWheelGetGroundForward(p, &n);
    {
        Vec3 nv;
        vecAdd(&nv, &p->vel, &p->accel);
        dv = vlInner(&n, &nv);
    }
    dp = vlInner(&n, &p->vel);
    m = p->thrust;
    base = p->var_top_speed_add + p->trail_force;
    lo = vcWheelGetAccel(p);
    b2 = base + p->param.top_speed_ground;
    w = p->var_top_speed_range;
    hi = w + b2;
    r = dp / hi;
    if (r > 1.0f) {
        r = 1.0f;
    }
    if (r > 0.5f) {
        r = (r - 0.5f) / 0.5f;
        sp = vcCalcDrag(w * r + b2, m);
    }
    if (sp < lo) {
        sp = lo;
    }
    if (sp > hi) {
        sp = hi;
    }
    q = p->attr;
    sp = __ir1(p->var_low_speed_accel * (1.0f - r) + sp);
    dp = sp + (p->wheel.spin * (f32)(3.141592653589793 * (2.0f * q->wheel.wheel_radius)) - dp);
    vcGetGravityAccel(p, &v);
    if (getDir(p, &v)) {
        d = -vlInner(&p->forward, &v);
        if (d > 0.0f) {
            dp = d * p->param.slope_speed_up + dp;
        } else if (d < 0.0f) {
            dp = d * (2.0f - p->param.slope_speed_down) + dp;
        }
    }
    f = getDot(p);
    if (f >= p->wheel.charge_steer_max) {
        t = 1.0f;
    } else {
        t = f / p->wheel.charge_steer_max;
    }
    q = p->attr;
    t = t * (q->wheel.drive_lean_scale - 1.0f) + 1.0f;
    dp *= t;
    vcWheelCalcTireGrip(p, &a, &b, dv, dp, sp * t, x);
    vecAddScaled(&p->accel, &n, a);
    vcWheelAddAccelAndSpin(p, a, b);
}

void vcWheelApplyPushThrust(VcWork* p, f32 x) {
    Vec3 n;
    f32 b;
    f32 a;
    f32 dp;
    f32 dv;
    f32 t;
    f32 lerp;
    VcAttr* q;
    vcWheelGetGroundForward(p, &n);
    {
        Vec3 nv;
        vecAdd(&nv, &p->vel, &p->accel);
        dv = vlInner(&n, &nv);
    }
    dp = vlInner(&n, &p->vel);
    t = vcGetSlipAngle(p) / 1.5707963267948966;
    if (t > 1.0f) {
        t = 1.0f;
    }
    q = p->attr;
    lerp = t * (q->wheel.var_push_accel_slip - q->wheel.var_push_accel) + q->wheel.var_push_accel;
    vcWheelCalcTireGrip(p, &a, &b, dv, lerp + (p->wheel.spin * (f32)(3.141592653589793 * (2.0f * q->wheel.wheel_radius)) - dp), lerp, x);
    vecAddScaled(&p->accel, &n, a);
    vcWheelAddAccelAndSpin(p, a, b);
}

void vcWheelAddBoostAccel(VcWork* p) {
    f32 out;
    f32 t = p->charge_value;
    if (vcUpdateBoostGain(p, &out) != 0) {
        p->engine_boost_frames = p->sound.wheel->engine_boost_frames;
        p->engine_boost_charge = (s32)t;
    }
    vcWheelAddAccel(p, out);
}

void vcWheelAddDashAccel(VcWork* p) {
    vcWheelAddAccel(p, vcApplyDash(p));
}

void vcWheelAddAccelBonus(VcWork* p) {
    vcWheelAddAccel(p, vcApplyAccelBonus(p));
}

void vcWheelApplyBrake(VcWork* p, f32 x) {
    Vec3 n;
    Vec3 pv;
    f32 b;
    f32 a;
    f32 dp;
    f32 dv;
    f32 s;
    f32 abs_s;
    f32 lim;
    f32 sp;
    f32 t;
    f32 c;
    VcAttr* q;
    f32 z;
    vcWheelGetGroundForward(p, &n);
    vecAdd(&pv, &p->vel, &p->accel);
    dv = vlInner(&n, &pv);
    dp = vlInner(&n, &p->vel);
    s = p->wheel.spin * (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius));
    abs_s = fabs(s);
    sp = vcCalcRatio(PSVECMag(&pv), p->top_speed_current);
    lim = lbvector_LerpFloatTableSample(&p->attr->wheel.brake_slick[0], 0.25f, sp);
    t = lbvector_LerpFloatTableSample(&p->attr->wheel.brake[0], 0.25f, sp);
    lim += p->ground_traction * (t - lim);
    t = vcGetSlipAngle(p) / 1.5707963267948966;
    if (t > 1.0f) {
        t = 1.0f;
    }
    q = p->attr;
    lim *= t * (q->wheel.brake_slip_scale - 1.0f) + 1.0f;
    if (lim > abs_s) {
        lim = abs_s;
    }
    if (s > 0.0f) {
        lim = -lim;
    }
    if (p->var_wall_launched) {
        c = lim;
    } else {
        c = s - dp;
        if ((dp > 0.0f && c > 0.0f) ||
            (dp < (z = 0.0f) && c < z)) {
            c = lim;
        } else {
            c = c + lim;
        }
    }
    vcWheelCalcTireGrip(p, &a, &b, dv, c, lim, x);
    if (dv * a <= 0.0f && fabs(a) > fabs(dv)) {
        p->wheel.spin = 0.0f;
        a = -dv;
    } else {
        vcWheelAddSpin(p, b);
    }
    vecAddScaled(&p->accel, &n, a);
}

void vcWheelApplyPushForwardBrake(VcWork* p) {
    Vec3 n;
    f32 a;
    f32 b;
    f32 d;
    f32 lim;
    vcWheelGetGroundForward(p, &n);
    d = n.x * (p->vel.x + p->accel.x) +
        n.y * (p->vel.y + p->accel.y) +
        n.z * (p->vel.z + p->accel.z);
    lim = stc_vcCommonParam->push_forward_brake;
    if (d > 0.0f) {
        lim = -lim;
    }
    vcWheelCalcTireGrip(p, &a, &b, d, lim, lim, 1.0f);
    if (d * a <= 0.0f && fabs(a) > fabs(d)) {
        p->wheel.spin = 0.0f;
        a = -d;
    } else {
        vcWheelAddSpin(p, b);
    }
    vecAddScaled(&p->accel, &n, a);
}

void vcWheelGetGroundForward(VcWork* p, Vec3* out) {
    Vec3 d;
    f32 r;
    f32 len;
    Vec3* a;
    Vec3* b;
    r = lbvector_ProjectOntoPlane(&p->ground_normal, &p->forward, &d);
    len = PSVECMag(&d);
    if (len > 0.00001f) {
        a = &p->ground_normal;
        b = &p->up;
        if (a->x * b->x + a->y * b->y + a->z * b->z < 0.0f) {
            len = -len;
        }
    } else {
        lbvector_ProjectOntoPlane(&p->ground_normal, &p->up, &d);
        len = PSVECMag(&d);
        if (r < 0.0f) {
            len = -len;
        }
    }
    vecScale(out, &d, 1.0f / len);
}

void vcWheelApplySideGrip(VcWork* p) {
    Vec3 pv;
    Vec3 along;
    Vec3 perp;
    Vec3 res;
    Vec3 side;
    Vec3 n;
    Vec3 tmp;
    f32 f;
    f32 len;
    f32 d;
    f32 s;
    f32 lim;
    f32 t;
    VcAttr* q;
    pv.x = p->vel.x + p->accel.x;
    pv.y = p->vel.y + p->accel.y;
    pv.z = p->vel.z + p->accel.z;
    len = PSVECMag(&pv);
    if (len > 0.00001f) {
        vcWheelGetGroundForward(p, &n); /* auto-inlined: defined above */
        d = n.x * pv.x + n.y * pv.y + n.z * pv.z;
        along.x = n.x * d;
        along.y = n.y * d;
        along.z = n.z * d;
        perp.x = pv.x - along.x;
        perp.y = pv.y - along.y;
        perp.z = pv.z - along.z;
        lbvector_CrossNormalize(&p->ground_normal, &n, &side);
        q = p->attr;
        s = len * -(p->wheel.steer * q->wheel.steer_side_scale / 1.5707963267948966);
        tmp.x = side.x * s;
        tmp.y = side.y * s;
        tmp.z = side.z * s;
        perp.x = perp.x + tmp.x;
        perp.y = perp.y + tmp.y;
        perp.z = perp.z + tmp.z;
        len = PSVECMag(&perp);
        f = getDot(p);
        if (f >= p->wheel.charge_steer_max) {
            t = 1.0f;
        } else {
            t = f / p->wheel.charge_steer_max;
        }
        q = p->attr;
        lim = t * (q->wheel.side_grip_lean - q->wheel.side_grip) + q->wheel.side_grip;
        lim *= vcWheelGetTraction(p);
        if (p->charge_held != 0) {
            lim *= p->attr->wheel.side_grip_charge;
        }
        if (len > lim) {
            t = (len - lim) / len;
            perp.x *= t;
            perp.y *= t;
            perp.z *= t;
            res.x = perp.x + along.x;
            res.y = perp.y + along.y;
            res.z = perp.z + along.z;
        } else {
            res = along;
        }
        tmp.x = res.x - pv.x;
        tmp.y = res.y - pv.y;
        tmp.z = res.z - pv.z;
        p->accel.x = p->accel.x + tmp.x;
        p->accel.y = p->accel.y + tmp.y;
        p->accel.z = p->accel.z + tmp.z;
    }
}

void vcWheelUpdateSpinJoint(VcWork* p)
{
    HSD_JObj* jobj;
    f32 r;
    if (vcWheelUpdateSpinAnim(p) != 0) {
        jobj = p->joints[6].jobj;
        r = HSD_JObjGetRotationX(jobj);
        r += 2.0 * (3.141592653589793 * p->wheel.spin);
        HSD_JObjSetRotationX(jobj, r);
    }
}

void vcWheelClampAccel(VcWork* p) {
    Vec3 v;
    v.x = p->vel.x + p->accel.x;
    v.y = p->vel.y + p->accel.y;
    v.z = p->vel.z + p->accel.z;
    if (lbvector_ClampLength(&v, p->attr->wheel.speed_max) != 0) {
        p->accel.x = v.x - p->vel.x;
        p->accel.y = v.y - p->vel.y;
        p->accel.z = v.z - p->vel.z;
    }
}

void vcWheelSpinUp(VcWork* p) {
    if (vcGetWheelSpinRatio(p) > 1.0f) {
        vcWheelAddSpin(p,
            -0.00219 / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius)));
    } else {
        f32 f = vcWheelGetAccel(p);
        vcWheelAddSpin(p,
            f / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius)));
        if (p->wheel.spin > p->wheel.spin_max) {
            p->wheel.spin = p->wheel.spin_max;
        }
    }
}

#define SCALE(p) ((f32)(3.141592653589793 * (2.0f * (p)->attr->wheel.wheel_radius)))

void vcWheelUpdateAirSpin(VcWork* p) {
    if (p->charge_held == 0) {
        if (vcGetWheelSpinRatio(p) > 1.0f) {
            vcWheelAddSpin(p, -0.00219 / SCALE(p));
        } else {
            f32 f = vcWheelGetAccel(p);
            vcWheelAddSpin(p, f / SCALE(p));
            { f32 m;
            if (p->wheel.spin > (m = p->wheel.spin_max)) {
                p->wheel.spin = m;
            } }
        }
    } else {
        f32 f = vcCalcRatio(p->wheel.spin * SCALE(p), p->top_speed_current);
        f = lbvector_LerpFloatTableSample(&p->attr->wheel.brake[0], 0.25f, f);
        p->wheel.spin -= f / SCALE(p);
        if (p->wheel.spin < 0.0f) {
            p->wheel.spin = 0.0f;
        }
    }
}

void vcWheelAbsorbGroundImpact(VcWork* p) {
    Vec3 v;
    Vec3 out;
    f32 f;
    v = p->vel;
    if (PSVECMag(&v) > 0.00001f) {
        f = lbvector_ProjectOntoPlane(&p->ground_normal, &v, &out);
        if (f < 0.0f) {
            p->wheel.ground_impact -= f;
            p->vel = out;
        }
    }
}

void vcWheelApplyRoughSpeedLoss(VcWork* p) {
    f32 b;
    f32 s;
    f32 d;
    if (p->rough_ratio) {
        d = 1.0f - p->rough_scale;
        s = 1.0f - d * p->param.rough_speed_loss;
        b = vcWheelGetAccel(p);
        vcApplyDragBrake(p, vcCalcDragCoef(p, s * vcGetCurrentTopSpeed(p), b) - p->thrust);
    }
}

#pragma auto_inline off
void vcWheelApplyLandThrust(VcWork* p, f32 a) {
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
    vcWheelApplyGroundThrust(p, a);
    if (p->charge_held != 0) {
        vcWheelApplyBrake(p, a);
    }
    p->vel.x += p->accel.x;
    p->vel.y += p->accel.y;
    p->vel.z += p->accel.z;
}
#pragma auto_inline reset

void vcWheelApplyPerfectLandThrust(VcWork* p) {
    Vec3 v;
    f32 f;
    f32 t;
    VcAttr* q;
    lbvector_ProjectOntoPlane(&p->base_forward, &p->ground_normal, &v);
    f = PSVECMag(&v);
    if (f > 0.00001f) {
        f32 inv = 1.0f / f;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
        f = lbvector_AngleBetweenUnit(&p->base_up, &v);
    } else {
        f = 0.0f;
    }
    if (f >= p->wheel.charge_steer_max) {
        t = 1.0f;
    } else {
        t = f / p->wheel.charge_steer_max;
    }
    q = p->attr;
    vcWheelApplyLandThrust(p, t * (q->wheel.land_grip_lean - q->wheel.land_grip) + q->wheel.land_grip);
}

void vcWheelApplyLanding(VcWork* p) {
    vcProjectVelOntoGround(p);
    vcWheelApplyLandThrust(p, p->attr->wheel.land_grip);
}

void vcWheelUpdateGroundPush(VcWork* vc) {
    Vec3 o2;
    Vec3 o1;
    Vec3 v;
    Vec3 v2;
    f32 f;
    MpContactPush* blk;
    if (vc->ground_contact) {
        if (vc->cur_ground_tri != -1 && grIsMoveFace(vc->cur_ground_tri) != 0) {
            f = mpGetFaceMoveDelta(&vc->ground_pos, vc->cur_ground_tri, &v, &vc->forward, &vc->up, &o1, &o2);
            if (f) {
                blk = &vc->ground_push;
                blk->push.x = v.x * f;
                blk->push.y = v.y * f;
                blk->push.z = v.z * f;
            }
            vcSetOrientation(vc, &o1, &o2);
        }
        vc->ground_push.id = vc->cur_ground_tri;
        applyBlk(vc, &vc->ground_push);
    }
    if (vc->ground_contact) {
        if (vc->cur_ground_tri != -1) {
            f = mpGetConveyorSpeed(&vc->ground_pos, vc->cur_ground_tri, &v2);
            if (f) {
                blk = &vc->conveyor_push;
                blk->push.x = v2.x * f;
                blk->push.y = v2.y * f;
                blk->push.z = v2.z * f;
            }
        }
        vc->conveyor_push.id = vc->cur_ground_tri;
        applyBlk(vc, &vc->conveyor_push);
    }
}

void vcWheelApplyRailChargeBoost(VcWork* p) {
    f32 out;
    f32 t = p->charge_value;
    if (vcApplyChargeBoost(p, &out) != 0) {
        p->engine_boost_frames = p->sound.wheel->engine_boost_frames;
        p->engine_boost_charge = (s32)t;
    }
    vcWheelAddAccel(p, out);
}

void vcWheelApplyRailDash(VcWork* p) {
    if (vcApplyRailDash(p) != 0) {
        vcWheelAddAccelAndSpin(p, p->dash_amount,
                    p->mv.rail.speed / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius)) - p->wheel.spin);
    }
}

void vcWheelApplyRailThrust(VcWork* p) {
    f32 r = vcApplyRailThrust(p);
    vcWheelAddAccelAndSpin(p, r,
                p->mv.rail.speed / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius)) - p->wheel.spin);
}

void vcWheelApplyRailBrake(VcWork* p) {
    f32 y;
    f32 x;
    f32 cur;
    f32 lo;
    f32 t;
    f32 v;
    f32 lim;
    f32 s;
    f32 d;

    cur = p->mv.rail.speed;
    t = vcCalcRatio(cur, p->top_speed_current);
    lo = lbvector_LerpFloatTableSample(&p->attr->wheel.brake_slick[0], 0.25f, t);
    v = lbvector_LerpFloatTableSample(&p->attr->wheel.brake[0], 0.25f, t);
    v = p->ground_traction * (v - lo) + lo;
    s = p->wheel.spin * (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius));
    lim = __fabs(s);
    if (v > lim) {
        v = lim;
    }
    if (s > 0.0f) {
        v = -v;
    }
    d = s - cur;
    d += v;
    vcWheelCalcTireGrip(p, &x, &y, cur, d, v, 1.0f);
    if (cur * x <= 0.0f && fabs(x) > fabs(cur)) {
        p->wheel.spin = 0.0f;
        x = -cur;
    } else {
        vcWheelAddSpin(p, y);
    }
    p->mv.rail.speed += x;
}
