#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdDededeSpinTurnEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_SPINTURNEND, p->motion_id == RDDEDEDEMOTION_SPINTURNL ? RDDEDEDEMOTION_SPINTURNLEND : RDDEDEDEMOTION_SPINTURNREND, 0, 0.0f, 1.0f, 0.0f);
}

void rdDededeSpinTurnEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDedede_EnterDefaultState(p);
    }
}

void rdDededeSpinTurnEnd_Input(RdWork* p) {
    rdDededeSpinTurn_Input(p);
}

void rdDededeSpinTurnEnd_Phys(RdWork* p) {
    rdDededeSpinTurn_Phys(p);
}

void rdDededeSpinTurnEnd_Coll(RdWork* p) {
    rdDededeSpinTurn_Coll(p);
}

void rdDededeSpinTurnEnd_PostColl(RdWork* p) {
    rdDededeSpinTurn_PostColl(p);
}

void rdDededeSpinTurnEnd_Cam(RdWork* p) {
    rdDededeSpinTurn_Cam(p);
}
