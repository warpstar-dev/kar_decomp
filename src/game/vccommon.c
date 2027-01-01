#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/gmglobal.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "game/vcwork.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/grlib.h"
#include "game/sfxid.h"
#include "game/plclearchecker.h"
#include "game/rider.h"
#include "game/clobject.h"

extern f32 vcDamageMultiplier;

void vcSetDamageMultiplier(void) {
    if (gmIsInCity()) {
        vcDamageMultiplier = stc_vcCommonParam->damage_multiplier_city;
    } else if (gmIsInStadium()) {
        vcDamageMultiplier = stc_vcCommonParam->damage_multiplier_stadium[gmGetCurrentStadiumGroup()];
    } else {
        vcDamageMultiplier = stc_vcCommonParam->damage_multiplier;
    }
}

void vcClearAllVel(VcWork* p) {
    p->speed = p->vel.x = p->vel.y = p->vel.z = 0.0f;
    vcClearAccel(p);
    vcClearKnockbackVel(p);
    vcClearPush(p);
    if (vcKindDescTable[p->kind]->clear_vel != NULL) {
        vcKindDescTable[p->kind]->clear_vel(p);
    }
}

void vcClearKnockbackVel(VcWork* p) {
    p->knockback_vel.x = p->knockback_vel.y = p->knockback_vel.z = 0.0f;
}

void vcNullCharge(VcWork* p) {
    p->nml_stickX = p->nml_stickY = 0.0f;
    p->charge_held = 0;
}

void vcClearInput(VcWork* p) {
    p->nml_stickX = p->nml_stickY = 0.0f;
    p->charge_held = 0;
    p->stick_down_frames = p->stick_up_frames = 0;
}

void vcClearAccel(VcWork* p) {
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
    p->charge_boost.x = p->charge_boost.y = p->charge_boost.z = 0.0f;
    p->dash_accel.x = p->dash_accel.y = p->dash_accel.z = 0.0f;
}

void vcClearPush(VcWork* p) {
    p->push_vel.x = p->push_vel.y = p->push_vel.z = 0.0f;
    p->ground_push.push.x = p->ground_push.push.y = p->ground_push.push.z = 0.0f;
    p->ground_push.id = -1;
    p->conveyor_push.push.x = p->conveyor_push.push.y = p->conveyor_push.push.z = 0.0f;
    p->conveyor_push.id = -1;
    p->var_extra_vel.x = p->var_extra_vel.y = p->var_extra_vel.z = 0.0f;
}

void vcSetOrientation(VcWork* p, Vec3* b, Vec3* c) {
    lbvector_NormalizeWithAxisFallback((Vec3*)c, &p->up);
    lbvector_CrossNormalize(&p->up, (Vec3*)b, &p->side);
    lbvector_CrossNormalize(&p->side, &p->up, &p->forward);
    p->model_dirty = 1;
    vcUpdateBaseVectors(p);
}

void vcSetOrientationByForward(VcWork* p, struct Vec3* b, struct Vec3* c) {
    lbvector_NormalizeWithAxisFallback(b, &p->forward);
    lbvector_CrossNormalize(c, &p->forward, &p->side);
    lbvector_CrossNormalize(&p->forward, &p->side, &p->up);
    p->model_dirty = 1;
    vcUpdateBaseVectors(p);
}

void vcUpdateModelTransform(VcWork* p) {
    if (p->wait_stop == 0) {
        JObj_SetOrientationMtx(p->joints[0].jobj, &p->forward, &p->up, &p->pos,
                    p->model_scale * p->param.model_scale);
        p->model_dirty = 0;
    }
}

f32 vcCalcDragCoef(VcWork* p, f32 a, f32 b) {
    return b / (stc_vcCommonParam->drag_scale * (1.21f * (a * a)));
}

void vcGetBaseMtx(VcWork* o, f32 (*m)[4]) {
    m[0][0] = o->base_side.x;
    m[1][0] = o->base_side.y;
    m[2][0] = o->base_side.z;
    m[0][1] = o->base_up.x;
    m[1][1] = o->base_up.y;
    m[2][1] = o->base_up.z;
    m[0][2] = o->base_forward.x;
    m[1][2] = o->base_forward.y;
    m[2][2] = o->base_forward.z;
    m[2][3] = 0.0f;
    m[1][3] = 0.0f;
    m[0][3] = 0.0f;
}

