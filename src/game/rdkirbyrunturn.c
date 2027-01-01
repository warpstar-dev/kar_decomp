#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/lbvector.h"

s32 rdKirbyRunTurn_CheckEnter(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 up;
    Vec3 c;
    f32 m;
    f32 s;
    a = p->mv.co.move_dir;
    b = p->mv.co.last_stick_dir;
    up.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    m = PSVECMag(&b);
    if (m) {
        lbvector_ProjectOntoPlane(&up, &a, &c);
        m = PSVECMag(&c);
        if (m) {
            s = 1.0f / m;
            c.x *= s;
            c.y *= s;
            c.z *= s;
            if (lbvector_AngleBetween(&b, &c) >= 0.017453292f * p->attr.kirby->turn_back_angle) {
                rdKirbyRunTurn_EnterFromBrake(p);
                return 1;
            }
        }
    }
    return 0;
}

void rdKirbyRunTurn_EnterFromBrake(RdWork* p) {
    Vec3 v;
    p->cmd_vars[0] = 0;
    p->anim_frame -= 1.0f;
    Rider_ActionStateChange(p, 0x75, -1, 0, p->anim_frame, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    v.x = -p->forward.x;
    v.y = -p->forward.y;
    v.z = -p->forward.z;
    Rider_UpdateGroundedMovementVectors(p, &v, &p->up);
    Rider_ClearMoveDirs(p);
    Rider_SetLanding(p);
}

void rdKirbyRunTurn_Enter(RdWork* p) {
    Vec3 v;
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, 0x75, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    v.x = -p->forward.x;
    v.y = -p->forward.y;
    v.z = -p->forward.z;
    Rider_UpdateGroundedMovementVectors(p, &v, &p->up);
    Rider_ClearMoveDirs(p);
    Rider_SetLanding(p);
}

void rdKirbyRunTurn_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) == 0) return;
    if (rdKirbyWait_CheckEnter(p) != 0) return;
    if (rdKirbyDash_CheckEnter(p) != 0) return;
    rdKirby_CheckWalkOrSwim(p);
}

void rdKirbyRunTurn_Input(RdWork* p) {
    RdKirbyAttr* q;
    f32 m;
    if (rdKirbySquat_CheckEnter(p) != 0) {
        q = p->attr.kirby;
        Rider_UpdateStickDir(p, q->stick_dead_zone);
        m = PSVECMag(&p->mv.co.last_stick_dir);
        if (m) {
            p->forward = p->mv.co.last_stick_dir;
            Rider_UpdateGroundedMovementVectors(p, &p->forward, &p->up);
        }
        Rider_ClearAllVel(p);
        Rider_ResetMoveState(p);
        return;
    }
    if (p->cmd_vars[0] != 0) {
        Rider_UpdateMoveStick(p);
        q = p->attr.kirby;
        Rider_UpdateStickDir(p, q->stick_dead_zone);
        rdKirby_TurnTowardStickDirFull(p);
    }
}

void rdKirbyRunTurn_Phys(RdWork* p) {
    RdKirbyAttr* q;
    if (p->cmd_vars[0] != 0) {
        rdKirby_WalkPhys(p);
        return;
    }
    q = p->attr.kirby;
    Rider_ApplyFriction(p, q->turn_friction);
    Rider_GroundPhys(p);
}

void rdKirbyRunTurn_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyRunTurn_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyRunTurn_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
