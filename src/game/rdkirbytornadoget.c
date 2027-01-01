#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbyTornadoGet_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_TORNADOGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 9, 1);
    Rider_SetCopyTimer(p, p->attr.kirby->tornado_copy_time);
    p->state_on_interrupt = rdKirbyTornadoGet_OnInterrupt;
    p->state_on_damage = rdKirbyTornadoGet_OnDamage;
    rdKirbyCopyTornado_GiveHat(p);
}

void rdKirbyTornadoGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyTornado_Init(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyTornadoGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyTornadoGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyTornadoGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyTornadoGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyTornadoGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyTornadoGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCopyTornado_Init(p);
    rdKirbyCopyTornado_OnDamage(p, damage);
}

void rdKirbyTornadoGet_OnInterrupt(RdWork* p) {
    rdKirbyCopyTornado_Remove(p);
}
