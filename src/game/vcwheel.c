#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/vcwork.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/gmglobal.h"
#include "game/lbairride.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "sysdolphin/baselib/tobj.h"
#include "game/vecinline.h"
#include "game/lbanim.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"

/* A plain static: compiled here, so its 1.0f takes the first pool slot ahead of vcWheelStartLoopAnim's 0.0f;
 * auto-inlined into vcWheelStartLoopAnim (auto_inline is switched off only from vcWheelStopChargeAnim on), the
 * unreferenced copy stripped by mwld. */
static void startAnim(HSD_AObj* aobj, f32 frame)
{
    HSD_AObjReqAnim(aobj, frame);
    HSD_AObjSetFlags(aobj, 0x20000000);
    HSD_AObjSetRate(aobj, 1.0f);
}

void vcWheelStartLoopAnim(VcWork* p)
{
    VcWheelDesc* info;
    s32 i;
    s32 k;

    info = p->data->wheel;
    p->wheel.anim_frame = 0.0f;
    if (info->anim[0].figatree != NULL || info->anim[0].matanim != NULL) {
        for (k = 0; k < p->data->model->joint_num; k++) {
            HSD_JObj* j = p->joints[k].jobj;
            if (p->joints[k].anim_flags.loop) {
                j->aobj = p->wheel.anim_set[0].jobj_aobj[k];
                startAnim(j->aobj, p->wheel.anim_frame);
                p->joints[k].anim_flags.wheel.charge = 0;
                p->joints[k].anim_flags.wheel.pause = 0;
            }
        }
        for (i = 0; i < p->wheel.anim_set[0].n_mobj; i++) {
            HSD_MObj* m = p->wheel.anim_set[0].mobj[i];
            if (m != NULL && p->wheel.anim_set[0].mobj_aobj[i] != NULL) {
                m->aobj = p->wheel.anim_set[0].mobj_aobj[i];
                startAnim(m->aobj, p->wheel.anim_frame);
            }
        }
        for (i = 0; i < p->wheel.anim_set[0].n_tobj; i++) {
            HSD_TObj* l = p->wheel.anim_set[0].tobj[i];
            if (l != NULL && p->wheel.anim_set[0].tobj_aobj[i] != NULL) {
                l->aobj = p->wheel.anim_set[0].tobj_aobj[i];
                startAnim(l->aobj, p->wheel.anim_frame);
            }
        }
    }
}

static void startLoopAnimPaused(HSD_AObj* aobj, f32 frame)
{
    HSD_AObjReqAnim(aobj, frame);
    HSD_AObjSetFlags(aobj, 0x20000000);
    HSD_AObjSetRate(aobj, 0.0f);
}

void vcWheelStartSpinAnim(VcWork* p)
{
    VcWheelDesc* info;
    s32 i;
    s32 k;

    info = p->data->wheel;
    if (info->anim[1].figatree != NULL || info->anim[1].matanim != NULL) {
        for (k = 0; k < p->data->model->joint_num; k++) {
            HSD_JObj* j = p->joints[k].jobj;
            if (p->joints[k].anim_flags.wheel.spin) {
                j->aobj = p->wheel.anim_set[1].jobj_aobj[k];
                startLoopAnimPaused(j->aobj, 0.0f);
                p->joints[k].anim_flags.wheel.charge = 0;
                p->joints[k].anim_flags.wheel.pause = 0;
            }
        }
        for (i = 0; i < p->wheel.anim_set[1].n_mobj; i++) {
            HSD_MObj* m = p->wheel.anim_set[1].mobj[i];
            if (m != NULL && p->wheel.anim_set[1].mobj_aobj[i] != NULL) {
                m->aobj = p->wheel.anim_set[1].mobj_aobj[i];
                startLoopAnimPaused(m->aobj, 0.0f);
            }
        }
        for (i = 0; i < p->wheel.anim_set[1].n_tobj; i++) {
            HSD_TObj* l = p->wheel.anim_set[1].tobj[i];
            if (l != NULL && p->wheel.anim_set[1].tobj_aobj[i] != NULL) {
                l->aobj = p->wheel.anim_set[1].tobj_aobj[i];
                startLoopAnimPaused(l->aobj, 0.0f);
            }
        }
        p->wheel.spin_anim_frame = 0.0f;
    }
}

static void startAnimPaused(HSD_AObj* aobj, f32 frame)
{
    HSD_AObjReqAnim(aobj, frame);
    HSD_AObjSetRate(aobj, 0.0f);
}

void vcWheelStartChargeAnim(VcWork* p)
{
    VcWheelDesc* info;
    s32 i;
    s32 k;

    info = p->data->wheel;
    if (info->anim[2].figatree != NULL || info->anim[2].matanim != NULL) {
        for (k = 0; k < p->data->model->joint_num; k++) {
            HSD_JObj* j = p->joints[k].jobj;
            if (p->wheel.anim_set[2].jobj_aobj[k] != NULL) {
                j->aobj = p->wheel.anim_set[2].jobj_aobj[k];
                startAnimPaused(j->aobj, 0.0f);
                p->joints[k].anim_flags.wheel.charge = 1;
                p->joints[k].anim_flags.wheel.spin = 0;
                p->joints[k].anim_flags.loop = 0;
            }
        }
        for (i = 0; i < p->wheel.anim_set[2].n_mobj; i++) {
            HSD_MObj* m = p->wheel.anim_set[2].mobj[i];
            if (m != NULL && p->wheel.anim_set[2].mobj_aobj[i] != NULL) {
                m->aobj = p->wheel.anim_set[2].mobj_aobj[i];
                startAnimPaused(m->aobj, 0.0f);
            }
        }
        for (i = 0; i < p->wheel.anim_set[2].n_tobj; i++) {
            HSD_TObj* l = p->wheel.anim_set[2].tobj[i];
            if (l != NULL && p->wheel.anim_set[2].tobj_aobj[i] != NULL) {
                l->aobj = p->wheel.anim_set[2].tobj_aobj[i];
                startAnimPaused(l->aobj, 0.0f);
            }
        }
    }
}

