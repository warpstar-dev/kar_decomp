#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/hitcoll.h"

s32 Rider_CanUseAbility(RdWork* p) {
    if (Rider_CheckUnableAbility(p) == 0 && Rider_IsMachineQuickSpin(p) == 0) {
        return 1;
    }
    return 0;
}

void Rider_CheckAttackOverlap(RdWork* self, HitCapsule* capsule, void (*cb)(RdWork*)) {
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[10]; gobj != NULL; gobj = gobj->next) {
        if (gobj != self->gobj && clobject_SlotOverlapsObject(capsule, ((RdWork*)gobj->user_data)->coll)) {
            cb(self);
            return;
        }
    }
    if (Rider_CheckEnemyOverlap(self, capsule, cb)) {
        return;
    }
    if (Rider_CheckWeaponOverlap(self, capsule, cb)) {
        return;
    }
    if (Rider_CheckItemOverlap(self, capsule, cb)) {
        return;
    }
    if (Rider_CheckYakuOverlap(self, capsule, cb)) {
        return;
    }
}
