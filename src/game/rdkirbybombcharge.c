#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/machine.h"

void rdKirbyBombCharge_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x5C, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyBombCharge_OnInterrupt;
    p->state_on_damage = rdKirbyBombCharge_OnDamage;
}

void rdKirbyBombChargeStart_AddCharge(RdWork* p) {
    p->ability.bomb.charge++;
    if (p->ability.bomb.charge > p->attr.kirby->bomb_charge_max) {
        p->ability.bomb.charge = p->attr.kirby->bomb_charge_max;
    }
}

void rdKirbyBombCharge_Anim(RdWork* p) {
    p->ability.bomb.charge++;
    if (p->ability.bomb.charge > p->attr.kirby->bomb_charge_max) {
        p->ability.bomb.charge = p->attr.kirby->bomb_charge_max;
    }
}

void rdKirbyBombCharge_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 1);
    if (rdKirbyBombThrow_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyBombCharge_Phys(RdWork* p) {
    rdKirbyBombRun_Phys(p);
}

void rdKirbyBombCharge_Coll(RdWork* p) {
    rdKirbyBombRun_Coll(p);
}

void rdKirbyBombCharge_PostColl(RdWork* p) {
    rdKirbyBombRun_PostColl(p);
}

void rdKirbyBombCharge_Cam(RdWork* p) {
    rdKirbyBombRun_Cam(p);
}

void rdKirbyBombCharge_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyBombCharge_OnInterrupt(p);
}

void rdKirbyBombCharge_OnInterrupt(RdWork* p) {
    rdKirbyBombRun_OnInterrupt(p);
}