void vcWheelStopChargeAnim(VcWork* p) {
    s32 i;
    HSD_AObj* aobj;
    HSD_MObj* q;
    HSD_AObj* v;
    VcJoint* pt;
    HSD_JObj* j;
    s32 k;
    HSD_AObj* a2;
    HSD_TObj* r;
    s32 m;
    HSD_AObj* a3;

    for (i = 0; i < p->data->model->joint_num; i++) {
        pt = &p->joints[i];
        aobj = lbJObjGetAObj(j = pt->jobj);
        if (p->wheel.anim_set[2].jobj_aobj[i] != NULL) {
            pt->anim_flags.wheel.charge = 0;
            if ((v = p->wheel.anim_set[0].jobj_aobj[i]) != NULL) {
                j->aobj = v;
                HSD_AObjReqAnim(aobj, p->wheel.anim_frame);
                HSD_AObjSetFlags(aobj, 0x20000000);
                HSD_AObjSetRate(aobj, 1.0f);
                p->joints[i].anim_flags.loop = 1;
            } else if ((v = p->wheel.anim_set[1].jobj_aobj[i]) != NULL) {
                j->aobj = v;
                HSD_AObjReqAnim(aobj, 0.0f);
                HSD_AObjSetFlags(aobj, 0x20000000);
                HSD_AObjSetRate(aobj, 0.0f);
                p->joints[i].anim_flags.wheel.spin = 1;
            }
        }
    }
    for (k = 0; k < p->wheel.anim_set[0].n_mobj; k++) {
        q = p->wheel.anim_set[0].mobj[k];
        if (q != NULL && (v = p->wheel.anim_set[0].mobj_aobj[k]) != NULL) {
            q->aobj = v;
            a2 = q->aobj;
            HSD_AObjReqAnim(a2, p->wheel.anim_frame);
            HSD_AObjSetFlags(a2, 0x20000000);
            HSD_AObjSetRate(a2, 1.0f);
        } else if (q != NULL && (v = p->wheel.anim_set[1].mobj_aobj[k]) != NULL) {
            q->aobj = v;
            a2 = q->aobj;
            HSD_AObjReqAnim(a2, 0.0f);
            HSD_AObjSetFlags(a2, 0x20000000);
            HSD_AObjSetRate(a2, 0.0f);
        }
    }
    for (m = 0; m < p->wheel.anim_set[0].n_tobj; m++) {
        r = p->wheel.anim_set[0].tobj[m];
        if (r != NULL && (v = p->wheel.anim_set[0].tobj_aobj[m]) != NULL) {
            r->aobj = v;
            a3 = r->aobj;
            HSD_AObjReqAnim(a3, p->wheel.anim_frame);
            HSD_AObjSetFlags(a3, 0x20000000);
            HSD_AObjSetRate(a3, 1.0f);
        } else if (r != NULL && (v = p->wheel.anim_set[1].tobj_aobj[m]) != NULL) {
            r->aobj = v;
            a3 = r->aobj;
            HSD_AObjReqAnim(a3, 0.0f);
            HSD_AObjSetFlags(a3, 0x20000000);
            HSD_AObjSetRate(a3, 0.0f);
        }
    }
}

static inline void attachAnimPaused(void** dst, void* src) {
    void* aobj;
    *dst = src;
    aobj = *dst;
    HSD_AObjReqAnim((void*)(aobj), 0.0f);
    HSD_AObjSetRate((void*)(aobj), 0.0f);
}

void vcWheelStartPauseAnim(VcWork* p) {
    s32 i;
    VcWheelDesc* info = p->data->wheel;

    if (info->anim[3].figatree != NULL || info->anim[3].matanim != NULL) {
        for (i = 0; i < p->data->model->joint_num; i++) {
            HSD_JObj* j = p->joints[i].jobj;
            if (p->wheel.anim_set[3].jobj_aobj[i] != NULL) {
                attachAnimPaused((void**)&j->aobj, p->wheel.anim_set[3].jobj_aobj[i]);
                p->joints[i].anim_flags.wheel.pause = 1;
            }
        }
        for (i = 0; i < p->wheel.anim_set[3].n_mobj; i++) {
            HSD_MObj* q = p->wheel.anim_set[3].mobj[i];
            HSD_AObj* v;
            if (q == NULL) {
                continue;
            }
            v = p->wheel.anim_set[3].mobj_aobj[i];
            if (v == NULL) {
                continue;
            }
            attachAnimPaused((void**)&q->aobj, v);
        }
        for (i = 0; i < p->wheel.anim_set[3].n_tobj; i++) {
            HSD_TObj* q = p->wheel.anim_set[3].tobj[i];
            HSD_AObj* v;
            if (q == NULL) {
                continue;
            }
            v = p->wheel.anim_set[3].tobj_aobj[i];
            if (v == NULL) {
                continue;
            }
            attachAnimPaused((void**)&q->aobj, v);
        }
    }
}

static inline void setSpinAnimFrame(VcWork* p, f32 f) {
    s32 i; HSD_JObj* obj;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* pt = &p->joints[i];
        if (pt->anim_flags.wheel.spin) {
            obj = pt->jobj;
            HSD_AObjReqAnim(obj->aobj, f);
            JObj_Anim(obj);
        }
    }
}

s32 vcWheelUpdateSpinAnim(VcWork* p) {
    s32 k; s32 r; f32 f;
    VcWheelDesc* info = p->data->wheel;

    if (info->anim[1].figatree != NULL || info->anim[1].matanim != NULL) {
        if (!p->engine_off) {
            p->wheel.spin_anim_frame = 60.0f * p->wheel.spin + p->wheel.spin_anim_frame;
            if (p->wheel.spin_anim_frame <= 0.0f) {
                p->wheel.spin_anim_frame = 0.0f;
            }
            f = p->wheel.spin_anim_frame;
            setSpinAnimFrame(p, f);
            for (k = 0; k < p->wheel.anim_set[1].n_mobj; k++) {
                if (p->wheel.anim_set[1].mobj[k] != NULL && p->wheel.anim_set[1].mobj_aobj[k] != NULL &&
                    (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].mobj_aobj[k] == NULL)) {
                    HSD_AObjReqAnim(p->wheel.anim_set[1].mobj[k]->aobj, f);
                    MObj_Anim(p->wheel.anim_set[1].mobj[k]);
                }
            }
            for (k = 0; k < p->wheel.anim_set[1].n_tobj; k++) {
                if (p->wheel.anim_set[1].tobj[k] != NULL && p->wheel.anim_set[1].tobj_aobj[k] != NULL &&
                    (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].tobj_aobj[k] == NULL)) {
                    HSD_AObjReqAnim(p->wheel.anim_set[1].tobj[k]->aobj, f);
                    HSD_TObjAnim(p->wheel.anim_set[1].tobj[k]);
                }
            }
        }
        r = 0;
    } else {
        r = 1;
    }
    return r;
}

static inline void initLoopAnimSet(VcWork* p, struct FigaTree* a, void* b, VcAnimSet* set)
{
    s32 i;
    vcAddJointAnims(p, a, b);
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* part = &p->joints[i];
        if (part->jobj != NULL && part->jobj->aobj != NULL) {
            part->anim_flags.in_anim_set = 1;
            p->joints[i].anim_flags.loop = 1;
        }
    }
    vcAnimSet_Store(p, set);
    HSD_JObjRemoveAnimAll(p->joints[0].jobj);
}

static inline void initSpinAnimSet(VcWork* p, struct FigaTree* a, void* b, VcAnimSet* set)
{
    s32 i;
    vcAddJointAnims(p, a, b);
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* part = &p->joints[i];
        if (part->jobj != NULL && part->jobj->aobj != NULL) {
            part->anim_flags.in_anim_set = 1;
            p->joints[i].anim_flags.wheel.spin = 1;
        }
    }
    vcAnimSet_Store(p, set);
    HSD_JObjRemoveAnimAll(p->joints[0].jobj);
}

static inline void initAnimSet(VcWork* p, struct FigaTree* a, void* b, VcAnimSet* set)
{
    s32 i;
    vcAddJointAnims(p, a, b);
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* part = &p->joints[i];
        if (part->jobj != NULL && part->jobj->aobj != NULL) {
            p->joints[i].anim_flags.in_anim_set = 1;
        }
    }
    vcAnimSet_Store(p, set);
    HSD_JObjRemoveAnimAll(p->joints[0].jobj);
}

