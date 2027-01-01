#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "msl/math_inline.h"
#include "msl/math_ppc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/vcwork.h"
#include "game/flagbits.h"
#include "game/vcdata.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/lbvector.h"
#include "game/vecinline.h"

void vcApplyBrake(VcWork* p, f32 lim) {
    Vec3 v;
    f32 len;
    f32 s;
    Vec3* a = &p->accel;
    Vec3* b = &p->vel;
    v.x = b->x + a->x;
    v.y = b->y + a->y;
    v.z = b->z + a->z;
    len = PSVECMag(&v);
    if (len < lim) {
        a->x = -b->x;
        a->y = -b->y;
        a->z = -b->z;
    } else if (len > 0.00001f) {
        s = -lim / len;
        a->x = v.x * s + a->x;
        a->y = v.y * s + a->y;
        a->z = v.z * s + a->z;
    }
}
void vcReduceSpeed(VcWork* p, f32 lim) {
    f32 len;
    len = PSVECMag(&p->vel);
    if (len < lim) {
        p->vel.x = p->vel.y = p->vel.z = 0.0f;
    } else if (len > 0.00001f) {
        vecScaleBy(&p->vel, (len - lim) / len);
    }
}
void vcApplyDragBrake(VcWork* p, f32 f) {
    f32 len = PSVECMag(&p->vel);
    if (len) {
        f32 lim = len * len * (f * grGetAirDensity());
        lim *= stc_vcCommonParam->drag_scale;
        vcApplyBrake(p, lim);
    }
}
void vcDecayKnockbackVel(VcWork* p) {
    f32 len;
    f32 d;
    len = PSVECMag(&p->knockback_vel);
    if (len > 0.00001f) {
        d = len - p->param.knockback_decay;
        if (d < 0.0f) {
            p->knockback_vel.x = p->knockback_vel.y = p->knockback_vel.z = 0.0f;
        } else {
            vecScaleBy(&p->knockback_vel, d / len);
        }
    }
}
f32 vcCalcForwardDrag(VcWork* p, Vec3* n) {
    Vec3 v;
    f32 d;
    f32 a;
    f32 force;
    vcGetRelativeAirflow(p, &v);
    if (PSVECMag(&v) > 0.00001f) {
        d = -vlInner(n, &v);
        if (p->param.over_top_speed_scale < 1.0f) {
            f32 e = d - p->top_speed_current;
            if (e > 0.0f) {
                d = e * p->param.over_top_speed_scale + p->top_speed_current;
            }
        }
        force = stc_vcCommonParam->drag_scale * (d * d * (p->thrust * grGetAirDensity()));
        a = fabs(d);
        if (force > a) {
            force = a;
        }
        p->drag_sum += force;
        if (d > 0.0f) {
            force = -force;
        }
    } else {
        force = 0.0f;
    }
    return force;
}
f32 vcCalcSideDrag(VcWork* p, Vec3* n, f32 k) {
    Vec3 v;
    f32 d;
    f32 force;
    f32 a;
    vcGetRelativeAirflow(p, &v);
    if (PSVECMag(&v) > 0.00001f) {
        d = -vlInner(n, &v);
        force = stc_vcCommonParam->drag_scale * (d * d * (k * grGetAirDensity()));
        a = fabs(d);
        if (force > a) {
            force = a;
        }
        p->drag_sum += force;
        if (d > 0.0f) {
            force = -force;
        }
    } else {
        force = 0.0f;
    }
    return force;
}

