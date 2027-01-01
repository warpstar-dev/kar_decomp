#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcActionDamageNumb_MotionTable[] = { 60, 61, 62, 63 };

void vcActionDamageNumb_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = HSD_Randi(4);
    vcSetAction(p, VCACTION_DAMAGENUMB, vcActionDamageNumb_MotionTable[p->damage.anim], 0, 0.0f, 1.0f);
}

void vcActionDamageNumb_Anim(struct VcWork* p) {
    vcActionDamage_UpdateHitStun(p);
}

void vcActionDamageNumb_Input(struct VcWork* p)
{
}

void vcActionDamageNumb_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
