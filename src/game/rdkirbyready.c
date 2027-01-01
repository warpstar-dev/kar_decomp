#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"

void rdKirbyReady_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_READY, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyReady_Anim(RdWork* p)
{
}

void rdKirbyReady_Input(RdWork* p) {
    if (rdKirbyReadyPushStart_CheckEnter(p) == 0) {
        return;
    }
}

void rdKirbyReady_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyReady_Coll(RdWork* p)
{
}

void rdKirbyReady_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdKirbyReady_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
