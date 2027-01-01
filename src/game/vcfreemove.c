#include "types.h"
#include "game/vccommonstate.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/vcdata.h"
#include "game/rider.h"

void vcFreeMove_Enter(VcWork* p) {
    Machine_ActionStateChange(p, 4, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcClearAllVel(p);
    vcDisableColl(p);
    p->no_trail |= 1;
}

void vcFreeMove_Anim(struct VcWork* p)
{
}

void vcFreeMove_Input(struct VcWork* p)
{
}

void vcFreeMove_Phys(VcWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    Vec3 e;
    Vec3 up;
    Vec3 f;
    f32 s;

    p->vel.x = p->vel.y = p->vel.z = 0.0f;
    if (p->mv.freemove.button_r != 0 && (p->mv.freemove.substick_x || p->mv.freemove.substick_y)) {
        a = p->forward;
        b = p->up;
        lbvector_RotateAboutAxis(&a, &b, -p->mv.freemove.substick_x * stc_vcCommonParam->freemove_turn);
        lbvector_NormalizeWithAxisFallback(&a, &a);
        lbvector_CrossNormalize(&b, &a, &c);
        lbvector_RotateAboutAxis(&a, &c, p->mv.freemove.substick_y * stc_vcCommonParam->freemove_turn);
        lbvector_NormalizeWithAxisFallback(&a, &a);
        lbvector_CrossNormalize(&a, &c, &b);
        p->forward = a;
        p->up = b;
    }
    if (p->mv.freemove.button_l != 0) {
        if (p->mv.freemove.stick_x || p->mv.freemove.stick_y) {
            d.x = p->mv.freemove.stick_x;
            d.y = p->mv.freemove.stick_y;
            d.z = 0.0f;
            s = stc_vcCommonParam->freemove_speed * lbvector_NormalizeWithAxisFallback(&d, &d);
            d.x *= s;
            d.y *= s;
            d.z *= s;
            RiderGObj_GetCameraViewDir(p->rider_gobj, &e);
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            lbvector_CrossNormalize(&e, &up, &f);
            e.y = 0.0f;
            if (PSVECMag(&e) == 0.0f) {
                e = up;
            } else {
                lbvector_NormalizeWithAxisFallback(&e, &e);
            }
            s = d.y;
            p->vel.x = e.x * s;
            p->vel.y = e.y * s;
            p->vel.z = e.z * s;
            f.x *= d.x;
            f.y *= d.x;
            f.z *= d.x;
            p->vel.x += f.x;
            p->vel.y += f.y;
            p->vel.z += f.z;
        }
        if (p->mv.freemove.substick_y) {
            p->vel.y += p->mv.freemove.substick_y * stc_vcCommonParam->freemove_speed;
        }
    }
}

void vcFreeMove_Coll(struct VcWork* p) {
    vcRunGroundCollision(p);
}
