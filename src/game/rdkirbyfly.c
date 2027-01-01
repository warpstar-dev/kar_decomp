#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/sfxid.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/rdsignal.h"

s32 rdKirbyFly_CheckEnter(RdWork* p) {
    if (Rider_GetMachineGroundOrAir(p) == 1) {
        rdKirbyFly_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyFly_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_FLY, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 4;
    rdFly_Enter(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

static inline f32 myabs(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void rdKirbyFly_Anim(RdWork* p) {
    rdFly_Anim(p);
    if (p->wing) {
        if (rdKirbyWingPitchUp_CheckEnter(p) != 0) return;
        if (rdKirbyWingPitchDown_CheckEnter(p) != 0) return;
        {
            f32 f = p->turn_blend;
            RdKirbyAttr* d = p->attr.kirby;
            if (myabs(f) < d->wing_flap_turn_max) {
                if (rdTestClearFrameSignal(p)) {
                    Rider_PlaySFX(p, SFX_cp_wing_wing1, 1.0f);
                    if (p->machine_gobj != NULL) {
                        MachineGObj_RequestCopyWingFallEffect(p->machine_gobj);
                    }
                }
            }
        }
    }
}

void rdKirbyFly_Input(RdWork* p) {
    rdFly_Input(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) return;
    if (rdKirbyPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) return;
}

void rdKirbyFly_Phys(RdWork* p) {
    rdFly_Phys(p);
}

void rdKirbyFly_Coll(RdWork* p) {
    rdFly_Coll();
}

void rdKirbyFly_PostColl(RdWork* p) {
    rdFly_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
    if (rdKirbyRebound_CheckEnter(p) != 0) return;
    if (rdKirbyLanding_CheckEnter(p) != 0) return;
    if (rdKirbyDrop_CheckEnter(p) != 0) return;
    if (Rider_GetMachineGroundOrAir(p) != 0) return;
    rdKirby_EnterDefaultState(p);
}

void rdKirbyFly_Cam(RdWork* p) {
    rdFly_Cam(p);
}
