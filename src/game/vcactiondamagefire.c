#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcActionDamageFire_MotionTable[][3] = {
    { 29, 30, 31 },
    { 32, 33, 34 },
    { 35, 36, 37 },
    { 38, 39, 40 },
};

void vcActionDamageFire_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = p->damage.level;
    vcSetAction(p, VCACTION_DAMAGEFIRE, vcActionDamageFire_MotionTable[p->damage.dir][p->damage.level], 0, 0.0f, 1.0f);
}

void vcActionDamageFire_Anim(struct VcWork* p) {
    vcActionDamage_UpdateHitStun(p);
}

void vcActionDamageFire_Input(struct VcWork* p)
{
}

void vcActionDamageFire_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
