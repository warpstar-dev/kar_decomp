#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarDrop_Enter(VcWork* p, s32 anim) {
    Machine_ActionStateChange(p, VCSTAR_DROP, anim, 0, 0.0f, 1.0f);
    p->star.engine_silent = 1;
    p->star.ceiling_hit = 1;
}

void vcStarDrop_Anim(VcWork* p) {
    if (vcDrop_CheckEnd(p) != 0) {
        vcStarFly_Enter(p);
    }
}

void vcStarDrop_Input(VcWork* p) {
}

void vcStarDrop_Phys(VcWork* p) {
    vcApplyGroundDrag(p);
    vcDrop_UpdatePitch(p);
    vcDrop_UpdateRoll(p);
    vcUprightKeepHeading(p);
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcApplyGravity(p);
    vcStarClampAccel(p);
}

void vcStarDrop_Coll(VcWork* p) {
    vcStarAirEnvColl(p);
    if (vcCheckWallStuck(p) == 0 && vcCheckAdhere(p) == 0) {
        if (p->ground_contact) {
            vcDrop_BounceOffGround(p);
        }
        vcUpdateGroundSurfaceEffect(p);
    }
}
