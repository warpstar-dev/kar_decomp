#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarRailChange_CheckEnter(VcWork* p) {
    s32 r = vcCheckRailChange(p);
    if (r != -1) {
        vcStarRailChange_Enter(p, r);
        return 1;
    }
    return 0;
}

void vcStarRailChange_Enter(VcWork* p, s32 r) {
    Machine_ActionStateChange(p, VCSTAR_RAILCHANGE, -1, 0, 0.0f, 1.0f);
    vcStartRailChange(p, r);
}

void vcStarRailChange_Anim(VcWork* p) {
    if (vcTickRailChangeTimer(p) != 0) {
        vcStarRailRun_Enter(p);
    }
}

void vcStarRailChange_Input(VcWork* p) {
    vcUpdateRailStickFrames(p);
}

void vcStarRailChange_Phys(VcWork* p) {
    vcApplyRailDrag(p);
    vcUpdatePitch(p);
    vcAddLift(p, p->attr->star.lift_rise);
    vcStarAddRailThrust(p);
    vcStarAddRailBoostAccel(p);
    vcStarAddRailDash(p);
    vcStarAddRailAccelBonus(p);
    vcStarUpdateAccelPitch(p);
    vcStarUpdateRoll(p);
}

void vcStarRailChange_Coll(VcWork* p) {
    vcStarRailEnvColl(p);
}
