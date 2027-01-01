#include "types.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/hitcoll.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

void vcBlueImpulseWait_Enter(VcWork* p) {
    Machine_ActionStateChange(p, 6, -1, 0, 0.0f, 1.0f);
    HurtData_BeginIntangibility(p->coll);
    vcDisableColl(p);
    p->model_hidden = 1;
    p->no_shadow = 1;
}

void vcBlueImpulseWait_Anim(struct VcWork* p)
{
}

void vcBlueImpulseWait_Input(struct VcWork* p)
{
}

void vcBlueImpulseWait_Phys(struct VcWork* p)
{
}

void vcBlueImpulseWait_Coll(struct VcWork* p)
{
}
