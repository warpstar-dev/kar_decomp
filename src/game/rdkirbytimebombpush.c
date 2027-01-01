#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/vecinline.h"
#include "game/rdsignal.h"

void rdKirbyTimeBombPush_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_TIMEBOMBPUSH, -1, 0, 0.0f, 1.0f, 0.0f);
    p->trigger_cb = rdKirbyTimeBombPush_Throw;
    p->state_on_interrupt = rdKirbyTimeBomb_OnInterrupt;
    p->state_on_damage = rdKirbyTimeBomb_OnDamage;
}

void rdKirbyTimeBombPush_Anim(RdWork* p) {
    if (rdKirbyTimeBomb_CheckBlast(p) != 0) {
        return;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
        Rider_ClearPowerup(p);
    }
}

void rdKirbyTimeBombPush_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyGetOff_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyTimeBombPush_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyTimeBombPush_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyTimeBombPush_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyTimeBombPush_Throw(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    RdKirbyAttr* q;
    f32 ang;
    f32 sc;
    if (rdTestClearFireSignal(p)) {
        a = p->forward;
        if (lbvector_AngleBetween(&a, &p->up) < 0.00001f) {
            lbvector_GetNonParallel(&a, &a);
        }
        lbvector_CrossNormalize(&p->up, &a, &b);
        lbvector_CrossNormalize(&b, &p->up, &a);
        q = p->attr.kirby;
        ang = 0.017453292f * -q->timebomb_throw_angle;
        vecScale(&c, &a, q->timebomb_throw_speed);
        lbvector_RotateAboutAxis(&c, &b, ang);
        Rider_GetMachinePosDelta(p, &d);
        lbvector_ProjectOntoPlane(&p->gravity_dir, &d, &d);
        c.x = d.x + c.x;
        c.y = d.y + c.y;
        c.z = d.z + c.z;
        Rider_ThrowTimeBomb(p->act.id48.bomb, &c);
        p->act.id48.bomb = NULL;
    }
}

void rdKirbyTimeBombPush_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
