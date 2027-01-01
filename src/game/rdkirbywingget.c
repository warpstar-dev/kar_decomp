#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/vcgenerator.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdKirbyWingGet_Enter(RdWork* p) {
    rdKirbyCopyWing_GiveHat(p);
    Rider_ActionStateChange(p, RDKIRBY_WINGGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 10, 1);
    Rider_SetCopyTimer(p, p->attr.kirby->wing_copy_time);
    p->ability_on_interrupt = rdKirbyCopyWing_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyWing_OnDamage;
    p->has_wings = 1;
    p->kv.kirby.cb_ability_tick = rdKirbyCopyWing_Tick;
    p->ability.bird.is_bike = MachineGObj_GetKind(p->machine_gobj);
    p->ability.bird.machine_kind = MachineGObj_GetMachineKind(p->machine_gobj);
    p->ability.bird.gen_index = MachineGObj_GetGenIndex(p->machine_gobj);
    p->ability.bird.timed_vanish = MachineGObj_IsTimedVanish(p->machine_gobj);
    vcGeneratorAddExist(vcMakeKind(p->ability.bird.is_bike, p->ability.bird.machine_kind), p->ability.bird.gen_index, p->ability.bird.timed_vanish);
    Rider_ReplaceMachineForAbility(p, 0, 0x11, 1, 0);
}

void rdKirbyWingGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyWingGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyWingGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyWingGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyWingGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyWingGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}
