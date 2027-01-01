#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/machine.h"
#include "game/vecinline.h"
#include "game/rdsignal.h"

void rdKirbyGordoPush_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_GORDOPUSH, -1, 0, 0.0f, 1.0f, 0.0f);
    p->trigger_cb = rdKirbyGordoPush_Throw;
    p->state_on_interrupt = rdKirbyGordo_OnInterrupt;
    p->state_on_damage = rdKirbyGordo_OnDamage;
}

void rdKirbyGordoPush_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (p->act.gordo.throws_left != 0) {
            rdKirbyGordoGet_Enter(p);
        } else {
            rdKirby_EnterDefaultState(p);
            Rider_ClearPowerup(p);
        }
    }
}

void rdKirbyGordoPush_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyGetOff_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyGordoPush_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyGordoPush_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyGordoPush_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyGordoPush_Throw(RdWork* p) {
    Vec3 n;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    Vec3 e;
    RdKirbyAttr* q;
    f32 ang;
    if (rdTestClearFireSignal(p)) {
        n.x = p->gravity_up.x;
        n.y = p->gravity_up.y;
        n.z = p->gravity_up.z;
        MachineGObj_GetForward(p->machine_gobj, &a);
        lbvector_ProjectOntoPlane(&p->gravity_dir, &a, &a);
        lbvector_CrossNormalize(&n, &a, &b);
        lbvector_CrossNormalize(&b, &n, &a);
        q = p->attr.kirby;
        ang = 0.017453292f * -q->gordo_throw_angle;
        vecScale(&c, &a, q->gordo_throw_speed);
        lbvector_RotateAboutAxis(&c, &b, ang);
        Rider_GetMachinePosDelta(p, &d);
        lbvector_ProjectOntoPlane(&p->gravity_dir, &d, &d);
        c.x = c.x + d.x;
        c.y = c.y + d.y;
        c.z = c.z + d.z;
        JObj_GetWorldPosition(p->parts[p->data->model->weapon_part].jobj, NULL, &e);
        Rider_ThrowGordo(p->act.gordo.gordo, &c, &e);
        p->act.gordo.throws_left--;
        p->act.gordo.gordo = NULL;
    }
}

void rdKirbyGordoPush_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
