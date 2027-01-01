#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarSuperJump_Enter(VcWork* p, struct HSD_AnimJoint* a, s32 b, s32 c, s32 d, f32 f) {
    Machine_ActionStateChange(p, VCSTAR_SUPERJUMP, -1, 0, 0.0f, 1.0f);
    vcSuperJump_Init(p, a, b, c, d, f);
    vcForceAirborne(p);
}

void vcStarSuperJump_Anim(VcWork* p) {
    if (vcAnimSuperJumpPath(p) != 0) {
        vcStarFly_Enter(p);
    }
}

void vcStarSuperJump_Input(VcWork* p) {
}

void vcStarSuperJump_Phys(VcWork* p) {
    vcFollowSuperJumpPath(p);
}

void vcStarSuperJump_Coll(VcWork* p) {
    vcSuperJump_Coll(p);
}

void vcStarSuperJump_EnterFromSave(VcWork* p, VcWorkSave* d) {
    Machine_ActionStateChange(p, VCSTAR_SUPERJUMP, -1, 0, 0.0f, 1.0f);
    vcSuperJump_InitFromSave(p, d);
}

void vcStarEnterRail(VcWork* p, f32 f) {
    if (p->charging) {
        vcStarRailRunPush_Enter(p);
    } else {
        vcStarRailRun_EnterOnRail(p);
    }
}
