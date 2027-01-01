#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

void vcActionDamageSleepEnd_Enter(VcWork* p) {
    vcSetAction(p, VCACTION_DAMAGESLEEPEND, -1, 0, 0.0f, 1.0f);
    p->no_input = 1;
}

void vcActionDamageSleepEnd_Anim(struct VcWork* p)
{
}

void vcActionDamageSleepEnd_Input(VcWork* p) {
    if (p->meta_knight_body) {
        p->charge_held = 1;
    }
}

void vcActionDamageSleepEnd_Phys(struct VcWork* p)
{
}
