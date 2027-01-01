#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"
#include "game/efrequest.h"
#include "game/rdsignal.h"

void rdKirbySpit_Enter(RdWork* p, s32 multi) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_SPIT, -1, 2, 0.0f, 1.0f, 0.0f);
    p->trigger_cb = rdKirbySpit_Shoot;
    p->kv.kirby.hold.multi = multi;
    p->kv.kirby.hold.ability = 0;
}

void rdKirbySpit_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbySpit_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbySpit_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbySpit_Coll(RdWork* p)
{
}

void rdKirbySpit_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbySpit_Shoot(RdWork* p) {
    if (rdTestClearFireSignal(p) != 0) {
        if (p->kv.kirby.hold.ability != 0) {
            Rider_CreateSpitAbility(p);
        } else {
            Rider_CreateSpit(p, p->kv.kirby.hold.multi);
            efRequest(p->gobj, EfKind_Stardanshot, p->ef_group[0], 0xC8, p->parts[18].jobj);
        }
    }
}

void rdKirbySpit_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
