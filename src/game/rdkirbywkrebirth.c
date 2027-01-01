#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/grlib.h"

void rdKirbyWkRebirth_Enter(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    if (grIsInvalidZone(p->mv.co.dead_zone) == 0) {
        grGetLocalDeadZoneParam(p->mv.co.dead_zone, &a, &b, &c);
    } else {
        grGetRebirthPos(&p->mv.co.respawn_pos, 0, &a, &b, &c);
    }
    Rider_SetRebirthReq(p, 0);
    Rider_SetRebirthPos(p, &a, &b, &c);
    Rider_ClearAllVel(p);
    Rider_ResetMoveState(p);
    Rider_ActionStateChange(p, 0x81, -1, 0, 0.0f, 1.0f, 0.0f);
    p->no_hit_coll = 1;
    p->rebirth = 1;
    p->action_timer = p->attr.kirby->rebirth_frames;
}

void rdKirbyWkRebirth_Anim(RdWork* p) {
    if (p->action_timer != 0) {
        p->action_timer = p->action_timer - 1;
    } else {
        rdKirbyFall_Start(p);
    }
}

void rdKirbyWkRebirth_Input(RdWork* p)
{
}

void rdKirbyWkRebirth_Phys(RdWork* p)
{
}

void rdKirbyWkRebirth_Coll(RdWork* p)
{
}

void rdKirbyWkRebirth_PostColl(RdWork* p)
{
}

void rdKirbyWkRebirth_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
