#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/efrequest.h"

void rdKirbyTornadoSpinEnd_Enter(RdWork* p) {
    s32 anim = rdKirbyTornadoSpin_GetMotion(p, p->ability.tornado.spin_right, 2);
    Rider_ActionStateChange(p, 0x65, anim, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyTornadoSpinEnd_OnInterrupt;
    p->state_on_damage = rdKirbyTornadoSpinEnd_OnDamage;
    efRequest(p->gobj, p->ability.tornado.spin_right + EfKind_CopytornadoLEnd, p->ef_group[1], 0xC8, p->parts[0].jobj);
}

void rdKirbyTornadoSpinEnd_Anim(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (p->kv.kirby.copy_timer == 0) {
            rdKirbyCopyTornado_Remove(p);
            rdKirbySitDown_Enter(p);
        } else {
            rdKirbyCopyTornado_Init(p);
            rdKirby_EnterDefaultState(p);
        }
    }
}

void rdKirbyTornadoSpinEnd_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyTornadoSpinEnd_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyTornadoSpinEnd_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyTornadoSpinEnd_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyTornadoSpinEnd_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}

void rdKirbyTornadoSpinEnd_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdKirbyTornadoSpinEnd_OnInterrupt(RdWork* p) {
    rdKirbyCopyTornado_Remove(p);
}
