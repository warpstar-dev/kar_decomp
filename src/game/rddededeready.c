#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"

void rdDededeReady_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_READY, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdDededeReady_Anim(RdWork* p)
{
}

void rdDededeReady_Input(RdWork* p) {
    if (rdDededeReadyPushStart_CheckEnter(p) == 0) {
        return;
    }
}

void rdDededeReady_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDededeReady_Coll(RdWork* p)
{
}

void rdDededeReady_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdDededeReady_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
