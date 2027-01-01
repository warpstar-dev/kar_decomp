#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/mpcoll.h"
#include "game/grlib.h"
#include "game/grcoll.h"
#include "game/mplib.h"

void vcWheelKeepOnGround(VcWork* p) {
    if (vcIsGroundOverhead(p) == 0) {
        if (p->up.x * p->knockback_vel.x + p->up.y * p->knockback_vel.y + p->up.z * p->knockback_vel.z < 0.00001f) {
            vcWheelSnapToGround(p, p->attr->wheel.probe_dist);
        }
    }
}

s32 vcWheelSnapToGround(VcWork* p, f32 f) {
    Vec3 pos;
    Vec3 t;
    Vec3 a;
    Vec3 b;
    Vec3 d;
    Vec3 n;
    f32 r;
    s32 id;

    vcProbeUnderContact(p, &pos);
    r = mpCollGetRadius(p->env_sphere2);
    pos.x = p->up.x * r + pos.x;
    pos.y = p->up.y * r + pos.y;
    pos.z = p->up.z * r + pos.z;
    t.x = p->ground_normal.x * -f + pos.x;
    t.y = p->ground_normal.y * -f + pos.y;
    t.z = p->ground_normal.z * -f + pos.z;
    id = grCastSphereGround(&pos, &t, &a, &b, r);
    if (grIsFaceIdInvalid(id) == 0) {
        d.x = pos.x - b.x;
        d.y = pos.y - b.y;
        d.z = pos.z - b.z;
        f = -PSVECMag(&d) - 0.1f;
        grGetFaceNormal(id, &n);
        p->pos.x = n.x * f + p->pos.x;
        p->pos.y = n.y * f + p->pos.y;
        p->pos.z = n.z * f + p->pos.z;
        return 1;
    }
    return 0;
}

void vcWheelGroundEnvColl(VcWork* p) {
    vcWheelGroundEnvCollBase(p);
}

void fn_vcWheelCheckWallHit(VcWork* p) {
    vcCheckNewWallHit(p);
}

void vcWheelAirEnvColl(VcWork* p) {
    vcAirEnvColl(p);
}

void vcWheelRailEnvColl(VcWork* p) {
    vcRailEnvColl(p);
    vcSetRailGroundContact(p);
    p->floor_contact = 1;
}