static inline void apply(VcWork* p, Vec3* n, f32 f) {
    if (f) {
        p->accel.x = n->x * f + p->accel.x;
        p->accel.y = n->y * f + p->accel.y;
        p->accel.z = n->z * f + p->accel.z;
    }
}
static inline void doA(VcWork* p, Vec3* n) {
    f32 f = vcCalcForwardDrag(p, n);
    apply(p, n, f);
}
static inline void doB(VcWork* p, Vec3* n, f32 k) {
    f32 f = vcCalcSideDrag(p, n, k);
    apply(p, n, f);
}
void vcApplyGroundDrag(VcWork* p) {
    doA(p, &p->forward);
    doB(p, &p->side, p->ground_grip);
    if (p->no_takeoff) {
        vcApplyUpDrag(p);
    }
}
static inline void doA2(VcWork* p) {
    doA(p, &p->forward);
}
void vcApplyPushDrag(VcWork* p) {
    doA2(p);
    doB(p, &p->side, p->param.push_grip);
    if (p->no_takeoff) {
        vcApplyUpDrag(p);
    }
}
f32 vcCalcAxisDrag(VcWork* p, Vec3* n, f32 grip) {
    Vec3 v;
    f32 d;
    f32 a;
    f32 force;
    vcGetRelativeAirflow(p, &v);
    if (PSVECMag(&v) > 0.00001f) {
        d = -vlInner(n, &v);
        force = stc_vcCommonParam->drag_scale * (d * d * (p->air_grip * grGetAirDensity()));
        a = fabs(d);
        if (force > a) {
            force = a;
        }
        p->drag_sum += force;
        if (d > 0.0f) {
            force = -force;
        }
    } else {
        force = 0.0f;
    }
    return force;
}
void vcApplyUpDrag(VcWork* p) {
    f32 f = vcCalcAxisDrag(p, &p->up, p->air_grip);
    if (f) {
        p->accel.x = p->up.x * f + p->accel.x;
        p->accel.y = p->up.y * f + p->accel.y;
        p->accel.z = p->up.z * f + p->accel.z;
    }
}
void vcApplyRiseDrag(VcWork* p) {
    Vec3 v;
    f32 d;
    f32 s;
    f32 a;
    Vec3* pos = &p->accel;
    Vec3* n = &p->gravity_up;
    vcGetRelativeAirflow(p, &v);
    v.x -= pos->x;
    v.y -= pos->y;
    v.z -= pos->z;
    if (v.x * n->x + v.y * n->y + v.z * n->z < 0.0f) {
        if (PSVECMag(&v) > 0.00001f) {
            d = -vlInner(n, &v);
            s = d * d * (p->air_grip * grGetAirDensity());
            a = __fabs(d);
            s = stc_vcCommonParam->drag_scale * s;
            if (s > a) {
                s = a;
            }
            p->drag_sum += s;
            if (d > 0.0f) {
                s = -s;
            }
        } else {
            s = 0.0f;
        }
        if (s) {
            pos->x = n->x * s + pos->x;
            pos->y = n->y * s + pos->y;
            pos->z = n->z * s + pos->z;
        }
    }
}
static inline f32 c8A(VcWork* p, Vec3* n, Vec3* v) {
    f32 d;
    f32 s;
    f32 e;
    f32 k;
    vcGetRelativeAirflow(p, v);
    if (PSVECMag(v) > 0.00001f) {
        d = -vlInner(n, v);
        if (p->param.over_top_speed_scale < 1.0f) {
            e = d - p->top_speed_current;
            if (e > 0.0f) {
                d = e * p->param.over_top_speed_scale + p->top_speed_current;
            }
        }
        s = d * d * (p->thrust * grGetAirDensity());
        e = __fabs(d);
        s = stc_vcCommonParam->drag_scale * s;
        if (s > e) {
            s = e;
        }
        p->drag_sum += s;
        if (d > 0.0f) {
            s = -s;
        }
    } else {
        s = 0.0f;
    }
    return s;
}
static inline f32 c8B(VcWork* p, Vec3* n, Vec3* v, f32 k) {
    f32 d;
    f32 force;
    f32 a;
    vcGetRelativeAirflow(p, v);
    if (PSVECMag(v) > 0.00001f) {
        d = -vlInner(n, v);
        force = stc_vcCommonParam->drag_scale * (d * d * (k * grGetAirDensity()));
        a = fabs(d);
        if (force > a) {
            force = a;
        }
        p->drag_sum += force;
        if (d > 0.0f) {
            force = -force;
        }
    } else {
        force = 0.0f;
    }
    return force;
}
static inline f32 c8C(VcWork* p, Vec3* n, Vec3* v, f32* k) {
    f32 d;
    f32 force;
    f32 a;
    vcGetRelativeAirflow(p, v);
    if (PSVECMag(v) > 0.00001f) {
        d = -vlInner(n, v);
        force = stc_vcCommonParam->drag_scale * (d * d * (*k * grGetAirDensity()));
        a = fabs(d);
        if (force > a) {
            force = a;
        }
        p->drag_sum += force;
        if (d > 0.0f) {
            force = -force;
        }
    } else {
        force = 0.0f;
    }
    return force;
}
static inline void blk4(VcWork* p, Vec3* vp) {
    f32 d;
    f32 s;
    f32 a;
    Vec3* pos = &p->accel;
    Vec3* n = &p->gravity_up;
    vcGetRelativeAirflow(p, vp);
    vp->x -= pos->x;
    vp->y -= pos->y;
    vp->z -= pos->z;
    if (vp->x * n->x + vp->y * n->y + vp->z * n->z < 0.0f) {
        if (PSVECMag(vp) > 0.00001f) {
            d = -vlInner(n, vp);
            s = d * d * (p->air_grip * grGetAirDensity());
            a = __fabs(d);
            s = stc_vcCommonParam->drag_scale * s;
            if (s > a) {
                s = a;
            }
            p->drag_sum += s;
            if (d > 0.0f) {
                s = -s;
            }
        } else {
            s = 0.0f;
        }
        if (s) {
            pos->x = n->x * s + pos->x;
            pos->y = n->y * s + pos->y;
            pos->z = n->z * s + pos->z;
        }
    }
}
void vcApplyAirDrag(VcWork* p) {
    Vec3 v3;
    Vec3 v1;
    Vec3 v2;
    Vec3 v;
    f32 s;
    f32 ax;
    f32 ay;
    f32 az;
    s = c8A(p, &p->base_forward, &v1);
    ax = p->base_forward.x * s;
    ay = p->base_forward.y * s;
    az = p->base_forward.z * s;
    s = c8B(p, &p->base_side, &v2, p->ground_grip);
    if (s) {
        ax = p->base_side.x * s + ax;
        ay = p->base_side.y * s + ay;
        az = p->base_side.z * s + az;
    }
    s = c8C(p, &p->base_up, &v3, &p->air_grip);
    if (s) {
        ax = p->base_up.x * s + ax;
        ay = p->base_up.y * s + ay;
        az = p->base_up.z * s + az;
    }
    p->accel.x += ax;
    p->accel.y += ay;
    p->accel.z += az;
    blk4(p, &v);
}
void vcApplyGravity(VcWork* p) {
    Vec3 v;
    vcGetGravityAccel(p, &v);
    p->accel.x += v.x;
    p->accel.y += v.y;
    p->accel.z += v.z;
}
void vcUpright(VcWork* p) {
    Vec3 v;
    f32 r = lbvector_AngleBetweenUnit(&p->up, &p->gravity_up);
    if (r) {
        f32 a = r * p->param.upright_rate;
        f32 b = 0.017453292f * p->param.upright_speed;
        lbvector_Slerp(&p->up, &p->gravity_up, (a > b) ? b / r : a / r, &v);
        vcSetOrientation(p, &p->forward, &v);
    }
}
static inline void rotTo(Vec3* from, Vec3* to, Vec3* out, f32 r, f32 rate, f32 max) {
    if (r) {
        f32 a = r * rate;
        /* t before out: the order the original evaluates them in */
        lbvector_Slerp(from, to, (a > max) ? max / r : a / r, out);
    } else {
        *out = *from;
    }
}
void vcUprightKeepHeading(VcWork* p) {
    Vec3 b;
    Vec3 a;
    Vec3 dir;
    Vec3 n;
    f32 max;
    f32 rate;
    f32 r;
    f32 len;
    n = p->gravity_up;
    r = lbvector_AngleBetweenUnit((Vec3*)(&p->up), &n);
    rate = p->param.upright_rate;
    max = 0.017453292f * p->param.upright_speed;
    rotTo((Vec3*)(&p->up), &n, &a, r, rate, max);
    lbvector_ProjectOntoPlane(&n, (Vec3*)(&p->forward), &dir);
    len = PSVECMag(&dir);
    if (len >= 0.00001f) {
        vecScaleBy(&dir, 1.0f / len);
    } else {
        lbvector_ProjectOntoPlane(&a, (Vec3*)(&p->forward), &dir);
        len = PSVECMag(&dir);
        if (len >= 0.00001f) {
            vecScaleBy(&dir, 1.0f / len);
        } else {
            dir = p->forward;
        }
    }
    r = lbvector_AngleBetweenUnit((Vec3*)(&p->forward), &dir);
    rotTo((Vec3*)(&p->forward), &dir, &b, r, rate, max);
    vcSetOrientationByForward(p, &b, &a);
}
void vcUpdatePitch(VcWork* p) {
    f32 a;
    f32 b;
    f32 t;
    f32 d;
    f32 r;
    f32 lim;
    if (p->ground_contact) {
        a = p->param.ground_pitch_up;
        b = p->param.ground_pitch_down;
    } else {
        a = p->param.air_pitch_up;
        b = p->param.air_pitch_down;
    }
    if (p->nml_stickX) {
        if (p->nml_stickX < 0.0f) {
            r = lbvector_AngleBetweenUnit(&p->gravity_dir, &p->forward);
            if (r > 1.5707963267948966) {
                t = a - 57.29578f * (r - 1.5707963267948966);
                if (t < 0.0f) {
                    t = 0.0f;
                }
            } else {
                t = a;
            }
        } else {
            t = b;
        }
        t = 0.017453292f * (t * p->nml_stickX);
    } else {
        t = 0.0f;
    }
    r = t - p->pitch;
    d = r * p->param.pitch_rate;
    r = vcGetSpeedRatio(p);
    lim = 0.017453292f * p->param.pitch_speed * (r * (p->param.pitch_speed_top - 1.0f) + 1.0f);
    if (d > lim) {
        d = lim;
    } else if (d < -lim) {
        d = -lim;
    }
    p->pitch += d;
    vcSetJointRotX(p, 2, p->pitch);
}
static inline void lerp(Vec3* out, Vec3* a, Vec3* b, f32 s, f32 t) {
    Vec3 ta;
    Vec3 tb;
    vecScale(&ta, a, s);
    vecScale(&tb, b, t);
    out->x = ta.x + tb.x;
    out->y = ta.y + tb.y;
    out->z = ta.z + tb.z;
}
s32 vcUpdateBoostGain(VcWork* p, f32* out) {
    Vec3 d;
    Vec3 v;
    Vec3 l;
    f32 len;
    f32 s;
    f32 om;
    f32 k;
    f32 r;
    f32 sp;
    s32 res;
    BOOL ok;
    Vec3* pos = &p->accel;
    Vec3* n = &p->forward;

    ok = FALSE;
    if (p->charge_display_value && !p->charge_applied && !p->damaged) {
        ok = TRUE;
    }
    if (ok) {
        if (!p->boosting) {
            v.x = p->vel.x + pos->x;
            v.y = p->vel.y + pos->y;
            v.z = p->vel.z + pos->z;
            len = PSVECMag(&v);
            if (len > 0.00001f) {
                lerp(&l, n, &v, len * p->param.boost_align, 1.0f - p->param.boost_align);
                d.x = l.x - v.x;
                d.y = l.y - v.y;
                d.z = l.z - v.z;
                pos->x += d.x;
                pos->y += d.y;
                pos->z += d.z;
            }
            p->boosting = 1;
            if (p->charge_value > stc_vcCommonParam->boost_rumble_charge) {
                vcStartRumble(p, 4, 0);
            }
            vcPlayBoostSFX(p);
            vcRestartEngineLoop(p);
            vcRestartSurfaceLoop(p);
            if (p->charge_value >= stc_vcCommonParam->boost_effect_charge) {
                vcStartBoostEffect(p);
            }
            if (p->charge_value >= stc_vcCommonParam->boost_extend_charge) {
                vcExtendBoostFrames(p, stc_vcCommonParam->boost_min_frames);
            }
            res = 1;
        } else {
            res = 0;
        }
        sp = lbvector_LerpFloatTableSample(p->param.boost_gain, 0.1f, p->charge_display_value);
        r = vcGetSlipAngle(p);
        if (r) {
            f32 lim = 0.017453292f * stc_vcCommonParam->boost_slip_angle;
            if (r < lim) {
                k = 1.0f;
            } else {
                k = 1.0 - (r - lim) / (3.141592653589793 - lim);
            }
        } else {
            k = 1.0f;
        }
        sp *= k * (p->param.boost_gain_any - p->param.boost_gain_sliding) + p->param.boost_gain_sliding;
        vcDepleteCharge(p, p->param.charge_deplete_rate);
        d.x = n->x * sp;
        d.y = n->y * sp;
        d.z = n->z * sp;
        p->charge_boost = d;
        pos->x += d.x;
        pos->y += d.y;
        pos->z += d.z;
        *out = sp;
        p->boost_applied = 1;
        return res;
    }
    *out = 0.0f;
    return 0;
}
f32 vcApplyDash(VcWork* p) {
    Vec3 dir;
    Vec3 d;
    f32 s;
    if (p->dash_frame != 0) {
        if (0.0f == p->dash_dir.x && 0.0f == p->dash_dir.y && 0.0f == p->dash_dir.z) {
            dir = p->forward;
        } else {
            dir = p->dash_dir;
        }
        s = p->dash_amount;
        d.x = dir.x * s;
        d.y = dir.y * s;
        d.z = dir.z * s;
        p->dash_accel = d;
        p->accel.x += d.x;
        p->accel.y += d.y;
        p->accel.z += d.z;
        p->dash_applied = 1;
        vcStartBoostEffect(p);
        vcExtendBoostFrames(p, stc_vcCommonParam->boost_min_frames);
        return p->dash_amount;
    }
    return 0.0f;
}
void vcUpdateGlidePitch(VcWork* p, f32 a, f32 b, f32 c) {
    f32 t;
    f32 lim;
    f32 d;
    if (p->nml_stickX) {
        if (p->nml_stickX < 0.0f) {
            lim = 0.017453292f * p->param.glide_up_speed;
            t = a;
        } else {
            lim = 0.017453292f * p->param.glide_down_speed;
            t = b;
        }
        t = t * p->nml_stickX;
    } else {
        t = 0.0f;
    }
    if (!t) {
        lim = c;
    }
    d = t - p->pitch;
    d *= p->param.glide_pitch_rate;
    if (d > lim) {
        d = lim;
    } else if (d < -lim) {
        d = -lim;
    }
    p->pitch += d;
    vcSetJointRotX(p, 2, p->pitch);
}
void vcSteerGlidePitch(VcWork* p) {
    vcUpdateGlidePitch(p, 0.017453292f * p->param.glide_up_amount, 0.017453292f * p->param.glide_down_amount, 0.017453292f * p->param.glide_return_speed);
}
void vcLevelGlidePitch(VcWork* p) {
    vcUpdateGlidePitch(p, 0.0f, 0.0f, 0.017453292f * p->param.glide_return_speed);
}
void vcUpdateRoll(VcWork* p, f32 a, f32 c) {
    f32 t;
    f32 lim;
    f32 d;
    if (p->nml_stickY) {
        t = a * p->nml_stickY;
        lim = 0.017453292f * p->param.roll_speed;
    } else {
        t = 0.0f;
    }
    if (!t) {
        lim = c;
    }
    d = t - p->roll;
    d *= p->param.roll_rate;
    if (d > lim) {
        d = lim;
    } else if (d < -lim) {
        d = -lim;
    }
    p->roll += d;
    HSD_JObjSetRotationY(p->joints[1].jobj, -p->roll);
    vcSetJointRotZ(p, 2, p->roll);
    if (p->roll) {
        Vec3 va;
        Vec3 vb;
        va = p->forward;
        vb = p->up;
        lbvector_RotateAboutAxis(&va, &p->gravity_dir, p->roll * p->param.roll_turn);
        lbvector_RotateAboutAxis(&vb, &p->gravity_dir, p->roll * p->param.roll_turn);
        vcSetOrientation(p, &va, &vb);
    }
}
void vcSteerRoll(VcWork* p) {
    vcUpdateRoll(p, 0.017453292f * p->param.roll_amount, 0.017453292f * p->param.roll_return_speed);
}
void vcLevelRoll(VcWork* p) {
    vcUpdateRoll(p, 0.0f, 0.017453292f * p->param.roll_return_speed);
}

