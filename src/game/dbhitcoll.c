#include "types.h"
#include "game/hitcoll.h"

s32 Hit_DrawCollision(HitObject* o, u32 blend) {
    s32 kind;
    s32 ret;
    s32 i;

    ret = 0;
    for (i = 0; i < o->nSlots; i++) {
        if (Hit_DrawCapsule(&o->slots[i], blend, o->scale) != 0) {
            ret = 1;
        }
    }
    kind = clobject_GetLinkedEffectiveState(o);
    if (kind == 0) {
        for (i = 0; i < o->nSegs; i++) {
            if (Hurt_DrawHurtboxByState(&o->segs[i], blend, o->scale) != 0) {
                ret = 1;
            }
        }
    } else {
        for (i = 0; i < o->nSegs; i++) {
            if (Hurt_DrawHurtbox(&o->segs[i], kind, blend, o->scale) != 0) {
                ret = 1;
            }
        }
    }
    return ret;
}
