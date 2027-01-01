#include "types.h"
#include "game/machine.h"
#include "sysdolphin/baselib/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/vcwork.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/lbairride.h"

void vcStarTurboInit(VcWork* p)
{
    HSD_JObj* a = p->joints[8].jobj;
    HSD_JObj* b = p->joints[11].jobj;
    f32 z;
    HSD_JObjGetTranslation(a, &p->star.base_pos);
    HSD_JObjGetTranslation(b, &p->star.second_base_pos);
    z = 0.0f;
    p->star.prev_pos[0].x = p->star.prev_pos[0].y = p->star.prev_pos[0].z = z;
    p->star.prev_pos[1].x = p->star.prev_pos[1].y = p->star.prev_pos[1].z = z;
    p->star.turbo_prev_rot.x = p->star.turbo_prev_rot.y = p->star.turbo_prev_rot.z = p->star.turbo_prev_rot.w = z;
    p->star.offset[0].x = p->star.offset[0].y = p->star.offset[0].z = z;
    p->star.offset[1].x = p->star.offset[1].y = p->star.offset[1].z = z;
    p->star.var_joint_angle = z;
}

static void vcStarTurboCalcPartOffset(VcWork* p, Vec3* base, Vec3* v, Vec3* out)
{
    f32 a;
    f32 b;
    f32 cur;
    f32 rate = 0.05f;

    a = 100.0f * -vcGetForwardAccel(p);
    b = 100.0f * -vcGetForwardAccel(p);
    if (b > 0.5f) {
        b = 0.5f;
    } else if (b < -0.5f) {
        b = -0.5f;
    }
    b *= 1.4f;
    if (a > 0.5f) {
        a = 0.5f;
    }
    a *= 0.05f;
    if (b != v->z) {
        v->z += a;
    }
    if (b > 0.0f) {
        if (b < v->z) {
            v->z = b;
        }
        if (-b > v->z) {
            v->z = -b;
        }
    } else {
        if (b > v->z) {
            v->z = b;
        }
        if (-b < v->z) {
            v->z = -b;
        }
    }
    a = 1.5f * (out->x - base->x);
    b = 3.0f * (out->y - base->y);
    if (a > 0.6f) {
        a = 0.6f;
    } else if (a < -0.6f) {
        a = -0.6f;
    }
    if (b > 0.4f) {
        b = 0.4f;
    } else if (b < -0.4f) {
        b = -0.4f;
    }
    cur = v->x;
    if (cur > a) {
        v->x = cur - 0.05f;
        if (v->x < a) {
            v->x = a;
        }
    } else if (cur < a) {
        v->x = cur + rate;
        if (v->x > a) {
            v->x = a;
        }
    }
    cur = v->y;
    if (cur > b) {
        v->y = cur - 0.05f;
        if (v->y < b) {
            v->y = b;
        }
    } else if (cur < b) {
        v->y = cur + rate;
        if (v->y > b) {
            v->y = b;
        }
    }
    out->x = base->x + v->x;
    out->y = base->y + v->y;
    out->z = base->z + v->z;
}

void HSD_MtxGetRotation(f32 (*m)[4], Quaternion* out);
void HSD_MtxGetScale(f32 (*m)[4], Vec3* out);
void HSD_MtxGetTranslate(f32 (*mat)[4], Vec3* out);
void HSD_MtxSRT(f32 (*m)[4], Vec3* vec1, Quaternion* vec2, Vec3* vec3, Vec3* ps);

void vcStarTurboThink(VcWork* p)
{
    Mtx m;
    Vec3 v1;
    Vec3 v2;
    Vec3 scale;
    Vec3 trans;
    Quaternion rot;
    HSD_JObj* jobj;
    f32 len;
    f32 tgt;
    f32 d;
    f32 ad;
    f32 step;
    f32 cur;

    if (p->is_demo) {
        return;
    }
    jobj = p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj;
    HSD_MtxGetRotation(HSD_JObjGetMtxPtr(jobj), &rot);
    len = PSVECMag(&p->star.prev_pos[0]);
    if (len) {
        HSD_MtxGetScale(HSD_JObjGetMtxPtr(jobj), &scale);
        HSD_MtxGetTranslate(HSD_JObjGetMtxPtr(jobj), &trans);
        HSD_MtxSRT(m, &scale, &p->star.turbo_prev_rot, &trans, NULL);
        PSMTXInverse(m, m);
        PSMTXMultVec(m, &p->star.prev_pos[0], &v1);
        PSMTXMultVec(m, &p->star.prev_pos[1], &v2);
        vcStarTurboCalcPartOffset(p, &p->star.base_pos, &p->star.offset[0], &v1);
        vcStarTurboCalcPartOffset(p, &p->star.second_base_pos, &p->star.offset[1], &v2);
        tgt = 45.0f * p->nml_stickY;
        cur = p->star.var_joint_angle;
        d = tgt - cur;
        ad = (d < 0.0f) ? -d : d;
        step = ad > 1.0f ? (tgt > cur ? 1.0f : -1.0f) : d;
        p->star.var_joint_angle += step;
    } else {
        v1.x = p->star.base_pos.x;
        v1.y = p->star.base_pos.y;
        v1.z = p->star.base_pos.z;
        v2.x = p->star.second_base_pos.x;
        v2.y = p->star.second_base_pos.y;
        v2.z = p->star.second_base_pos.z;
    }
    HSD_JObjSetTranslate(p->joints[8].jobj, &v1);
    HSD_JObjSetTranslate(p->joints[11].jobj, &v2);
    HSD_JObjSetRotationY(p->joints[8].jobj, 0.017453292f * p->star.var_joint_angle);
    HSD_JObjSetRotationY(p->joints[11].jobj, 0.017453292f * p->star.var_joint_angle);
    JObj_GetWorldPosition(jobj, &p->star.base_pos, &p->star.prev_pos[0]);
    JObj_GetWorldPosition(jobj, &p->star.second_base_pos, &p->star.prev_pos[1]);
    p->star.turbo_prev_rot.x = rot.x;
    p->star.turbo_prev_rot.y = rot.y;
    p->star.turbo_prev_rot.z = rot.z;
    p->star.turbo_prev_rot.w = rot.w;
}