void vcTurnDownhill(VcWork* p, Vec3* in) {
    Vec3 d;
    Vec3 w;
    f32 len;
    f32 m;
    f32 s;
    f32 ang;
    f32 vlInner;

    lbvector_ProjectOntoPlane(in, &p->gravity_dir, &d);
    len = PSVECMag(&d);
    if (len > 0.00001f) {
        s = 1.0f / len;
        d.x *= s;
        d.y *= s;
        d.z *= s;
        lbvector_ProjectOntoPlane(&p->up, &d, &w);
        m = PSVECMag(&w);
        if (m > 0.00001f) {
            s = 1.0f / m;
            w.x *= s;
            w.y *= s;
            w.z *= s;
            ang = lbvector_AngleBetweenUnit(&w, &p->forward);
            if (ang <= 3.141592653589793 - 0.017453292f * stc_vcCommonParam->slope_turn_dead_angle) {
                vlInner = w.x * p->side.x + w.y * p->side.y + w.z * p->side.z;
                ang *= len * (len * p->param.slope_turn_rate);
                if (vlInner < 0.0f) {
                    ang = -ang;
                }
                w = p->forward;
                lbvector_RotateAboutAxis(&w, &p->up, ang);
                vcSetOrientation(p, &w, &p->up);
            }
        }
    }
}

