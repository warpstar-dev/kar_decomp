#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

s32 rdDededeSpinTurn_CheckEnter(RdWork* p) {
    if (MachineGObj_ConsumePanelQuickSpinStart(p->machine_gobj) != 0) {
        rdDededeSpinTurn_Enter(p, MachineGObj_GetQuickSpinDir(p->machine_gobj));
        return 1;
    }
    return 0;
}

void rdDedede_NewAttackSerial(RdWork* p) {
    RiderGObj_NewAttackSerial(p->gobj);
}

void rdDededeSpinTurn_Enter(RdWork* self, s32 a) {
    if (a > 0) a = 0x6e; else a = 0x6c;
    Rider_ActionStateChange(self, RDDEDEDE_SPINTURN, a, 0, 0.0f, 1.0f, 0.0f);
    Rider_GiveInvincibility(self, self->attr.dedede->spin_invincible_frames);
    self->think = rdDedede_NewAttackSerial;
}

void rdDededeSpinTurn_Anim(RdWork* p) {
    if (MachineGObj_IsPanelQuickSpin(p->machine_gobj) == 0) {
        rdDededeSpinTurnEnd_Enter(p);
    }
}

void rdDededeSpinTurn_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdDededeSpinTurn_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDededeSpinTurn_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdDededeSpinTurn_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdDededeSpinTurn_Cam(RdWork* p) {
    rdRun_Cam(p);
}
