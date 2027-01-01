#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/sfxid.h"
#include "game/efrequest.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/efglobal.h"
#include "game/efanime.h"

/* the Plasma ability's spark model effect (rdKirbyCopyPlasma_Init's efRequest(.., rdKirbyCopyPlasma_InitEffect)): ep
 * = the EfObj, its model GObj ep->u.gobj, eup = that GObj's EfUser (plasma.anim = the playing anim). */

static void setSt0(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    if (d->plasma.anim == 0) return;
    if (d->plasma.anim == 3 && efModelIsAnimEnd(o) == 0) return;
    efResetModel(g);
    efReqAnim(g, 0, 0.0f);
    efModelSetAnimRate(o, 1.0f);
    d->plasma.anim = 0;
}

static void setSt1(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    if (d->plasma.anim == 1) return;
    if (d->plasma.anim == 3 && efModelIsAnimEnd(o) == 0) return;
    if (d->plasma.anim == 0 && efModelIsAnimEnd(o) == 0) return;
    efResetModel(g);
    efReqAnim(g, 1, 0.0f);
    efSetAnimLoop(g);
    efModelSetAnimRate(o, 1.0f);
    d->plasma.anim = 1;
}

static void setSt2(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    if (d->plasma.anim == 2) return;
    if (d->plasma.anim == 3 && efModelIsAnimEnd(o) == 0) return;
    efResetModel(g);
    efReqAnim(g, 2, 0.0f);
    efModelSetAnimRate(o, 0.0f);
    d->plasma.anim = 2;
}

static void setSt3(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    if (d->plasma.anim == 3) return;
    if (d->plasma.anim == 3 && efModelIsAnimEnd(o) == 0) return;
    efResetModel(g);
    efReqAnim(g, 3, 0.0f);
    efModelSetAnimRate(o, 1.0f);
    d->plasma.anim = 3;
}

static void setSt4(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    if (d->plasma.anim == 4) return;
    if (d->plasma.anim == 3 && efModelIsAnimEnd(o) == 0) return;
    efResetModel(g);
    efReqAnim(g, 4, 0.0f);
    efModelSetAnimRate(o, 0.0f);
    d->plasma.anim = 4;
}

static void setSt5(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    if (d->plasma.anim == 5) return;
    if (d->plasma.anim == 3 && efModelIsAnimEnd(o) == 0) return;
    efResetModel(g);
    efReqAnim(g, 5, 0.0f);
    efSetAnimLoop(g);
    efModelSetAnimRate(o, 1.0f);
    d->plasma.anim = 5;
}

static void spawn(RdWork* k, f32 rate, f32 chance)
{
    HSD_GObj* g0 = k->gobj;
    HSD_JObj* jobj = k->parts[5].jobj;
    s32 i;
    s32 n = rate * (f32)k->attr.kirby->plasma_sparks;
    for (i = 0; i < n; i++) {
        efRequest(g0, EfKind_P_1_PlasmaA, k->ef_group[0], 0xC9, jobj);
    }
    if ((f32)n > 1.0f) {
        s32 lo = k->attr.kirby->plasma_elec_chance_full;
        if (HSD_Randi(lo + (s32)(chance * ((f32)k->attr.kirby->plasma_elec_chance_empty - (f32)lo))) == 0) {
            s32 sfx = SFX_cp_plasma_elec_eff1;
            if (HSD_Randi(2) != 0) {
                sfx = SFX_cp_plasma_elec_eff2;
            }
            if (k->ability.plasma.track != 0) {
                Rider_PlaySFXOnTrack(k, k->ability.plasma.track, sfx, 1.0f);
            }
        }
    }
}

#pragma auto_inline off
void rdKirbyCopyPlasma_StepEffect(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* d = o->user_data;
    RdWork* k = g->owner->user_data;
    f32 f;
    switch (d->plasma.anim) {
    case 4:
        efRequest(o, EfKind_P_1_PlasmaB, k->ef_group[0], 0xC9, k->parts[5].jobj);
        { f32 s = efModelGetAnimEndFrame(o); efModelSetAnimFrame(o, s * (k->ability.plasma.var_charge / (f32)k->attr.kirby->var_plasma_charge_max)); }
        break;
    case 1:
        spawn(k, 0.01f, 0.99f);
        break;
    case 2:
    case 5:
        f = (4.0f - k->mash.timer) / 4.0f;
        if (f > 1.0f) {
            f = 1.0f;
        }
        spawn(k, f, 1.0f - f);
        if (d->plasma.anim == 2) {
            efModelSetAnimFrame(o, f * efModelGetAnimEndFrame(o));
        }
        break;
    }
}

#pragma auto_inline reset

void rdKirbyCopyPlasma_EffectProc(HSD_GObj* t)
{
    EfUser* s = t->user_data;
    EfObj* g = s->ep;
    RdWork* k = g->owner->user_data;
    if (k->ability.plasma.var_release_time == (f32)k->attr.kirby->var_plasma_release_time) {
        setSt3(g);
    } else if (k->mash.timer < 4.0f) {
        if (k->mash.timer <= 0.0f) {
            setSt5(g);
        } else {
            setSt2(g);
        }
    } else if (k->var_idle_spark != 0) {
        if (s->plasma.var_idle_played == 0) {
            setSt0(g);
            s->plasma.var_idle_played = 1;
        } else {
            setSt1(g);
        }
    } else {
        setSt4(g);
        s->plasma.var_idle_played = 0;
    }
    rdKirbyCopyPlasma_StepEffect(g);
}

static inline EfUser* efUserOf(EfUser* user) { return user; }

/* The spark model's proc is installed with the owner GObj still passed as a fourth argument
 * (HSD_GObj_SetupProc only declares three), which is what keeps it in r6. */
void rdKirbyCopyPlasma_InitEffect(EfObj* g)
{
    HSD_GObj* o = g->u.gobj;
    EfUser* s = efUserOf(o->user_data);
    HSD_GObj* owner = g->owner;
    RdWork* k = owner->user_data;

    ((void (*)(HSD_GObj*, HSD_GObjEvent, s32, HSD_GObj*))HSD_GObj_SetupProc)(o, (HSD_GObjEvent)rdKirbyCopyPlasma_EffectProc, 0xb, owner);
    EffectModel_AttachToJObj(g, k->parts[5].jobj, 1);
    s->plasma.anim = -1;
    s->plasma.var_idle_played = 0;
    setSt0((EfObj*)(s32)g);
}
