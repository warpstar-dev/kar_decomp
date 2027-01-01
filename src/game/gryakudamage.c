#include "types.h"
#include "game/grwork.h"
#include "game/gryakulib.h"

void grYakuAddDamage(GroundYaku* d, f32 f) {
    d->damage += f;
    if (d->damage > 9999.0f) {
        d->damage = 9999.0f;
    }
}

void fn_gryakulib_NoopCallback(struct HSD_GObj* gobj, struct HitDamage* damage) {
}
