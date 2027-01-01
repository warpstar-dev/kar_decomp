#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/sfxid.h"
#include "game/rider.h"
#include "game/efrequest.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/lbairride.h"

void rdKirbyJump_Enter(RdWork* p) {
    Vec3 off;
    Vec3 out;
    RdKirbyAttr* q;
    p->cmd_vars[2] = 0;
    if (p->full_jump) {
        Rider_ActionStateChange(p, RDKIRBY_JUMP, -1, 0, 0.0f, 1.0f, 0.0f);
        Rider_PlaySFX(p, SFX_kirby_jump_hi, 1.0f);
    } else {
        Rider_ActionStateChange(p, RDKIRBY_JUMP, -1, 0, 8.0f, 1.0f, 0.0f);
        Rider_PlaySFX(p, SFX_kirby_jump, 1.0f);
    }
    Rider_SetNullCallbacks(p);
    p->vel.y = p->full_jump ? p->attr.kirby->full_jump_vel : p->attr.kirby->short_hop_vel;
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
    Rider_ClearMoveVel(p);
    Rider_ResetAirVelMax(p);
    off.x = off.y = off.z = 0.0f;
    JObj_GetWorldPosition(*(void**)p->parts, &off, &out);
    efRequest(p->gobj, EfKind_P_2_KibyJumpSmoke, p->ef_group[0], 0x64, &out);
    q = p->attr.kirby;
    p->action_timer = q->jump_effect_delay;
    Rider_SetAirborne(p);
    Rider_SetJumping(p);
}

void rdKirbyJump_Anim(RdWork* p) {
    Vec3 out;
    Vec3 off;
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyFall_Enter(p);
        return;
    }
    if (p->cmd_vars[2] == 0) {
        p->action_timer--;
        if (p->action_timer <= 0) {
            off.x = off.y = off.z = 0.0f;
            JObj_GetWorldPosition(*(void**)p->parts, &off, &out);
            efRequest(p->gobj, EfKind_P_1_KirbyFootSmoke, p->ef_group[0], 0x64, &out);
            p->cmd_vars[2] = 1;
        }
    }
}

void rdKirbyJump_Input(RdWork* p) {
    RdKirbyAttr* q = p->attr.kirby;
    rdKirby_AirInput(p, q->stick_dead_zone);
}

void rdKirbyJump_Phys(RdWork* p) {
    if (p->ground_or_air == 1) {
        rdKirby_ApplyAirAccel(p);
    }
}

void rdKirbyJump_Coll(RdWork* p) {
    if (p->ground_or_air == 1) {
        Rider_AirColl(p, rdKirbyWkLanding_Enter);
    }
}

void rdKirbyJump_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyJump_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
