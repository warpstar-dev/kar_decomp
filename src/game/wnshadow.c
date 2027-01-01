#include "types.h"
#include "game/wnlib.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/simpleshadow.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "msl/math.h"
#include "game/grlib.h"
#include "game/mpcoll.h"
#include "msl/trig_inline.h"
#include "game/mplib.h"

#define QUARTER_PI 0.7853981633974483

void wnCreateSimpleShadowGObj(WnWork* p) {
    p->shadow_gobj = SimpleShadow_CreateGObj(0);
    SimpleShadow_SetRenderDisable(p->shadow_gobj);
    p->shadow_active = 0;
}

void wnSetNoShadow(WnWork* p) {
    p->no_shadow = 1;
}

void wnClearNoShadow(WnWork* p) {
    p->no_shadow = 0;
}

void wnUpdateSimpleShadowRender(WnWork* p) {
    if (p->shadow_active && p->in_view) {
        SimpleShadow_SetRenderEnable(p->shadow_gobj);
    } else {
        SimpleShadow_SetRenderDisable(p->shadow_gobj);
    }
}

static inline s32 check(WnWork* p) {
    if (p->no_shadow || p->draw_switch.no_shadow) {
        p->shadow_active = 0;
        return 0;
    }
    p->shadow_active = 1;
    return 1;
}

static inline f32 quot(f32 n, f32 d) {
    return n / d;
}

void wnUpdateShadowSizeAndVis(WnWork* p) {
    s32 on;
    MpColl* g;
    f32 r;
    f32 tn;
    f32 a;
    f32 w;

    on = check(p);
    if (on && (g = p->env_sphere) != NULL) {
        Vec3 tgt;
        Vec3 hit;
        Vec3 nrm;
        Vec3 gp;
        Vec3 start;
        Vec3 scale;
        s32 res;
        f32 reach = 20.0f;

        tgt.x = p->gravity_dir.x * reach + p->joint_pos.x;
        tgt.y = p->gravity_dir.y * reach + p->joint_pos.y;
        tgt.z = p->gravity_dir.z * reach + p->joint_pos.z;
        r = mpCollGetRadius(g);
        res = grCastSphereGround(&p->joint_pos, &tgt, &hit, &nrm, r);
        if (grIsFaceIdInvalid(res) == 0) {
            grGetFaceNormal(res, &gp);
            a = lbvector_AngleBetweenUnit(&p->gravity_dir, &gp) - 1.5707963267948966;
            if (a > 0.0f) {
                f32 nr;
                f32 t;
                f32 sc;
                w = p->common.shadow_size;
                if (a > 85.0f) {
                    t = 1.0f;
                } else {
                    tn = tan(a);
                    t = 1.0f + (w / wnSin(a) + quot(w, tn));
                    if (t > 10.0f) {
                        t = 10.0f;
                    }
                }
                nr = -r;
                sc = 2.0f * w;
                hit.x = p->gravity_dir.x * t + nrm.x;
                hit.y = p->gravity_dir.y * t + nrm.y;
                hit.z = p->gravity_dir.z * t + nrm.z;
                start.x = p->gravity_dir.x * nr + p->joint_pos.x;
                start.y = p->gravity_dir.y * nr + p->joint_pos.y;
                start.z = p->gravity_dir.z * nr + p->joint_pos.z;
                scale.x = scale.y = scale.z = sc * p->scale;
                SimpleShadow_SetUp(p->shadow_gobj, &p->forward);
                SimpleShadow_SetEndpoints(p->shadow_gobj, &start, &hit);
                SimpleShadow_SetExtents(p->shadow_gobj, &scale);
                return;
            }
        }
        p->shadow_active = 0;
    }
}

f32 wnSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
