#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/grlib.h"

void vcStarUpdateBump(VcWork* p) {
    Vec3 v;
    if (p->ground_contact) {
        vcUpdateBump(p);
    } else if (vcGetProbeNormal(p, &v) == 0) {
        p->bump_offset.x = p->bump_offset.y = p->bump_offset.z = 0.0f;
    } else {
        VcAttr* d = p->attr;
        vcUpdateBumpHeight(p, d->star.air_bump_scale, d->star.air_bump_step);
        vcSetBumpOffset(p, p->bump_height, &v);
    }
}

void vcStarRequestProbeBump(VcWork* p) {
    if (p->probe_tri != -1) {
        vcRequestBumpAnim(p, grGetCollisionFaceMaterialId(p->probe_tri));
    }
}
