#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/lbvector.h"
#include "game/rdstate.h"

static inline s32 check(RdWork* p) {
    if (p->jumps_used != 0) {
        if ((Rider_IsAirJump(p) == 0 || (Rider_IsAirJump(p) != 0 && p->cmd_vars[3] != 0)) && (p->button & 0x100)) {
            return 1;
        }
    } else {
        if (p->trigger & 0x100) {
            return 1;
        }
    }
    return 0;
}

s32 rdKirbyWkFly_CheckEnter(RdWork* p) {
    if (p->jumps_used < p->attr.kirby->max_jumps) {
        if (check(p)) {
            rdKirbyWkFly_Enter(p);
            return 1;
        }
    }
    return 0;
}

void rdKirbyWkFly_Enter(RdWork* p) {
    Vec3 v;
    s32 n = p->jumps_used;
    p->cmd_vars[3] = 0;
    Rider_ActionStateChange(p, 0x7C, n + RDKIRBYMOTION_WKAERIALFLY1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_ClearMoveVel(p);
    Rider_ResetAirVelMax(p);
    v = p->vel;
    v.y = 0.0f;
    lbvector_ClampLength(&v, p->attr.kirby->air_jump_speed);
    p->vel = v;
    p->move_vel = p->vel;
    p->vel.y = p->attr.kirby->jump_vel[p->jumps_used];
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
    Rider_SetAirborne(p);
    Rider_SetFlying(p);
    Rider_SetAirJump(p);
    p->jumps_used++;
}

void rdKirbyWkFly_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyFall_Enter(p);
    }
}

void rdKirbyWkFly_Input(RdWork* p) {
    rdKirby_AirInput(p, p->attr.kirby->stick_dead_zone);
}

void rdKirbyWkFly_Phys(RdWork* p) {
    rdKirby_ApplyAirAccel(p);
}

void rdKirbyWkFly_Coll(RdWork* p) {
    if (p->ground_or_air == 1) {
        Rider_AirColl(p, rdKirbyWkLanding_Enter);
    }
}

void rdKirbyWkFly_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyWkFly_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
