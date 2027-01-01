#include "types.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/rider.h"

void rdMetaKnightPushForward_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_PUSHFORWARD, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightPushForward_Anim(struct RdWork* p) {
    rdPushForward_Anim(p);
}

void rdMetaKnightPushForward_Input(RdWork* p) {
    rdPushForward_Input(p);
    if (Rider_IsAButtonReleased(p) != 0) {
        rdMetaKnightPushEnd_EnterAtStart(p);
    } else if (Rider_IsMachinePushForwardEnded(p) != 0) {
        rdMetaKnightPush_EnterAtStart(p);
    }
}

void rdMetaKnightPushForward_Phys(struct RdWork* p) {
    rdPushForward_Phys(p);
}

void rdMetaKnightPushForward_Coll(struct RdWork* p) {
    rdPushForward_Coll();
}

void rdMetaKnightPushForward_PostColl(RdWork* p) {
    rdPushForward_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightPushForward_Cam(struct RdWork* p) {
    rdPushForward_Cam(p);
}
