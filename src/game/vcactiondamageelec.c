#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcActionDamageElec_MotionTable[] = { 56, 57, 58, 59 };

void vcActionDamageElec_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = HSD_Randi(4);
    vcSetAction(p, VCACTION_DAMAGEELEC, vcActionDamageElec_MotionTable[p->damage.anim], 0, 0.0f, 1.0f);
}

void vcActionDamageElec_Anim(struct VcWork* p) {
    vcActionDamage_UpdateHitStun(p);
}

void vcActionDamageElec_Input(struct VcWork* p)
{
}

void vcActionDamageElec_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
