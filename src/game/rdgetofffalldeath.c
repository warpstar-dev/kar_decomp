#include "types.h"
#include "game/rdcommonstate.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/cpdata.h"
#include "game/plclearchecker.h"

void rdGetOffFallDeath_Enter(RdWork* p, s32 dead_zone, CoursePos* pos) {
    p->mv.co.dead_zone = dead_zone;
    p->mv.co.respawn_pos = *pos;
    p->mv.co.fall_timer = 120;
    Rider_RunInterruptCallbacks(p);
    cpCheerFallDeath(p->player);
    Rider_ActionStateChange(p, RDSTATE_GETOFFFALLDEATH, -1, 0, 0.0f, 1.0f, 0.0f);
    p->fall_death = 1;
    p->no_hit_coll = 1;
}

void rdGetOffFallDeath_Anim(RdWork* p) {
    if (Rider_CheckRebirth(p) == 0) {
        return;
    }
}

void rdGetOffFallDeath_Input(RdWork* p)
{
}

void rdGetOffFallDeath_Phys(RdWork* p) {
    if (p->mv.co.fall_timer > 0) {
        p->mv.co.fall_timer -= 1;
        Rider_AirPhys(p);
    } else {
        Rider_ClearAllVel(p);
    }
}

void rdGetOffFallDeath_Coll(RdWork* p)
{
}

void rdGetOffFallDeath_PostColl(RdWork* p)
{
}

void rdGetOffFallDeath_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}

void Rider_StartDerbyRebirth(RdWork* p) {
    p->ko_no_hit_coll = 0;
    plStoreHp(p->player, 0.0f);
    plSetHpMax(p->player, 0.0f);
    Rider_GiveRebirthMachine(p, 0);
    Rider_SetCameraOnFoot(p, 0);
    rdRebirth_Enter(p);
}