void vcResetToBaseOrientation(VcWork* p) {
    Quaternion q;

    q.x = q.y = q.z = 0.0f;
    p->forward = p->base_forward;
    p->up = p->base_up;
    p->side = p->base_side;
    HSD_JObjSetRotation(p->joints[1].jobj, &q);
    HSD_JObjSetRotation(p->joints[2].jobj, &q);
}

void vcUpdateBaseVectors(VcWork* p) {
    HSD_JObj* jobj = p->joints[3].jobj;
    f32 (*m)[4];
    Vec3 c;
    Vec3 b;
    Vec3 a;

    if (p->model_dirty) {
        vcUpdateModelTransform(p);
        p->model_dirty = 0;
    }
    m = HSD_JObjGetMtxPtr(jobj);
    c.x = m[0][2];
    c.y = m[1][2];
    c.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&c, &p->base_forward);
    b.x = m[0][1];
    b.y = m[1][1];
    b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&b, &p->base_up);
    a.x = m[0][0];
    a.y = m[1][0];
    a.z = m[2][0];
    lbvector_NormalizeWithAxisFallback(&a, &p->base_side);
}

void vcSetJointRotX(VcWork* p, s32 idx, f32 v) {
    HSD_JObj* jobj = p->joints[idx].jobj;

    if (v != HSD_JObjGetRotationX(jobj)) {
        HSD_JObjSetRotationX(jobj, v);
        vcUpdateBaseVectors(p);
    }
}

void vcSetJointRotZ(VcWork* p, s32 idx, f32 v) {
    HSD_JObj* jobj = p->joints[idx].jobj;

    if (v != HSD_JObjGetRotationZ(jobj)) {
        HSD_JObjSetRotationZ(jobj, v);
        vcUpdateBaseVectors(p);
    }
}

void vcUpdateGravity(VcWork* o) {
    if (o->wait_stop == 0) {
        o->gravity = grGetGravity(&o->pos, &o->gravity_dir);
        o->gravity_up.x = -o->gravity_dir.x;
        o->gravity_up.y = -o->gravity_dir.y;
        o->gravity_up.z = -o->gravity_dir.z;
    }
}

static inline void setup_model(VcWork* p) {
    if (HSD_GObj_CurrentInvokedProc != NULL && HSD_GObj_CurrentInvokedProc->s_link > 7) {
        p->axes_reset_pending = 1;
    } else {
        vcResetToBaseOrientation(p);
    }
}

static inline void setGrounded(VcWork* p) {
    p->ground_or_air = 0;
    p->pitch = 0.0f;
    p->roll = 0.0f;
    p->ground_frames = p->air_frames = 0;
    p->top_speed_current = p->param.top_speed_ground;
    p->wall_turn = 0.0f;
    p->takeoff_frames = 0;
    setup_model(p);
    vcRestartEngineLoop(p);
    vcRestartSurfaceLoop(p);
}

/* returns whether the machine was in the air */
static inline s32 changeToGrounded(VcWork* p) {
    s32 changed = 0;

    if (p->ground_or_air != 0) {
        setGrounded(p);
        changed = 1;
    }
    return changed;
}

s32 vcSetGrounded(VcWork* p) {
    s32 changed = changeToGrounded(p);

    vcKindDescTable[p->kind]->on_grounded(p, changed);
    return changed;
}

void vcForceGrounded(VcWork* p) {
    setGrounded(p);
    vcKindDescTable[p->kind]->on_grounded(p, 1);
}

static inline void setAirborne(VcWork* p) {
    p->ground_or_air = 1;
    p->pitch = 0.0f;
    p->roll = 0.0f;
    p->ground_frames = p->air_frames = 0;
    p->top_speed_current = p->param.top_speed_air;
    p->rough_ratio = 0.0f;
    p->wall_turn = 0.0f;
    p->skid_ef_accum = 0.0f;
    vcClearBumpOffset(p);
    vcClearSkidOffset(p);
    setup_model(p);
}

/* returns whether the machine was on the ground */
static inline s32 changeToAirborne(VcWork* p) {
    s32 changed = 0;

    if (p->ground_or_air != 1) {
        setAirborne(p);
        changed = 1;
    }
    return changed;
}

s32 vcSetAirborne(VcWork* p) {
    s32 changed = changeToAirborne(p);

    vcKindDescTable[p->kind]->on_airborne(p, changed);
    return changed;
}

void vcForceAirborne(VcWork* p) {
    setAirborne(p);
    vcKindDescTable[p->kind]->on_airborne(p, 1);
}

void vcClearCharge(VcWork* p) {
    p->charge_cooldown_timer = 0;
    p->charge_applied = p->boosting = p->charge_loop_on = 0;
    p->charge_value = 0.0f;
    p->charge_display_value = 0.0f;
    p->charge_full_timer = 0;
}

