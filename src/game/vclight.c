#include "types.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/vcwork.h"
#include "game/lbcolanim.h"
#include "game/machine.h"
#include "game/lbarealight.h"
#include "game/rdwork.h"
#include "game/rider.h"

void vcInitColAnim(VcWork* p) {
    lbcolanim_Init(&p->colanim, rdStageLObj, rdInfiniteLObj);
}

void vcApplyLightUser(VcWork* p) {
    GXColor amb;
    GXColor dif;
    Vec3 pos;
    if (rdStageLObj != NULL) {
        lbarealight_GetUserAmbDif(p->light_user, &amb, &dif, &pos);
        HSD_LObjSetColor(rdAmbientLObj, amb);
        HSD_LObjSetColor(rdInfiniteLObj, dif);
        HSD_LObjSetPosition(rdInfiniteLObj, &pos);
    }
}

void vcResolveTopColAnim(VcWork* p, s32 a) {
    if (p->rider_gobj != NULL && Rider_GetColAnimId(p->rider_gobj->user_data) != 0) {
        s32 n = Rider_GetColAnimPrio(p->rider_gobj->user_data);
        if (vcGetColAnimPrio(p) <= n) {
            Rider_ResolveColAnim(p->rider_gobj->user_data, a);
            p->colanim_on_rider = 1;
        }
    }
    if (!p->colanim_on_rider) {
        vcResolveColAnim(p, a);
    }
}

void vcClearResolvedColAnim(VcWork* p) {
    if (p->colanim_on_rider) {
        Rider_ClearCurrentColAnim(p->rider_gobj->user_data);
        p->colanim_on_rider = 0;
    } else {
        vcClearCurrentColAnim(p);
    }
}
