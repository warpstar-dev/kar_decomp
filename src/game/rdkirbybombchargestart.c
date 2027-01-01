#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdKirbyBombChargeStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdKirbyBombChargeStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyBombChargeStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x5B, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyBombChargeStart_OnInterrupt;
    p->state_on_damage = rdKirbyBombChargeStart_OnDamage;
}

void rdKirbyBombChargeStart_Anim(RdWork* p) {
    rdKirbyBombChargeStart_AddCharge(p);
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyBombCharge_Enter(p);
    }
}

void rdKirbyBombChargeStart_Input(RdWork* p) {
    rdKirbyBombCharge_Input(p);
}

void rdKirbyBombChargeStart_Phys(RdWork* p) {
    rdKirbyBombCharge_Phys(p);
}

void rdKirbyBombChargeStart_Coll(RdWork* p) {
    rdKirbyBombCharge_Coll(p);
}

void rdKirbyBombChargeStart_PostColl(RdWork* p) {
    rdKirbyBombCharge_PostColl(p);
}

void rdKirbyBombChargeStart_Cam(RdWork* p) {
    rdKirbyBombCharge_Cam(p);
}

void rdKirbyBombChargeStart_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyBombCharge_OnInterrupt(p);
}

void rdKirbyBombChargeStart_OnInterrupt(RdWork* p) {
    rdKirbyBombCharge_OnInterrupt(p);
}