void vcResetCharge(VcWork* p) {
    p->charge_applied = p->boosting = p->charge_loop_on = 0;
    p->charge_value = 0.0f;
    p->charge_display_value = 0.0f;
    p->charge_full_timer = 0;
    vcEndColAnim(p, 0x1D);
}

void vcFillCharge(VcWork* p) {
    p->charge_applied = 1;
    p->boosting = 0;
    p->charge_value = 1.0f;
    p->charge_display_value = 1.0f;
    p->charge_full_timer = 0;
    p->charge_cooldown_timer = 0;
}

void vcAddChargeInAir(VcWork* p, f32 dt) {
    if (!p->charge_max && !p->charge_none && p->charge_cooldown_timer == 0) {
        if (p->charge_value < 1.0f) {
            p->charge_value += dt;
            if (p->charge_value > 1.0f) {
                p->charge_value = 1.0f;
                vcPlaySFX(p, SFX_wstar_charge_max, 1.0f);
                vcApplyColAnim(p, 0x1D, 0);
            }
        }
        p->charge_display_value = p->charge_value;
        p->charge_applied = 1;
        p->boosting = 0;
        p->charge_loop_on = 0;
    }
}

void vcDepleteCharge(VcWork* p, f32 dt) {
    if (!p->charge_max) {
        if (1.0f == p->charge_value) {
            vcEndColAnim(p, 0x1D);
        }
        p->charge_value -= dt;
        p->charge_full_timer = 0;
        if (p->charge_value < 0.0f) {
            p->charge_value = 0.0f;
        }
        if (dt > 0.1f) {
            dt = 0.1f;
        }
        p->charge_display_value -= dt;
        if (p->charge_display_value < 0.0f) {
            p->charge_display_value = 0.0f;
            p->boosting = 0;
        }
    }
}

void vcChargeUpdate(VcWork* p) {
    p->charge_applied = p->charge_loop_on = 0;
    if (p->charge_cooldown_timer != 0) {
        p->charge_cooldown_timer--;
        if (p->charge_cooldown_timer == 0) {
            vcEndColAnim(p, 0x1F);
        }
    }
    if (p->charge_full_timer != 0) {
        p->charge_full_timer--;
        if (p->charge_full_timer == 0) {
            vcResetCharge(p);
            p->charge_cooldown_timer = p->param.charge_cooldown_duration;
            vcPlaySFX(p, vcSoundKind[p->kind][p->machine_kind].overheat, 1.0f);
            vcApplyColAnim(p, 0x1F, 0);
        }
    }
}

void vcUpdateWrongWay(VcWork* o) {
    Vec3 v;
    s32 hit;
    f32 t;

    if (o->wait_stop) {
        return;
    }
    if (vcIsOnCourse(o) == 0) {
        return;
    }
    splArcLengthTangent(&v, grGetConnectSpline(o->course_pos.id), o->course_pos.t);
    lbvector_NormalizeWithAxisFallback(&v, &v);
    hit = 0;
    if (lbvector_AngleBetween(&o->forward, (Vec3*)&v) > 0.017453292f * stc_vcCommonParam->wrong_way_angle
        && o->course_pos.rate - o->prev_course_pos.rate < 0.0f) {
        t = grGetCourseDistance(o->prev_course_pos.id, o->prev_course_pos.t, o->course_pos.id, o->course_pos.t);
        if ((-1.0f) != t && t >= stc_vcCommonParam->wrong_way_min_move) {
            hit = 1;
        }
    }
    if (hit == 0) {
        o->wrong_way_frames = 0;
        if (o->wrong_way) {
            (o->right_way_frames)++;
        }
    } else {
        (o->wrong_way_frames)++;
        o->right_way_frames = 0;
    }
    if (!o->wrong_way) {
        if ((f32)o->wrong_way_frames >= stc_vcCommonParam->wrong_way_on_frames) {
            o->wrong_way = 1;
        }
    } else {
        if ((f32)o->right_way_frames >= stc_vcCommonParam->wrong_way_off_frames) {
            o->wrong_way = 0;
        }
    }
}

s32 vcGetCourseDir(VcWork* p, struct Vec3* a, Vec3* out) {
    CoursePos pp;
    if (grFindCoursePosition(a, &pp) != 0) {
        splArcLengthTangent(out, grGetConnectSpline(pp.id), pp.t);
        lbvector_NormalizeWithAxisFallback(out, out);
        if (p->wrong_way) {
            out->x = -out->x;
            out->y = -out->y;
            out->z = -out->z;
        }
        return 1;
    }
    return 0;
}