/* x in [0.5, 1] mapped to [0, 1] (vcApplyRailThrust's thrust above half speed). A plain static, compiled here, so its
 * 0.5f is pooled ahead of the inlined sqrtf's 0.5 / 3.0 (as in the DOL); auto-inlined, the copy stripped by mwld. */
static f32 aboveHalf(f32 x) {
    return (x - 0.5f) / 0.5f;
}

f32 vcApplyRailThrust(VcWork* p) {
    f32 spd;
    f32 unused;
    f32 c;
    f32 base;
    f32 vlInner;
    f32 max;
    f32 v;
    f32 r;
    f32 k;
    f32 t;
    VcCommonParam* tbl;

    grGetRailThrustParam(p->mv.rail.rail_id, &unused, &spd, p->mv.rail.param);
    spd = base = spd * p->param.rail_speed_scale;
    if (p->ground_contact) {
        if (grGetRailDashParam(p->mv.rail.rail_id, &c, p->mv.rail.param)) {
            spd += c;
        }
    } else {
        vlInner = p->mv.rail.tangent.x * p->gravity_up.x + p->mv.rail.tangent.y * p->gravity_up.y + p->mv.rail.tangent.z * p->gravity_up.z;
        if (vlInner > 0.0f) {
            spd = base * (vlInner * (p->param.rail_climb_scale - 1.0f) + 1.0f);
        } else if (vlInner < 0.0f) {
            vlInner = -vlInner;
            spd = base * (vlInner * (p->param.rail_descent_scale - 1.0f) + 1.0f);
        }
    }
    if (spd > 0.0f) {
        r = spd;
        tbl = stc_vcCommonParam;
        max = sqrtf(r / (tbl->drag_scale * (tbl->rail_thrust * grGetAirDensity())));
        k = p->var_top_speed_range;
        t = max + (p->var_top_speed_add + p->trail_force);
        vlInner = p->mv.rail.speed / (k + t);
        if (vlInner > 1.0f) {
            vlInner = 1.0f;
        }
        if (vlInner > 0.5f) {
            r = vcCalcDrag(k * aboveHalf(vlInner) + t, p->thrust);
        }
        if (r > max) {
            r = max;
        }
        spd = r;
    }
    p->mv.rail.speed += spd;
    return spd;
}

