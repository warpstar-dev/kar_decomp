#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/rdcommonstate.h"
#include "game/lbvector.h"
#include "game/rdwork.h"
#include "game/rddata.h"
#include "game/rider.h"
#include "game/hitcoll.h"
#include "game/rdstate.h"
#include "game/cpdata.h"

void Rider_LaunchOnKo(RdWork* p) {
    Vec3 v;
    f32 s;
    p->mv.co.damage_timer = Rider_CalcDamageTime(stc_rdCommonParam->ko_damage);
    (p->mv.co.damage_level) = 3;
    (p->mv.co.damage_kind) = 0;
    s = stc_rdCommonParam->ko_damage * stc_rdCommonParam->knockback_scale;
    v = p->forward;
    v.x *= s;
    v.y *= s;
    v.z *= s;
    lbvector_RotateAboutAxis(&v, &p->side, 0.017453292f * -stc_rdCommonParam->ko_launch_angle);
    p->knockback_vel = v;
    Rider_SetAirborne(p);
    Rider_ApplyColAnim(p, 4, 0);
    rdGetOffDamage_EnterState(p, 0xD, 0x58);
    Rider_ApplyCamFlash(p, 2, 0, 0);
    Rider_ApplyCamFlash(p, 3, 0, 1);
}

static inline f32 fabsf_(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void rdKirbyGetOffDamage_SetDamage(RdWork* p, HitDamage* damage) {
    Vec3 vel;
    Vec3 dir2;
    Vec3 dir;
    Vec3 out;
    Vec3 up;
    f32 f;
    f32 s;
    f32 y;
    s32 type;
    s32 n;
    s32 k;

    f = damage->amount;
    type = damage->kind;
    p->mv.co.damage_kind = type;
    n = Rider_CalcDamageTime(f);
    if (n == 0) {
        n = 1;
    }
    p->mv.co.damage_timer = n;
    if (Rider_CanWalk(p) != 0) {
        n = Rider_GetDamageLevel(p, n);
    } else {
        n = 3;
    }
    p->mv.co.damage_level = n;
    Rider_ClearAllVel(p);
    s = f * stc_rdCommonParam->knockback_scale;
    vel = damage->knockback_dir;
    vel.x *= s;
    vel.y *= s;
    vel.z *= s;
    p->knockback_vel = vel;
    Rider_SetAirborne(p);
    dir = damage->attack_vector;
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    if (fabsf_(dir.y) < 0.9f) {
        up.z = 0.0f;
        up.x = 0.0f;
        up.y = 1.0f;
        lbvector_ProjectOntoPlane(&up, &dir, &dir);
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
    } else {
        dir = p->forward;
    }
    dir2 = dir;
    lbvector_Slerp(&p->forward, &dir, 1.0f, &out);
    Rider_UpdateGroundedMovementVectors(p, &out, &p->up);
    y = PSVECMag(&p->mv.co.last_stick_dir);
    if (y) {
        lbvector_Slerp(&p->mv.co.last_stick_dir, &dir2, 1.0f, &p->mv.co.last_stick_dir);
    }
    if (damage->taken) {
        switch (type) {
        case 1:
            Rider_ApplyColAnim(p, n + 7, 0);
            break;
        case 2:
            Rider_ApplyColAnim(p, n + 0xB, 0);
            break;
        case 4:
            Rider_ApplyStateColAnim(p, n + 0xF, 0);
            break;
        default:
        case 3:
            Rider_ApplyColAnim(p, 4, 0);
            break;
        }
    }
    if (damage->taken) {
        k = 0;
        switch (type) {
        case 3:
            break;
        case 1:
            k = 8;
            break;
        case 2:
            k = 9;
            break;
        case 4:
            k = 10;
            break;
        }
        if (k != 0) {
            Rider_ApplyCamFlash(p, k, 0, 0);
        }
    }
}

void rdGetOffDamage_EnterState(RdWork* p, s32 action, s32 anim) {
    s32 idx = p->mv.co.damage_level;
    Rider_ActionStateChange(p, action, anim, 0, 0.0f, 1.0f, 0.0f);
    Rider_GiveIntangibility(p, stc_rdCommonParam->damage_intangible_frames[idx]);
    p->damaged = 1;
    p->unable_ability = 1;
    Rider_RequestQuakeEffect(p, 0);
    Rider_DamageStart(p);
    p->hitlag_cb = Rider_ApplySDI;
    Rider_SetFlying(p);
}

void fn_rdGetOffDamage_ApplyDamage(RdWork* p, HitDamage* damage, s32 action) {
    Vec3 c;
    Vec3 b;
    Vec3 a;
    Vec3 d;
    Vec3 e;
    f32 f;
    f32 k;
    f32 y;
    s32 type;
    s32 t;
    s32 s;

    f = damage->amount;
    type = damage->kind;
    p->mv.co.damage_kind = type;
    t = Rider_CalcDamageTime(f);
    if (t == 0) {
        t = 1;
    }
    p->mv.co.damage_timer = t;
    if (Rider_CanWalk(p) != 0) {
        t = Rider_GetDamageLevel(p, t);
    } else {
        t = 3;
    }
    p->mv.co.damage_level = t;
    Rider_ClearAllVel(p);
    k = f * stc_rdCommonParam->knockback_scale;
    c = damage->knockback_dir;
    c.x *= k;
    c.y *= k;
    c.z *= k;
    p->knockback_vel = c;
    Rider_SetAirborne(p);
    a = damage->attack_vector;
    lbvector_NormalizeWithAxisFallback(&a, &a);
    if (fabsf_(a.y) < 0.9f) {
        e.x = e.z = 0.0f;
        e.y = 1.0f;
        lbvector_ProjectOntoPlane(&e, &a, &a);
        a.x = -a.x;
        a.y = -a.y;
        a.z = -a.z;
    } else {
        a = p->forward;
    }
    b = a;
    lbvector_Slerp(&p->forward, &a, 1.0f, &d);
    Rider_UpdateGroundedMovementVectors(p, &d, &p->up);
    y = PSVECMag(&p->mv.co.last_stick_dir);
    if (y) {
        lbvector_Slerp(&p->mv.co.last_stick_dir, &b, 1.0f, &p->mv.co.last_stick_dir);
    }
    if (damage->taken) {
        switch (type) {
        case 1:
            Rider_ApplyColAnim(p, t + 7, 0);
            break;
        case 2:
            Rider_ApplyColAnim(p, t + 0xB, 0);
            break;
        case 4:
            Rider_ApplyStateColAnim(p, t + 0xF, 0);
            break;
        default:
            Rider_ApplyColAnim(p, 4, 0);
            break;
        }
    }
    if (damage->taken) {
        s = 0;
        switch (type) {
        case 1:
            s = 8;
            break;
        case 2:
            s = 9;
            break;
        case 4:
            s = 10;
            break;
        }
        if (s != 0) {
            Rider_ApplyCamFlash(p, s, 0, 0);
        }
    }
    rdGetOffDamage_EnterState(p, action, rdGetOffDamage_GetFlyMotion(p));
}

s32 rdGetOffDamage_FlyMotionTable[] = { 88, 89, 92, 90, 94, 88, 91, 93, 88, 88 };

s32 rdGetOffDamage_GetFlyMotion(RdWork* p) {
    if (Rider_IsDamageIce(p) != 0 && p->state == RDSTATE_GETOFFDAMAGEICE) {
        return p->motion_id;
    }
    return rdGetOffDamage_FlyMotionTable[(p->mv.co.damage_kind)];
}

s32 rdGetOffDamage_SelectState(RdWork* p, HitDamage* damage) {
    if (Rider_IsDamageIce(p) != 0 && p->state == 0x13) {
        return 0x13;
    }
    switch (damage->kind) {
    case 1:
        return 0xE;
    case 3:
        return 0xF;
    case 2:
        return 0x11;
    case 7:
        return 0x12;
    case 4:
        return 0x13;
    case 6:
        return 0x10;
    default:
        return 0xD;
    }
}

void rdGetOffDamage_StartIceOrSpin(RdWork* p, struct HitDamage* damage, s32 b, s32 c) {
    switch (p->state) {
    case RDSTATE_GETOFFDAMAGEICE:
        if (b != 0) {
            rdGetOffDamageIce_Continue(p);
        } else {
            rdGetOffDamageIce_Start(p, damage);
        }
        break;
    case RDSTATE_GETOFFDAMAGESPIN:
        if (c != 0) {
            rdGetOffDamageSpin_Continue(p);
        } else {
            rdGetOffDamageSpin_Start(p);
        }
        break;
    }
}

/* Rider_StartGetOffDamage below calls it out of line */
#pragma push
#pragma auto_inline off
void rdGetOffDamage_Start(RdWork* p, HitDamage* damage) {
    s32 a;
    s32 b;
    (p->mv.co.damage_level) = 0;
    cpCheerGetOffDamage(p->player);
    if (damage->kind != 5) {
        p->cmd_vars[2] = 0;
        a = Rider_IsDamageIce(p);
        b = Rider_IsDamageSpin(p);
        fn_rdGetOffDamage_ApplyDamage(p, damage, rdGetOffDamage_SelectState(p, damage));
        rdGetOffDamage_StartIceOrSpin(p, damage, a, b);
    }
}
#pragma pop

void Rider_StartGetOffDamage(RdWork* p, HitDamage* damage) {
    Rider_RunDamageCallbacks(p, damage);
    fn_Rider_CheerDamage(p, damage->kind);
    if (Rider_CanWalk(p) != 0) {
        rdKirbyGetOffDamage_Start(p, damage);
    } else {
        rdGetOffDamage_Start(p, damage);
    }
    p->no_bump = 1;
}

void rdGetOffDamage_End(RdWork* p) {
    if ((p->mv.co.damage_level) == 3) {
        if (p->ground_or_air == 0) {
            if (Rider_IsDamageIce(p) != 0 || Rider_IsSleeping(p) != 0) {
                rdGetOffDownWait_Enter(p);
            } else {
                rdGetOffDownBound_Enter(p);
            }
        } else {
            rdGetOffDamageFall_Start(p);
        }
    } else {
        rdKirbyGetOffDamage_End(p);
    }
}

void rdGetOffDamage_UpdateTimer(RdWork* p, s32 a) {
    if (p->mv.co.damage_timer != 0) {
        p->mv.co.damage_timer -= 1;
    }
    if (p->damaged && p->mv.co.damage_timer == 0) {
        p->damaged = 0;
        if (a != 0) {
            Rider_DamageEnd(p);
        }
    }
}

void rdGetOffDamage_Anim(RdWork* p) {
    s32 done;
    rdGetOffDamage_UpdateTimer(p, 1);
    if ((p->mv.co.damage_level) == 3) {
        if (Rider_CheckAnimationEnd(p) != 0) {
            rdGetOffDamage_End(p);
        }
    } else if (!p->damaged) {
        done = 0;
        if (Rider_IsAnimLoop(p) != 0) {
            if (Rider_IsAnimRewinded(p) != 0) {
                done = 1;
            }
        } else if (Rider_CheckAnimationEnd(p) != 0) {
            done = 1;
        }
        if (done != 0) {
            rdGetOffDamage_End(p);
        }
    }
}

void rdGetOffDamage_Input(RdWork* p)
{
}

void Rider_ApplySDI(RdWork* p) {
    Vec3 sp20;
    Vec3 up;
    Vec3 right;
    f32 y, x, r, t, s, sx, sy, a, b;
    RdCommonParam* g;

    if (p->hitlag == 0) {
        return;
    }
    x = p->nml_stickX;
    y = p->nml_stickY;
    a = x * x;
    b = y * y;
    g = stc_rdCommonParam;
    r = g->sdi_min_stick_mag;
    if (a + b >= r * r) {
        t = g->sdi_stick_window;
        if ((f32) p->stick_frames_right < t || (f32) p->stick_frames_left < t ||
            (f32) p->stick_frames_up < t || (f32) p->stick_frames_down < t) {
            s = g->sdi_pos_scale;
            sx = x * s;
            sy = y * s;
            up.z = 0.0f;
            up.x = 0.0f;
            up.y = 1.0f;
            RiderGObj_GetCameraDir(p->gobj, &sp20);
            lbvector_CrossNormalize(&sp20, &up, &right);
            lbvector_CrossNormalize(&up, &right, &sp20);
            sp20.x *= sy;
            sp20.y *= sy;
            sp20.z *= sy;
            right.x *= sx;
            right.y *= sx;
            right.z *= sx;
            a = sp20.x + right.x;
            b = sp20.z + right.z;
            p->pos.x += a;
            p->pos.z += b;
            p->stick_frames_up = 0xFE;
            p->stick_frames_down = 0xFE;
            p->stick_frames_right = 0xFE;
            p->stick_frames_left = 0xFE;
        }
    }
}

void Rider_DownPhys(RdWork* p) {
    Rider_ApplyFriction(p, p->down_friction);
    Rider_GroundPhys(p);
}

void rdGetOffDamage_Phys(RdWork* p) {
    if (p->ground_or_air == 1) {
        Rider_AirPhys(p);
    } else {
        Rider_ApplyFriction(p, p->down_friction);
        Rider_GroundPhys(p);
    }
}

void rdGetOffDamage_OnLeaveGround(RdWork* p) {
    if (Rider_IsDamageIce(p) == 0 && Rider_IsDamageSpin(p) == 0 && Rider_IsSleeping(p) == 0 && (p->mv.co.damage_level) == 3) {
        if (p->ground_or_air == 0) {
            if (Rider_IsDamageIce(p) != 0 || Rider_IsSleeping(p) != 0) {
                rdGetOffDownWait_Enter(p);
            } else {
                rdGetOffDownBound_Enter(p);
            }
        } else {
            rdGetOffDamageFall_Start(p);
        }
    }
}

void rdGetOffDamage_OnLand(RdWork* p) {
    if (Rider_IsDamageIce(p) == 0 && Rider_IsSleeping(p) == 0) {
        rdGetOffDamage_End(p);
    }
}

void rdGetOffDamage_Coll(RdWork* p) {
    if (p->ground_or_air == 1) {
        Rider_AirColl(p, rdGetOffDamage_OnLand);
    } else {
        Rider_GroundColl(p, rdGetOffDamage_OnLeaveGround);
    }
}

void rdGetOffDamage_PostColl(RdWork* p)
{
}

void rdGetOffDamage_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
