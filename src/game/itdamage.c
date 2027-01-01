#include "types.h"
#include "game/itwork.h"
#include "game/itdata.h"

void Item_AddDamage(ItWork* p, f32 dmg) {
    p->damage = (s32)((f32) p->damage + dmg);
    if (p->damage > 0x270f) {
        p->damage = 0x270f;
    }
}
