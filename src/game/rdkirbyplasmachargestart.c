#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/sfxid.h"

s32 rdKirbyPlasmaChargeStart_CheckEnter(RdWork* p) {
    if (p->copy_kind == COPYKIND_PLASMA) {
        if (rdKirbyPlasmaShoot_CheckEnter(p) != 0) {
            return 1;
        }
        if (p->button & 0x100) {
            rdKirbyPlasmaChargeStart_Enter(p);
            return 1;
        }
    }
    return 0;
}

void rdKirbyPlasmaChargeStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x5E, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_StartStateSFX(p, SFX_cp_plasma_tame_lp, 1.0f);
}

void rdKirbyPlasmaChargeStart_Anim(RdWork* p) {
    fn_801B2E50();
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyPlasmaCharge_Enter(p);
    }
}

void rdKirbyPlasmaChargeStart_Input(RdWork* p) {
    rdKirbyPlasmaCharge_SetMachineInput(p);
    if (rdKirbyGetOff_CheckEnter(p) != 0 || rdKirbyPlasmaShoot_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyPlasmaChargeStart_Phys(RdWork* p) {
    rdKirbyPlasmaCharge_Phys(p);
}

void rdKirbyPlasmaChargeStart_Coll(RdWork* p) {
    rdKirbyPlasmaCharge_Coll(p);
}

void rdKirbyPlasmaChargeStart_PostColl(RdWork* p) {
    rdKirbyPlasmaCharge_PostColl(p);
}

void rdKirbyPlasmaChargeStart_Cam(RdWork* p) {
    rdKirbyPlasmaCharge_Cam(p);
}