static inline Vec3 scaled(Vec3* v, f32 s) {
    Vec3 r;
    r.x = v->x * s;
    r.y = v->y * s;
    r.z = v->z * s;
    return r;
}
s32 vcApplyChargeBoost(VcWork* p, f32* out) {
    s32 ok;
    s32 first;
    f32 f;

    ok = 0;
    if (p->charge_display_value && !p->charge_applied && !p->damaged) {
        ok = 1;
    }
    if (ok) {
        if (!p->boosting) {
            p->boosting = 1;
            if (p->charge_value > stc_vcCommonParam->boost_rumble_charge) {
                vcStartRumble(p, 4, 0);
            }
            vcPlayBoostSFX(p);
            vcRestartEngineLoop(p);
            first = 1;
        } else {
            first = 0;
        }
        f = lbvector_LerpFloatTableSample(p->param.boost_gain, 0.1f, p->charge_display_value);
        f *= p->param.boost_gain_any;
        vcDepleteCharge(p, p->param.charge_deplete_rate);
        p->charge_boost = scaled(&p->mv.rail.tangent, f);
        p->mv.rail.speed += f;
        *out = f;
        p->boost_applied = 1;
        return first;
    }
    *out = 0.0f;
    return 0;
}

BOOL vcApplyRailDash(VcWork* p) {
    Vec3 d;

    if (p->dash_frame != 0) {
        if (0.0f == p->dash_dir.x && 0.0f == p->dash_dir.y &&
            0.0f == p->dash_dir.z) {
            d = p->mv.rail.tangent;
            p->mv.rail.speed += p->dash_amount;
        } else {
            d = p->dash_dir;
            p->mv.rail.speed += p->dash_amount * (p->mv.rail.tangent.x * p->dash_dir.x + p->mv.rail.tangent.y * p->dash_dir.y + p->mv.rail.tangent.z * p->dash_dir.z);
        }
        p->dash_accel = scaled(&d, p->dash_amount);
        p->dash_applied = 1;
        vcStartBoostEffect(p);
        vcExtendBoostFrames(p, stc_vcCommonParam->boost_min_frames);
        return TRUE;
    }
    return FALSE;
}

