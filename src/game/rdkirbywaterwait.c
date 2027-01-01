#include "types.h"
#include "game/sfxid.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbyWaterWait_Start(RdWork* p) {
    if (p->state == 0x7A) {
        rdKirbyWaterWait_Enter(p, p->anim_frame);
        return;
    }
    p->cmd_vars[1] = 0;
    rdKirbyWaterWait_Enter(p, 0.0f);
}

void rdKirbyWaterWait_Enter(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDKIRBY_WATERWAIT, -1, 0, f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    Rider_SetSwimming(p);
    Rider_SetWaterExitCb(p, rdKirbyWait_Enter);
    if (0.0f == f) {
        p->swim_ripple_timer = p->attr.kirby->swim_ripple_interval;
    }
    p->mv.co.stick_dir.x = p->mv.co.stick_dir.y = p->mv.co.stick_dir.z = 0.0f;
}

void rdKirbySwim_PlaySfx(RdWork* p) {
    if (Rider_IsAnimLoop(p) != 0) {
        if (p->anim_frame >= p->attr.kirby->swim_sfx_frame && p->cmd_vars[1] == 0) {
            Rider_PlaySFX(p, SFX_kirby_oyogi, 1.0f);
            p->cmd_vars[1] = 1;
        }
        if (Rider_IsAnimRewinded(p) != 0) {
            p->cmd_vars[1] = 0;
        }
    }
}

void rdKirbySwim_UpdateRipple(RdWork* p) {
    if (p->swim_ripple_timer <= 0) {
        Rider_RequestWaterRippleEffect(p);
        p->swim_ripple_timer = p->attr.kirby->swim_ripple_interval;
    }
    p->swim_ripple_timer--;
}

void rdKirbyWaterWait_Anim(RdWork* p) {
    rdKirbySwim_PlaySfx(p);
    rdKirbySwim_UpdateRipple(p);
}

void rdKirbyWaterWait_Input(RdWork* p) {
    Rider_UpdateMoveStick(p);
    if (rdKirbySwimDash_CheckEnter(p) != 0) return;
    if (rdKirbySwim_CheckEnterByStick(p) != 0) return;
    if (rdKirbySquat_CheckEnter(p) != 0) return;
    Rider_UpdateStickDir(p, p->attr.kirby->swim_stick_dead_zone);
    rdKirby_TurnTowardStickDirByAngle(p, p->attr.kirby->swim_turn_scale_back, p->attr.kirby->swim_turn_scale_front);
}

void rdKirbyWaterWait_Phys(RdWork* p) {
    rdKirby_SwimPhys(p);
}

void rdKirbyWaterWait_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyWaterWait_PostColl(RdWork* p)
{
}

void rdKirbyWaterWait_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
