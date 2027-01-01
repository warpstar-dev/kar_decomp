#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdKirbyCopyBomb_Remove(RdWork* p) {
    rdKirbyCopyBomb_RemoveHat();
    rdKirbyCopy_Remove(p);
}

void Rider_DropBomb(RdWork* p) {
    Vec3 v;
    if (p->ability.bomb.bomb != NULL) {
        v.x = v.y = v.z = 0.0f;
        Rider_ThrowBomb(p->ability.bomb.bomb, &v, 0);
    }
}

f32 Rider_GetBombChargeRatio(RdWork* p) {
    return (f32)p->ability.bomb.charge / (f32)p->attr.kirby->bomb_charge_max;
}
