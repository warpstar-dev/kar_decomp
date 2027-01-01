#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdMetaKnightPitchUp_CheckEnter(RdWork* p) {
    if (p->nml_stickY < -p->attr.metaknight->wing_stick_y) {
        rdMetaKnightPitchUp_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightPitchUp_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x27, -1, 0x0, 0.0f, 1.0f, 0.0f);
    p->motion_frames_left = Rider_GetMotionFrames(p, RDMOTION_PITCHU);
}

void rdMetaKnightPitchUp_Anim(RdWork* p) {
    s32 n = p->motion_frames_left;
    if (n != 0) {
        p->motion_frames_left = n - 1;
    }
}

void rdMetaKnightPitchUp_Input(RdWork* p) {
    rdPitch_Input(p);
    if (rdMetaKnightPushStart_CheckEnterFromFly(p) == 0 && p->motion_frames_left == 0 && rdMetaKnightPitchDown_CheckEnter(p) == 0 && p->nml_stickY > -p->attr.metaknight->wing_stick_y && rdMetaKnightFly_CheckEnter(p) == 0) {
        rdMetaKnightRun_Enter(p);
    }
}

void rdMetaKnightPitchUp_Phys(RdWork* p) {
    rdPitch_Phys(p);
}

void rdMetaKnightPitchUp_Coll(struct RdWork* p) {
    rdPitch_Coll();
}

void rdMetaKnightPitchUp_PostColl(RdWork* p) {
    rdPitch_PostColl(p);
    if (rdMetaKnightRebound_CheckEnter(p) == 0 && rdMetaKnightLanding_CheckEnter(p) == 0 && rdMetaKnightDrop_CheckEnter(p) == 0 && Rider_GetMachineGroundOrAir(p) == 0) {
        rdMetaKnightRun_Enter(p);
    }
}

void rdMetaKnightPitchUp_Cam(struct RdWork* p) {
    rdPitch_Cam(p);
}
