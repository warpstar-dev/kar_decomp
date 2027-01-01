#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/rdcommonstate.h"

void rdWait_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_WAIT, -1, 0, 0.0f, 1.0f,
                               0.0f);
    p->state_hidden = 1;
    p->no_hit_coll = 1;
}

void rdWait_Anim(RdWork* p)
{
}

void rdWait_Input(RdWork* p)
{
}

void rdWait_Phys(RdWork* p)
{
}

void rdWait_Coll(RdWork* p)
{
}

void rdWait_PostColl(RdWork* p)
{
}

void rdWait_Cam(RdWork* p) {
    Rider_UpdateCamFromRider(p);
}
