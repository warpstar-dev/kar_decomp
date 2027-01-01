#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

s32 rdMetaKnightSpinTurn_CheckEnter(RdWork* p) {
    if (MachineGObj_ConsumePanelQuickSpinStart(p->machine_gobj) != 0) {
        rdMetaKnightSpinTurn_Enter(p, MachineGObj_GetQuickSpinDir(p->machine_gobj));
        return 1;
    }
    return 0;
}

void rdMetaKnight_NewAttackSerial(RdWork* p) {
    RiderGObj_NewAttackSerial(p->gobj);
}

void rdMetaKnightSpinTurn_Enter(RdWork* p, s32 d) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_SPINTURN, d > 0 ? RDMETAKNIGHTMOTION_SPINTURNR : RDMETAKNIGHTMOTION_SPINTURNL, 0, 0.0f, 1.0f, 0.0f);
    Rider_GiveInvincibility(p, p->attr.metaknight->spin_invincible_frames);
    p->think = rdMetaKnight_NewAttackSerial;
}

void rdMetaKnightSpinTurn_Anim(RdWork* p) {
    if (MachineGObj_IsPanelQuickSpin(p->machine_gobj) == 0) {
        rdMetaKnightSpinTurnEnd_Enter(p);
    }
}

void rdMetaKnightSpinTurn_Input(struct RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdMetaKnightSpinTurn_Phys(struct RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdMetaKnightSpinTurn_Coll(struct RdWork* p) {
    rdRun_Coll(p);
}

void rdMetaKnightSpinTurn_PostColl(struct RdWork* p) {
    rdRun_PostColl(p);
}

void rdMetaKnightSpinTurn_Cam(struct RdWork* p) {
    rdRun_Cam(p);
}
