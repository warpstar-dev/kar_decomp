#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/vcgenerator.h"
#include "game/machine.h"

void rdKirbyCopyWing_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer == 0) {
        rdKirbyCopyWing_Remove(p);
        rdKirbySitDown_Enter(p);
    }
}

void rdKirbyCopyWing_Remove(RdWork* p) {
    rdKirbyCopyWing_RemoveHat(p);
    p->has_wings = 0;
    rdKirbyCopy_Remove(p);
    if (!p->ko) {
        Rider_ReplaceMachineForAbility(p, p->ability.bird.is_bike, p->ability.bird.machine_kind, 0, 0);
    } else {
        vcGeneratorRemoveExist(vcMakeKind(p->ability.bird.is_bike, p->ability.bird.machine_kind), p->ability.bird.gen_index, p->ability.bird.timed_vanish);
    }
}

void rdKirbyCopyWing_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdKirbyCopyWing_OnInterrupt(RdWork* p) {
    rdKirbyCopyWing_RemoveHat(p);
    p->has_wings = 0;
    rdKirbyCopy_Remove(p);
    if (!p->ko) {
        Rider_ReplaceMachineForAbility(p, p->ability.bird.is_bike, p->ability.bird.machine_kind, 0, 0);
    } else {
        vcGeneratorRemoveExist(vcMakeKind(p->ability.bird.is_bike, p->ability.bird.machine_kind), p->ability.bird.gen_index, p->ability.bird.timed_vanish);
    }
}
