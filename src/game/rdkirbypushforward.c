#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

void rdKirbyPushForward_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_PUSHFORWARD, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyPushForward_Anim(RdWork* p) {
    rdPushForward_Anim(p);
}

void rdKirbyPushForward_Input(RdWork* p) {
    rdPushForward_Input(p);
    if (Rider_IsAButtonReleased(p) != 0) {
        rdKirbyPushEnd_EnterAtStart(p);
    } else if (Rider_IsMachinePushForwardEnded(p) != 0) {
        rdKirbyPush_EnterAtStart(p, 0);
    }
}

void rdKirbyPushForward_Phys(RdWork* p) {
    rdPushForward_Phys(p);
}

void rdKirbyPushForward_Coll(RdWork* p) {
    rdPushForward_Coll();
}

void rdKirbyPushForward_PostColl(RdWork* p) {
    rdPushForward_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
}

void rdKirbyPushForward_Cam(RdWork* p) {
    rdPushForward_Cam(p);
}
