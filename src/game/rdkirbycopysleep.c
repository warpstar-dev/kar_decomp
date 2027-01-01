#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdKirbyCopySleep_Remove(RdWork* p) {
    p->ability_on_interrupt = NULL;
    p->ability_on_damage = NULL;
    rdKirbyCopySleep_RemoveHat(p);
    rdKirbyCopy_Remove(p);
    Rider_EndMachineSleep(p);
}

void rdKirbyCopySleep_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->ability_on_interrupt = NULL;
    p->ability_on_damage = NULL;
    rdKirbyCopySleep_RemoveHat(p);
    rdKirbyCopy_Remove(p);
    Rider_EndMachineSleep(p);
}

void rdKirbyCopySleep_OnInterrupt(RdWork* p) {
    p->ability_on_interrupt = 0;
    p->ability_on_damage = 0;
    rdKirbyCopySleep_RemoveHat(p);
    rdKirbyCopy_Remove(p);
    Rider_EndMachineSleep(p);
}
