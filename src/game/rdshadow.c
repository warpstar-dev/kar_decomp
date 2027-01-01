#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/math.h"
#include "msl/trig_inline.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/simpleshadow.h"
#include "game/lbvector.h"
#include "game/rider.h"
#include "game/grlib.h"
#include "game/mpcoll.h"
#include "game/mplib.h"

/* The rider's shadow and forward debug volume. Rider_UpdateShadowSizeAndVis inlines Rider_UpdateShadowActive. */

void Rider_CreateShadow(RdWork* p) {
    p->shadow_gobj = SimpleShadow_CreateGObj(0);
    SimpleShadow_SetRenderDisable(p->shadow_gobj);
    p->shadow_active = 0;
}

s32 Rider_UpdateShadowActive(RdWork* p) {
    if (p->no_shadow || p->machine_gobj != NULL || p->draw_switch.no_shadow) {
        p->shadow_active = 0;
        return 0;
    }
    p->shadow_active = 1;
    return 1;
}

void Rider_UpdateSimpleShadowRender(RdWork* p) {
    if (p->shadow_active && p->in_view) {
        SimpleShadow_SetRenderEnable(p->shadow_gobj);
    } else {
        SimpleShadow_SetRenderDisable(p->shadow_gobj);
    }
}

static inline f32 dv(f32 a, f32 b) { return a / b; }
void Rider_UpdateShadowSizeAndVis(RdWork* p) {
    Vec3 s44;
    Vec3 s38;
    Vec3 s2c;
    Vec3 s20;
    Vec3 s14;
    Vec3 s8;
    MpColl* m;
    s32 h;
    f32 r;
    f32 t;
    f32 ang;
    f32 len;
    f32 k;

    if (Rider_UpdateShadowActive(p) == 0) {
        return;
    }
    {
        f32 d = 20.0f;
        s44.x = p->gravity_dir.x * d + p->center.x;
        s44.y = p->gravity_dir.y * d + p->center.y;
        s44.z = p->gravity_dir.z * d + p->center.z;
    }
    m = p->env_sphere;
    r = mpCollGetRadius(m);
    h = grCastSphereGround(&p->center, &s44, &s38, &s2c, r);
    if (grIsFaceIdInvalid(h) == 0) {
        grGetFaceNormal(h, &s20);
        ang = lbvector_AngleBetweenUnit(&p->gravity_dir, &s20) - 1.5707963267948966;
        if (ang > 0.0f) {
            len = p->shadow_size;
            if (ang > 85.0f) {
                k = 1.0f;
            } else {
                t = tan(ang);
                k = 1.0f + (len / rdSin(ang) + dv(len, t));
                if (k > 10.0f) {
                    k = 10.0f;
                }
            }
            s38.x = p->gravity_dir.x * k + s2c.x;
            s38.y = p->gravity_dir.y * k + s2c.y;
            s38.z = p->gravity_dir.z * k + s2c.z;
            s14.x = p->gravity_dir.x * -r + p->center.x;
            s14.y = p->gravity_dir.y * -r + p->center.y;
            s14.z = p->gravity_dir.z * -r + p->center.z;
            s8.x = s8.y = s8.z = 2.0f * len;
            SimpleShadow_SetUp(p->shadow_gobj, &p->forward);
            SimpleShadow_SetEndpoints(p->shadow_gobj, &s14, &s38);
            SimpleShadow_SetExtents(p->shadow_gobj, &s8);
            return;
        }
    }
    p->shadow_active = 0;
}

/* rdSin: the sinPoly/cosPoly2 approximation also in dbmap.c / lbcolanimcmd.c. */

f32 rdSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
