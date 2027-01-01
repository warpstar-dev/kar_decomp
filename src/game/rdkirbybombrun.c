#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

void rdKirbyBombRun_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x5A, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyBombRun_OnInterrupt;
    p->state_on_damage = rdKirbyBombRun_OnDamage;
}

void rdKirbyBombRun_Anim(RdWork* p)
{
}

void rdKirbyBombRun_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyBombChargeStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyBombRun_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyBombRun_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyBombRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyBombRun_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}

void rdKirbyBombRun_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyBombRun_OnInterrupt(p);
}

void rdKirbyBombRun_OnInterrupt(RdWork* p) {
    Rider_DropBomb(p);
    rdKirbyCopyBomb_Remove(p);
}
