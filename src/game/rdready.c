#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdReady_Enter(RdWork* p) {
    RdWorkFn f = rdKindDescTable[p->kind]->ready_enter;
    if (f != NULL) {
        f(p);
    }
}

void Rider_RaceStart(RdWork* rd) {
    RdWorkFn f = rdKindDescTable[rd->kind]->race_start;
    if (f != NULL) {
        f(rd);
    }
}