s32 vcGetCourseDirAndPos(VcWork* p, struct Vec3* a, Vec3* out, Vec3* out2) {
    CoursePos pp;
    HSD_Spline* spl;
    if (grFindCoursePosition(a, &pp) != 0) {
        spl = grGetConnectSpline(pp.id);
        splArcLengthTangent(out, spl, pp.t);
        splArcLengthPoint(out2, spl, pp.t);
        lbvector_NormalizeWithAxisFallback(out, out);
        if (p->wrong_way) {
            out->x = -out->x;
            out->y = -out->y;
            out->z = -out->z;
        }
        return 1;
    }
    return 0;
}

void vcRunInterruptCallbacks(VcWork* p) {
    if (p->state_on_interrupt != NULL) {
        p->state_on_interrupt(p);
    }
    if (p->var_on_interrupt != NULL) {
        p->var_on_interrupt(p);
    }
}

void vcGetRelativeAirflow(VcWork* p, Vec3* out) {
    f32 x = -p->vel.x;
    f32 y = -p->vel.y;
    f32 z = -p->vel.z;
    out->x = x + p->airflow_vel.x;
    out->y = y + p->airflow_vel.y;
    out->z = z + p->airflow_vel.z;
}

void vcAddVel(VcWork* p, Vec3* v) {
    if (p->on_rail) {
        vcAddRailVel(p, v);
        return;
    }
    p->vel.x += v->x;
    p->vel.y += v->y;
    p->vel.z += v->z;
}

void vcGetRiderSitPos(VcWork* p, struct Vec3* out) {
    JObj_GetWorldPosition(p->joints[p->param.rider_sit_bone_idx].jobj, NULL, out);
}

s32 vcGetRiderPly(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return RiderGObj_GetPly(p->rider_gobj);
    }
    return 5;
}

f32 vcGetCurrentTopSpeed(VcWork* p) {
    return p->var_top_speed_range + (p->top_speed_current + p->var_top_speed_add);
}

f32 vcGetPatchStatLevel(VcWork* p, s32 idx) {
    f32 a = p->stats.a[idx];
    f32 b = p->stats2.a[idx];
    s32 x = p->temp_effect_stats[0][idx];
    s32 y = p->temp_effect_stats[1][idx];
    s32 z = p->temp_effect_stats[2][idx];
    f32 v = a + b + (f32)(x + y + z);
    f32 max = gmGetPatchMax();
    f32 r = v / (f32)max;

    if (r > 1.0f) {
        return 1.0f;
    }
    if (r < (-1.0f)) {
        return (-1.0f);
    }
    return r;
}

f32 vcStatScale(f32* p, f32 x) {
    if (x) {
        if (x > 0.0f) { return x * (p[1] - 1.0f) + 1.0f; }
        return -x * (p[0] - 1.0f) + 1.0f;
    }
    return 1.0f;
}

f32 vcStatOffset(f32* p, f32 x) {
    f32 zero = 0.0f;
    if (x) {
        if (x > zero) {
            return x * (p[1] - zero) + zero;
        }
        return -x * (p[0] - zero) + zero;
    }
    return zero;
}

static inline f32 clampf(f32 x, f32 max, f32 min) {
    if (x > max) {
        return max;
    }
    if (x < min) {
        return min;
    }
    return x;
}

f32 vcGetPatchStatScale(VcWork* p, s32 stat) {
    f32 sum;
    f32 v;
    VcStatRow* e;
    s32 a;
    s32 b;

    sum = p->stats.a[stat] + p->stats2.a[stat] +
          (f32)(p->temp_effect_stats[0][stat] + p->temp_effect_stats[1][stat] + p->temp_effect_stats[2][stat]);
    v = clampf(sum / (f32)gmGetPatchMax(), 1.0f, (-1.0f));

    e = &stc_vcDataCommon->stat_rows[stat];
    if (v) {
        if (v > 0.0f) {
            return v * (e->scale_max - 1.0f) + 1.0f;
        }
        return -v * (e->scale_min - 1.0f) + 1.0f;
    }
    return 1.0f;
}

void Machine_GivePatch(VcWork* p, s32 idx, s32 amount) {
    vcAddStat(p->stats.a, idx, amount);
    vcRefreshStatColAnim(p);
    if (!p->kirby_body) {
        vcUpdateParam(p);
    }
}

