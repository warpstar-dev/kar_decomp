#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/cmlib.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/plclearchecker.h"
#include "game/cmwork.h"
#include "game/rdcommonstate.h"

void rdBoardEnd_Enter(RdWork* o) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    s32 anim = (plGetStartAnim(o->player) == 3) + 1;
    Rider_ActionStateChange(o, RDSTATE_BOARDEND, anim, 0, 0.0f,
                               1.0f, 0.0f);
    Rider_LinkBoardingMachine(o, o->mv.geton.machine);
    Rider_BoardMachine(o);
    MachineGObj_GetForward(o->machine_gobj, &b);
    MachineGObj_GetUp(o->machine_gobj, &a);
    CmCam_SetFront(o->cam, &b);
    CmCam_SetUp(o->cam, &a);
    MachineGObj_GetSitPos(o->machine_gobj, &c);
    CmCam_SetPos(o->cam, &c);
    CmCam_SetCamSphereRadius(o->cam, MachineGObj_GetCamSphereRadius(o->machine_gobj));
    CmCam_SetUpdated(o->cam, 1);
}

void rdBoardEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdReady_Enter(p);
    }
}

void rdBoardEnd_Input(RdWork* p)
{
}

void rdBoardEnd_Phys(RdWork* p)
{
}

void rdBoardEnd_Coll(RdWork* p)
{
}

void rdBoardEnd_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdBoardEnd_Cam(RdWork* p)
{
}
