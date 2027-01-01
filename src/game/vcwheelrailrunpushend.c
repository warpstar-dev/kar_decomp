#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

extern const f32 STRUCT_FLOAT_COUNT_1805E2174;
extern const f32 STRUCT_FLOAT_COUNT_1805E2170;

s32 vcWheelRailRunPushEnd_CheckEnter(VcWork* p) {
    if (p->charge_held == 0) {
        vcWheelRailRunPushEnd_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelRailRunPushEnd_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RAILRUNPUSHEND, -1, 0, STRUCT_FLOAT_COUNT_1805E2174, STRUCT_FLOAT_COUNT_1805E2170);
    p->on_rail = 1;
}

/* POOL: written as literals the pool comes out as 0.0f, 1.0f, the original has 1.0f first, so the reads stay externs and the
 * slots are defined after the last user. */
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2170 = 1.0f;
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E2174 = 0.0f;

/* END POOL */

void vcWheelRailRunPushEnd_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelRailRun_EnterOnRail(p);
    } else {
        vcWheelRailRun_Anim(p);
    }
}

void vcWheelRailRunPushEnd_Input(struct VcWork* p) {
    vcWheelRailRun_Input(p);
}

void vcWheelRailRunPushEnd_Phys(struct VcWork* p) {
    vcWheelRailRun_Phys(p);
}

void vcWheelRailRunPushEnd_Coll(struct VcWork* p) {
    vcWheelRailRun_Coll(p);
}
