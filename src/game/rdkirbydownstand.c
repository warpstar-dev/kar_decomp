#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdKirbyDownStand_CheckEnter(RdWork* p) {
    if ((p->mv.co.move_stick_x || p->mv.co.move_stick_y) && Rider_CanWalk(p) != 0) {
        rdKirbyDownStand_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyDownStand_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x7D, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_ClearAllVel(p);
    Rider_SetLanding(p);
    Rider_ResetJumps(p);
}

void rdKirbyDownStand_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyWait_Enter(p);
    }
}

void rdKirbyDownStand_Input(RdWork* p)
{
}

void rdKirbyDownStand_Phys(RdWork* p)
{
}

void rdKirbyDownStand_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyDownStand_PostColl(RdWork* p)
{
}

void rdKirbyDownStand_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
