#include "types.h"
#include "game/vccommonstate.h"
#include "game/vcwork.h"
#include "game/machine.h"

void vcActionDamageSleep_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = 0;
    vcSetAction(p, VCACTION_DAMAGESLEEP, -1, 0, 0.0f, 1.0f);
    vcStartMash(p, vcGetSleepMashTime(), 0);
    p->no_input = 1;
    p->sleeping = 1;
}

void vcActionDamageSleep_Anim(VcWork* p) {
    p->mash.timer -= vcGetSleepMashDecay();
}

void vcActionDamageSleep_Input(VcWork* p) {
    if (p->meta_knight_body) {
        p->charge_held = 1;
    }
    vcUpdateMash(p, vcGetSleepMashStep());
    if (p->mash.timer <= 0.0f) {
        if (p->meta_knight_body) {
            vcActionDamageSleepEnd_Enter(p);
        } else {
            vcResetAction(p);
        }
    }
}

void vcActionDamageSleep_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
