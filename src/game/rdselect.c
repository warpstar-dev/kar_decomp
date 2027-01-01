#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/rdcommonstate.h"

s32 rdSelect_MotionTable[] = {
    RDMOTION_BOARD,
    RDMOTION_BOARDEND,
    RDMOTION_BOARDENDSP,
    RDMOTION_RUN1,
};

void rdSelect_Enter(RdWork* p, s32 a, s32 kind, HSD_GObj* machine) {
    switch (kind) {
    case 0:
        Rider_ActionStateChange(p, RDSTATE_SELECT, -1, 0, 0.0f, 1.0f, 0.0f);
        break;
    case 1:
        Rider_ActionStateChange(p, RDSTATE_SELECT, rdSelect_MotionTable[a], 0, 0.0f, 1.0f, 0.0f);
        break;
    case 2:
        Rider_ActionStateChange(p, RDSTATE_SELECT, RDMOTION_FLY1, 0, 0.0f, 1.0f, 0.0f);
        break;
    }
    p->no_hit_coll = 1;
    p->mv.geton.machine = machine;
    p->mv.geton.seat_check = 1;
    MachineGObj_EnterSelect(machine, a, kind);
    Rider_LinkBoardingMachine(p, p->mv.geton.machine);
    Rider_BoardMachine(p);
}

void rdSelect_Anim(RdWork* p)
{
}

void rdSelect_Input(RdWork* p)
{
}

void rdSelect_Phys(RdWork* p)
{
}

void rdSelect_Coll(RdWork* p)
{
}

void rdSelect_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdSelect_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
