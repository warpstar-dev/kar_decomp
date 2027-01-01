#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarRailRunPush_CheckEnter(VcWork* p) {
    if (p->charge_held != 0) {
        vcStarRailRunPush_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarRailRunPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_RAILRUNPUSH, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcStarRailRunPush_Anim(VcWork* p) {
    vcStarRunPush_Anim(p);
}

void vcStarRailRunPush_Input(VcWork* p) {
    if (vcStarRailRun_CheckEnter(p) == 0) {
        return;
    }
}

void vcStarRailRunPush_Phys(VcWork* p) {
    vcApplyRailDrag(p);
    vcAddLift(p, -p->attr->star.push_sink);
    vcStarAddRailThrust(p);
    vcStarApplyRailFriction(p);
    vcStarAddRailDash(p);
    vcStarAddRailAccelBonus(p);
    if (p->ground_contact) {
        vcStarPushAddCharge(p, p->param.charge_rate);
    }
    vcStarUpdateAccelPitch(p);
    vcStarUpdateRoll(p);
}

void vcStarRailRunPush_Coll(VcWork* p) {
    vcStarRailEnvColl(p);
    vcUpdateGroundSurfaceEffect(p);
    vcRequestGroundBump(p);
    vcStarUpdateBump(p);
}
