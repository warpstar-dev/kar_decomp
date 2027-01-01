#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/machine.h"

s32 rdMetaKnightQuickSpinTurn_CheckEnter(RdWork* p) {
    s32 x;
    if (Rider_CheckQuickSpinInput(p, &x)) {
        rdMetaKnightQuickSpinTurn_Enter(p, x);
        return 1;
    }
    return 0;
}

void rdMetaKnightQuickSpinTurn_Enter(RdWork* p, s32 d) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_QUICKSPINTURN, d > 0 ? RDMETAKNIGHTMOTION_QUICKSPINTURNR : RDMETAKNIGHTMOTION_QUICKSPINTURNL, 0, 0.0f, 1.0f, 0.0f);
    Rider_StartMachineQuickSpin(p, p->motion_id == RDMETAKNIGHTMOTION_QUICKSPINTURNL ? -1 : 1);
    p->mv.quick_spin_turn.xA38 = 0;
}

void rdMetaKnightQuickSpinTurn_Anim(RdWork* p) {
    if (MachineGObj_IsInputQuickSpin(p->machine_gobj) == 0) {
        rdMetaKnight_EnterDefaultState(p);
    }
}

void rdMetaKnightQuickSpinTurn_Input(struct RdWork* p) {
    rdMetaKnightSpinTurn_Input(p);
}

void rdMetaKnightQuickSpinTurn_Phys(struct RdWork* p) {
    rdMetaKnightSpinTurn_Phys(p);
}

void rdMetaKnightQuickSpinTurn_Coll(struct RdWork* p) {
    rdMetaKnightSpinTurn_Coll(p);
}

void rdMetaKnightQuickSpinTurn_PostColl(RdWork* p) {
    rdMetaKnightSpinTurn_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightQuickSpinTurn_Cam(struct RdWork* p) {
    rdMetaKnightSpinTurn_Cam(p);
}