void vcGiveAllUp(VcWork* p, s32 add) {
    s32 id;
    vcAddAllStats(p->stats.a, add);
    id = vcGetRiderPly(p);
    if (id != 5) {
        plSetAllUpCollected(id, add + plGetAllUpCollected(id));
    }
    vcRefreshStatColAnim(p);
    if (!p->kirby_body) {
        vcUpdateParam(p);
    }
}

void vcSetStats(VcWork* p, PlBlk24* in) {
    vcCopyClampedStats(&p->stats, in);
    vcRefreshStatColAnim(p);
    vcReloadParam(p);
}

void vcClearStatBonus(VcWork* p) {
    f32 z = 0.0f;
    p->stats2.a[0] = z;
    p->stats2.a[1] = z;
    p->stats2.a[2] = z;
    p->stats2.a[3] = z;
    p->stats2.a[4] = z;
    p->stats2.a[5] = z;
    p->stats2.a[6] = z;
    p->stats2.a[7] = z;
    p->stats2.a[8] = z;
}

void vcInitTempEffects(VcWork* p)
{
    u32 i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 9; j++) {
            p->temp_effect_stats[i][j] = 0;
        }
        p->temp_effect_colanim[i] = 0;
    }
    p->charge_max = 0;
    p->charge_none = 0;
}

void vcClearTempEffect(VcWork* p, s32 i) {
    s32 old;
    if (i != -1) {
        p->temp_effect_stats[i][0] = 0;
        p->temp_effect_stats[i][1] = 0;
        p->temp_effect_stats[i][2] = 0;
        p->temp_effect_stats[i][3] = 0;
        p->temp_effect_stats[i][4] = 0;
        p->temp_effect_stats[i][5] = 0;
        p->temp_effect_stats[i][6] = 0;
        p->temp_effect_stats[i][7] = 0;
        p->temp_effect_stats[i][8] = 0;
        switch (i) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            if (p->charge_max) {
                p->charge_full_timer = 1;
            }
            p->charge_max = 0;
            p->charge_none = 0;
            break;
        }
        old = p->temp_effect_colanim[i];
        p->temp_effect_colanim[i] = 0;
        vcEndColAnim(p, old);
    }
}

void vcClearTempEffects(VcWork* p) {
    s32 i;
    for (i = 0; i < 3; i++) {
        vcClearTempEffect(p, i);
    }
}

void vcEndCandy(VcWork* p) {
    p->candy = 0;
    HurtData_EndInvincibility(p->coll);
    vcEndColAnim(p, 6);
}

s32 vcApplyTempEffectColAnims(VcWork* p) {
    s32 i;
    s32 r = 0;
    for (i = 0; i < 3; i++) {
        if (vcApplyTempEffectColAnim(p, p->temp_effect_colanim[i]) == 1) {
            r = 1;
        }
    }
    return r;
}

s32 vcApplyTempEffectColAnim(VcWork* p, s32 a) {
    if (a == 0) {
        return 0;
    }
    return vcApplyColAnim(p, a, 0);
}

void vcStartCandy(VcWork* p, s32 x) {
    p->candy = 1;
    vcBeginInvincibility(p, x);
    RiderGObj_StartCandy(p->rider_gobj, x);
}

void vcStartTempEffect(VcWork* p, s32 a, f32 f) {
    s32 i;
    HSD_GObj* g = p->rider_gobj;
    if (g != NULL) {
        if (a == 0x1B) {
            vcStartCandy(p, (s32)f);
        } else {
            if (a == 0x17 || a == 0x18) {
                i = 0;
            } else if (a == 0x15 || a == 0x16) {
                i = 1;
            } else {
                i = 2;
            }
            RiderGObj_SetTempEffectTimer(g, i, (s32)f);
            RiderGObj_SetTempEffect(p->rider_gobj, a, i, p->temp_effect_stats[i]);
            vcSetTempEffectColAnim(p, a, i);
        }
    }
}

static inline void apply(VcWork* p) {
    s32 j;
    for (j = 0; j < 3; j++) {
        if (p->temp_effect_colanim[j] != 0) {
            vcApplyColAnim(p, p->temp_effect_colanim[j], 0);
        }
    }
}
void vcSetTempEffectColAnim(VcWork* p, s32 a, s32 i) {
    vcUpdateParam(p);
    switch (a) {
    case 21:
        p->temp_effect_colanim[i] = 0x2A;
        break;
    case 22:
        p->temp_effect_colanim[i] = 0x2B;
        break;
    case 23:
        p->temp_effect_colanim[i] = 0x28;
        break;
    case 24:
        p->temp_effect_colanim[i] = 0x29;
        break;
    case 25:
        p->temp_effect_colanim[i] = 0x2C;
        break;
    case 26:
        p->temp_effect_colanim[i] = 0x2D;
        break;
    }
    apply(p);
}

