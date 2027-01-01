#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/mpcoll.h"

void rdKirbyDrawEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_DRAWEND, -1, 2, 0.0f, 1.0f, 0.0f);
    efRequest(p->gobj, EfKind_SuikomiEnd, p->ef_group[1], 0xC8, p->parts[18].jobj);
}

void rdKirbyDrawEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyDrawEnd_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyDrawEnd_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdKirbyDrawEnd_Coll(RdWork* p) {
    rdKirbyDraw_Coll(p);
}

void rdKirbyDrawEnd_PostColl(RdWork* p) {
    rdKirbyDraw_PostColl(p);
}

void rdKirbyDrawEnd_Cam(RdWork* p) {
    rdKirbyDraw_Cam(p);
}
