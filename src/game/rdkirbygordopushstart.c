#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbyGordoPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdKirbyGordoPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyGordoPushStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_GORDOPUSHSTART, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyGordo_OnInterrupt;
    p->state_on_damage = rdKirbyGordo_OnDamage;
}

void rdKirbyGordoPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyGordoPush_Enter(p);
    }
}

void rdKirbyGordoPushStart_Input(RdWork* p) {
    rdKirbyGordoPush_Input(p);
}

void rdKirbyGordoPushStart_Phys(RdWork* p) {
    rdKirbyGordoPush_Phys(p);
}

void rdKirbyGordoPushStart_Coll(RdWork* p) {
    rdKirbyGordoPush_Coll(p);
}

void rdKirbyGordoPushStart_PostColl(RdWork* p) {
    rdKirbyGordoPush_PostColl(p);
}

void rdKirbyGordoPushStart_Cam(RdWork* p) {
    rdKirbyGordoPush_Cam(p);
}
