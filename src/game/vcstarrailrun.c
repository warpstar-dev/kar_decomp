#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarRailRun_CheckEnter(VcWork* p) {
    if (p->charge_held == 0) {
        vcStarRailRun_EnterOnRail(p);
        return 1;
    }
    return 0;
}

void vcStarRailRun_EnterOnRail(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_RAILRUN, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
    p->mv.rail.stick_up_frames = p->mv.rail.stick_down_frames = 0;
}

void vcStarRailRun_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_RAILRUN, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
}

void vcStarRailRun_Anim(VcWork* p) {
}

void vcStarRailRun_Input(VcWork* p) {
    if (vcStarRailRunPush_CheckEnter(p) != 0) {
        return;
    }
    if (vcStarRailChange_CheckEnter(p) != 0) {
        return;
    }
}

void vcStarRailRun_Phys(VcWork* p) {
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

void vcStarRailRun_Coll(VcWork* p) {
    vcStarRailEnvColl(p);
    vcStarRequestProbeBump(p);
    vcStarUpdateBump(p);
    vcStarAddRailEffect(p);
}
