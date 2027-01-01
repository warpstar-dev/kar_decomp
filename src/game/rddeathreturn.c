#include "types.h"
#include "game/rdcommonstate.h"
#include "game/rdwork.h"
#include "game/plclearchecker.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/wnlib.h"
#include "game/rdstate.h"
#include "game/efrequest.h"
#include "game/rddata.h"
#include "game/cpdata.h"
#include "game/mpcoll.h"

void Rider_GiveRebirthMachine(RdWork* p, s32 a) {
    HSD_GObj* t;
    plCreateMachine(p->player, a);
    t = plGetMachineGObj(p->player);
    Rider_LinkBoardingMachine(p, t);
    Rider_BoardMachine(p);
    Rider_SetMachineGObj(p, p->boarding_machine);
    MachineGObj_OnRiderBoard(p->machine_gobj);
    plStoreMachinePointer(p->player, p->machine_gobj);
    plSetIsBike(p->player, MachineGObj_GetKind(p->machine_gobj));
    plSetMachineKind(p->player, MachineGObj_GetMachineKind(p->machine_gobj));
    Rider_UpdateMachineExistNum(p);
    p->ko = 0;
}

void rdDeathReturn_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    p->cmd_vars[1] = 0;
    p->cmd_vars[2] = 0;
    Rider_RunInterruptCallbacks(p);
    Rider_ActionStateChange(p, RDSTATE_DEATHRETURN, -1, 4, 0.0f, 1.0f, 0.0f);
    Rider_ClearAllVel(p);
    p->mv.co.ko_timer = 0;
    p->no_hit_coll = 1;
}

void rdDeathReturn_Anim(RdWork* p) {
    if (p->cmd_vars[2] != 0) {
        efRequest(p->gobj, EfKind_TeleportIn, p->ef_group[0], 0xDA, p->parts[2].jobj, 0, p->player);
        p->cmd_vars[2] = 0;
        p->cmd_vars[2] = 0;
    }
    if (p->cmd_vars[0] != 0) {
        p->cmd_vars[1] = 1;
        p->ko_no_hit_coll = 0;
        Rider_GiveRebirthMachine(p, 0);
        Rider_GiveMachineIntangibility(p, stc_rdCommonParam->death_return_intangible_frames);
        Rider_SetCameraOnFoot(p, 0);
        Rider_EnterDefaultState(p);
        MachineGObj_EnterDefaultState(p->machine_gobj);
        cpCheerDeathReturn(p->player);
    }
}

void rdDeathReturn_Input(RdWork* p)
{
}

void rdDeathReturn_Phys(RdWork* p) {
    if (p->cmd_vars[1] != 0) {
        Rider_UpdateSpringDelayedInput(p);
    }
}

void rdDeathReturn_Coll(RdWork* p) {
    Rider_GroundColl(p, rdGetOffDamageFall_Start);
}

void rdDeathReturn_PostColl(RdWork* p) {
    if (p->cmd_vars[1] != 0) {
        Rider_FollowMachine(p);
    }
}

void rdDeathReturn_Cam(RdWork* p) {
    if (p->cmd_vars[1] != 0) {
        Rider_UpdateCamFromMachine(p);
    } else {
        fn_rdGetOff_UpdateCam(p);
    }
}
