#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcActionDamageCutup_MotionTable[][3] = {
    { 41, 42, 43 },
    { 44, 45, 46 },
    { 47, 48, 49 },
    { 50, 51, 52 },
};

void vcActionDamageCutup_Enter(VcWork* p, HitDamage* damage) {
    p->damage.anim = p->damage.level;
    vcSetAction(p, VCACTION_DAMAGECUTUP, vcActionDamageCutup_MotionTable[p->damage.dir][p->damage.level], 0, 0.0f, 1.0f);
}

void vcActionDamageCutup_Anim(struct VcWork* p) {
    vcActionDamage_UpdateHitStun(p);
}

void vcActionDamageCutup_Input(struct VcWork* p)
{
}

void vcActionDamageCutup_Phys(struct VcWork* p) {
    vcApplyDamageBrake(p);
}
