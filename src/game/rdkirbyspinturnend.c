#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbySpinTurnEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_SPINTURNEND, p->motion_id == RDKIRBYMOTION_SPINTURNL ? RDKIRBYMOTION_SPINTURNLEND : RDKIRBYMOTION_SPINTURNREND, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbySpinTurnEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (rdKirbyPushStart_CheckEnter(p) == 0) {
            rdKirby_EnterDefaultState(p);
        }
    }
}

void rdKirbySpinTurnEnd_Input(RdWork* p) {
    rdKirbySpinTurn_Input(p);
}

void rdKirbySpinTurnEnd_Phys(RdWork* p) {
    rdKirbySpinTurn_Phys(p);
}

void rdKirbySpinTurnEnd_Coll(RdWork* p) {
    rdKirbySpinTurn_Coll(p);
}

void rdKirbySpinTurnEnd_PostColl(RdWork* p) {
    rdKirbySpinTurn_PostColl(p);
}

void rdKirbySpinTurnEnd_Cam(RdWork* p) {
    rdKirbySpinTurn_Cam(p);
}
