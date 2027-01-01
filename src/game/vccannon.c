#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/grlib.h"

void vcStartCannon(VcWork* p)
{
    Vec3 a;
    Vec3 b;

    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->in_cannon = 1;
    grGetCannonAnimJoint(p->yaku_gobj, &p->cannon_anim);
    vcClearAllVel(p);
    p->model_hidden = 1;
    p->no_shadow = 1;
    p->rider_hidden = 1;
    p->riding_yaku = 1;
    grGetYakuReferencePositionAndVectors(p->yaku_gobj, &p->pos, &a, &b);
    vcSetOrientation(p, &a, &b);
}

void vcCannon_Coll(struct VcWork* p) {
    vcAttachedEnvColl(p);
}