void vcSetChargeItemFlags(VcWork* p, s32 a) {
    if (a == 0x19) {
        p->charge_max = 1;
        vcFillCharge(p);
    } else if (a == 0x1A) {
        p->charge_none = 1;
        vcResetCharge(p);
    }
}

void vcSetMaxHP(VcWork* p) {
    if (!p->hp) {
        p->hp = p->param.hp_max;
    }
}

s32 vcIsOnCourse(VcWork* p) {
    if (grIsCourse() != 0 && !p->off_course) {
        return 1;
    }
    return 0;
}

/* jobj.h's dirty test with the flags in a local: vcApplyModelOffset differs with the header's (li r3 / r4 exchanged) */

void vcSetTransform(VcWork* p, Vec3* pos, Vec3* up, Vec3* fwd) {
    Quaternion q;
    Vec3 c2;
    Vec3 c1;
    Vec3 c0;
    MtxPtr m;
    HSD_JObj* jobj;
    q.x = q.y = q.z = 0.0f;
    p->pos = *pos;
    HSD_JObjSetRotation(p->joints[1].jobj, &q);
    HSD_JObjSetRotation(p->joints[2].jobj, &q);
    lbvector_NormalizeWithAxisFallback(fwd, (Vec3*)(&p->up));
    lbvector_CrossNormalize((Vec3*)(&p->up), up, (Vec3*)(&p->side));
    lbvector_CrossNormalize((Vec3*)(&p->side), (Vec3*)(&p->up), (Vec3*)(&p->forward));
    p->model_dirty = 1;
    jobj = p->joints[3].jobj;
    if (p->model_dirty) {
        vcUpdateModelTransform(p);
        p->model_dirty = 0;
    }
    m = HSD_JObjGetMtxPtr(jobj);
    c0.x = m[0][2];
    c0.y = m[1][2];
    c0.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&c0, (Vec3*)(&p->base_forward));
    c1.x = m[0][1];
    c1.y = m[1][1];
    c1.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&c1, (Vec3*)(&p->base_up));
    c2.x = m[0][0];
    c2.y = m[1][0];
    c2.z = m[2][0];
    lbvector_NormalizeWithAxisFallback(&c2, (Vec3*)(&p->base_side));
    vcUpdateModelTransform(p);
    if (!p->wait_stop) {
        p->gravity = grGetGravity((Vec3*)(&p->pos), &p->gravity_dir);
        p->gravity_up.x = -p->gravity_dir.x;
        p->gravity_up.y = -p->gravity_dir.y;
        p->gravity_up.z = -p->gravity_dir.z;
    }
    JObj_GetWorldPosition(p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj, NULL, &p->center);
    clobject_RefreshSegmentsAndSlots(p->coll);
    vcActivateAndUpdateHitTrigger(p);
    vcResetHeadOnHitColl(p);
    vcResetCandyHitColl(p);
    vcResetBoostHitColl(p);
    vcInitEnvSpheres(p);
    vcInitCoursePos(p);
    p->wrong_way = 0;
    p->wrong_way_frames = p->right_way_frames = 0;
}

f32 vcGetForwardAccel(VcWork* p) {
    return p->forward.x * p->move_accel.x + p->forward.y * p->move_accel.y + p->forward.z * p->move_accel.z;
}

f32 vcCalcRatio(f32 a, f32 b) {
    if (a <= 0.0f) {
        return 0.0f;
    }
    if (a >= b) {
        return 1.0f;
    }
    return a / b;
}

f32 vcGetSpeedRatio(VcWork* p) {
    f32 max = p->top_speed_current;
    return vcCalcRatio(PSVECMag(&p->vel), max);
}

f32 vcGetRailSpeedRatio(VcWork* p) {
    f32 r = p->mv.rail.speed / p->top_speed_current;
    if (r < 0.0f) {
        r = -r;
    }
    if (r > 1.0f) {
        return 1.0f;
    }
    return r;
}

void vcUpdateCenter(VcWork* p) {
    JObj_GetWorldPosition(p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj, (struct Vec3*)NULL, &p->center);
}

void vcResetAction(VcWork* p) {
    vcSetAction(p, VCACTION_NONE, -1, 0, 0.0f, 1.0f);
}

s32 vcIsRiderHitlag(VcWork* p) {
    return RiderGObj_IsHitlagWithAbility(p->rider_gobj);
}

