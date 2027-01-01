#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcActionDamage_MotionTable[][3] = {
    { 17, 18, 19 },
    { 20, 21, 22 },
    { 23, 24, 25 },
    { 26, 27, 28 },
};

void vcActionDamage_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = p->damage.level;
    vcSetAction(p, VCACTION_DAMAGE, vcActionDamage_MotionTable[p->damage.dir][p->damage.level], 0, 0.0f, 1.0f);
}

void vcActionDamage_Anim(struct VcWork* p) {
    vcActionDamage_UpdateHitStun(p);
}

void vcActionDamage_Input(struct VcWork* p)
{
}

void vcActionDamage_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
