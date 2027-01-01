#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdKirbySwimDash_CheckEnter(RdWork* p) {
    RdKirbyAttr* c = p->attr.kirby;
    if ((p->nml_stickX >= c->dash_stick && p->stick_frames_right < c->dash_flick_frames) ||
        (p->nml_stickX <= -c->dash_stick && p->stick_frames_left < c->dash_flick_frames) ||
        (p->nml_stickY >= c->dash_stick && p->stick_frames_up < c->dash_flick_frames) ||
        (p->nml_stickY <= -c->dash_stick && p->stick_frames_down < c->dash_flick_frames)) {
        rdKirbySwimDash_Start(p);
        return 1;
    }
    return 0;
}

void rdKirbySwimDash_Start(RdWork* p) {
    rdKirbySwimDash_Enter(p, p->anim_frame);
    Rider_ClearMoveDirs(p);
    p->lean = 0;
}

void rdKirbySwimDash_Enter(RdWork* p, f32 f) {
    p->cmd_vars[1] = 0;
    Rider_ActionStateChange(p, 0x7B, -1, 0x100, f, p->attr.kirby->swim_dash_anim_rate, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    Rider_SetWaterExitCb(p, rdKirbyDash_EnterAtStart);
    if (0.0f == f) {
        p->swim_ripple_timer = p->attr.kirby->swim_ripple_interval;
    }
    p->dash_timer = p->attr.kirby->dash_min_frames;
}

void rdKirbySwimDash_Anim(RdWork* p) {
    rdKirbySwim_PlaySfx(p);
    rdKirbySwim_UpdateRipple(p);
}

void rdKirbySwimDash_Input(RdWork* p) {
    f32 t = p->attr.kirby->swim_dash_stick;
    f32 x;
    if (rdKirby_MoveInput(p, t) != 0) return;
    if (p->dash_timer != 0) {
        p->dash_timer--;
    }
    if (p->dash_timer == 0 && rdKirbySwim_CheckEnter(p) != 0) return;
    x = p->mv.co.move_stick_x;
    if (x < 0.0f) x = -x;
    if (x < t) {
        x = p->mv.co.move_stick_y;
        if (x < 0.0f) x = -x;
        if (x < t) {
            if (rdKirbySwim_CheckEnterByStick(p) != 0) return;
        }
    }
}

void rdKirbySwimDash_Phys(RdWork* p) {
    rdKirby_SwimPhys(p);
}

void rdKirbySwimDash_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbySwimDash_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbySwimDash_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
