#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/wnwork.h"
#include "game/wnlib.h"
#include "game/mpcoll.h"
#include "game/mplib.h"
#include "game/lbvector.h"

void wnUpdateGuided(WnWork* p) {
    f32 f = mpCollGetRadius(p->env_sphere);
    wnGuidedUpdate(p->guided, &p->pos, &p->forward, f, mpGetRangeZoneId(p->env_sphere));
}

void wnTurnTowardTarget(WnWork* p, f32 a, f32 b) {
    Vec3 d;
    Vec3 n;
    Vec3 t;
    WnGuided* o = p->guided;
    f32 len;
    f32 inv;
    f32 ang;
    f32 m;
    f32 diff;

    d.x = o->target.x - p->joint_pos.x;
    d.y = o->target.y - p->joint_pos.y;
    d.z = o->target.z - p->joint_pos.z;
    len = PSVECMag(&d);
    if (len > 0.00001f) {
        inv = 1.0f / len;
        n.x = d.x * inv;
        n.y = d.y * inv;
        n.z = d.z * inv;
    } else {
        return;
    }
    ang = lbvector_AngleBetween(&n, &p->forward);
    a = 0.017453292f * a;
    if (ang > a) {
        t.x = t.z = 0.0f;
        t.y = 1.0f;
        lbvector_SlerpAboutAxis(&p->forward, &n, &t, &n, a / ang);
    }
    wnSetOrientationByForward(p, &n, &p->up);
    m = PSVECMag(&p->vel);
    diff = m - b;
    if (diff > 0.1f) {
        inv = b / m; b += inv * diff;
    }
    p->vel.x = p->forward.x * b;
    p->vel.y = p->forward.y * b;
    p->vel.z = p->forward.z * b;
}