BOOL vcApplyRailAccelBonus(VcWork* p, f32* out) {
    if (p->accel_bonus_timer != 0) {
        *out = p->accel_bonus;
        p->mv.rail.speed += *out;
        return TRUE;
    }
    return FALSE;
}

void vcApplyWallTurn(VcWork* p) {
    Vec3 v;
    f32 a;
    f32 m;
    if (p->wall_turn) {
        m = p->param.wall_turn_max;
        a = p->wall_turn * p->param.wall_turn_rate;
        if (a > m) {
            a = m;
        } else if (a < -m) {
            a = -m;
        }
        v = p->forward;
        lbvector_RotateAboutAxis(&v, &p->up, a);
        vcSetOrientation(p, &v, &p->up);
        p->wall_turn -= a;
        if (fabs(p->wall_turn) < 0.017453292f) {
            p->wall_turn = 0.0f;
        }
    }
}

f32 vcApplyAccelBonus(VcWork* p) {
    if (p->accel_bonus_timer != 0) {
        f32 t = p->accel_bonus;
        p->accel.x += p->forward.x * t;
        p->accel.y += p->forward.y * t;
        p->accel.z += p->forward.z * t;
        return t;
    }
    return 0.0f;
}

void vcSetSkidLevel(VcWork* p, f32 lo, f32 hi, f32 s, f32 t) {
    f32 r = 0.0f;
    f32 v = vcGetSlipAngle(p);
    if (v > hi) {
        v = hi;
    }
    if (v >= lo) {
        r = s * ((v - lo) / (hi - lo));
        r *= t * vcGetGroundSpeedRatio(p);
    }
    p->skid_level = r;
}

void vcUpdateSkidLevel(VcWork* p) {
    vcSetSkidLevel(p, 0.017453292f * p->param.skid_angle, 1.5707964f,
         p->param.skid_level, p->param.skid_speed_scale);
}

f32 vcApplyTakeoffAccel(VcWork* p) {
    if (p->takeoff_frames != 0) {
        p->accel.x += p->takeoff_accel.x;
        p->accel.y += p->takeoff_accel.y;
        p->accel.z += p->takeoff_accel.z;
        return PSVECMag((Vec3*)(&p->takeoff_accel.x));
    }
    return 0.0f;
}
