#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

void vcActionSpinTurnEnd_Enter(VcWork* p) {
    vcSetAction(p, VCACTION_SPINTURNEND, vcGetSpinEndMotionId(p), 0, 0.0f, 1.0f);
    vcRequestSpinTurnEndEffect(p);
}

void vcActionSpinTurnEnd_Anim(VcWork* p) {
    if (p->motion2.ended) {
        vcResetAction(p);
    }
}

void vcActionSpinTurnEnd_Input(struct VcWork* p)
{
}

void vcActionSpinTurnEnd_Phys(struct VcWork* p)
{
}
