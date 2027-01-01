#include "types.h"
#include "game/rddata.h"
#include "game/machine.h"
#include "game/vcwork.h"
#include "game/rider.h"
#include "game/hitcoll.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/rdwork.h"

f32 vcGetIceMashTime(void) {
    return stc_rdCommonParam->ice_mash_time;
}

f32 vcGetRiderDamageScale(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return RiderGObj_GetDamageScale(p->rider_gobj);
    }
    return 1.0f;
}

f32 vcGetIceMashStep(void) {
    return stc_rdCommonParam->ice_mash_step;
}

f32 vcGetIceMashDecay(void) {
    return stc_rdCommonParam->ice_mash_decay;
}

f32 vcCalcIceTimerReduction(HitDamage* damage) {
    return stc_rdCommonParam->ice_mash_damage * damage->taken;
}

f32 vcGetSleepMashTime(void) {
    return stc_rdCommonParam->sleep_mash_time;
}

f32 vcGetSleepMashStep(void) {
    return stc_rdCommonParam->sleep_mash_step;
}

f32 vcGetSleepMashDecay(void) {
    return stc_rdCommonParam->sleep_mash_decay;
}

s32 vcRiderHasTornado(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return Rider_HasTornado(p->rider_gobj->user_data);
    }
    return 0;
}

s32 vcRiderHasMininado(VcWork* p) {
    if (p->rider_gobj != NULL) {
        return Rider_HasMininado(p->rider_gobj->user_data);
    }
    return 0;
}

s32 vcUpdateMash(VcWork* p, f32 dt) {
    if (p->rider_gobj != NULL) {
        return RdMash_Update(p->rider_gobj->user_data, &p->mash, dt);
    }
    return 0;
}

void vcStartMash(VcWork* p, s32 a, s32 b) {
    RdMash_Start(&p->mash, a, b, 1);
}

void vcClearMashCount(VcWork* d) {
    RdMash_ClearCount(&d->mash);
}

void vcClearMashChanged(VcWork* d) {
    RdMash_ClearChanged(&d->mash);
}
