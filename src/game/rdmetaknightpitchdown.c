#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdMetaKnightPitchDown_CheckEnter(RdWork* p) {
    if (p->nml_stickY > p->attr.metaknight->wing_stick_y) {
        rdMetaKnightPitchDown_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightPitchDown_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x28, -1, 0x0, 0.0f, 1.0f, 0.0f);
    p->motion_frames_left = Rider_GetMotionFrames(p, RDMOTION_PITCHD);
}

void rdMetaKnightPitchDown_Anim(RdWork* p) {
    s32 n = p->motion_frames_left;
    if (n != 0) {
        p->motion_frames_left = n - 1;
    }
}

void rdMetaKnightPitchDown_Input(RdWork* p) {
    rdPitch_Input(p);
    if (rdMetaKnightPushStart_CheckEnterFromFly(p) == 0 && p->motion_frames_left == 0 && rdMetaKnightPitchUp_CheckEnter(p) == 0 && p->nml_stickY < p->attr.metaknight->wing_stick_y && rdMetaKnightFly_CheckEnter(p) == 0) {
        rdMetaKnightRun_Enter(p);
    }
}

void rdMetaKnightPitchDown_Phys(RdWork* p) {
    rdPitch_Phys(p);
}

void rdMetaKnightPitchDown_Coll(struct RdWork* p) {
    rdPitch_Coll();
}

void rdMetaKnightPitchDown_PostColl(RdWork* p) {
    rdPitch_PostColl(p);
    if (rdMetaKnightRebound_CheckEnter(p) == 0 && rdMetaKnightLanding_CheckEnter(p) == 0 && rdMetaKnightDrop_CheckEnter(p) == 0 && Rider_GetMachineGroundOrAir(p) == 0) {
        rdMetaKnightRun_Enter(p);
    }
}

void rdMetaKnightPitchDown_Cam(struct RdWork* p) {
    rdPitch_Cam(p);
}