static void vcWheelInitAnims(VcWork* p)
{
    VcWheelDesc* s;

    switch (p->machine_kind) {
    case 1:
        p->no_airflow = 1;
        p->kirby_body = 1;
        p->rider_body = 1;
        break;
    case 6:
        p->full_detail = 1;
        break;
    }
    p->var_no_rail_sfx = 1;

    s = p->data->wheel;
    vcAnimSet_Clear(p, &p->wheel.anim_set[0]);
    if (s->anim[0].figatree != NULL || s->anim[0].matanim != NULL) {
        initLoopAnimSet(p, s->anim[0].figatree, s->anim[0].matanim, &p->wheel.anim_set[0]);
    }
    s = p->data->wheel;
    vcAnimSet_Clear(p, &p->wheel.anim_set[1]);
    if (s->anim[1].figatree != NULL || s->anim[1].matanim != NULL) {
        initSpinAnimSet(p, s->anim[1].figatree, s->anim[1].matanim, &p->wheel.anim_set[1]);
    }
    s = p->data->wheel;
    vcAnimSet_Clear(p, &p->wheel.anim_set[2]);
    if (s->anim[2].figatree != NULL || s->anim[2].matanim != NULL) {
        initAnimSet(p, s->anim[2].figatree, s->anim[2].matanim, &p->wheel.anim_set[2]);
    }
    s = p->data->wheel;
    vcAnimSet_Clear(p, &p->wheel.anim_set[3]);
    if (s->anim[3].figatree != NULL || s->anim[3].matanim != NULL) {
        initAnimSet(p, s->anim[3].figatree, s->anim[3].matanim, &p->wheel.anim_set[3]);
    }
    p->wheel.pause_anim_frame = 0.0f;
    vcWheelStartLoopAnim(p);
    vcWheelStartSpinAnim(p);
    vcWheelInitChargeSFX(p);
}

#include "game/efdata.h"

static void vcWheelInit(VcWork* p) {
    VcAttr* d;
    Vec3* v;
    vcRequestDisplayGroup(p, 0, 0);
    d = p->attr;
    p->wheel.charge_steer_max = 0.017453292f * d->wheel.steer_max * d->wheel.steer_charge_scale;
    p->wheel.anim_frame = 0.0f;
    p->wheel.spin_anim_frame = 0.0f;
    p->wheel.emit_timer = 0;
    p->wheel.boost_handle[0] = 0;
    p->wheel.boost_handle[1] = 0;
    p->wheel.boost_handle[2] = 0;
    p->wheel.boost_handle[3] = 0;
    p->wheel.charge_anim_on = 0;
    p->wheel.anim_paused = 0;
    p->wheel.ground_impact = 0.0f;
    p->wheel.skid_level = 0.0f;
    p->wheel.rumble_on = 0;
    p->wheel.dash_effect = 0;
    p->wheel.skid_ef_accum = 0.0f;
    p->wheel.bump_step = 0;
    p->ground_grip = p->param.ground_grip;
    p->air_grip = p->param.air_grip;
    if (p->snap_to_ground && gmGetMapDebug() == 0) {
        vcProbeGround(p, 5.0f);
        p->pos = p->probe_pos;
        vcSetGroundContact(p, p->probe_tri, &p->probe_pos);
        vcForceGrounded(p);
    } else {
        p->probe_tri = -1;
        vcForceAirborne(p);
    }
    vcWheelUpdateCamDir(p);
}

static void vcWheelClearSpinSteer(VcWork* p) {
    p->wheel.spin = 0.0f;
    p->wheel.steer = 0.0f;
}

static void vcCopyCommonAttributesBike(VcWork* p) {
    *(VcKindWheelAttr*)p->attr = *stc_vcDataKind[p->kind]->attr.wheel;
    *(VcDataWheelAttr*)&p->attr->wheel.wheel_radius = *p->data->attr.wheel;
    p->sound = stc_vcDataKind[p->kind]->sound;
    p->patch = stc_vcDataKind[p->kind]->patch;
}

static inline void clampMin(f32* v, f32 m) {
    if (*v < m) {
        *v = m;
    }
}

