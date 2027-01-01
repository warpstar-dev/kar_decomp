#include "types.h"
#include "game/hitcoll.h"
#include "game/emwork.h"
#include "game/flagbits.h"

void Enemy_UpdateTrigger(EmWork* p) {
    if (p->data->trigger != NULL) {
        collision_UpdateMotionDescFromModel(&p->trigger, p->coll_scale);
    }
}

void Enemy_InitTrigger(EmWork* p) {
    HitInit b;
    HitCapsule* hit = &p->trigger;
    EmTriggerDesc* s = p->data->trigger;
    if (s != NULL) {
        Trigger_ClearParameterStruct(&b);
        b.scale = s->radius;
        b.offset = s->offset;
        b.ignore_scale = 0;
        b.bone_capsule = 0;
        collision_ActivateMotionDesc(hit, &b, ((struct HSD_JObj**)p->joints)[s->joint]);
        if (p->data->trigger != NULL) {
            collision_UpdateMotionDescFromModel(hit, p->coll_scale);
        }
    } else {
        Hit_SetInactive(hit);
    }
}
