#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/mpcoll.h"

void rdAttack_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdAttack_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdAttack_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdAttack_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdAttack_Cam(RdWork* p) {
    rdRun_Cam(p);
}
