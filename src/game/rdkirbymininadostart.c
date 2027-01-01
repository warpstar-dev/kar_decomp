#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"

void rdKirbyMininadoStart_Enter(RdWork* p, s32 flag) {
    p->act.id50.spin_right = flag;
    Rider_ActionStateChange(p, RDKIRBY_MININADOSTART, flag > 0 ? RDKIRBYMOTION_MININADORSTART : RDKIRBYMOTION_MININADOLSTART, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyMininadoStart_OnInterrupt;
    p->state_on_damage = rdKirbyMininadoStart_OnDamage;
}

void rdKirbyMininadoStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        Rider_StartMachineSpin(p, p->attr.kirby->mininado_spin_frames, p->act.id50.spin_right);
    }
}

void rdKirbyMininadoStart_Input(RdWork* p) {
    rdKirbyMininadoLoop_Input(p);
}

void rdKirbyMininadoStart_Phys(RdWork* p) {
    rdKirbyMininadoLoop_Phys(p);
}

void rdKirbyMininadoStart_Coll(RdWork* p) {
    rdKirbyMininadoLoop_Coll(p);
}

void rdKirbyMininadoStart_PostColl(RdWork* p) {
    rdKirbyMininadoLoop_PostColl(p);
    if (rdKirbyMininadoLoop_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyMininadoStart_Cam(RdWork* p) {
    rdKirbyMininadoLoop_Cam(p);
}

void rdKirbyMininadoStart_OnInterrupt(RdWork* p) {
    Rider_ClearPowerup(p);
}

void rdKirbyMininadoStart_OnDamage(RdWork* p, struct HitDamage* damage) {
    Rider_ClearPowerup(p);
}
