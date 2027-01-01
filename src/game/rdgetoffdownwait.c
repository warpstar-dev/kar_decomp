#include "types.h"
#include "dolphin/mtx.h"
#include "game/rdwork.h"
#include "game/rddata.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/gmglobal.h"
#include "game/rdcommonstate.h"

static inline f32 fabs_(f32 x) {
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

s32 rdGetOffDownWait_CheckEnter(RdWork* p, s32 a) {
    f32 m;
    f32 x = p->mv.co.move_stick_x;
    f32 y = p->mv.co.move_stick_y;
    if (a != 0) {
        m = PSVECMag(&p->vel);
    } else {
        m = 0.0f;
    }
    if (m < 0.000405f
        && fabs_(x) < stc_rdCommonParam->down_move_stick
        && fabs_(y) < stc_rdCommonParam->down_move_stick) {
        rdGetOffDownWait_Enter(p);
        return 1;
    }
    return 0;
}

void rdGetOffDownWait_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_GETOFFDOWNWAIT, -1, 4, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_ClearAllVel(p);
    Rider_SetLanding(p);
    p->unable_ability = 1;
    p->mv.co.move_dir.x = p->mv.co.move_dir.y = p->mv.co.move_dir.z = p->mv.co.stick_dir.x = p->mv.co.stick_dir.y = p->mv.co.stick_dir.z = 0.0f;
    if (!p->is_boss && gmIsDestructionDerby() != 0) {
        rdDeathReturn_Enter(p);
    }
}

void rdGetOffDownWait_Anim(RdWork* p)
{
}

void rdGetOffDownWait_Input(RdWork* p) {
    Rider_UpdateMoveStick(p);
    if (rdKirbyDownStand_CheckEnter(p) != 0 || Rider_DeadCrawlCheck(p) != 0) {
        return;
    }
}

void rdGetOffDownWait_Phys(RdWork* p) {
    Rider_DownPhys(p);
}

void rdGetOffDownWait_Coll(RdWork* p) {
    Rider_GroundColl(p, rdGetOffDamageFall_Start);
}

void rdGetOffDownWait_PostColl(RdWork* p)
{
}

void rdGetOffDownWait_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
