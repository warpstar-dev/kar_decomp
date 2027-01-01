#include "types.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/mpcoll.h"

s32 Rider_IsMachineRunPushForward(RdWork* o) {
    return MachineGObj_IsRunPushForward(o->machine_gobj) != 0;
}

void rdPushForward_Anim(RdWork* o) {
    Rider_SetAnimRate(o, MachineGObj_GetPushForwardAnimRate(o->machine_gobj));
}

s32 Rider_IsAButtonReleased(RdWork* o) {
    return !(o->button & 0x100);
}

s32 Rider_IsMachinePushForwardEnded(RdWork* o) {
    return MachineGObj_IsRunPushForward(o->machine_gobj) == 0;
}

void rdPushForward_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 1);
}

void rdPushForward_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdPushForward_Coll(void)
{
}

void rdPushForward_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdPushForward_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
