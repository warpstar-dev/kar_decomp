#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"

void rdKirbyPlasmaGet_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_PLASMAGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 5, 1);
    p->state_on_interrupt = rdKirbyPlasmaGet_OnInterrupt;
    p->state_on_damage = rdKirbyPlasmaGet_OnDamage;
    Rider_StartMash(p, 0, 0, 4.0f);
    p->show_keylever = 0;
    p->ability.plasma.fire_timer = 0;
    p->ability.plasma.firing = 0;
    p->ability.plasma.level = 0;
    p->ability.plasma.track = 0;
    p->ability.plasma.effect = 0;
    rdKirbyCopyPlasma_GiveHat(p);
}

void rdKirbyPlasmaGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyPlasma_Init(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyPlasmaGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyPlasmaGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyPlasmaGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyPlasmaGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyPlasmaGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyPlasmaGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCopyPlasma_Init(p);
    rdKirbyCopyPlasma_OnDamage(p, damage);
}

void rdKirbyPlasmaGet_OnInterrupt(RdWork* p) {
    rdKirbyCopyPlasma_Remove(p);
}
