#include "types.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/rddata.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/mpcoll.h"

void Rider_UpdateSpring(RdWork* o, s32 arg1)
{
    HSD_JObj* jobj;
    f32 pos;
    f32 acc;
    f32 d;
    f32 lim;
    f32 sy;
    f32 tgt;
    f32 ty;
    f32 p;
    f32 v;

    pos = o->spring_disp;
    jobj = o->parts[0x31].jobj;
    if (pos < 0.0f) {
        acc = stc_rdCommonParam->spring_stretch_accel;
    } else {
        acc = stc_rdCommonParam->spring_stiffness * -(pos / ((1.0f - stc_rdCommonParam->spring_min_scale_y) / stc_rdCommonParam->spring_squash_rate));
    }
    if (arg1 != 0) {
        d = o->up.x * (o->pos_delta.x - o->prev_pos_delta.x) + o->up.y * (o->pos_delta.y - o->prev_pos_delta.y) + o->up.z * (o->pos_delta.z - o->prev_pos_delta.z);
        if (o->has_wings && d < 0.0f) {
            d = 0.0f;
        }
        if (!o->spring_overstretched || !(d < 0.0f)) {
            lim = stc_rdCommonParam->spring_impulse_max;
            if (d > lim) {
                d = lim;
            } else if (d < -lim) {
                d = -lim;
            }
            acc += d;
        }
    }
    if (pos < -stc_rdCommonParam->spring_stretch_max && o->spring_vel < 0.0f) {
        if (acc < 0.0f) {
            acc += stc_rdCommonParam->spring_stretch_damp * -(o->spring_vel + acc);
        }
        o->spring_overstretched = 1;
    }
    o->spring_vel += acc;
    p = o->spring_disp;
    if (p < 0.0f && p + (v = o->spring_vel) > 0.0f) {
        if (v < stc_rdCommonParam->spring_stretch_end_damp) {
            o->spring_vel = 0.0f;
            o->spring_disp = 0.0f;
        } else {
            o->spring_vel = v - stc_rdCommonParam->spring_stretch_end_damp;
        }
    } else if (p > 0.0f && p + (v = o->spring_vel) < 0.0f) {
        lim = stc_rdCommonParam->spring_squash_end_damp;
        if (v > -lim) {
            o->spring_vel = 0.0f;
            o->spring_disp = 0.0f;
        } else {
            o->spring_vel = v + lim;
        }
        if (o->spring_vel < -stc_rdCommonParam->spring_stretch_vel_max) {
            o->spring_vel = -stc_rdCommonParam->spring_stretch_vel_max;
        }
        o->spring_overstretched = 0;
    }
    o->spring_disp += o->spring_vel;
    if (o->spring_disp >= 0.0f) {
        ty = 0.0f;
        if (o->spring_disp > (1.0f - stc_rdCommonParam->spring_min_scale_y) / stc_rdCommonParam->spring_squash_rate) {
            o->spring_vel = 0.0f;
        }
        tgt = 1.0f - o->spring_disp * stc_rdCommonParam->spring_squash_rate;
        lim = stc_rdCommonParam->spring_min_scale_y;
        if (tgt < lim) {
            tgt = lim;
        }
    } else {
        tgt = 1.0f;
        ty = -o->spring_disp * stc_rdCommonParam->spring_lift_rate;
    }
    sy = HSD_JObjGetScaleY(jobj);
    sy += stc_rdCommonParam->spring_scale_follow * (tgt - HSD_JObjGetScaleY(jobj));
    HSD_JObjSetTranslateY(jobj, ty);
    HSD_JObjSetScaleY(jobj, sy);
}

void Rider_UpdateSpringDelayedInput(RdWork* p) {
    Rider_UpdateSpring(p, p->spring_input_delay == 0);
}

void Rider_UpdateSpringNoInput(RdWork* p) {
    Rider_UpdateSpring(p, 0);
}

void Rider_ResetSpring(RdWork* p) {
    HSD_JObj* j = p->parts[49].jobj;
    p->spring_disp = 0.0f;
    p->spring_vel = 0.0f;
    HSD_JObjSetTranslateY(j, 0.0f);
    HSD_JObjSetScaleY(j, 1.0f);
}

void Rider_TickSpringDelay(RdWork* p) {
    s32 n = p->spring_input_delay;
    if (n != 0) {
        p->spring_input_delay = n - 1;
    }
}

void Rider_DecayKnockbackVel(RdWork* p) {
    f32 len = PSVECMag(&p->knockback_vel);
    if (len > 0.00001f) {
        f32 zero = 0.0f;
        f32 d = len - (p->knockback_decay);
        if (d < zero) {
            p->knockback_vel.z = 0.0f;
            p->knockback_vel.y = 0.0f;
            p->knockback_vel.x = 0.0f;
        } else {
            f32 s = d / len;
            p->knockback_vel.x *= s;
            p->knockback_vel.y *= s;
            p->knockback_vel.z *= s;
        }
    }
}
