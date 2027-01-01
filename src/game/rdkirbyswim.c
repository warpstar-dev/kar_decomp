#include "types.h"
#include "dolphin/mtx.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdKirbySwim_CheckEnter(RdWork* p) {
    if (PSVECMag(&p->vel) >= p->attr.kirby->swim_enter_ratio * p->attr.kirby->swim_speed) {
        rdKirbySwim_Enter(p, p->anim_frame);
        return 1;
    }
    return 0;
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

s32 rdKirbySwim_CheckEnterByStick(RdWork* p) {
    f32 x = p->mv.co.move_stick_x;
    f32 y = p->mv.co.move_stick_y;
    RdKirbyAttr* c = p->attr.kirby;
    if (ABS(x) >= p->attr.kirby->swim_stick_dead_zone || ABS(y) >= c->swim_stick_dead_zone) {
        rdKirbySwim_Enter(p, p->anim_frame);
        return 1;
    }
    return 0;
}

void rdKirbySwim_EnterAtStart(RdWork* p) {
    p->cmd_vars[1] = 0;
    rdKirbySwim_Enter(p, 0.0f);
}

void rdKirbySwim_Enter(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, 0x7A, -1, 0x100, f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    Rider_SetSwimming(p);
    Rider_SetWaterExitCb(p, rdKirbyWalk_EnterAtStart);
    Rider_ClearMoveDirs(p);
    if (0.0f == f) {
        p->swim_ripple_timer = p->attr.kirby->swim_ripple_interval;
    }
    p->lean = 0;
}

void rdKirbySwim_Anim(RdWork* p) {
    Rider_SetAnimRate(p, PSVECMag(&p->vel) / p->attr.kirby->swim_anim_speed);
    rdKirbySwim_PlaySfx(p);
    rdKirbySwim_UpdateRipple(p);
}

void rdKirbySwim_Input(RdWork* p) {
    if (rdKirby_MoveInput(p, p->attr.kirby->swim_stick_dead_zone) != 0) return;
    if (rdKirbySwimDash_CheckEnter(p) != 0) return;
}

void rdKirbySwim_Phys(RdWork* p) {
    rdKirby_SwimPhys(p);
}

void rdKirbySwim_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbySwim_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbySwim_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