static void vcApplyBikeStatScaling(VcWork* p) {
    VcAttr* q;
    VcWheelPatch* pt;
    VcWheelPatchLv2* lv2;
    VcWheelPatchLv3* lv3;
    VcWheelPatchLv4* lv4;
    VcWheelPatchLv0* lv0;
    VcWheelPatchLv6* lv6;
    VcWheelPatchLv7* lv7;
    VcWheelPatchLv5* lv5;
    f32 s;
    f32 r;

    pt = p->patch.wheel;
    s = vcGetPatchStatLevel(p, 1);
    p->param.slope_speed_up *= vcStatScale(pt->lv1.slope_speed_up, s);
    p->param.top_speed_ground *= vcStatScale(pt->lv1.top_speed_ground, s);
    p->param.boost_gain_any *= vcStatScale(pt->lv1.boost_gain_any, s);
    p->param.boost_gain_sliding *= vcStatScale(pt->lv1.boost_gain_sliding, s);
    p->param.takeoff_speed *= vcStatScale(pt->lv1.takeoff_speed, s);
    p->param.rail_climb_scale *= vcStatScale(pt->lv1.rail_climb_scale, s);
    r = vcStatScale(pt->lv1.accel_curve, s);
    p->attr->wheel.accel_curve[0] *= r;
    p->attr->wheel.accel_curve[1] *= r;
    p->attr->wheel.accel_curve[2] *= r;
    p->attr->wheel.accel_curve[3] *= r;
    p->attr->wheel.accel_curve[4] *= r;
    p->attr->wheel.accel_curve[5] *= r;
    p->attr->wheel.accel_curve[6] *= r;
    p->attr->wheel.accel_curve[7] *= r;
    p->attr->wheel.accel_curve[8] *= r;
    p->attr->wheel.accel_curve[9] *= r;
    r = vcStatScale(pt->lv1.brake, s);
    p->attr->wheel.brake[0] *= r;
    p->attr->wheel.brake[1] *= r;
    p->attr->wheel.brake[2] *= r;
    p->attr->wheel.brake[3] *= r;
    p->attr->wheel.brake[4] *= r;
    vcMulStatScale(&p->attr->wheel.grip, pt->lv1.grip, s);
    vcMulStatScale(&p->attr->wheel.slide_grip, pt->lv1.slide_grip, s);
    vcMulStatScale(&p->attr->wheel.grip_charge, pt->lv1.grip_charge, s);
    vcMulStatScale(&p->attr->wheel.var_skid_spin_scale, pt->lv1.var_skid_spin_scale, s);
    lv2 = &p->patch.wheel->lv2;
    s = vcGetPatchStatLevel(p, 2);
    p->param.top_speed_ground *= vcStatScale(lv2->top_speed_ground[p->machine_kind], s);
    p->param.top_speed_air *= vcStatScale(lv2->top_speed_air[p->machine_kind], s);
    p->param.rail_speed_scale *= vcStatScale(lv2->rail_speed_scale, s);
    r = vcStatScale(lv2->accel_curve, s);
    p->attr->wheel.accel_curve[0] *= r;
    p->attr->wheel.accel_curve[1] *= r;
    p->attr->wheel.accel_curve[2] *= r;
    p->attr->wheel.accel_curve[3] *= r;
    p->attr->wheel.accel_curve[4] *= r;
    p->attr->wheel.accel_curve[5] *= r;
    p->attr->wheel.accel_curve[6] *= r;
    p->attr->wheel.accel_curve[7] *= r;
    p->attr->wheel.accel_curve[8] *= r;
    p->attr->wheel.accel_curve[9] *= r;
    r = vcStatScale(lv2->brake, s);
    p->attr->wheel.brake[0] *= r;
    p->attr->wheel.brake[1] *= r;
    p->attr->wheel.brake[2] *= r;
    p->attr->wheel.brake[3] *= r;
    p->attr->wheel.brake[4] *= r;
    vcMulStatScale(&p->attr->wheel.grip, lv2->grip, s);
    vcMulStatScale(&p->attr->wheel.slide_grip, lv2->slide_grip, s);
    vcMulStatScale(&p->attr->wheel.grip_charge, lv2->grip_charge, s);
    lv3 = &p->patch.wheel->lv3;
    s = vcGetPatchStatLevel(p, 3);
    p->param.roll_speed *= vcStatScale(lv3->roll_speed, s);
    p->param.roll_amount *= vcStatScale(lv3->roll_amount, s);
    p->param.roll_turn *= vcStatScale(lv3->roll_turn, s);
    p->param.glide_up_speed *= vcStatScale(lv3->glide_up_speed, s);
    p->param.glide_down_speed *= vcStatScale(lv3->glide_down_speed, s);
    vcMulStatScale(&p->attr->wheel.steer_rate_lo, lv3->steer_rate_lo[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.steer_rate_hi, lv3->steer_rate_hi[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.steer_return_lo, lv3->steer_return_lo[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.steer_return_hi, lv3->steer_return_hi[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.turn_scale_lo, lv3->turn_scale_lo[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.turn_scale_hi, lv3->turn_scale_hi[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.turn_scale_charge, lv3->turn_scale_charge[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.turn_scale_slip, lv3->turn_scale_slip[p->machine_kind], s);
    vcMulStatScale(&p->attr->wheel.side_grip, lv3->side_grip, s);
    vcMulStatScale(&p->attr->wheel.side_grip_lean, lv3->side_grip_lean, s);
    vcMulStatScale(&p->attr->wheel.turn_scale_slow, lv3->turn_scale_slow, s);
    vcMulStatScale(&p->attr->wheel.side_grip_charge, lv3->side_grip_charge, s);
    r = vcStatScale(lv3->brake, s);
    p->attr->wheel.brake[0] *= r;
    p->attr->wheel.brake[1] *= r;
    p->attr->wheel.brake[2] *= r;
    p->attr->wheel.brake[3] *= r;
    p->attr->wheel.brake[4] *= r;
    vcMulStatScale(&p->attr->wheel.grip, lv3->grip, s);
    vcMulStatScale(&p->attr->wheel.slide_grip, lv3->slide_grip, s);
    vcMulStatScale(&p->attr->wheel.grip_charge, lv3->grip_charge, s);
    lv4 = &p->patch.wheel->lv4;
    s = vcGetPatchStatLevel(p, 4);
    p->param.charge_full_duration *= vcStatScale(lv4->charge_full_duration, s);
    p->param.charge_cooldown_duration *= vcStatScale(lv4->charge_cooldown_duration, s);
    p->param.charge_rate *= vcStatScale(lv4->charge_rate, s);
    p->param.charge_rate_turning *= vcStatScale(lv4->charge_rate_turning, s);
    r = vcStatScale(lv4->brake, s);
    p->attr->wheel.brake[0] *= r;
    p->attr->wheel.brake[1] *= r;
    p->attr->wheel.brake[2] *= r;
    p->attr->wheel.brake[3] *= r;
    p->attr->wheel.brake[4] *= r;
    vcMulStatScale(&p->attr->wheel.grip, lv4->grip, s);
    vcMulStatScale(&p->attr->wheel.slide_grip, lv4->slide_grip, s);
    vcMulStatScale(&p->attr->wheel.grip_charge, lv4->grip_charge, s);
    lv0 = &p->patch.wheel->lv0;
    s = vcGetPatchStatLevel(p, 0);
    p->param.knockback_decay *= vcStatScale(lv0->knockback_decay, s);
    p->param.damage_brake *= vcStatScale(lv0->damage_brake, s);
    p->param.headon_damage *= vcStatScale(lv0->headon_damage, s);
    p->param.defense *= vcStatScale(lv0->defense, s);
    p->param.top_speed_ground *= vcStatScale(lv0->top_speed_ground, s);
    p->param.slope_speed_up *= vcStatScale(lv0->slope_speed_up, s);
    p->param.slope_speed_down *= vcStatScale(lv0->slope_speed_down, s);
    p->param.ground_grip *= vcStatScale(lv0->ground_grip, s);
    p->param.roll_amount *= vcStatScale(lv0->roll_amount, s);
    p->param.roll_speed *= vcStatScale(lv0->roll_speed, s);
    p->param.roll_turn *= vcStatScale(lv0->roll_turn, s);
    p->param.roll_return_speed *= vcStatScale(lv0->roll_return_speed, s);
    p->param.glide_up_speed *= vcStatScale(lv0->glide_up_speed, s);
    p->param.glide_down_speed *= vcStatScale(lv0->glide_down_speed, s);
    p->param.air_grip *= vcStatScale(lv0->air_grip, s);
    p->param.slope_turn_rate *= vcStatScale(lv0->slope_turn_rate, s);
    p->param.rail_climb_scale *= vcStatScale(lv0->rail_climb_scale, s);
    p->param.rail_descent_scale *= vcStatScale(lv0->rail_descent_scale, s);
    p->param.weight *= vcStatScale(lv0->weight, s);
    p->param.boost_gain_any *= vcStatScale(lv0->boost_gain_any, s);
    r = vcStatScale(lv0->accel_curve, s);
    p->attr->wheel.accel_curve[0] *= r;
    p->attr->wheel.accel_curve[1] *= r;
    p->attr->wheel.accel_curve[2] *= r;
    p->attr->wheel.accel_curve[3] *= r;
    p->attr->wheel.accel_curve[4] *= r;
    p->attr->wheel.accel_curve[5] *= r;
    p->attr->wheel.accel_curve[6] *= r;
    p->attr->wheel.accel_curve[7] *= r;
    p->attr->wheel.accel_curve[8] *= r;
    p->attr->wheel.accel_curve[9] *= r;
    vcMulStatScale(&p->attr->wheel.turn_scale_lo, lv0->turn_scale_lo, s);
    vcMulStatScale(&p->attr->wheel.turn_scale_hi, lv0->turn_scale_hi, s);
    vcMulStatScale(&p->attr->wheel.turn_scale_charge, lv0->turn_scale_charge, s);
    vcMulStatScale(&p->attr->wheel.turn_scale_slip, lv0->turn_scale_slip, s);
    vcMulStatScale(&p->attr->wheel.side_grip, lv0->side_grip, s);
    vcMulStatScale(&p->attr->wheel.side_grip_lean, lv0->side_grip_lean, s);
    vcMulStatScale(&p->attr->wheel.side_grip_charge, lv0->side_grip_charge, s);
    r = vcStatScale(lv0->brake, s);
    p->attr->wheel.brake[0] *= r;
    p->attr->wheel.brake[1] *= r;
    p->attr->wheel.brake[2] *= r;
    p->attr->wheel.brake[3] *= r;
    p->attr->wheel.brake[4] *= r;
    vcMulStatScale(&p->attr->wheel.grip, lv0->grip, s);
    vcMulStatScale(&p->attr->wheel.slide_grip, lv0->slide_grip, s);
    vcMulStatScale(&p->attr->wheel.grip_charge, lv0->grip_charge, s);
    vcMulStatScale(&p->attr->wheel.jump_push_sink, lv0->jump_push_sink, s);
    vcMulStatScale(&p->attr->wheel.probe_dist, lv0->probe_dist, s);
    q = p->attr;
    q->wheel.gravity_scale *= vcStatScale(lv0->gravity_scale, s);
    pt = p->patch.wheel;
    s = vcGetPatchStatLevel(p, 5);
    p->param.weight *= vcStatScale(pt->lv5.weight, s);
    p->param.knockback_decay *= vcStatScale(pt->lv5.knockback_decay, s);
    p->param.damage_brake *= vcStatScale(pt->lv5.damage_brake, s);
    p->param.headon_damage *= vcStatScale(pt->lv5.headon_damage, s);
    p->param.defense *= vcStatScale(pt->lv5.defense, s);
    p->param.slope_speed_up *= vcStatScale(pt->lv5.slope_speed_up, s);
    p->param.slope_speed_down *= vcStatScale(pt->lv5.slope_speed_down, s);
    p->param.ground_grip *= vcStatScale(pt->lv5.ground_grip, s);
    p->param.takeoff_speed *= vcStatScale(pt->lv5.takeoff_speed, s);
    p->param.roll_speed *= vcStatScale(pt->lv5.roll_speed, s);
    p->param.roll_turn *= vcStatScale(pt->lv5.roll_turn, s);
    p->param.glide_up_speed *= vcStatScale(pt->lv5.glide_up_speed, s);
    p->param.glide_down_speed *= vcStatScale(pt->lv5.glide_down_speed, s);
    p->param.land_slope_scale *= vcStatScale(pt->lv5.land_slope_scale, s);
    p->param.drop_speed1 *= vcStatScale(pt->lv5.drop_speed1, s);
    p->param.drop_speed2 *= vcStatScale(pt->lv5.drop_speed2, s);
    p->param.drop_bounce *= vcStatScale(pt->lv5.drop_bounce, s);
    p->param.slope_turn_rate *= vcStatScale(pt->lv5.slope_turn_rate, s);
    p->param.rail_climb_scale *= vcStatScale(pt->lv5.rail_climb_scale, s);
    p->param.rail_descent_scale *= vcStatScale(pt->lv5.rail_descent_scale, s);
    vcMulStatScale(&p->attr->wheel.jump_push_sink, pt->lv5.jump_push_sink, s);
    vcMulStatScale(&p->attr->wheel.probe_dist, pt->lv5.probe_dist, s);
    vcMulStatScale(&p->attr->wheel.gravity_scale, pt->lv5.gravity_scale, s);
    vcMulStatScale(&p->attr->wheel.air_accel, pt->lv5.air_accel, s);
    lv6 = &p->patch.wheel->lv6;
    s = vcGetPatchStatLevel(p, 6);
    p->param.offense *= vcStatScale(lv6->offense, s);
    p->param.headon_scale *= vcStatScale(lv6->headon_scale, s);
    lv7 = &p->patch.wheel->lv7;
    s = vcGetPatchStatLevel(p, 7);
    p->param.weight *= vcStatScale(lv7->weight, s);
    p->param.knockback_decay *= vcStatScale(lv7->knockback_decay, s);
    p->param.damage_brake *= vcStatScale(lv7->damage_brake, s);
    p->param.defense *= vcStatScale(lv7->defense, s);
    if (!p->kirby_body) {
        p->param.hp_max *= vcGetPatchStatScale(p, 8);
    }
    lv5 = &p->patch.wheel->lv5;
    s = vcGetPatchStatLevel(p, 5);
    vcAddStatOffset(&p->param.air_grip, lv5->air_grip, s);
    clampMin(&p->param.air_grip, 0.0f);
}
static void vcAdjustAttributesBike(VcWork* p) {
    vcApplyBikeStatScaling(p);
    p->wheel.spin_max = p->param.top_speed_ground / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius));
    vcWheelSetThrust(p);
}

static void vcWheelFree(VcWork* p) {
    vcAnimSet_Remove(p, &p->wheel.anim_set[0]);
    vcAnimSet_Remove(p, &p->wheel.anim_set[2]);
    vcAnimSet_Remove(p, &p->wheel.anim_set[1]);
    vcAnimSet_Remove(p, &p->wheel.anim_set[3]);
    vcWheelStopRumble(p);
}

static void vcWheelClearSkid(VcWork* p) {
    p->wheel.skid_level = p->slip = 0.0f;
}

static inline void animPauseJoints(VcWork* p) {
    s32 i;
    HSD_JObj* obj;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* e = &p->joints[i];
        if (e->anim_flags.wheel.pause) {
            obj = e->jobj;
            HSD_AObjReqAnim(obj->aobj, p->wheel.pause_anim_frame);
            JObj_Anim(obj);
        }
    }
}

static inline void animLoopJoints(VcWork* p) {
    s32 i;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* e = &p->joints[i];
        if (e->anim_flags.loop) {
            JObj_Anim(e->jobj);
        }
    }
}

static void vcWheelAnimThink(VcWork* p) {
    s32 j;
    if (p->engine_off) {
        if (p->wheel.anim_paused == 0) {
            p->wheel.pause_anim_frame += 1.0f;
            animPauseJoints(p);
            vcAnimSet_ReqAnim(p, &p->wheel.anim_set[3], p->wheel.pause_anim_frame);
            vcAnimSet_Anim(p, &p->wheel.anim_set[3]);
            p->wheel.anim_paused = 1;
        }
    } else if (p->wheel.anim_paused != 0) {
        p->wheel.anim_paused = 0;
        vcWheelStartLoopAnim(p);
        vcWheelStartSpinAnim(p);
    }
    if (!p->engine_off && !p->stopped) {
        p->wheel.anim_frame += 1.0f;
        animLoopJoints(p);
        for (j = 0; j < p->wheel.anim_set[0].n_mobj; j++) {
            if (p->wheel.anim_set[0].mobj[j] != NULL && p->wheel.anim_set[0].mobj_aobj[j] != NULL &&
                (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].mobj_aobj[j] == NULL)) {
                MObj_Anim(p->wheel.anim_set[0].mobj[j]);
            }
        }
        for (j = 0; j < p->wheel.anim_set[0].n_tobj; j++) {
            if (p->wheel.anim_set[0].tobj[j] != NULL && p->wheel.anim_set[0].tobj_aobj[j] != NULL &&
                (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].tobj_aobj[j] == NULL)) {
                HSD_TObjAnim(p->wheel.anim_set[0].tobj[j]);
            }
        }
    }
}

void vcWheelUpdateCamDir(VcWork* p) {
    s32 done = 0;
    Vec3 v;
    if (p->ground_contact) {
        f32 len;
        lbvector_ProjectOntoPlane(&p->ground_normal, &p->forward, &v);
        len = PSVECMag(&v);
        if (len >= 1e-05f) {
            vecScale(&p->cam_front, &v, 1.0f / len);
            lbvector_CrossNormalize(&p->cam_front, &p->side, &p->cam_up);
            done = 1;
        }
    }
    if (done == 0) {
        p->cam_front = p->forward;
        p->cam_up = p->up;
    }
}

static inline void createBoostEffect(VcWork* p, VcWheelDesc* info, s32 k) {
    if (p->wheel.boost_handle[k] == 0) {
        u64 h = 0;
        s32 id = info->particle_bone[k];
        s32 e = info->boost_particle;
        if (id != -1) {
            h = efRequest(p->gobj, e, p->ef_group[0], 0xCD, p->joints[id].jobj);
        }
        p->wheel.boost_handle[k] = h;
    }
}

static void vcWheelStartBoostEffect(VcWork* p) {
    VcWheelDesc* info = p->data->wheel;
    if (!p->engine_off && !p->boost_effect_on) {
        if (info->boost_particle != -1) {
            createBoostEffect(p, info, 0);
            createBoostEffect(p, info, 1);
            createBoostEffect(p, info, 2);
            createBoostEffect(p, info, 3);
        }
        p->boost_effect_on = 1;
    }
}

void vcWheelStopRumble(VcWork* p) {
    if (p->wheel.rumble_on) {
        vcStopRumble(p, 1);
        p->wheel.rumble_on = 0;
    }
}

static inline void setChargeAnimFrame(VcWork* p, f32 frame) {
    s32 i;
    HSD_JObj* obj;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* e = &p->joints[i];
        if (e->anim_flags.wheel.charge) {
            obj = e->jobj;
            HSD_AObjReqAnim(obj->aobj, frame);
            JObj_Anim(obj);
        }
    }
}

