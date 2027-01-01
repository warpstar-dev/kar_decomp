#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/mpcoll.h"

s32 rdKirbySpinTurn_CheckEnter(RdWork* p) {
    if (MachineGObj_ConsumePanelQuickSpinStart(p->machine_gobj) != 0) {
        rdKirbySpinTurn_Enter(p, MachineGObj_GetQuickSpinDir(p->machine_gobj), 0.0f);
        return 1;
    }
    return 0;
}

s32 rdKirbySpinTurn_CheckResume(RdWork* p) {
    f32 f;
    if (MachineGObj_IsPanelQuickSpin(p->machine_gobj) != 0) {
        f = MachineGObj_GetQuickSpinFrame(p->machine_gobj);
        rdKirbySpinTurn_Enter(p, MachineGObj_GetQuickSpinDir(p->machine_gobj), f);
        return 1;
    }
    return 0;
}

static void rdKirbySpinTurn_NewAttackSerial(RdWork* p) {
    RiderGObj_NewAttackSerial(p->gobj);
}

void rdKirbySpinTurn_Enter(RdWork* p, s32 x, f32 f) {
    Rider_ActionStateChange(p, RDKIRBY_SPINTURN, (x > 0) ? RDKIRBYMOTION_SPINTURNR : RDKIRBYMOTION_SPINTURNL, 0, f, 1.0f, 0.0f);
    Rider_GiveInvincibility(p, p->attr.kirby->spin_invincible_frames);
    p->think = (void*)rdKirbySpinTurn_NewAttackSerial;
}

void rdKirbySpinTurn_Anim(RdWork* p) {
    if (MachineGObj_IsPanelQuickSpin(p->machine_gobj) == 0) {
        rdKirbySpinTurnEnd_Enter(p);
    }
}

void rdKirbySpinTurn_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) return;
    if (rdKirbyTornadoSpinStart_CheckEnter(p) != 0) return;
}

void rdKirbySpinTurn_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbySpinTurn_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbySpinTurn_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbySpinTurn_Cam(RdWork* p) {
    rdRun_Cam(p);
}
