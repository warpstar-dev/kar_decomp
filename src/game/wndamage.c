#include "types.h"
#include "game/wnwork.h"
#include "game/wneffect.h"

void wnAddDamage(WnWork* d, f32 f) {
    d->damage += f;
    if (d->damage > 9999.0f) {
        d->damage = 9999.0f;
    }
}
