#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/sfxid.h"
#include "game/machine.h"
#include "game/rdstate.h"
#include "game/rdsignal.h"

s32 rdKirbyWingPitchUp_CheckEnter(RdWork* p) {
    if (p->nml_stickY < -p->attr.kirby->wing_stick_y) {
        rdKirbyWingPitchUp_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyWingPitchUp_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, 0x66, -1, 0, 0.0f, 1.0f, 0.0f);
    p->motion_frames_left = Rider_GetMotionFrames(p, RDKIRBYMOTION_WINGPITCHU);
}

void rdKirbyWingPitchUp_Anim(RdWork* p) {
    if (rdTestClearFrameSignal(p)) {
        Rider_PlaySFX(p, SFX_cp_wing_wing1, 1.0f);
        if (p->machine_gobj != NULL) {
            MachineGObj_RequestCopyWingFallEffect(p->machine_gobj);
        }
    }
    if (p->motion_frames_left != 0) {
        p->motion_frames_left = p->motion_frames_left - 1;
    }
}

void rdKirbyWingPitchUp_Input(RdWork* p) {
    rdPitch_Input(p);
    if (rdKirbyWing_CheckResume(p) == 0 && p->motion_frames_left == 0 && rdKirbyWingPitchDown_CheckEnter(p) == 0 &&
        p->nml_stickY > -p->attr.kirby->wing_stick_y && rdKirbyFly_CheckEnter(p) == 0) {
        rdKirbyRun_Enter(p);
    }
}

void rdKirbyWingPitchUp_Phys(RdWork* p) {
    rdPitch_Phys(p);
}

void rdKirbyWingPitchUp_Coll(RdWork* p) {
    rdPitch_Coll();
}

void rdKirbyWingPitchUp_PostColl(RdWork* p) {
    rdPitch_PostColl(p);
    if (rdKirbyRebound_CheckEnter(p) == 0 && rdKirbyLanding_CheckEnter(p) == 0 && rdKirbyDrop_CheckEnter(p) == 0 && Rider_GetMachineGroundOrAir(p) == 0) {
        rdKirbyRun_Enter(p);
    }
}

void rdKirbyWingPitchUp_Cam(RdWork* p) {
    rdPitch_Cam(p);
}
