#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/lbairride.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/mtx.h"

void vcStarHydraInit(VcWork* p)
{
    HSD_JObj* j0 = p->joints[8].jobj;
    HSD_JObj* j1 = p->joints[11].jobj;
    HSD_JObjGetTranslation(j0, &p->star.base_pos);
    HSD_JObjGetTranslation(j1, &p->star.second_base_pos);
    p->star.offset[1].x = p->star.offset[1].y = p->star.offset[1].z = p->star.offset[0].x = p->star.offset[0].y = p->star.offset[0].z =
        p->star.prev_rot.x = p->star.prev_rot.y = p->star.prev_rot.z = p->star.prev_rot.w =
        p->star.prev_pos[1].x = p->star.prev_pos[1].y = p->star.prev_pos[1].z =
        p->star.prev_pos[0].x = p->star.prev_pos[0].y = p->star.prev_pos[0].z = 0.0f;
}

static inline void follow(Vec3* base, Vec3* v, Vec3* out)
{
    f32 dx;
    f32 dy;
    dx = 3.0f * (out->x - base->x);
    dy = 2.0f * (out->y - base->y);
    if (dx > 0.5f) {
        dx = 0.5f;
    } else if (dx < -0.5f) {
        dx = -0.5f;
    }
    if (dy > 1.5f) {
        dy = 1.5f;
    } else if (dy < -1.5f) {
        dy = -1.5f;
    }
    if (v->x > dx) {
        v->x -= 0.05f;
        if (v->x < dx) {
            v->x = dx;
        }
    } else if (v->x < dx) {
        v->x += 0.05f;
        if (v->x > dx) {
            v->x = dx;
        }
    }
    if (v->y > dy) {
        v->y -= 0.15f;
        if (v->y < dy) {
            v->y = dy;
        }
    } else if (v->y < dy) {
        v->y += 0.15f;
        if (v->y > dy) {
            v->y = dy;
        }
    }
}

static void vcStarHydraCalcPartOffset(VcWork* p, Vec3* base, Vec3* v, Vec3* out)
{
    f32 a;
    f32 b;

    f32 accel;
    accel = -vcGetForwardAccel(p);
    a = 100.0f * accel;
    b = 100.0f * -vcGetForwardAccel(p);
    if (b > 0.0f) {
        if (b > 0.5f) {
            b = 0.5f;
        }
        b *= 0.1f;
    } else {
        if (b < -0.5f) {
            b = -0.5f;
        }
        b *= 1.2f;
    }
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
    follow(base, v, out);
    out->x = base->x + v->x;
    out->y = base->y + v->y;
    out->z = base->z + v->z;
}

void HSD_MtxGetRotation(f32 (*m)[4], Quaternion* out);
void HSD_MtxSRT(f32 (*m)[4], Vec3* vec1, Quaternion* vec2, Vec3* vec3, Vec3* ps);

void vcStarHydraThink(VcWork* p)
{
    Mtx m;
    Vec3 v1;
    Vec3 v2;
    Vec3 scale;
    Vec3 trans;
    Quaternion rot;
    HSD_JObj* jobj;

    if (p->is_demo) {
        return;
    }
    jobj = p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj;
    HSD_MtxGetRotation(HSD_JObjGetMtxPtr(jobj), &rot);
    if (PSVECMag(&p->star.prev_pos[0])) {
        HSD_MtxGetScale(HSD_JObjGetMtxPtr(jobj), &scale);
        HSD_MtxGetTranslate(HSD_JObjGetMtxPtr(jobj), &trans);
        HSD_MtxSRT(m, &scale, &p->star.prev_rot, &trans, NULL);
        PSMTXInverse(m, m);
        PSMTXMultVec(m, &p->star.prev_pos[0], &v1);
        PSMTXMultVec(m, &p->star.prev_pos[1], &v2);
        vcStarHydraCalcPartOffset(p, &p->star.base_pos, &p->star.offset[0], &v1);
        vcStarHydraCalcPartOffset(p, &p->star.second_base_pos, &p->star.offset[1], &v2);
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
    JObj_GetWorldPosition(jobj, &p->star.base_pos, &p->star.prev_pos[0]);
    JObj_GetWorldPosition(jobj, &p->star.second_base_pos, &p->star.prev_pos[1]);
    p->star.prev_rot.x = rot.x;
    p->star.prev_rot.y = rot.y;
    p->star.prev_rot.z = rot.z;
    p->star.prev_rot.w = rot.w;
}
