#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/lbairride.h"
#include "game/vcwork.h"
#include "sysdolphin/baselib/hsdproto.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/quatlib.h"
#include "sysdolphin/baselib/mtx.h"
#include "game/vecinline.h"
#include "game/machine.h"

void vcStarWagonInit(VcWork* p)
{
    HSD_JObj* d = p->joints[9].jobj;
    HSD_JObjGetTranslation(d, &p->star.base_pos);
    p->star.prev_base_pos.x = p->star.prev_base_pos.y = p->star.prev_base_pos.z = 0.0f;
    p->star.last_rot.x = p->star.last_rot.y = p->star.last_rot.z = 0.0f;
    p->star.last_rot.w = 1.0f;
    p->star.joint_rot[0].x = p->star.joint_rot[0].y = p->star.joint_rot[0].z = 0.0f;
    p->star.joint_rot[0].w = 1.0f;
    p->star.joint_rot[1].x = p->star.joint_rot[1].y = p->star.joint_rot[1].z = 0.0f;
    p->star.joint_rot[1].w = 1.0f;
}

/* a plain static: its 0.25f is pooled ahead of vcStarWagonSwingJoints's 1e-5f; the linker drops the out-of-line copy */
static void approach(f32* x, f32* t)
{
    if (*x < *t) {
        *x += 0.25f;
        if (*x > *t) {
            *x = *t;
        }
    } else {
        *x = *x - 0.25f;
        if (*x < *t) {
            *x = *t;
        }
    }
}

static inline f32 mulk(f32 a, f32 k)
{
    return a * k;
}

static void vcStarWagonSwingJoints(VcWork* o, Vec3* v)
{
    Vec3 n;
    Vec3 axis;
    Quaternion q;
    Quaternion t1;
    Quaternion t2;
    f32 ang;

    lbvector_NormalizeWithAxisFallback(v, v);
    lbvector_NormalizeWithAxisFallback(&o->star.base_pos, &n);
    axis = vecCross(&n, v);
    if (PSVECMag(&axis) > 1e-5f) {
        ang = lbvector_AngleBetweenUnit(v, &n);
        ang *= 2.0f;
        QuatSetUp(&axis, &q, ang);
    } else {
        q.x = q.y = q.z = 0.0f;
        q.w = 1.0f;
    }
    t1.x = mulk(o->star.joint_rot[0].x, 0.5f);
    t1.y = mulk(o->star.joint_rot[0].y, 0.5f);
    t1.z = mulk(o->star.joint_rot[0].z, 0.5f);
    t2.x = mulk(o->star.joint_rot[1].x, 0.5f);
    t2.y = mulk(o->star.joint_rot[1].y, 0.5f);
    t2.z = mulk(o->star.joint_rot[1].z, 0.5f);
    HSD_JObjSetRotation(o->joints[9].jobj, &t1);
    HSD_JObjSetRotation(o->joints[14].jobj, &t2);
    approach(&o->star.joint_rot[0].x, &q.x);
    approach(&o->star.joint_rot[0].y, &q.y);
    approach(&o->star.joint_rot[0].z, &q.z);
    o->star.joint_rot[0].w = q.w;
    approach(&o->star.joint_rot[1].x, &q.x);
    approach(&o->star.joint_rot[1].y, &q.y);
    approach(&o->star.joint_rot[1].z, &q.z);
    o->star.joint_rot[1].w = q.w;
    if (o->star.joint_rot[0].x > 0.0f) {
        o->star.joint_rot[0].x = 0.0f;
    }
    if (o->star.joint_rot[1].x < 0.0f) {
        o->star.joint_rot[1].x = 0.0f;
    }
    HSD_JObjSetRotation(o->joints[8].jobj, &o->star.joint_rot[0]);
    HSD_JObjSetRotation(o->joints[13].jobj, &o->star.joint_rot[1]);
}

void HSD_MtxGetRotation(f32 (*m)[4], Quaternion* out);
void HSD_MtxSRT(f32 (*m)[4], Vec3* vec1, Quaternion* vec2, Vec3* vec3, Vec3* ps);

void vcStarWagonThink(VcWork* p)
{
    Mtx m;
    Vec3 v;
    Vec3 scale;
    Vec3 trans;
    Quaternion rot;
    HSD_JObj* jobj;

    if (p->is_demo) {
        return;
    }
    jobj = p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj;
    HSD_MtxGetRotation(HSD_JObjGetMtxPtr(jobj), &rot);
    if (PSVECMag(&p->star.prev_base_pos)) {
        HSD_MtxGetScale(HSD_JObjGetMtxPtr(jobj), &scale);
        HSD_MtxGetTranslate(HSD_JObjGetMtxPtr(jobj), &trans);
        HSD_MtxSRT(m, &scale, &p->star.last_rot, &trans, NULL);
        PSMTXInverse(m, m);
        PSMTXMultVec(m, &p->star.prev_base_pos, &v);
    } else {
        v.x = p->star.base_pos.x;
        v.y = p->star.base_pos.y;
        v.z = p->star.base_pos.z;
    }
    vcStarWagonSwingJoints(p, &v);
    JObj_GetWorldPosition((HSD_JObj*)jobj, &p->star.base_pos, &p->star.prev_base_pos);
    p->star.last_rot.x = rot.x;
    p->star.last_rot.y = rot.y;
    p->star.last_rot.z = rot.z;
    p->star.last_rot.w = rot.w;
}
