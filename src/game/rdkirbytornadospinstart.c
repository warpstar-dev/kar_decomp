#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

void rdKirbyTornadoSpinStart_Enter(RdWork* p, s32 a) {
    s32 anim;
    if (a > 0) {
        p->ability.tornado.spin_right = 1;
    } else {
        p->ability.tornado.spin_right = 0;
    }
    anim = rdKirbyTornadoSpin_GetMotion(p, p->ability.tornado.spin_right, 0);
    Rider_ActionStateChange(p, 0x63, anim, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyTornadoSpinStart_OnInterrupt;
    p->state_on_damage = rdKirbyTornadoSpinStart_OnDamage;
}

void rdKirbyTornadoSpinStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        Rider_TickCopyTimer(p);
        Rider_StartMachineSpin(p, p->attr.kirby->tornado_spin_frames, !p->ability.tornado.spin_right ? -1 : 1);
    }
}

void rdKirbyTornadoSpinStart_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyTornadoSpinStart_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyTornadoSpinStart_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyTornadoSpinStart_PostColl(RdWork* p) {
    rdRun_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyTornadoSpinStart_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}

void rdKirbyTornadoSpinStart_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdKirbyTornadoSpinStart_OnInterrupt(RdWork* p) {
    rdKirbyCopyTornado_Remove(p);
}
