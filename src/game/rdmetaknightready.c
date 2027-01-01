#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"

void rdMetaKnightReady_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_READY, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightReady_Anim(struct RdWork* p)
{
}

void rdMetaKnightReady_Input(struct RdWork* p) {
    if (rdMetaKnightReadyPushStart_CheckEnter(p) == 0) {
        return;
    }
}

void rdMetaKnightReady_Phys(struct RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdMetaKnightReady_Coll(struct RdWork* p)
{
}

void rdMetaKnightReady_PostColl(struct RdWork* p) {
    Rider_FollowMachine(p);
}

void rdMetaKnightReady_Cam(struct RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
