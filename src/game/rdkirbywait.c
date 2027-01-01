#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/lbvector.h"

/* Kirby's Wait state */
s32 rdKirbyWait_CheckEnter(RdWork* p) {
    f32 x = p->mv.co.move_stick_x;
    f32 y = p->mv.co.move_stick_y;
    RdKirbyAttr* d;
    if (PSVECMag(&p->vel) < 0.000405f) {
        d = p->attr.kirby;
        if ((x < 0.0f ? -x : x) < p->attr.kirby->stick_dead_zone &&
            (y < 0.0f ? -y : y) < d->stick_dead_zone) {
            if (p->ground_or_air == 0) {
                if (Rider_IsInWater(p) != 0) {
                    rdKirbyWaterWait_Start(p);
                } else {
                    rdKirbyWait_Enter(p);
                }
            } else {
                rdKirbyFall_Start(p);
            }
            return 1;
        }
    }
    return 0;
}

void rdKirbyWait_Enter(RdWork* p) {
    s32 alt = HSD_Randi(p->attr.kirby->wait_alt_chance);
    Rider_ActionStateChange(p, RDKIRBY_WAIT, RDKIRBYMOTION_WKWAIT2 + (alt ? -1 : 0), 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    Rider_SetWaterEnterCb(p, rdKirbyWaterWait_Start);
    p->mv.co.move_dir.x = p->mv.co.move_dir.y = p->mv.co.move_dir.z = p->mv.co.stick_dir.x = p->mv.co.stick_dir.y = p->mv.co.stick_dir.z = 0.0f;
}

void rdKirbyWait_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyWait_Enter(p);
    }
}

void rdKirby_TurnTowardStickDirByAngle(RdWork* p, f32 a, f32 b) {
    Vec3 v;
    Vec3 w;
    f32 d;
    v = p->forward;
    w = p->mv.co.last_stick_dir;
    d = lbvector_AngleBetween(&w, &v);
    rdKirby_TurnTowardStickDir(p, d / 3.1415927f * (a - b) + b);
}

void rdKirbyWait_Input(RdWork* p) {
    f32 a;
    f32 b;
    Rider_UpdateMoveStick(p);
    if (rdKirbyDash_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirby_CheckWalkOrSwim(p) != 0) {
        return;
    }
    if (rdKirbySquat_CheckEnter(p) != 0) {
        return;
    }
    Rider_UpdateStickDir(p, p->attr.kirby->stick_dead_zone);
    a = p->attr.kirby->wait_turn_scale_back;
    b = p->attr.kirby->wait_turn_scale_front;
    rdKirby_TurnTowardStickDirByAngle(p, a, b);
}

void rdKirbyWait_Phys(RdWork* p) {
    rdKirby_WalkPhys(p);
}

void rdKirbyWait_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyWait_PostColl(RdWork* p)
{
}

void rdKirbyWait_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
