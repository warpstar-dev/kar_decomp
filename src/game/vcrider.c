#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/rdwork.h"
#include "game/vcwork.h"
#include "game/rider.h"
#include "game/machine.h"

f32 vcGetRiderStickY(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return Rider_GetNmlStickY(p->rider_gobj->user_data);
    }
    return 0.0f;
}

s32 Machine_GetRiderKind(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return Rider_GetKind(p->rider_gobj);
    }
    return -1;
}

s32 Machine_GetRiderColor(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return RiderGObj_GetColor(p->rider_gobj);
    }
    return -1;
}

void vcSetLastRider(VcWork* p, HSD_GObj* last_rider) {
    HSD_GObj* c = p->last_rider;
    if (c != NULL && c != last_rider) {
        RiderGObj_ResetStartingMachine(c, p->gobj);
    }
    p->last_rider = last_rider;
}

void vcClearLastRider(VcWork* p) {
    if (p->last_rider != NULL) {
        RiderGObj_ResetStartingMachine(p->last_rider, p->gobj);
    }
    p->last_rider = NULL;
}
