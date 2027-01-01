#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbySwallow_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_SWALLOW, -1, 2, 0.0f, 1.0f, 0.0f);
}

void rdKirbySwallow_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (Rider_CanStartCopyShuffle(p) == 0 || p->kv.kirby.var_inhaled_ability_count == 1) {
            rdKirby_GiveCopyAbility(p, p->kv.kirby.hold.ability);
        } else {
            rdKirbyCopyShuffle_Init(p, p->kv.kirby.hold.ability);
        }
    }
}

void rdKirbySwallow_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbySwallow_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbySwallow_Coll(RdWork* p)
{
}

void rdKirbySwallow_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbySwallow_Cam(RdWork* p) {
    rdRun_Cam(p);
}
