#include "types.h"
#include "game/vccommonstate.h"
#include "sysdolphin/baselib/random.h"
#include "game/vcwork.h"
#include "game/machine.h"

void vcActionDamageIce_Enter(VcWork* p, HitDamage* damage) {
    f32 t;
    p->damage.anim = HSD_Randi(4);
    vcSetAction(p, VCACTION_DAMAGEICE, -1, 0, 0.0f, 1.0f);
    t = damage->taken;
    t *= vcGetIceMashTime();
    t *= vcGetRiderDamageScale(p);
    vcStartMash(p, t, 0);
    p->no_input = 1;
    if (damage->taken) {
        vcApplyActionColAnim(p, p->damage.level + 0xE, 0);
    }
}

void vcReduceIceTimer(VcWork* p, HitDamage* damage) {
    p->mash.timer -= vcCalcIceTimerReduction(damage);
}

void vcActionDamageIce_Anim(VcWork* p) {
    p->mash.timer -= vcGetIceMashDecay();
}

void vcActionDamageIce_Input(VcWork* p) {
    vcUpdateMash(p, vcGetIceMashStep());
    if (p->mash.timer <= 0.0f) {
        vcResetAction(p);
    }
}

void vcActionDamageIce_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