static inline void requestJointEffect(VcWork* p, s32 id, s32 idx) {
    if (idx != -1) {
        efRequest(p->gobj, id, p->ef_group[0], 0xCD, p->joints[idx].jobj);
    }
}

static inline s32 countBoostEffects(VcWork* p) {
    s32 n;
    n = efCheckKey(&p->wheel.boost_handle[0]);
    n += efCheckKey(&p->wheel.boost_handle[1]);
    n += efCheckKey(&p->wheel.boost_handle[2]);
    n += efCheckKey(&p->wheel.boost_handle[3]);
    return n;
}

static inline s32 setCamAxesFromGround(VcWork* p) {
    Vec3 v;
    f32 len;
    f32 s;
    s32 done;

    done = 0;
    if (p->ground_contact) {
        lbvector_ProjectOntoPlane(&p->ground_normal, &p->forward, &v);
        len = PSVECMag(&v);
        if (len >= 1e-05f) {
            s = 1.0f / len;
            p->cam_front.x = v.x * s;
            p->cam_front.y = v.y * s;
            p->cam_front.z = v.z * s;
            lbvector_CrossNormalize(&p->cam_front, &p->side, &p->cam_up);
            done = 1;
        }
    }
    return done;
}

static void vcWheelThink(VcWork* p) {
    f32 acc;
    f32 frame;
    s32 flags;
    VcWheelDesc* info;
    VcWheelAttr* q;
    s32 cnt;

    if (setCamAxesFromGround(p) == 0) {
        p->cam_front = p->forward;
        p->cam_up = p->up;
    }
    acc = p->wheel.spin;
    if (p->engine_boost_frames != 0) {
        p->engine_boost_frames -= 1;
        acc += (f32)p->engine_boost_charge * p->sound.wheel->engine_boost_scale;
    }
    p->engine_level = acc;
    if (!p->engine_off) {
        if (p->charging) {
            if (p->wheel.charge_anim_on == 0) {
                vcWheelStartChargeAnim(p);
                p->wheel.charge_anim_on = 1;
            }
            frame = 1.0f;
        } else {
            if (p->wheel.charge_anim_on != 0) {
                vcWheelStopChargeAnim(p);
                p->wheel.charge_anim_on = 0;
            }
            frame = 0.0f;
        }
        setChargeAnimFrame(p, frame);
        vcAnimSet_ReqAnim(p, &p->wheel.anim_set[2], frame);
        vcAnimSet_Anim(p, &p->wheel.anim_set[2]);
    }
    flags = 0;
    info = p->data->wheel;
    if (!p->engine_off && !p->stopped && !p->boost_effect_on) {
        p->wheel.emit_timer += 1;
        if (p->charging) {
            cnt = p->wheel.emit_timer;
            if ((f32)cnt == info->charge_emit_frame1) {
                flags |= 1;
            }
            if ((f32)cnt >= info->charge_emit_frame2) {
                flags |= 2;
                p->wheel.emit_timer = 0;
            }
        } else {
            cnt = p->wheel.emit_timer;
            if ((f32)cnt == info->emit_frame1) {
                flags |= 1;
            }
            if ((f32)cnt >= info->emit_frame2) {
                flags |= 2;
                p->wheel.emit_timer = 0;
            }
        }
        if (info->cruise_particle != -1) {
            if (flags & 1) {
                requestJointEffect(p, info->cruise_particle, info->particle_bone[0]);
                requestJointEffect(p, info->cruise_particle, info->particle_bone[1]);
            }
            if (flags & 2) {
                requestJointEffect(p, info->cruise_particle, info->particle_bone[2]);
                requestJointEffect(p, info->cruise_particle, info->particle_bone[3]);
            }
        }
    }
    if (p->boost_effect_on) {
        if (countBoostEffects(p) == 0) {
            p->boost_effect_on = 0;
        }
    }
    vcUpdateSurfaceEffect(p);
    vcWheelUpdateDashEffect(p);
    vcWheelUpdateDriftEffect(p);
    vcWheelUpdateSkidEffect(p);
    vcWheelUpdateChargeSFX(p);
    vcSetSkidColAnim(p, p->skid_level + p->wheel.skid_level);
    q = &p->attr->wheel;
    if (p->wheel.skid_level >= p->attr->wheel.rumble_skid_level ||
        (p->ground_contact && p->charging && PSVECMag(&p->vel) >= q->rumble_speed)) {
        if (!p->wheel.rumble_on) {
            vcStartRumble(p, 1, 0);
            p->wheel.rumble_on = 1;
        }
    } else if (p->wheel.rumble_on) {
        vcStopRumble(p, 1);
        p->wheel.rumble_on = 0;
    }
    p->rev = 60.0f * (60.0f * p->wheel.spin);
}

