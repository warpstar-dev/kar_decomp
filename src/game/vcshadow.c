#include "types.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/simpleshadow.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "msl/trig_inline.h"
#include "msl/math_inline.h"

void vcCreateShadow(VcWork* p) {
    p->shadow_gobj = SimpleShadow_CreateGObj(p->data->model->var_shadow_joint);
    SimpleShadow_SetRenderDisable(p->shadow_gobj);
    p->shadow_active = 0;
}

s32 vcUpdateShadowActive(VcWork* p) {
    if (p->no_shadow || p->draw_switch.no_shadow) {
        p->shadow_active = 0;
        return 0;
    }
    p->shadow_active = 1;
    return 1;
}

void vcUpdateSimpleShadowRender(VcWork* p) {
    if (p->shadow_active && p->in_view) {
        SimpleShadow_SetRenderEnable(p->shadow_gobj);
    } else {
        SimpleShadow_SetRenderDisable(p->shadow_gobj);
    }
}

static inline f32 __ir6(f32 v) { return v; }

void vcUpdateShadowSizeAndVis(VcWork* p) {
    Vec3 v98;
    Vec3 v8c;
    Vec3 v80;
    Vec3 v74;
    Vec3 v68;
    Vec3 v5c;
    Vec3 v50;
    Vec3 v44;
    Vec3 v38;
    Vec3 v2c;
    Vec3 v20;
    Vec3 v14;
    Vec3 v8;
    f32 r;
    f32 t;
    f32 len;
    f32 ang;
    f32 k;
    s32 h;
    s32 hit;

    if (vcUpdateShadowActive(p) == 0) {
        return;
    }
    if (p->wait_stop) {
        return;
    }
    JObj_GetPositionOrientation(p->joints[stc_vcDataKind[p->kind]->param->shadow_joint].jobj, &v80, &v68, &v5c);
    r = vcGetEnvSphereRadius(p);
    hit = 0;
    if (p->on_rail) {
        f32 s;
        hit = 1;
        v50.x = -p->mv.rail.normal.x;
        v50.y = -p->mv.rail.normal.y;
        v50.z = -p->mv.rail.normal.z;
        s = 5.0f + r;
        v74.x = v50.x * s + v80.x;
        v74.y = v50.y * s + v80.y;
        v74.z = v50.z * s + v80.z;
        v44 = p->mv.rail.normal;
    } else {
        {
            f32 nr = __ir6(-r);
            v38.x = p->gravity_dir.x * nr + v80.x;
            v38.y = p->gravity_dir.y * nr + v80.y;
            v38.z = p->gravity_dir.z * nr + v80.z;
        }
        {
            f32 down = 20.0f;
            v98.x = p->gravity_dir.x * down + v80.x;
            v98.y = p->gravity_dir.y * down + v80.y;
            v98.z = p->gravity_dir.z * down + v80.z;
        }
        h = grCastSphereGround(&v38, &v98, &v8c, &v74, r);
        if (grIsFaceIdInvalid(h) == 0) {
            v50 = p->gravity_dir;
            hit = 1;
            grGetFaceNormal(h, &v44);
        }
    }
    if (hit) {
        ang = lbvector_AngleBetweenUnit(&v50, &v44) - 1.5707963267948966;
        if (ang > 0.0f) {
            len = p->param.shadow_size;
            if (ang > 85.0f) {
                k = 1.0f;
            } else {
                t = tan(ang);
                k = __ir6(len / vcSin(ang)); k += len / t; k = 1.0f + k;
                if (k > (10.0f)) {
                    k = 10.0f;
                }
            }
            v8c.x = v50.x * k + v74.x;
            v8c.y = v50.y * k + v74.y;
            v8c.z = v50.z * k + v74.z;
            v2c.x = v50.x * -r + v80.x;
            v2c.y = v50.y * -r + v80.y;
            v2c.z = v50.z * -r + v80.z;
            lbvector_ProjectOntoPlane(&v50, &v68, &v14);
            {
                f32 m = PSVECMag(&v14);
                if (m < 0.00001f) {
                    lbvector_GetNonParallel(&v50, &v14);
                } else {
                    f32 q = 1.0f / m;
                    v14.x *= q;
                    v14.y *= q;
                    v14.z *= q;
                }
            }
            if (p->data->model->var_shadow_joint != NULL) {
                f32 d;
                f32 e;
                f32 zero = 0.0f;
                v20.x = v20.y = v20.z = p->model_scale * p->param.model_scale;
                lbvector_CrossNormalize(&v14, &v50, &v8);
                d = fabs(v14.x * v68.x + v14.y * v68.y + v14.z * v68.z);
                if (d < p->param.shadow_min_scale_z) {
                    d = p->param.shadow_min_scale_z;
                }
                v20.z = v20.z * d;
                e = fabs(v8.x * v5c.x + v8.y * v5c.y + v8.z * v5c.z);
                if (p->param.var_shadow_tilt_scale != zero) {
                    e = (1.0f - e) * p->param.var_shadow_tilt_scale + 1.0f;
                }
                if (e < p->param.shadow_min_scale_x) {
                    e = p->param.shadow_min_scale_x;
                }
                v20.x = v20.x * e;
            } else {
                v20.x = v20.y = v20.z = len;
            }
            SimpleShadow_SetUp(p->shadow_gobj, &v14);
            SimpleShadow_SetEndpoints(p->shadow_gobj, &v2c, &v8c);
            SimpleShadow_SetExtents(p->shadow_gobj, &v20);
            return;
        }
    }
    p->shadow_active = 0;
}

f32 vcSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
