#include "types.h"
#include "game/rider.h"
#include "game/machine.h"

void vcLoadHitlagShakeJObj(struct HSD_JObj** o, s32 n) {
    rdLoadHitlagShakeJObj(o, n);
}

void vcRemoveHitlagShakeJObj(struct HSD_JObj** o) {
    rdRemoveHitlagShakeJObj(o);
}

void vcUpdateHitlagShake(struct HSD_JObj** o, struct Vec3* out) {
    rdUpdateHitlagShake(o, out);
}

f32 fn_vcGetHitlagScale(u32 n) {
    return Rider_GetHitlagScale(n);
}
