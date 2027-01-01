#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelSuperJump_Enter(VcWork* p, struct HSD_AnimJoint* a, s32 b, s32 c, s32 d, f32 f) {
    Machine_ActionStateChange(p, VCWHEEL_SUPERJUMP, -1, 0, 0.0f, 1.0f);
    vcSuperJump_Init(p, a, b, c, d, f);
    vcSetAirborne(p);
}

void vcWheelSuperJump_Anim(VcWork* p) {
    if (vcAnimSuperJumpPath(p) != 0) {
        vcWheelJump_Enter(p);
    }
}

void vcWheelSuperJump_Input(struct VcWork* p)
{
}

void vcWheelSuperJump_Phys(VcWork* a) {
    vcFollowSuperJumpPath(a);
    vcWheelSpinUp(a);
}

void vcWheelSuperJump_Coll(VcWork* p) {
    vcSuperJump_Coll(p);
}

void vcWheelSuperJump_EnterFromSave(VcWork* p, VcWorkSave* save) {
    Machine_ActionStateChange(p, VCWHEEL_SUPERJUMP, -1, 0, 0.0f, 1.0f);
    vcSuperJump_InitFromSave(p, save);
}