static void vcWheelOnGrounded(VcWork* p, s32 b) {
    vcWheelSetGroundThrust(p);
    if (b != 0) {
        vcSetArrowParent(p, 0, 1);
        p->wheel.ground_impact = 0.0f;
    }
}

static void vcWheelOnAirborne(VcWork* p, s32 b) {
    vcWheelSetAirThrust(p);
    if (b != 0) {
        vcSetArrowParent(p, stc_vcDataKind[p->kind]->param->arrow_parent, 1);
    }
}

f32 vcWheelGetTraction(VcWork* p) {
    f32 v = p->ground_traction + p->attr->wheel.traction_bonus;
    if (v > 1.0f) {
        return 1.0f;
    }
    return v;
}

void vcWheelSetGroundThrust(VcWork* p) {
    f32 v = vcWheelGetMaxAccel(p);
    f32 m = p->param.top_speed_ground;
    if (v > m) {
        v = m;
    }
    p->thrust = vcCalcDragCoef(p, m, v);
}

void vcWheelSetAirThrust(VcWork* p) {
    p->thrust = p->attr->wheel.air_accel;
}

void vcWheelSetThrust(VcWork* p) {
    if (p->on_rail) {
        vcSetRailThrust(p);
    } else if (p->ground_or_air == 0) {
        f32 v = vcWheelGetMaxAccel(p);
        f32 m = p->param.top_speed_ground;
        if (v > m) {
            v = m;
        }
        p->thrust = vcCalcDragCoef(p, m, v);
    } else {
        p->thrust = p->attr->wheel.air_accel;
    }
}

/* the wheel kind table's +0x58 hook: vcRestoreWork hands it the VcWorkSave of a machine re-create */
static void vcWheelEnterFromSave(VcWork* p, VcWorkSave* q) {
    switch (q->kind) {
    case 1:
        vcWheelGondola_EnterFromSave(p, q);
        break;
    case 2:
        vcWheelSuperJump_EnterFromSave(p, q);
        break;
    case 3:
        vcWheelCannon_Enter(p);
        break;
    case 4:
        vcStartRailFromSave(p, q);
        break;
    default:
        p->wheel.spin = PSVECMag(&p->vel) /
            (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius));
        vcEnterDefaultState(p);
        vcForceAirborne(p);
        break;
    }
}

