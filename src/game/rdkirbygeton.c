#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/lbvector.h"
#include "game/machine.h"
#include "game/plclearcheckerlib.h"
#include "game/rdstate.h"

/* rdKirbyGetOn_Enter's flight to the star, a plain static compiled here: the original pools its 20.0f before
 * rdKirbyGetOn_Enter's 0.0f / 1.0f; -inline auto expands it there. */
static void flyTo(RdWork* p, Vec3* v)
{
    f32 t;
    f32 dx, dy, dz;
    t = 20.0f;
    p->sit_pos = *v;
    p->action_timer = t;
    dx = v->x - p->pos.x;
    dy = v->y - p->pos.y;
    dz = v->z - p->pos.z;
    p->vel.x = dx / t;
    p->vel.y = dy / t;
    p->vel.z = dz / t;
}

void rdKirbyGetOn_Enter(struct HSD_GObj* g, RdWork* p) {
    Vec3 v;
    p->cmd_vars[0] = 0;
    p->cmd_vars[1] = 0;
    p->cmd_vars[2] = 0;
    p->cmd_vars[3] = 0;
    Rider_RunInterruptCallbacks(p);
    if (p->ground_or_air == 0) {
        Rider_ActionStateChange(p, 0x73, RDKIRBYMOTION_WKGETON, 0, 0.0f, 1.0f, 0.0f);
    } else {
        Rider_ActionStateChange(p, 0x73, RDKIRBYMOTION_WKJUMPGETON, 0, 0.0f, 1.0f, 0.0f);
    }
    rdKirbyGetOn_Start(g, p);
    Rider_SetNullCallbacks(p);
    MachineGObj_GetRiderSitPos(p->boarding_machine, &v);
    flyTo(p, &v);
    Rider_SetAirborne(p);
    Rider_SetJumping(p);
    if (p->machine_exist_num != MachineGObj_GetExistNum(g)) {
        plIncrementGetOnMachineNum(*(u8*)(&p->player), g);
    }
    p->no_bump = 1;
    p->state_on_damage = rdKirbyGetOn_OnDamage;
    p->state_on_interrupt = rdKirbyGetOn_OnInterrupt;
}

void rdKirbyGetOn_Anim(RdWork* p) {
    if (p->cmd_vars[0] != 0) {
        p->cmd_vars[0] = 0;
        Rider_DropPatchesForNewMachine(p, p->boarding_machine);
        p->no_bump = 1;
        p->no_hit_coll = 1;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (p->cmd_vars[2] == 0) {
            p->cmd_vars[2] = 1;
        }
        Rider_ClearAllMotion(p);
        if (p->cmd_vars[1] == 3) {
            rdKirbyGetOn_End(p);
        }
    } else if (p->action_timer != 0) {
        p->action_timer = p->action_timer - 1;
    } else if (p->cmd_vars[3] == 0) {
        Rider_ClearAllMotion(p);
        p->cmd_vars[3] = 1;
    }
}

void rdKirbyGetOn_Input(RdWork* p)
{
}

void rdKirbyGetOn_Phys(RdWork* p)
{
}

void rdKirbyGetOn_Coll(RdWork* p)
{
}

void rdKirbyGetOn_PostColl(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 r2;
    Vec3 r1;
    Vec3 old;
    Vec3 cur;
    f32 da;
    f32 db;
    f32 lim;
    Vec3 d;
    MachineGObj_GetRiderSitPos(p->boarding_machine, &cur);
    old = p->sit_pos;
    d.x = cur.x - old.x;
    d.y = cur.y - old.y;
    d.z = cur.z - old.z;
    p->pos.x += d.x;
    p->pos.y += d.y;
    p->pos.z += d.z;
    p->sit_pos = cur;
    Rider_GetBoardingSitAxes(p, &a, &b);
    da = lbvector_AngleBetween(&a, &p->forward);
    db = lbvector_AngleBetween(&b, &p->up);
    if (da >= 2.9670596f) {
        MachineGObj_GetSitSide(p->boarding_machine, &a);
        da = lbvector_AngleBetween(&a, &p->forward);
    }
    lim = 0.017453292f * p->attr.kirby->geton_turn_rate;
    if (da > lim) {
        lbvector_Slerp(&p->forward, &a, lim / da, &r1);
        lbvector_NormalizeWithAxisFallback(&r1, &r1);
    } else {
        r1 = p->forward;
        p->cmd_vars[1] |= 1;
    }
    if (db > lim) {
        lbvector_Slerp(&p->up, &b, lim / db, &r2);
        lbvector_NormalizeWithAxisFallback(&r2, &r2);
    } else {
        r2 = p->up;
        p->cmd_vars[1] |= 2;
    }
    Rider_UpdateGroundedMovementVectors(p, &r1, &r2);
}

void rdKirbyGetOn_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}

void rdKirbyGetOn_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyGetOn_OnInterrupt(p);
}

void rdKirbyGetOn_OnInterrupt(RdWork* p) {
    Rider_UnlinkBoardingMachine(p);
}
