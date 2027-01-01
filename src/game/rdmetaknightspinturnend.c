#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdMetaKnightSpinTurnEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_SPINTURNEND, p->motion_id == RDMETAKNIGHTMOTION_SPINTURNL ? RDMETAKNIGHTMOTION_SPINTURNLEND : RDMETAKNIGHTMOTION_SPINTURNREND, 0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightSpinTurnEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_EnterDefaultState(p);
    }
}

void rdMetaKnightSpinTurnEnd_Input(struct RdWork* p) {
    rdMetaKnightSpinTurn_Input(p);
}

void rdMetaKnightSpinTurnEnd_Phys(struct RdWork* p) {
    rdMetaKnightSpinTurn_Phys(p);
}

void rdMetaKnightSpinTurnEnd_Coll(struct RdWork* p) {
    rdMetaKnightSpinTurn_Coll(p);
}

void rdMetaKnightSpinTurnEnd_PostColl(struct RdWork* p) {
    rdMetaKnightSpinTurn_PostColl(p);
}

void rdMetaKnightSpinTurnEnd_Cam(struct RdWork* p) {
    rdMetaKnightSpinTurn_Cam(p);
}
