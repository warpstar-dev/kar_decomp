#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbyMininadoEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_MININADOEND, p->act.id50.spin_right ? RDKIRBYMOTION_MININADOREND : RDKIRBYMOTION_MININADOLEND, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyMininadoEnd_OnInterrupt;
    p->state_on_damage = rdKirbyMininadoEnd_OnDamage;
}

void rdKirbyMininadoEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        Rider_ClearPowerup(p);
        if (rdKirbyPushStart_CheckEnter(p) == 0) {
            rdKirby_EnterDefaultState(p);
        }
    }
}

void rdKirbyMininadoEnd_Input(RdWork* p) {
    rdKirbyMininadoLoop_Input(p);
}

void rdKirbyMininadoEnd_Phys(RdWork* p) {
    rdKirbyMininadoLoop_Phys(p);
}

void rdKirbyMininadoEnd_Coll(RdWork* p) {
    rdKirbyMininadoLoop_Coll(p);
}

void rdKirbyMininadoEnd_PostColl(RdWork* p) {
    rdKirbyMininadoLoop_PostColl(p);
}

void rdKirbyMininadoEnd_Cam(RdWork* p) {
    rdKirbyMininadoLoop_Cam(p);
}

void rdKirbyMininadoEnd_OnInterrupt(RdWork* p) {
    Rider_ClearPowerup(p);
}

void rdKirbyMininadoEnd_OnDamage(RdWork* p, struct HitDamage* damage) {
    Rider_ClearPowerup(p);
}
