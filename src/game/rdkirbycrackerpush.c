#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/machine.h"

void rdKirbyCrackerPush_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_CRACKERPUSH, -1, 0, p->act.firecracker.timer * p->act.firecracker.anim_rate, p->act.firecracker.anim_rate, 0.0f);
    p->trigger_cb = rdKirbyCrackerPush_Trigger;
    p->state_on_interrupt = rdKirbyCracker_OnInterrupt;
    p->state_on_damage = rdKirbyCracker_OnDamage;
}

void rdKirbyCrackerPush_Anim(RdWork* p)
{
}

void rdKirbyCrackerPush_Input(RdWork* p) {
    f32 a;
    f32 b;
    Rider_ApplyStickCurves(p, &a, &b);
    MachineGObj_SetInput(p->machine_gobj, b, a, 1);
    if (rdKirbyGetOff_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyCrackerPush_Phys(RdWork* p) {
    rdKirbyCrackerRun_Phys(p);
}

void rdKirbyCrackerPush_Coll(RdWork* p) {
    rdKirbyCrackerRun_Coll(p);
}

void rdKirbyCrackerPush_PostColl(RdWork* p) {
    rdKirbyCrackerRun_PostColl(p);
}

void rdKirbyCrackerPush_Trigger(RdWork* p) {
    if (rdKirbyCracker_UpdateFire(p) == 0 && p->act.firecracker.shots_left != 0) {
        if (rdKirbyCrackerPushEnd_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdKirbyCrackerPush_Cam(RdWork* p) {
    rdKirbyCrackerRun_Cam(p);
}
