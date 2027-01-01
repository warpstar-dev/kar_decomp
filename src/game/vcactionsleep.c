#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

void vcActionSleep_Enter(VcWork* p) {
    vcSetAction(p, VCACTION_SLEEP, -1, 0, 0.0f, 1.0f);
    vcClearCharge(p);
    p->sleeping = 1;
}

void vcActionSleep_Anim(struct VcWork* p)
{
}

void vcActionSleep_Input(struct VcWork* p)
{
}

void vcActionSleep_Phys(struct VcWork* p)
{
}

void vcEndSleep(VcWork* p) {
    vcResetAction(p);
    if (p->charge_max) {
        vcFillCharge(p);
    } else if (p->charge_none) {
        vcResetCharge(p);
    }
}
