#include "types.h"
#include "game/hitcoll.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/sfxid.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efrequest.h"
#include "dolphin/mtxtypes.h"
#include "game/vcdata.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/plclearcheckerlib.h"

void vcInitHitTrigger(VcWork* p) {
    HitTriggerSrc* s = p->data->trigger_sphere;
    Trigger_Init(&p->hit_trigger, &s->desc, p->joints[s->joint].jobj,
                p->model_scale, p->param.weight);
    p->no_bump = 0;
}

void vcActivateAndUpdateHitTrigger(VcWork* p) {
    Trigger_ActivateAndUpdate(&p->hit_trigger, p->model_scale, p->param.weight);
}

void vcUpdateHitTriggerMotion(VcWork* p) {
    Trigger_UpdateMotion(&p->hit_trigger, p->model_scale, p->param.weight);
}

void vcResetHitTrigger(VcWork* p) {
    f32 s = 1.0f;
    Trigger_SetRadiusAndResponseScale(&p->hit_trigger, p->data->trigger_sphere->desc.radius * s, s);
}

static inline void spawn(VcWork* o, Vec3* c, Vec3* d) {
    Trigger_GetCollPos(&o->hit_trigger, c);
    d->x = c->x - o->pos.x;
    d->y = c->y - o->pos.y;
    d->z = c->z - o->pos.z;
    efRequest(o->gobj, EfKind_P_1_HitHibanaAll, o->ef_group[0], 0xD2, o->joints[0].jobj, d);
}

void vcCheckMachineBump(VcWork* p) {
    Vec3 d;
    Vec3 c;
    Vec3 va;
    Vec3 vb;
    f32 fb;
    f32 fa;
    HSD_GObj* gobj;
    s32 seen;
    VcWork* other;

    if (p->no_bump) {
        return;
    }
    if (p->no_machine_bump) {
        return;
    }
    seen = 0;
    for (gobj = HSD_GObjPLinkHead[9]; gobj != NULL; gobj = gobj->next) {
        if (p->gobj == gobj) {
            seen = 1;
            continue;
        }
        if (seen == 0) {
            continue;
        }
        other = gobj->user_data;
        if (other->no_hit_coll || other->no_bump || other->no_machine_bump) {
            continue;
        }
        if (Trigger_CheckColl(&other->hit_trigger, &p->hit_trigger)) {
            if (Trigger_CalcPairPushback(other, &other->hit_trigger, &vb, &fa, p, &p->hit_trigger, &va, &fb)) {
                vcRequestQuakeEffect(other, 0);
                vcRequestQuakeEffect(p, 0);
                vcPlaySFX(other, (fa + fb >= stc_vcCommonParam->hit_sfx_l_min) ? SFX_char_hit_l : SFX_char_hit_s,
                            1.0f);
                spawn(other, &c, &d);
                spawn(p, &c, &d);
                plIncrementBumpNum(vcGetRiderPly(other));
                plIncrementBumpNum(vcGetRiderPly(p));
                vcLeaveFormationToWait(other);
                vcLeaveFormationToWait(p);
                vcCheckKnockAway(p, other, &va);
                vcCheckKnockAway(other, p, &vb);
            }
            if (!other->no_bump_push) {
                vcAddVel(other, &vb);
            }
            if (!p->no_bump_push) {
                vcAddVel(p, &va);
            }
        } else {
            Trigger_ClearPairContact(p, &p->hit_trigger, other, &other->hit_trigger);
        }
    }
}

void vcCheckItemBump(VcWork* p) {
    Vec3 va;
    Vec3 vb;
    f32 fb;
    f32 fa;
    HSD_GObj* gobj;
    ItWork* obj;

    for (gobj = HSD_GObjPLinkHead[13]; gobj != NULL; gobj = gobj->next) {
        if (!Item_IsBumpable(gobj)) {
            continue;
        }
        obj = gobj->user_data;
        if (obj->trigger_off) {
            continue;
        }
        if (Trigger_CheckColl(&p->hit_trigger, &obj->hit_trigger)) {
            if (Trigger_CalcPairPushback(obj, &obj->hit_trigger, &vb, &fa, p, &p->hit_trigger, &va, &fb)) {
                vcRequestQuakeEffect(p, 0);
                vcPlaySFX(p, (fa + fb >= stc_vcCommonParam->hit_sfx_l_min) ? SFX_char_hit_l : SFX_char_hit_s,
                            1.0f);
            }
            if (p->no_bump_push) {
                continue;
            }
            vcAddVel(p, &va);
        } else {
            Trigger_ClearPairContact(p, &p->hit_trigger, obj, &obj->hit_trigger);
        }
    }
}
