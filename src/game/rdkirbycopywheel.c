#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/vcgenerator.h"
#include "game/machine.h"
#include "game/hitcoll.h"

void rdKirbyCopyWheel_Init(RdWork* p) {
    Rider_SetCopyKind(p, 1, 0);
    p->hidden = 1;
    p->ability_on_interrupt = rdKirbyCopyWheel_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyWheel_OnDamage;
    p->kv.kirby.cb_ability_tick = rdKirbyCopyWheel_Tick;
    Rider_SetCopyTimer(p, p->attr.kirby->wheel_copy_time);
    p->ability.wheel.is_bike = MachineGObj_GetKind(p->machine_gobj);
    p->ability.wheel.machine_kind = MachineGObj_GetMachineKind(p->machine_gobj);
    p->ability.wheel.gen_index = MachineGObj_GetGenIndex(p->machine_gobj);
    p->ability.wheel.timed_vanish = MachineGObj_IsTimedVanish(p->machine_gobj);
    vcGeneratorAddExist(vcMakeKind(p->ability.wheel.is_bike, p->ability.wheel.machine_kind), p->ability.wheel.gen_index, p->ability.wheel.timed_vanish);
    Rider_ReplaceMachineForAbility(p, 1, 1, 1, rdKirby_GetMaterialColor(p));
}

void rdKirbyCopyWheel_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer == 0) {
        rdKirbyCopyWheel_Remove(p);
        rdKirbySitDown_Enter(p);
    }
}

void rdKirbyCopyWheel_Trigger(RdWork* p) {
    HitCapsule* hit = &p->coll->slots[3];
    collision_UpdateMotionDescFromModel(hit, p->base_scale);
    collision_ContactSlotsTickLifetimes(hit);
}

void rdKirbyCopyWheel_Remove(RdWork* p) {
    p->hidden = 0;
    rdKirbyCopy_Remove(p);
    clobject_DisableHitSlot(p->coll, 3);
    p->coll->mask &= ~8;
    if (!p->ko) {
        Rider_ReplaceMachineForAbility(p, p->ability.wheel.is_bike, p->ability.wheel.machine_kind, 0, 0);
    } else {
        vcGeneratorRemoveExist(vcMakeKind(p->ability.wheel.is_bike, p->ability.wheel.machine_kind), p->ability.wheel.gen_index, p->ability.wheel.timed_vanish);
    }
}

void rdKirbyCopyWheel_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->ability_on_recover = rdKirbyCopyWheel_OnRecover;
    clobject_DisableHitSlot(p->coll, 3);
}

void rdKirbyCopyWheel_OnRecover(RdWork* p) {
    Hit_SetActive(&p->coll->slots[3]);
}

void rdKirbyCopyWheel_OnInterrupt(RdWork* p) {
    p->hidden = 0;
    rdKirbyCopy_Remove(p);
    clobject_DisableHitSlot(p->coll, 3);
    p->coll->mask &= ~8;
    if (!p->ko) {
        Rider_ReplaceMachineForAbility(p, p->ability.wheel.is_bike, p->ability.wheel.machine_kind, 0, 0);
    } else {
        vcGeneratorRemoveExist(vcMakeKind(p->ability.wheel.is_bike, p->ability.wheel.machine_kind), p->ability.wheel.gen_index, p->ability.wheel.timed_vanish);
    }
}
