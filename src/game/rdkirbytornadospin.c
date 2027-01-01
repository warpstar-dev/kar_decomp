#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/machine.h"

void rdKirbyTornadoSpin_Enter(RdWork* p, f32 frame) {
    Rider_ActionStateChange(p, 0x64, rdKirbyTornadoSpin_GetMotion(p, p->ability.tornado.spin_right, 1), 0, frame, 1.0f, 0.0f);
    Rider_GiveInvincibility(p, p->attr.kirby->spin_invincible_frames);
    p->state_on_interrupt = rdKirbyTornadoSpin_OnInterrupt;
    p->state_on_damage = rdKirbyTornadoSpin_OnDamage;
    efRequest(p->gobj, p->ability.tornado.spin_right + EfKind_CopytornadoL, p->ef_group[1], 0xC8, p->parts[0].jobj);
}

void rdKirbyTornadoSpin_Anim(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (MachineGObj_IsTornadoQuickSpin(p->machine_gobj) == 0) {
        rdKirbyTornadoSpinEnd_Enter(p);
    }
}

void rdKirbyTornadoSpin_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyTornadoSpin_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyTornadoSpin_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyTornadoSpin_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyTornadoSpin_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}

void rdKirbyTornadoSpin_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdKirbyTornadoSpin_OnInterrupt(RdWork* p) {
    rdKirbyCopyTornado_Remove(p);
}
