#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/plclearchecker.h"
#include "dolphin/mtxtypes.h"
#include "game/grlib.h"

s32 vcRebirth_CheckEnter(VcWork* p) {
    if (plGetRebirthReq(vcGetRiderPly(p)) != 0) {
        vcRebirth_Enter(p);
        return 1;
    }
    return 0;
}

void vcRebirth_Enter(VcWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    if (grIsInvalidZone(p->mv.falldeath.dead_zone) == 0) {
        grGetLocalDeadZoneParam(p->mv.falldeath.dead_zone, &a, &b, &c);
    } else {
        grGetRebirthPos(&p->mv.falldeath.respawn_pos, vcGetRiderPly(p), &a, &b, &c);
    }
    plSetRebirthReq(vcGetRiderPly(p), 0);
    vcSetTransform(p, &a, &b, &c);
    vcClearAllVel(p);
    vcResetCharge(p);
    if (vcKindDescTable[p->kind]->rebirth_enter != NULL) {
        vcKindDescTable[p->kind]->rebirth_enter(p);
    }
    vcForceAirborne(p);
    p->no_arrow = 1;
    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->rebirth = 1;
}

void vcRebirth_Coll(struct VcWork* p) {
    vcAttachedEnvColl(p);
}
