#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"
#include "game/rdsignal.h"

s32 rdKirbyTimeBomb_CheckBlast(RdWork* p) {
    if (p->act.id48.bomb != NULL && Rider_IsTimeBombBlastAttached(p->act.id48.bomb) != 0) {
        rdKirby_EnterDefaultState(p);
        Rider_ClearPowerup(p);
        return 1;
    }
    return 0;
}

void rdKirbyTimeBombGet_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_TIMEBOMBGET, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyTimeBomb_OnInterrupt;
    p->state_on_damage = rdKirbyTimeBomb_OnDamage;
    p->act.id48.bomb = 0;
}

void rdKirbyTimeBombGet_Anim(RdWork* p) {
    if (rdTestClearFireSignal(p)) {
        p->act.id48.bomb = Rider_CreateTimeBomb(p);
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyTimeBombRun_Enter(p);
    }
}

void rdKirbyTimeBombGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyTimeBombGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyTimeBombGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyTimeBombGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyTimeBombGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyTimeBomb_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyTimeBomb_OnInterrupt(p);
}

void rdKirbyTimeBomb_OnInterrupt(RdWork* p) {
    Vec3 v;
    if (p->act.id48.bomb != NULL) {
        v.x = v.y = v.z = 0.0f;
        Rider_ThrowTimeBomb(p->act.id48.bomb, &v);
    }
    Rider_ClearPowerup(p);
}
