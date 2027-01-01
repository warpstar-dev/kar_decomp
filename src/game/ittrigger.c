#include "types.h"
#include "game/flagbits.h"
#include "game/itwork.h"
#include "game/hitcoll.h"
#include "game/itdata.h"
#include "sysdolphin/baselib/gobjtypes.h"

void Item_InitTrigger(ItWork* p) {
    HitTriggerSrc* q = p->data->trigger;
    if (q != NULL) {
        Trigger_Init(&p->hit_trigger, &q->desc, p->joints[q->joint], p->scale, 50.0f);
        p->trigger_off = 0;
    } else {
        Hit_SetInactive(&p->hit_trigger.hit);
    }
}

void Item_UpdateTrigger(ItWork* p) { Trigger_UpdateMotion(&p->hit_trigger, p->scale, 50.0f); }

void Item_DisableTrigger(HSD_GObj* gobj) {
    ((ItWork*) gobj->user_data)->trigger_off = 1;
}
