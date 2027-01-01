#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/mpcoll.h"

s32 rdKirbyMininadoLoop_CheckEnter(RdWork* p) {
    if (MachineGObj_ConsumeMininadoQuickSpinStart(p->machine_gobj) != 0) {
        rdKirbyMininadoLoop_Enter(p, 0.0f);
        return 1;
    }
    return 0;
}

s32 rdKirbyMininadoLoop_CheckResume(RdWork* p) {
    if (MachineGObj_IsMininadoQuickSpin(p->machine_gobj) != 0) {
        p->act.id50.spin_right = MachineGObj_GetQuickSpinDir(p->machine_gobj);
        rdKirbyMininadoLoop_Enter(p, MachineGObj_GetQuickSpinFrame(p->machine_gobj));
        return 1;
    }
    return 0;
}

static void rdKirbyMininadoLoop_NewAttackSerial(RdWork* p) {
    RiderGObj_NewAttackSerial(p->gobj);
}

void rdKirbyMininadoLoop_Enter(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDKIRBY_MININADOLOOP, p->act.id50.spin_right ? RDKIRBYMOTION_MININADOR : RDKIRBYMOTION_MININADOL, 0, f, 1.0f, 0.0f);
    Rider_GiveInvincibility(p, p->attr.kirby->mininado_invincible_frames);
    p->think = rdKirbyMininadoLoop_NewAttackSerial;
    p->state_on_interrupt = rdKirbyMininadoLoop_OnInterrupt;
    p->state_on_damage = rdKirbyMininadoLoop_OnDamage;
}

void rdKirbyMininadoLoop_Anim(RdWork* p) {
    if (MachineGObj_IsMininadoQuickSpin(p->machine_gobj) == 0) {
        rdKirbyMininadoEnd_Enter(p);
    }
}

void rdKirbyMininadoLoop_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) return;
    if (rdKirbyTornadoSpinStart_CheckEnter(p) != 0) return;
}

void rdKirbyMininadoLoop_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyMininadoLoop_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyMininadoLoop_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyMininadoLoop_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyMininadoLoop_OnInterrupt(RdWork* p) {
    Rider_ClearPowerup(p);
}

void rdKirbyMininadoLoop_OnDamage(RdWork* p, struct HitDamage* damage) {
    Rider_ClearPowerup(p);
}
