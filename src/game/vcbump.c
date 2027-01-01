#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/vcwork.h"
#include "game/lbairride.h"
#include "game/vcdata.h"
#include "game/grlib.h"
#include "game/machine.h"

/* the machine's bump and skid joints; vcUpdateBump inlines vcUpdateBumpHeight / vcSetBumpOffset */

void vcCreateBumpSkidJObjs(VcWork* p) {
    p->bump_jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    p->bump_scale = 1.0f;
    p->skid_jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
}

void vcRemoveBumpSkidJObjs(VcWork* p) {
    HSD_JObjRemove(p->bump_jobj);
    HSD_JObjRemove(p->skid_jobj);
}

void vcResetBump(VcWork* p) {
    p->bump_dist = 0.0f;
    p->bump_interval = 0;
}

static inline void pick(VcWork* p, s32 kind, f32 len) {
    VcAnimPick* e;
    s32 r;
    s32 i;
    s32 sum;
    f32 spd;

    if (len > 0.00001f) {
        spd = len / stc_vcCommonParam->bump_ref_speed;
        HSD_Randi(100);
        e = &stc_vcDataCommon->anims->picks[grGetMaterialBumpRow(kind)];
        r = HSD_Randi(100);
        for (i = sum = 0; i < 10; i++) {
            sum += e->w[i];
            if (r < sum) {
                break;
            }
        }
        p->bump_interval = e->bump_interval;
        HSD_JObjRemoveAnim(p->bump_jobj);
        lbCopyJointSRT(p->bump_jobj, lbGetDummyJoint());
        if (i != 9) {
            HSD_JObjAddAnim(p->bump_jobj, stc_vcDataCommon->anims->anim[i], NULL, NULL);
            HSD_JObjReqAnimByFlags(p->bump_jobj, 1, 0.0f);
            HSD_AObjSetRate(p->bump_jobj->aobj, e->anim_rate);
            p->bump_scale = spd * e->bump_scale;
        }
        p->bump_dist = 0.0f;
    }
}

void vcRequestBumpAnim(VcWork* p, s32 kind) {
    if (kind == 0x1D) {
        if (JObj_IsAObjPlaying(p->bump_jobj) == 0) {
            pick(p, kind, stc_vcCommonParam->bump_ref_speed);
        }
    } else if (p->bump_dist >= (f32)p->bump_interval) {
        pick(p, kind, PSVECMag(&p->move_delta));
    }
}

void vcRequestGroundBump(VcWork* p) {
    if (p->ground_contact) {
        vcRequestBumpAnim(p, p->ground_material);
    }
}

void vcSetBumpOffset(VcWork* p, f32 s, Vec3* v) {
    if (!s) {
        return;
    }
    p->bump_offset.x = v->x * s;
    p->bump_offset.y = v->y * s;
    p->bump_offset.z = v->z * s;
}

void vcUpdateBumpHeight(VcWork* p, f32 scale, f32 max) {
    Vec3 v;
    f32 d;
    f32 m;
    if (JObj_IsAObjPlaying(p->bump_jobj) != 0) {
        HSD_JObjAnimAll(p->bump_jobj);
    } else {
        p->bump_dist += PSVECMag(&p->move_delta);
    }
    HSD_JObjGetTranslation(p->bump_jobj, &v);
    m = scale * (p->bump_scale * v.y);
    if (p->rough_ratio) {
        m *= p->rough_ratio * p->param.bump_rough_scale;
    }
    d = m - p->bump_height;
    if (d > max) {
        d = max;
    } else if (d < -max) {
        d = -max;
    }
    p->bump_height += d;
}

void vcUpdateBump(VcWork* p) {
    vcUpdateBumpHeight(p, p->param.bump_amplitude, p->param.bump_step);
    vcSetBumpOffset(p, p->bump_height, &p->ground_normal);
}

void vcClearBumpOffset(VcWork* p) {
    p->bump_offset.x = p->bump_offset.y = p->bump_offset.z = p->bump_height = 0.0f;
}

void vcUpdateSkidAnim(VcWork* p) {
    s32 idx;
    Vec3 v;
    u8* t;
    f32 sc;
    if (p->skid_level && JObj_IsAObjPlaying(p->skid_jobj) == 0) {
        if (p->side.x * p->move_delta.x + p->side.y * p->move_delta.y + p->side.z * p->move_delta.z > 0.0f) {
            idx = 0;
        } else {
            idx = 1;
        }
        HSD_JObjRemoveAnim(p->skid_jobj);
        lbCopyJointSRT(p->skid_jobj, lbGetDummyJoint());
        HSD_JObjAddAnim(p->skid_jobj, stc_vcDataCommon->anims->skid_anim[idx], NULL, NULL);
        HSD_JObjReqAnimByFlags(p->skid_jobj, 1, 0.0f);
        HSD_AObjSetRate((p->skid_jobj)->aobj, 1.0f);
    }
    if (JObj_IsAObjPlaying(p->skid_jobj) != 0) {
        HSD_JObjAnimAll(p->skid_jobj);
    }
    if (p->skid_level) {
        HSD_JObjGetTranslation(p->skid_jobj, &v);
        sc = p->skid_level;
        p->skid_offset.x = v.x * sc;
        p->skid_offset.y = v.y * sc;
        p->skid_offset.z = v.z * sc;
    } else {
        p->skid_offset.x = p->skid_offset.y = p->skid_offset.z = 0.0f;
    }
}

void vcClearSkidOffset(VcWork* p) {
    p->skid_offset.x = p->skid_offset.y = p->skid_offset.z = 0.0f;
}
