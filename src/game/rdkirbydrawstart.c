#include "types.h"
#include "game/sfxid.h"
#include "game/rider.h"
#include "game/efrequest.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbyDrawStart_Enter(RdWork* p) {
    HSD_JObj* v;
    Rider_ActionStateChange(p, RDKIRBY_DRAWSTART, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_ClearInhaled(p);
    p->inhaling = 1;
    p->trigger_cb = rdKirbyDrawStart_UpdateMotionCapsule;
    p->attack_cb = rdKirbyDrawStart_TryInhale;
    p->state_on_interrupt = rdKirbyDraw_OnInterrupt;
    p->state_on_damage = rdKirbyDraw_OnDamage;
    Rider_ActivateMotionCapsule(p, &p->attr.kirby->inhale_coll);
    v = p->parts[18].jobj;
    efRequest(p->gobj, EfKind_Suikomi, p->ef_group[1], 0xDA, v, v, p->player);
    Rider_StartStateSFX(p, SFX_kirby_suikomi_lp, 1.0f);
}

void rdKirbyDrawStart_Anim(RdWork* p) {
    if (Rider_TickInhaled(p) != 0) {
        return;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyDraw_Enter(p);
    }
}

void rdKirbyDrawStart_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyDrawStart_Phys(RdWork* p) {
    rdKirbyDraw_Phys(p);
}

void rdKirbyDrawStart_Coll(RdWork* p) {
    rdKirbyDraw_Coll(p);
}

void rdKirbyDrawStart_PostColl(RdWork* p) {
    rdKirbyDraw_PostColl(p);
}

void rdKirbyDrawStart_UpdateMotionCapsule(RdWork* p) {
    rdKirbyDraw_UpdateMotionCapsule(p);
}

void rdKirbyDrawStart_TryInhale(RdWork* p) {
    Rider_TryInhale(p);
}

void rdKirbyDrawStart_Cam(RdWork* p) {
    rdKirbyDraw_Cam(p);
}
