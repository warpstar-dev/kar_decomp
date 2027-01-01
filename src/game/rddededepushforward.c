#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

void rdDededePushForward_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_PUSHFORWARD, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdDededePushForward_Anim(RdWork* p) {
    rdPushForward_Anim(p);
}

void rdDededePushForward_Input(RdWork* p) {
    rdPushForward_Input(p);
    if (Rider_IsAButtonReleased(p) != 0) {
        rdDededePushEnd_EnterAtStart(p);
    } else if (Rider_IsMachinePushForwardEnded(p) != 0) {
        rdDededePush_EnterAtStart(p);
    }
}

void rdDededePushForward_Phys(RdWork* p) {
    rdPushForward_Phys(p);
}

void rdDededePushForward_Coll(RdWork* p) {
    rdPushForward_Coll();
}

void rdDededePushForward_PostColl(RdWork* p) {
    rdPushForward_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededePushForward_Cam(RdWork* p) {
    rdPushForward_Cam(p);
}
