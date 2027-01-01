#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/machine.h"

s32 rdDededeQuickSpinTurn_CheckEnter(RdWork* p) {
    s32 dir;
    if (Rider_CheckQuickSpinInput(p, &dir) != 0) {
        rdDededeQuickSpinTurn_Enter(p, dir);
        return 1;
    }
    return 0;
}

void rdDededeQuickSpinTurn_Enter(RdWork* p, s32 d) {
    Rider_ActionStateChange(p, RDDEDEDE_QUICKSPINTURN, d > 0 ? RDDEDEDEMOTION_QUICKSPINTURNR : RDDEDEDEMOTION_QUICKSPINTURNL, 0, 0.0f, 1.0f, 0.0f);
    Rider_StartMachineQuickSpin(p, p->motion_id == RDDEDEDEMOTION_QUICKSPINTURNL ? -1 : 1);
    p->mv.quick_spin_turn.xA38 = 0;
}

void rdDededeQuickSpinTurn_Anim(RdWork* p) {
    if (MachineGObj_IsInputQuickSpin(p->machine_gobj) == 0) {
        rdDedede_EnterDefaultState(p);
    }
}

void rdDededeQuickSpinTurn_Input(RdWork* p) {
    rdDededeSpinTurn_Input(p);
}

void rdDededeQuickSpinTurn_Phys(RdWork* p) {
    rdDededeSpinTurn_Phys(p);
}

void rdDededeQuickSpinTurn_Coll(RdWork* p) {
    rdDededeSpinTurn_Coll(p);
}

void rdDededeQuickSpinTurn_PostColl(RdWork* p) {
    rdDededeSpinTurn_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeQuickSpinTurn_Cam(RdWork* p) {
    rdDededeSpinTurn_Cam(p);
}
