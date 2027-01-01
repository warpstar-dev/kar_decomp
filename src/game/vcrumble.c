#include "types.h"
#include "game/vcwork.h"
#include "game/rider.h"
#include "game/machine.h"

void vcStartRumble(VcWork* p, s32 a, s32 b) {
    struct HSD_GObj* q = p->rider_gobj;
    if (q != NULL) {
        RiderGObj_StartRumble(q, a, b);
    }
}

void vcStopRumble(VcWork* p, s32 id) {
    struct HSD_GObj* q = p->rider_gobj;
    if (q != NULL) {
        RiderGObj_StopRumble(q, id);
    }
}