s32 vcIsRiderHitlagVictim(VcWork* p) {
    return RiderGObj_IsHitlagVictimWithAbility(p->rider_gobj);
}

static inline void jobjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline Vec3 getBase(VcWork* p, HSD_JObj* jobj, Vec3* cur)
{
    if (JObj_IsAObjPlaying(jobj) != 0) {
        return *cur;
    }
    return p->joint_desc->child->position;
}

void vcApplyModelOffset(VcWork* p) {
    Vec3 off;
    Vec3 cur;
    Vec3 pos;
    Mtx m;
    HSD_JObj* jobj = p->joints[1].jobj;
    off = p->bump_offset;
    off.x += p->skid_offset.x;
    off.y += p->skid_offset.y;
    off.z += p->skid_offset.z;
    off.x += p->wall_push.x;
    off.y += p->wall_push.y;
    off.z += p->wall_push.z;
    HSD_JObjGetTranslation(jobj, &cur);
    pos = getBase(p, jobj, &cur);
    if (off.x || off.y || off.z) {
        m[0][0] = p->side.x;
        m[1][0] = p->side.y;
        m[2][0] = p->side.z;
        m[0][1] = p->up.x;
        m[1][1] = p->up.y;
        m[2][1] = p->up.z;
        m[0][2] = p->forward.x;
        m[1][2] = p->forward.y;
        m[2][2] = p->forward.z;
        m[0][3] = m[1][3] = m[2][3] = 0.0f;
        HSD_MtxInverse(m, m);
        PSMTXMultVec(m, &off, &off);
        pos.x += off.x;
        pos.y += off.y;
        pos.z += off.z;
    }
    if (pos.x != cur.x || pos.y != cur.y || pos.z != cur.z) {
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void vcUpdateStopped(VcWork* p) {
    if (p->is_demo) {
        p->stopped = 0;
    } else if (PSVECMag(&p->pos_delta) < stc_vcCommonParam->stopped_speed || p->quick_spin) {
        if (!p->stopped) {
            VcWorkFn f = vcKindDescTable[p->kind]->on_stop;
            if (f != NULL) {
                f(p);
            }
        }
    } else {
        p->stopped = 0;
    }
}

void vcSetPanelHitlag(VcWork* p) {
    vcSetExtraHitlag(p, stc_vcCommonParam->panel_hitlag);
}

/* saves the machine into d (restored by vcRestoreWork); the per-state part (d + 0x60) is copied from the state's own mv
 * member: gondola (in_gondola), super jump (super_jump), rail (on_rail); in a cannon (in_cannon) only its yaku GObj. */
void vcSaveWork(VcWork* p, VcWorkSave* d) {
    s32 kind;
    HSD_AObj* q;
    d->vel = p->vel;
    d->gobj = p->gobj;
    d->yaku_gobj = NULL;
    if (p->in_gondola) {
        kind = 1;
        d->mv.gondola.slide_frames = p->mv.gondola.slide_frames;
        d->mv.gondola.ofs = p->mv.gondola.ofs;
        d->yaku_gobj = p->yaku_gobj;
    } else if (p->super_jump) {
        d->mv.superjump.path_anim = p->mv.superjump.path_anim;
        d->mv.superjump.path_pos = p->mv.superjump.path_pos;
        d->mv.superjump.blend_frames = p->mv.superjump.blend_frames;
        q = p->mv.superjump.path_jobj->aobj;
        if (q == NULL) {
            __assert("aobj.h", 0x95, "aobj");
        }
        kind = 2;
        d->mv.superjump.anim_frame = q->curr_frame;
        d->mv.superjump.jump_cam = p->mv.superjump.jump_cam;
        d->mv.superjump.var_strong = p->mv.superjump.var_strong;
    } else if (p->in_cannon) {
        kind = 3;
        d->yaku_gobj = p->yaku_gobj;
    } else if (p->on_rail) {
        kind = 4;
        d->mv.rail.rail_id = p->mv.rail.rail_id;
        d->mv.rail.param = p->mv.rail.param;
        d->mv.rail.speed = p->mv.rail.speed;
        d->mv.rail.pos = p->mv.rail.pos;
        d->mv.rail.lift_pos = p->mv.rail.lift_pos;
        d->mv.rail.tangent = p->mv.rail.tangent;
        d->mv.rail.normal = p->mv.rail.normal;
        d->mv.rail.blend_offset = p->mv.rail.blend_offset;
        d->mv.rail.blend_frames = p->mv.rail.blend_frames;
    } else {
        kind = 0;
    }
    d->kind = kind;
    d->ground_or_air = 1;
    vcGetEnvSpherePos(p, &d->env_sphere_pos);
    d->accel_bonus_frames = p->accel_bonus_frames;
    d->accel_bonus = p->accel_bonus;
    d->damage_brake_scale = p->damage_brake_scale;
    d->stats2 = p->stats2;
    d->hp = p->hp;
    d->heal_pending = p->heal_pending;
}

void vcRestoreWork(VcWork* p, VcWorkSave* d) {
    void (*f)(VcWork*, VcWorkSave*);
    p->vel = d->vel;
    p->pos_delta = p->vel;
    p->ground_or_air = d->ground_or_air;
    p->accel_bonus_frames = d->accel_bonus_frames;
    p->accel_bonus = d->accel_bonus;
    p->damage_brake_scale = d->damage_brake_scale;
    p->stats2 = d->stats2;
    if (d->hp) {
        p->hp = d->hp;
        if (p->hp > p->param.hp_max) {
            p->hp = p->param.hp_max;
        }
    }
    if (d->heal_pending) {
        vcStartHeal(p, d->heal_pending, 0);
    }
    if (d->yaku_gobj != NULL) {
        p->yaku_gobj = d->yaku_gobj;
        grYakuReplaceUser(p->yaku_gobj, d->gobj, p->gobj);
    }
    if (d->kind == 0) {
        fn_vcSnapEnvSphere(p, &d->env_sphere_pos);
    }
    f = vcKindDescTable[p->kind]->restore_work;
    if (f != NULL) {
        f(p, d);
    }
}

void vcEnterDefaultState(VcWork* o) {
    VcWorkFn f = vcKindDescTable[o->kind]->var_resume_enter;
    if (f != NULL) {
        f(o);
    }
}

void vcDisableColl(VcWork* p) {
    p->no_hit_coll = 1;
    p->no_zones = 1;
    p->no_rail_attach = 1;
}

void vcGetGravityAccel(VcWork* p, Vec3* out) {
    f32 s = p->gravity;
    out->x = p->gravity_dir.x * s;
    out->y = p->gravity_dir.y * s;
    out->z = p->gravity_dir.z * s;
}

void vcInitDragCoef(VcWork* p) {
    f32 v = p->param.var_drag_ref_speed;
    p->var_drag_coef = 0.025f / (stc_vcCommonParam->drag_scale * (1.21f * (v * v)));
}

f32 vcGetSlipAngle(VcWork* p) {
    Vec3 v;
    if (PSVECMag(&p->vel) < 1e-05f) {
        return 0.0f;
    }
    lbvector_ProjectOntoPlane(&p->up, &p->vel, &v);
    if (PSVECMag(&v) < 1e-05f) {
        return 0.0f;
    }
    return lbvector_AngleBetween(&v, &p->forward);
}

void vcAddCharge(VcWork* p, f32 amt) {
    if (!p->charge_max && !p->charge_none && p->charge_cooldown_timer == 0) {
        if (p->charge_value < 1.0f) {
            p->charge_value += amt;
            if (p->charge_value > 1.0f) {
                p->charge_value = 1.0f;
                p->charge_full_timer = p->param.charge_full_duration;
                vcPlaySFX(p, SFX_wstar_charge_max, 1.0f);
                vcApplyColAnim(p, 0x1D, 0);
            }
        }
        p->charge_display_value = p->charge_value;
        p->charge_applied = 1;
        p->boosting = 0;
        p->charge_loop_on = 1;
    }
    if (amt && 1.0f != p->charge_value) {
        p->charge_rising = 1;
    }
}

void vcIncrementCharge(VcWork* p) {
    f32 t = vcGetSlipAngle(p) / 3.141592653589793;
    vcAddCharge(p, t * (p->param.charge_rate_turning - p->param.charge_rate) + p->param.charge_rate);
}

f32 vcGetGroundSpeedRatio(VcWork* p) {
    f32 max = p->param.top_speed_ground;
    return vcCalcRatio(PSVECMag(&p->vel), max);
}

f32 vcCalcDrag(f32 v, f32 m) {
    return stc_vcCommonParam->drag_scale * ((1.21f * m) * (v * v));
}

void vcStartBoostEffect(VcWork* o) {
    s32 kind = o->kind;
    VcWorkFn f = vcKindDescTable[kind]->start_boost_effect;
    if (f != NULL) {
        if (kind == 0) {
            if (o->machine_kind != 4 && o->machine_kind != 5) {
                f(o);
            }
        } else {
            f(o);
        }
    }
}
