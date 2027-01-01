#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdKirbyWingPitchDown_CheckEnter(RdWork* p) {
    if (p->nml_stickY > p->attr.kirby->wing_stick_y) {
        rdKirbyWingPitchDown_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyWingPitchDown_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x67, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyWingPitchDown_Anim(RdWork* p)
{
}

void rdKirbyWingPitchDown_Input(RdWork* p) {
    rdPitch_Input(p);
    if (rdKirbyWing_CheckResume(p) == 0 && p->motion_frames_left == 0 && rdKirbyWingPitchUp_CheckEnter(p) == 0 &&
        p->nml_stickY < p->attr.kirby->wing_stick_y && rdKirbyFly_CheckEnter(p) == 0) {
        rdKirbyRun_Enter(p);
    }
}

void rdKirbyWingPitchDown_Phys(RdWork* p) {
    rdPitch_Phys(p);
}

void rdKirbyWingPitchDown_Coll(RdWork* p) {
    rdPitch_Coll();
}

void rdKirbyWingPitchDown_PostColl(RdWork* p) {
    rdPitch_PostColl(p);
    if (rdKirbyRebound_CheckEnter(p) == 0 && rdKirbyLanding_CheckEnter(p) == 0 && rdKirbyDrop_CheckEnter(p) == 0 && Rider_GetMachineGroundOrAir(p) == 0) {
        rdKirbyRun_Enter(p);
    }
}

void rdKirbyWingPitchDown_Cam(RdWork* p) {
    rdPitch_Cam(p);
}
