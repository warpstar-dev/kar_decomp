#include "types.h"
#include "game/vccommonstate.h"
#include "game/sfxid.h"
#include "game/vcwork.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/vcdata.h"
#include "game/vcstate.h"
#include "game/machine.h"

s32 vcCheckKnockAway(VcWork* p, VcWork* q, Vec3* v) {
    f32 len;
    f32 b;
    f32 a;
    f32 lim;
    if (p->has_slot && !q->has_slot && !p->knocked_away) {
        len = PSVECMag(v);
        b = stc_vcCommonParam->knock_weight_scale * p->param.weight;
        a = stc_vcCommonParam->knock_weight_scale * q->param.weight + stc_vcCommonParam->knock_offense_scale * q->param.offense;
        if (a > 1e-05f) {
            lim = b * p->param.knock_threshold / a;
        } else {
            lim = b * p->param.knock_threshold;
        }
        if (len >= lim) {
            vcWaitCrash_Enter(p, v, a / b);
            return 1;
        }
    }
    return 0;
}

void vcWaitCrash_Enter(VcWork* p, Vec3* v, f32 s) {
    Vec3 a;
    Vec3 b;
    Vec3 axis;
    f32 d;

    Machine_ActionStateChange(p, 2, -1, 0, 0.0f, 1.0f);
    p->mv.shared2.anim_len = vcGetAnimFrames(p, p->motion.id);
    if (s > stc_vcCommonParam->crash_sfx_large_min) {
        p->mv.shared2.sfx = SFX_char_hit_obj_nora_l;
    } else {
        p->mv.shared2.sfx = SFX_char_hit_obj_nora_s;
    }
    p->mv.shared2.sfx_count = vcSoundCommon->crash_sfx_count;
    d = PSVECMag(v);
    if (d) {
        lbvector_NormalizeWithAxisFallback(v, &a);
        lbvector_NormalizeWithAxisFallback(&p->gravity_up, &b);
        d = a.x * b.x + a.y * b.y + a.z * b.z;
        if (1.0f - (d < 0.0f ? -d : d) < 1e-05f) {
            v->x = p->gravity_up.x * s;
            v->y = p->gravity_up.y * s;
            v->z = p->gravity_up.z * s;
        } else {
            lbvector_CrossNormalize(v, &p->gravity_up, &axis);
            lbvector_RotateAboutAxisAndScale(v, &axis, 0.017453292f * stc_vcCommonParam->crash_launch_angle, s);
        }
    } else {
        v->x = p->gravity_up.x * s;
        v->y = p->gravity_up.y * s;
        v->z = p->gravity_up.z * s;
    }
    vcSetAirborne(p);
    vcWait_DisableFeatures(p);
    p->knocked_away = 1;
}

void vcWaitCrash_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) == 0 && p->motion.ended) {
        vcCallWaitEnter(p);
    }
}

void vcWaitCrash_Input(struct VcWork* p)
{
}

void vcWaitCrash_Phys(VcWork* p) {
    f32 s;
    f32 m;
    f32 d;
    Vec3 v;
    Vec3 t;

    vcApplyAirDrag(p);
    vcUprightKeepHeading(p);
    s = p->param.knock_gravity * (stc_vcCommonParam->crash_gravity_scale * p->param.weight);
    t.x = p->gravity_dir.x * s;
    t.y = p->gravity_dir.y * s;
    t.z = p->gravity_dir.z * s;
    p->accel.x = p->accel.x + t.x;
    p->accel.y = p->accel.y + t.y;
    p->accel.z = p->accel.z + t.z;
    m = p->param.knock_speed_max;
    d = stc_vcCommonParam->crash_speed_max_div * p->param.weight;
    if (d > 1e-05f) {
        m = m / d;
    }
    v.x = p->vel.x + p->accel.x;
    v.y = p->vel.y + p->accel.y;
    v.z = p->vel.z + p->accel.z;
    if (lbvector_ClampLength(&v, m)) {
        p->accel.x = v.x - p->vel.x;
        p->accel.y = v.y - p->vel.y;
        p->accel.z = v.z - p->vel.z;
    }
}

void vcWaitCrash_Coll(VcWork* p) {
    f32 t;
    vcAirEnvColl(p);
    if (p->ground_contact && p->mv.shared2.anim_len) {
        t = p->motion.frame / p->mv.shared2.anim_len;
        t = (t > 1.0f) ? 0.0f : 1.0f - t;
        vcBounceOffGround(p, t * p->param.knock_bounce);
        if (p->mv.shared2.sfx_count != 0) {
            p->mv.shared2.sfx_count = p->mv.shared2.sfx_count - 1;
            vcPlaySFX(p, p->mv.shared2.sfx, 1.0f);
        }
    }
    vcUpdateGroundSurfaceEffect(p);
}
