#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcActionDamageSpin_MotionTable[] = { 53, 54, 55, 0 };

void vcActionDamageSpin_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = p->damage.level;
    vcSetAction(p, VCACTION_DAMAGESPIN, vcActionDamageSpin_MotionTable[p->damage.level], 0, 0.0f, 1.0f);
}

void vcActionDamageSpin_Anim(struct VcWork* p) {
    vcActionDamage_UpdateHitStun(p);
}

void vcActionDamageSpin_Input(struct VcWork* p)
{
}

void vcActionDamageSpin_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
