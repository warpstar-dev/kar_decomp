#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "game/vcwork.h"
#include "game/machine.h"

void vcStarApplySlopeSpeedLoss(VcWork* p) {
    Vec3 v;
    Vec3 n;
    Vec3 d;
    Vec3 e;
    f32 len;
    f32 m;
    f32 s;
    if (p->ground_contact) {
        v = p->vel;
        len = PSVECMag(&v);
        if (len > 0.00001f) {
            vcGetUnderContactOfs(p, &n);
            if (vcIsInSlopeCone(p, &p->base_forward, &p->base_up, &n, p->attr->star.slope_cone_scale) == 0) {
                len *= p->attr->star.off_slope_speed_scale;
            }
            lbvector_ProjectOntoPlane((Vec3*)(&p->ground_normal), &v, &d);
            m = PSVECMag(&d);
            if (m < 0.00001f) {
                lbvector_ProjectOntoPlane((Vec3*)(&p->ground_normal), (Vec3*)(&p->base_forward), &e);
                m = PSVECMag(&e);
                if (m < 0.00001f) {
                    lbvector_ProjectOntoPlane((Vec3*)(&p->ground_normal), (Vec3*)(&p->base_up), &e);
                    m = PSVECMag(&e);
                    if (m < 0.00001f) {
                        lbvector_GetNonParallel((Vec3*)(&p->ground_normal), &e);
                        m = 1.0f;
                    }
                }
                s = len / m;
                p->vel.x = e.x * s;
                p->vel.y = e.y * s;
                p->vel.z = e.z * s;
            } else {
                s = len / m;
                p->vel.x = d.x * s;
                p->vel.y = d.y * s;
                p->vel.z = d.z * s;
            }
        }
    }
}
