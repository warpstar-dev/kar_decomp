#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/cpdata.h"
#include "game/rdsignal.h"
#include "game/mpcoll.h"

void rdKirbyBombGet_Enter(RdWork* p) {
    cpCheerBombGet((*(u8*)(&p->player)));
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_BOMBGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 4, 1);
    p->state_on_interrupt = rdKirbyBombGet_OnInterrupt;
    p->state_on_damage = rdKirbyBombGet_OnDamage;
    p->ability.bomb.bomb = 0;
    p->ability.bomb.charge = 0;
    rdKirbyCopyBomb_GiveHat(p);
    Rider_SetCopyTimer(p, 0);
}

void rdKirbyBombGet_Anim(RdWork* p) {
    if (rdTestClearFireSignal(p)) {
        p->ability.bomb.bomb = Rider_CreateBomb(p);
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyBombRun_Enter(p);
    }
}

void rdKirbyBombGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyBombGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyBombGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyBombGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyBombGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyBombGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyBombGet_OnInterrupt(p);
}

void rdKirbyBombGet_OnInterrupt(RdWork* p) {
    if (p->ability.bomb.bomb != NULL) {
        Rider_DropBomb(p);
    }
    rdKirbyCopyBomb_Remove(p);
}
