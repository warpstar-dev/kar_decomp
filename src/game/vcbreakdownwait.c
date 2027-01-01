#include "types.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "game/vccommonstate.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/sfxid.h"
#include "game/efrequest.h"
#include "game/plwork.h"
#include "game/rider.h"

s32 vcBreakDownWait_CheckEnter(VcWork* p) {
    if (p->rider_body) {
        vcBreakDownWait_Enter(p);
        return 1;
    }
    return 0;
}

void vcBreakDownWait_Enter(VcWork* p) {
    Machine_ActionStateChange(p, 1, -1, 0x20, 0.0f, 1.0f);
    vcClearAllVel(p);
    p->no_shadow = 1;
}

void vcBreakDownWait_Anim(VcWork* p) {
    if (p->rider_gobj == NULL) {
        HSD_GObjFree(p->gobj);
    }
}

void vcBreakDownWait_Input(struct VcWork* p)
{
}

void vcBreakDownWait_Phys(struct VcWork* p)
{
}

void vcBreakDownWait_Coll(struct VcWork* p)
{
}

void vcBreakDown_Explode(VcWork* p) {
    efRequest(NULL, EfKind_P_1_StarBreakAll, 0, 0x64, &p->center);
    if (p->mv.breakdown.ko_ply != 5) {
        RiderGObj_RequestQuakeEffect(plGetRiderGObj(p->mv.breakdown.ko_ply), 2);
    }
    efRequest(NULL, EfKind_QuakeMAll, 0, 0x1FE, 0, &p->pos);
    if (p->mv.breakdown.ko_ply != 5) {
        vcApplyCamFlash(p, 4, 0, 0, p->mv.breakdown.ko_ply);
    }
    vcApplyCamFlash(p, 5, 0, 1, p->mv.breakdown.ko_ply);
    fn_vcPlaySFXUntracked(p, SFX_vehicle_bomb, 1);
    HSD_GObjFree(p->gobj);
}