f32 vcGetWheelSteer(VcWork* p) {
    return p->wheel.steer;
}

#define JLOOP(name, bit) \
static inline void name(VcWork* p) { \
    s32 i; \
    HSD_JObj* obj; \
    for (i = 0; i < p->data->model->joint_num; i++) { \
        VcJoint* e = &p->joints[i]; \
        if (e->anim_flags.bit) { \
            obj = e->jobj; \
            HSD_AObjReqAnim(obj->aobj, 0.0f); \
            JObj_Anim(obj); \
        } \
    } \
}

JLOOP(loopJ40, loop)
JLOOP(loopJ20, wheel.spin)
JLOOP(loopJ08, wheel.charge)

void vcWheelEngineOff(VcWork* p) {
    s32 i;
    if (!p->engine_off) {
        p->engine_off = 1;
        loopJ40(p);
        for (i = 0; i < p->wheel.anim_set[0].n_mobj; i++) {
            if (p->wheel.anim_set[0].mobj[i] != NULL && p->wheel.anim_set[0].mobj_aobj[i] != NULL &&
                (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].mobj_aobj[i] == NULL)) {
                HSD_AObjReqAnim(p->wheel.anim_set[0].mobj[i]->aobj, 0.0f);
                MObj_Anim(p->wheel.anim_set[0].mobj[i]);
            }
        }
        for (i = 0; i < p->wheel.anim_set[0].n_tobj; i++) {
            if (p->wheel.anim_set[0].tobj[i] != NULL && p->wheel.anim_set[0].tobj_aobj[i] != NULL &&
                (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].tobj_aobj[i] == NULL)) {
                HSD_AObjReqAnim(p->wheel.anim_set[0].tobj[i]->aobj, 0.0f);
                HSD_TObjAnim(p->wheel.anim_set[0].tobj[i]);
            }
        }
        loopJ20(p);
        for (i = 0; i < p->wheel.anim_set[1].n_mobj; i++) {
            if (p->wheel.anim_set[1].mobj[i] != NULL && p->wheel.anim_set[1].mobj_aobj[i] != NULL &&
                (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].mobj_aobj[i] == NULL)) {
                HSD_AObjReqAnim(p->wheel.anim_set[1].mobj[i]->aobj, 0.0f);
                MObj_Anim(p->wheel.anim_set[1].mobj[i]);
            }
        }
        for (i = 0; i < p->wheel.anim_set[1].n_tobj; i++) {
            if (p->wheel.anim_set[1].tobj[i] != NULL && p->wheel.anim_set[1].tobj_aobj[i] != NULL &&
                (p->wheel.charge_anim_on == 0 || p->wheel.anim_set[2].tobj_aobj[i] == NULL)) {
                HSD_AObjReqAnim(p->wheel.anim_set[1].tobj[i]->aobj, 0.0f);
                HSD_TObjAnim(p->wheel.anim_set[1].tobj[i]);
            }
        }
        loopJ08(p);
        vcAnimSet_ReqAnim(p, &p->wheel.anim_set[2], 0.0f);
        vcAnimSet_Anim(p, &p->wheel.anim_set[2]);
        vcWheelStartPauseAnim(p);
    }
}

void vcWheelPushAddCharge(VcWork* p, f32 a) {
    vcAddCharge(p, a);
}

static void vcWheelEnterByState(VcWork* p) {
    if (p->ground_or_air == 0) {
        if (p->rider_gobj == NULL) {
            vcWheelWaitRun_Enter(p);
        } else if (p->charging) {
            vcWheelRunPush_EnterAtStart(p);
        } else {
            vcWheelRun_Enter(p);
        }
    } else {
        if (p->rider_gobj == NULL) {
            vcWheelWaitJump_Enter(p);
        } else if (p->charging) {
            vcWheelJumpPush_EnterFromPush(p);
        } else {
            vcWheelJump_Enter(p);
        }
    }
}

void vcWheelAddSpin(VcWork* p, f32 f) {
    p->wheel.spin += f;
}

f32 vcGetWheelSpinRatio(VcWork* p) {
    f32 a = p->wheel.spin;
    f32 v;
    if (a > 0.0f) {
        v = a / p->wheel.spin_max;
        if (v > 1.0f) {
            return 1.0f;
        }
        return v;
    }
    return 0.0f;
}

f32 vcWheelGetAccel(VcWork* p) {
    return lbvector_LerpFloatTableSample(&p->attr->wheel.accel_curve[0], 0.1f, vcGetWheelSpinRatio(p));
}

f32 vcWheelGetMaxAccel(VcWork* p) {
    return lbvector_LerpFloatTableSample(&p->attr->wheel.accel_curve[0], 0.1f, 1.0f);
}

static inline f32 calcGroundDrag(VcWork* p) {
    f32 v = vcWheelGetMaxAccel(p);
    f32 m = p->param.top_speed_ground;
    if (v > m) {
        v = m;
    }
    return vcCalcDragCoef(p, m, v);
}

static inline f32 calcSpinRatio(VcWork* p, f32 a) {
    f32 v = a / p->wheel.spin_max;
    if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}

static inline f32 distToTurns(VcWork* p, f32 a) {
    return a / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius));
}

static inline f32 sampleAccelCurve(VcWork* p, f32 t) {
    return lbvector_LerpFloatTableSample(&p->attr->wheel.accel_curve[0], 0.1f, t);
}

static f32 vcWheelCalcGroundAccel(VcWork* p, f32 dist) {
    f32 speed;
    f32 r;
    f32 sub;
    speed = calcGroundDrag(p);
    r = sampleAccelCurve(p, calcSpinRatio(p, distToTurns(p, dist)));
    sub = vcCalcDrag(dist, speed);
    return vcWheelCalcGroundThrust(p, r, dist, speed, 0.0f) - sub;
}

static void vcWheelRestoreColAnim(VcWork* p) {
    f32 s = p->skid_level + p->wheel.skid_level;
    if (s) {
        vcApplyColAnim(p, 0x18, 0);
    }
}

void vcWheelAddAccelAndSpin(VcWork* p, f32 a, f32 b) {
    if (!p->charging) {
        p->wheel.spin += b;
    }
    p->fwd_accel_sum += a;
}

void vcWheelAddAccel(VcWork* p, f32 a) {
    vcWheelAddAccelAndSpin(p, a, a / (f32)(3.141592653589793 * (2.0f * p->attr->wheel.wheel_radius)));
}

void vcWheelApplySlopeGravity(VcWork* p) {
    Vec3 v;
    vcGetGravityAccel(p, &v);
    if (vcIsGroundOverhead(p) == 0) {
        lbvector_ProjectOntoPlane(&p->ground_normal, &v, &v);
    }
    p->accel.x += v.x;
    p->accel.y += v.y;
    p->accel.z += v.z;
}

void vcWheelApplyGravity(VcWork* p) {
    Vec3 v;
    f32 s;
    vcGetGravityAccel(p, &v);
    s = p->attr->wheel.gravity_scale;
    p->accel.x = v.x * s + p->accel.x;
    p->accel.y = v.y * s + p->accel.y;
    p->accel.z = v.z * s + p->accel.z;
}

void vcWheelApplyGroundFriction(VcWork* p) {
    vcApplyBrake(p, p->ground_friction * p->attr->wheel.ground_friction_scale);
}

