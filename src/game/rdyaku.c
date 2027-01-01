#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/hitcoll.h"
#include "game/grwork.h"
#include "game/rider.h"

s32 Rider_CheckYakuOverlap(struct RdWork* p, HitCapsule* hit, void (*cb)(struct RdWork*)) {
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        if (clobject_SlotOverlapsObject(hit, ((GroundYaku*)gobj->user_data)->hit_coll)) {
            cb(p);
            return 1;
        }
    }
    return 0;
}
