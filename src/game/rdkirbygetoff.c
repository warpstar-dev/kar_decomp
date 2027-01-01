#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/lbvector.h"
#include "game/efrequest.h"

s32 rdKirbyGetOff_CheckEnter(RdWork* p) {
    if (p->kind == 0 && (p->can_get_off || Rider_IsKirbyMachineAdhered(p) != 0) && (p->button & 0x100) && Rider_CheckGetOffInput(p) != 0) {
        Rider_SetFreeAbilityGObj(p);
        Rider_RunInterruptCallbacks(p);
        rdKirbyGetOff_Enter(p);
        return 1;
    }
    return 0;
}

/* rdKirbyGetOff_Enter + rdKirbyGetOff_Anim (pool 805E1748: 0.0, pi/180 from the plain static launch helper, compiled first; then 1.0) */

static void launch(RdWork* p) {
    Vec3 axis;
    Vec3 v;
    f32 s;
    f32 ang;
    f32 m;
    RdKirbyAttr* d;
    if (p->cmd_vars[0] != 0) {
        lbvector_CrossNormalize(&p->up, &p->forward, &axis);
        d = p->attr.kirby;
        v.x = d->getoff_jump_speed;
        v.y = v.z = 0.0f;
        ang = 0.017453292f * -d->getoff_jump_angle;
        m = PSVECMag(&v);
        v.x = p->forward.x * m;
        v.y = p->forward.y * m;
        v.z = p->forward.z * m;
        lbvector_RotateAboutAxis(&v, &axis, ang);
        p->vel = v;
        s = p->attr.kirby->getoff_flash_scale;
        efRequest(p->gobj, EfKind_P_2_Flash, p->ef_group[0], 0xD0, *(s32*)p->parts, &s);
        Rider_SetAirborne(p);
        p->cmd_vars[0] = 0;
    }
}

void rdKirbyGetOff_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    rdKirby_GetOffMachine(p, 0);
    Rider_ActionStateChange(p, 0x6E, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetGrounded(p);
    Rider_SetJumping(p);
    Rider_ResetMoveState(p);
    Rider_ResetJumps(p);
    p->no_bump = 1;
}
void rdKirbyGetOff_Anim(RdWork* p) {
    launch(p);
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyFall_Enter(p);
    }
}

void rdKirbyGetOff_Input(RdWork* p)
{
}

void rdKirbyGetOff_Phys(RdWork* p) {
    if (p->ground_or_air == 1) {
        Rider_AirPhys(p);
    }
}

void rdKirbyGetOff_Coll(RdWork* p) {
    if (p->ground_or_air == 1) {
        Rider_AirColl(p, rdKirbyWkLanding_Enter);
    }
}

void rdKirbyGetOff_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyGetOff_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
