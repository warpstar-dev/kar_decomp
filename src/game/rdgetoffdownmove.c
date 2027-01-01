#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/rdcommonstate.h"
#include "game/rdwork.h"
#include "game/rddata.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/lbvector.h"

static inline f32 fabsf_(f32 x) {
    return x < 0.0f ? -x : x;
}

s32 Rider_DeadCrawlCheck(RdWork* p) {
    f32 a;
    f32 b;

    if (Rider_CanWalk(p) == 0) {
        a = p->mv.co.move_stick_x;
        b = p->mv.co.move_stick_y;
        PSVECMag(&p->vel);
        if ((p->trigger & 0x100) || fabsf_(a) >= stc_rdCommonParam->down_move_stick ||
            fabsf_(b) >= stc_rdCommonParam->down_move_stick)
        {
            rdGetOffDownMove_Enter(p);
            return 1;
        }
    }
    return 0;
}

void rdGetOffDownMove_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_GETOFFDOWNMOVE, -1, 4, 0.0f, 1.0f,
                               0.0f);
    Rider_SetNullCallbacks(p);
    Rider_ClearAllVel(p);
    Rider_SetLanding(p);
    p->unable_ability = 1;
    if (p->mv.co.move_stick_x || p->mv.co.move_stick_y) {
        p->mv.co.var_stick_move = 1;
    } else {
        p->mv.co.var_stick_move = 0;
    }
    p->mv.co.move_dir.x = p->mv.co.move_dir.y = p->mv.co.move_dir.z = p->mv.co.stick_dir.x = p->mv.co.stick_dir.y = p->mv.co.stick_dir.z = 0.0f;
}

void rdGetOffDownMove_Anim(RdWork* p) {
    if (!p->mv.co.var_stick_move && Rider_IsAnimLoop(p) != 0 && Rider_IsAnimRewinded(p) != 0) {
        if (rdGetOffDownWait_CheckEnter(p, 0) != 0) {
            return;
        }
    }
}

void rdGetOffDownMove_Input(RdWork* p) {
    Rider_UpdateMoveStick(p);
    if (p->mv.co.var_stick_move) {
        if (rdGetOffDownWait_CheckEnter(p, 0) != 0) {
            return;
        }
    }
}

void rdGetOffDownMove_Phys(RdWork* p)
{
    Vec3 c;
    Vec3 b;
    Vec3 a;
    f32 kc;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 ka;
    f32 t;
    RdCommonParam* prm;

    Rider_DownPhys(p);
    b.z = 0.0f;
    b.x = 0.0f;
    b.y = 1.0f;
    RiderGObj_GetCameraDir(p->gobj, &a);
    lbvector_CrossNormalize(&a, &b, &c);
    lbvector_CrossNormalize(&b, &c, &a);
    prm = stc_rdCommonParam;
    if (p->nml_stickX * p->nml_stickX + p->nml_stickY * p->nml_stickY >= prm->down_flick_stick * prm->down_flick_stick &&
        (p->stick_frames_right < prm->flick_frames || p->stick_frames_left < prm->flick_frames || p->stick_frames_up < prm->flick_frames || p->stick_frames_down < prm->flick_frames)) {
        kc = p->nml_stickX * prm->down_flick_speed;
        ka = p->nml_stickY * prm->down_flick_speed;
    } else {
        kc = p->nml_stickX * prm->down_move_speed;
        ka = p->nml_stickY * prm->down_move_speed;
    }
    {
        a.x *= ka;
        a.y *= ka;
        a.z *= ka;
        c.x *= kc;
        c.y *= kc;
        c.z *= kc;
    }
    rx = a.x + c.x;
    ry = a.y + c.y;
    rz = a.z + c.z;
    p->mv.co.last_stick_dir.x = -rx;
    p->mv.co.last_stick_dir.y = -ry;
    p->mv.co.last_stick_dir.z = -rz;
    p->pos.x += rx;
    p->pos.z += rz;
    Rider_TurnTowardStickDir(p, stc_rdCommonParam->down_turn_rate, 1.0f);
}

void rdGetOffDownMove_Coll(RdWork* p) {
    Rider_GroundColl(p, rdGetOffDamageFall_Start);
}

void rdGetOffDownMove_PostColl(RdWork* p)
{
}

void rdGetOffDownMove_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
