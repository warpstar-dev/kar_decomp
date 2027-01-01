#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"
#include "game/lbairride.h"
#include "game/rdsignal.h"

void rdKirbyGordoGet_Start(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_GORDOGET, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyGordo_OnInterrupt;
    p->state_on_damage = rdKirbyGordo_OnDamage;
    p->act.gordo.gordo = 0;
    p->act.gordo.throws_left = p->attr.kirby->gordo_throws;
}

void rdKirbyGordoGet_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_GORDOGET, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyGordo_OnInterrupt;
    p->state_on_damage = rdKirbyGordo_OnDamage;
    p->act.gordo.gordo = 0;
}

void rdKirbyGordoGet_Anim(RdWork* p) {
    if (rdTestClearFireSignal(p)) {
        p->act.gordo.gordo = Rider_CreateGordo(p);
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyGordoRun_Enter(p);
    }
}

void rdKirbyGordoGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyGordoGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyGordoGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyGordoGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyGordoGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyGordo_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyGordo_OnInterrupt(p);
}

void rdKirbyGordo_OnInterrupt(RdWork* p) {
    Vec3 w;
    Vec3 v;
    if (p->act.gordo.gordo != NULL) {
        v.x = v.y = v.z = 0.0f;
        JObj_GetWorldPosition(p->parts[p->data->model->weapon_part].jobj, NULL, &w);
        Rider_ThrowGordo(p->act.gordo.gordo, &v, &w);
    }
    Rider_ClearPowerup(p);
}
