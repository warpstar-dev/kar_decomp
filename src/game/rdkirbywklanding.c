#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/sfxid.h"
#include "game/rider.h"
#include "game/lbvector.h"
#include "game/efrequest.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/lbairride.h"
#include "game/grlib.h"

void rdKirbyWkLanding_Enter(RdWork* p) {
    Vec3 v;
    Vec3 w;
    Vec3 c2;
    Vec3 c1;
    Vec3 zero;
    Vec3 pos;
    f32 s;
    f32 mag;
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, RDKIRBY_WKLANDING, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_ClearAccel(p);
    v = p->vel;
    v.y = 0.0f;
    Rider_GetGroundNormal(p, &w);
    lbvector_ProjectOntoPlane(&w, &v, &p->vel);
    mag = PSVECMag(&v);
    if (mag) {
        s = p->attr.kirby->land_speed_scale;
        p->vel.x = v.x * s;
        p->vel.y = v.y * s;
        p->vel.z = v.z * s;
    }
    c1 = p->forward;
    Rider_GetUnderContactNormal(p, &c2);
    Rider_UpdateGroundedMovementVectors(p, &c1, &c2);
    Rider_SetLanding(p);
    p->no_bump = 0;
    Rider_ResetJumps(p);
    Rider_ClearMoveDirs(p);
    zero.x = zero.y = zero.z = 0.0f;
    if (Rider_IsInWater(p) != 0) {
        JObj_GetWorldPosition(p->parts[5].jobj, &zero, &pos);
        efRequest(p->gobj, EfKind_P_2_KibySplashAll, p->ef_group[0], 0x64, &pos);
        Rider_RequestWaterRippleEffect(p);
        Rider_PlaySFX(p, SFX_kirby_tyak_water, 1.0f);
    } else {
        JObj_GetWorldPosition(p->parts[0].jobj, &zero, &pos);
        efRequest(p->gobj, EfKind_P_2_KibyJumpSmoke, p->ef_group[0], 0x64, &pos);
        efRequest(p->gobj, EfKind_P_2_KibyLandingStar, p->ef_group[0], 0x64, &pos);
        Rider_PlaySFX(p, SFX_kirby_tyaku, 1.0f);
    }
}

void rdKirbyWkLanding_Anim(RdWork* p) {
    Vec3 out;
    f32 mag;
    Vec3 n;
    Vec3 a;
    if (p->cmd_vars[0] != 0) {
        a = p->forward;
        grGetGravity(&p->pos, &out);
        n.x = -out.x;
        n.y = -out.y;
        n.z = -out.z;
        Rider_UpdateGroundedMovementVectors(p, &a, &n);
        p->cmd_vars[0] = 0;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        mag = PSVECMag(&p->mv.co.stick_dir);
    if (mag) {
            if (rdKirbyDash_CheckEnter(p) != 0) {
                return;
            }
            if (rdKirby_CheckWalkOrSwim(p) != 0) {
                return;
            }
        }
        if (rdKirbyWait_CheckEnter(p) != 0) {
            return;
        }
    }
}

static inline s32 jumpcheck(RdWork* p) {
    Vec3 a;
    Vec3 n;
    Vec3 out;
    if (p->jump_queued) {
        p->land_jump_timer = p->land_jump_timer - 1;
        if (p->land_jump_timer == 0) {
            if (!(p->button & 0x100)) {
                p->full_jump = 0;
            }
            rdKirbyJump_Enter(p);
            a = p->forward;
            grGetGravity(&p->pos, &out);
            n.x = -out.x;
            n.y = -out.y;
            n.z = -out.z;
            Rider_UpdateGroundedMovementVectors(p, &a, &n);
            return 1;
        }
    } else if (p->trigger & 0x100) {
        p->jump_queued = 1;
    }
    return 0;
}
void rdKirbyWkLanding_Input(RdWork* p) {
    if (jumpcheck(p) == 0) {
        Rider_UpdateMoveStick(p);
        Rider_UpdateStickDir(p, p->attr.kirby->stick_dead_zone);
        rdKirby_TurnTowardStickDirFull(p);
    }
}

void rdKirbyWkLanding_Phys(RdWork* p) {
    rdKirby_WalkPhys(p);
}

void rdKirbyWkLanding_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyWkLanding_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyWkLanding_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
