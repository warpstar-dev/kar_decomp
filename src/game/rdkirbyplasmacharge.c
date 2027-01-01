#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdKirbyPlasmaCharge_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x5F, -1, 0x20, 0.0f, 1.0f, 0.0f);
}

void fn_801B2E50(void)
{
}

void rdKirbyPlasmaCharge_Anim(RdWork* p)
{
}

void rdKirbyPlasmaCharge_SetMachineInput(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 1);
}

void rdKirbyPlasmaCharge_Input(RdWork* p) {
    f32 y;
    f32 x;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 1);
    if (rdKirbyGetOff_CheckEnter(p) == 0 && rdKirbyPlasmaShoot_CheckEnter(p) == 0 && rdKirbyRun_CheckEnter(p) != 0) {
        p->var_idle_spark = 0;
        p->ability.plasma.var_charge = (f32)p->attr.kirby->var_plasma_charge_max;
    }
}

void rdKirbyPlasmaCharge_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyPlasmaCharge_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyPlasmaCharge_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyPlasmaCharge_Cam(RdWork* p) {
    rdRun_Cam(p);
}
