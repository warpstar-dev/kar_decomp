#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/hitcoll.h"
#include "game/rdsignal.h"
#include "game/mpcoll.h"

void rdKirbyWheelGet_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_WHEELGET, -1, 0, 0.0f, 1.0f, 0.0f);
    rdKirbyCopyWheel_Init(p);
}

void rdKirbyWheelGet_Anim(RdWork* p) {
    if (rdTestClearFrameSignal(p) != 0) {
        p->coll->mask |= 8;
        p->kv.kirby.cb_ability_trigger = rdKirbyCopyWheel_Trigger;
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyWheelGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyWheelGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyWheelGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyWheelGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyWheelGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}