VcStateRow vcWheel_StateTable[36] = {
    { VCMOTION_WAIT, 0, { vcWheelWaitStop_Anim, vcWheelWaitStop_Input, vcWheelWaitStop_Phys, vcWheelWaitStop_Coll } },
    { VCMOTION_WAIT, 0, { vcWheelWaitRun_Anim, vcWheelWaitRun_Input, vcWheelWaitRun_Phys, vcWheelWaitRun_Coll } },
    { VCMOTION_WAIT, 0, { vcWheelWaitJump_Anim, vcWheelWaitJump_Input, vcWheelWaitJump_Phys, vcWheelWaitJump_Coll } },
    { -1, 0, { vcWheelAdhere_Anim, vcWheelAdhere_Input, vcWheelAdhere_Phys, vcWheelAdhere_Coll } },
    { -1, 0, { vcWheelReady_Anim, vcWheelReady_Input, vcWheelReady_Phys, vcWheelReady_Coll } },
    { VCWHEELMOTION_RUNPUSHSTART, 0x1024, { vcWheelReadyPushStart_Anim, vcWheelReadyPushStart_Input, vcWheelReadyPushStart_Phys, vcWheelReadyPushStart_Coll } },
    { VCWHEELMOTION_RUNPUSH, 0x1024, { vcWheelReadyPush_Anim, vcWheelReadyPush_Input, vcWheelReadyPush_Phys, vcWheelReadyPush_Coll } },
    { VCWHEELMOTION_RUNPUSHEND, 0x1024, { vcWheelReadyPushEnd_Anim, vcWheelReadyPushEnd_Input, vcWheelReadyPushEnd_Phys, vcWheelReadyPushEnd_Coll } },
    { -1, 0x24, { vcWheelRun_Anim, vcWheelRun_Input, vcWheelRun_Phys, vcWheelRun_Coll } },
    { VCWHEELMOTION_RUNPUSHSTART, 0x1024, { vcWheelRunPushStart_Anim, vcWheelRunPushStart_Input, vcWheelRunPushStart_Phys, vcWheelRunPushStart_Coll } },
    { VCWHEELMOTION_RUNPUSH, 0x1024, { vcWheelRunPush_Anim, vcWheelRunPush_Input, vcWheelRunPush_Phys, vcWheelRunPush_Coll } },
    { VCMOTION_RUNPUSHFORWARD, 0x1024, { vcWheelRunPushForward_Anim, vcWheelRunPushForward_Input, vcWheelRunPushForward_Phys, vcWheelRunPushForward_Coll } },
    { VCWHEELMOTION_RUNPUSHEND, 0x24, { vcWheelRunPushEnd_Anim, vcWheelRunPushEnd_Input, vcWheelRunPushEnd_Phys, vcWheelRunPushEnd_Coll } },
    { -1, 0x25, { vcWheelJump_Anim, vcWheelJump_Input, vcWheelJump_Phys, vcWheelJump_Coll } },
    { -1, 0x25, { vcWheelJumpPush_Anim, vcWheelJumpPush_Input, vcWheelJumpPush_Phys, vcWheelJumpPush_Coll } },
    { -1, 0x24, { vcWheelLanding_Anim, vcWheelLanding_Input, vcWheelLanding_Phys, vcWheelLanding_Coll } },
    { VCMOTION_DROP1, 0x24, { vcWheelDrop_Anim, vcWheelDrop_Input, vcWheelDrop_Phys, vcWheelDrop_Coll } },
    { -1, 0x25, { vcWheelSuperJump_Anim, vcWheelSuperJump_Input, vcWheelSuperJump_Phys, vcWheelSuperJump_Coll } },
    { -1, 0x2024, { vcWheelRailRun_Anim, vcWheelRailRun_Input, vcWheelRailRun_Phys, vcWheelRailRun_Coll } },
    { VCWHEELMOTION_RUNPUSHSTART, 0x3024, { vcWheelRailRunPushStart_Anim, vcWheelRailRunPushStart_Input, vcWheelRailRunPushStart_Phys, vcWheelRailRunPushStart_Coll } },
    { VCWHEELMOTION_RUNPUSH, 0x3024, { vcWheelRailRunPush_Anim, vcWheelRailRunPush_Input, vcWheelRailRunPush_Phys, vcWheelRailRunPush_Coll } },
    { VCWHEELMOTION_RUNPUSHEND, 0x2024, { vcWheelRailRunPushEnd_Anim, vcWheelRailRunPushEnd_Input, vcWheelRailRunPushEnd_Phys, vcWheelRailRunPushEnd_Coll } },
    { VCMOTION_RAILCHANGE, 0x2024, { vcWheelRailChange_Anim, vcWheelRailChange_Input, vcWheelRailChange_Phys, vcWheelRailChange_Coll } },
    { -1, 0x26, { vcWheelGondola_Anim, vcWheelGondola_Input, vcWheelGondola_Phys, vcWheelGondola_Coll } },
    { -1, 0x27, { vcWheelCannon_Anim, vcWheelCannon_Input, vcWheelCannon_Phys, vcWheelCannon_Coll } },
    { VCMOTION_FALLDEATH, 0, { vcWheelFallDeath_Anim, vcWheelFallDeath_Input, vcWheelFallDeath_Phys, vcWheelFallDeath_Coll } },
    { VCMOTION_REBIRTH, 0, { vcWheelRebirth_Anim, vcWheelRebirth_Input, vcWheelRebirth_Phys, vcWheelRebirth_Coll } },
    { VCMOTION_BREAKDOWN, 0x24, { vcWheelBreakDown_Anim, vcWheelBreakDown_Input, vcWheelBreakDown_Phys, vcWheelBreakDown_Coll } },
};

VcArchive var_vcWheelFiles[7] = {
    { "VcWheelNormal.dat", "vcDataWheelNormal" },
    { "VcWheelKirby.dat", "vcDataWheelKirby" },
    { "VcWheelWheelie.dat", "vcDataWheelWheelie" },
    { "VcWheelRex.dat", "vcDataWheelRex" },
    { "VcWheelScooter.dat", "vcDataWheelScooter" },
    { "VcWheelDedede.dat", "vcDataWheelDedede" },
    { "VcWheelVsDedede.dat", "vcDataWheelVsDedede" },
};

VcKindFuncs vcWheel_KindDesc = {
    vcWheel_StateTable,
    NULL,
    NULL,
    vcWheelInitAnims,
    vcWheelInit,
    vcWheelClearSpinSteer,
    NULL,
    vcCopyCommonAttributesBike,
    vcAdjustAttributesBike,
    vcWheelFree,
    NULL,
    vcWheelClearSkid,
    vcWheelAnimThink,
    NULL,
    vcWheelThink,
    vcWheelOnGrounded,
    vcWheelOnAirborne,
    vcWheelWait_Enter,
    vcWheelReady_Enter,
    vcWheelRaceStart,
    vcWheelRun_Enter,
    vcWheelEnterByState,
    vcWheelEnterFromSave,
    vcWheelSuperJump_Enter,
    vcWheelEnterRail,
    vcWheelGondola_Enter,
    vcWheelCannon_Enter,
    vcWheelFallDeath_Enter,
    vcWheelRebirth_Enter,
    vcWheelBreakDown_Enter,
    vcWheelAdhere_Enter,
    vcWheelDrop_Enter,
    NULL,
    vcWheelRestoreColAnim,
    vcWheelStartBoostEffect,
    vcWheelCalcGroundAccel,
    NULL,
    NULL,
};
