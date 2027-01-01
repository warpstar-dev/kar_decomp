#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/hitcoll.h"
#include "game/sfxid.h"
#include "game/rddata.h"
#include "game/vcwork.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/plclearcheckerlib.h"

void Rider_InitHitTrigger(RdWork* p) {
    HitTriggerSrc* s = p->data->trigger_sphere;
    Trigger_Init(&p->hit_trigger, &s->desc, p->parts[s->joint].jobj, p->base_scale, p->weight);
    p->no_bump = 0;
}

void Rider_ActivateAndUpdateHitTrigger(RdWork* p) {
    Trigger_ActivateAndUpdate(&p->hit_trigger, p->base_scale, p->weight);
}

void Rider_UpdateHitTriggerMotion(RdWork* p) {
    Trigger_UpdateMotion(&p->hit_trigger, p->base_scale, p->weight);
}

void Rider_ResetHitTrigger(RdWork* p) {
    f32 s = 1.0f;
    Trigger_SetRadiusAndResponseScale(&p->hit_trigger, p->data->trigger_sphere->desc.radius * s, s);
}

void Rider_CheckRiderBump(RdWork* p) {
    Vec3 va;
    Vec3 vb;
    f32 fb;
    f32 fa;
    HSD_GObj* gobj;
    s32 seen;
    RdWork* other;

    if (p->no_bump) {
        return;
    }
    seen = 0;
    for (gobj = HSD_GObjPLinkHead[10]; gobj != NULL; gobj = gobj->next) {
        if (p->gobj == gobj) {
            seen = 1;
            continue;
        }
        other = gobj->user_data;
        if (rdIsHitCollOff(other)) {
            continue;
        }
        if (other->no_bump) {
            continue;
        }
        if (Rider_IsOnMachine(p)) {
            continue;
        }
        if (seen == 0) {
            continue;
        }
        if (Trigger_CheckColl(&other->hit_trigger, &p->hit_trigger)) {
            if (Trigger_CalcPairPushback(other, &other->hit_trigger, &vb, &fa, p, &p->hit_trigger, &va, &fb)) {
                Rider_RequestQuakeEffect(other, 0);
                Rider_RequestQuakeEffect(p, 0);
                Rider_PlaySFX(p, (fa + fb >= stc_rdCommonParam->hit_sfx_l_min) ? SFX_namachar_hit_l : SFX_namachar_hit_s,
                            1.0f);
                plIncrementBumpNum(other->player);
                plIncrementBumpNum(p->player);
            }
            Rider_AddVel(p, &va);
            Rider_AddVel(other, &vb);
        } else {
            Trigger_ClearPairContact(p, &p->hit_trigger, other, &other->hit_trigger);
        }
    }
}

static inline s32 checkHold(RdWork* p, VcWork* star) {
    u32 id;
    if (p->kind == 0 && !p->ko && p->ground_or_air == 1) {
        if (p->star_bump_id == (id = (u32)star->gobj)) {
            if (p->jumps_used >= p->attr.kirby->max_jumps) {
                if (p->star_bump_timer > 0) {
                    p->star_bump_timer--;
                } else {
                    p->no_bump = 1;
                    return 1;
                }
            }
        } else {
            p->star_bump_id = id;
            p->star_bump_timer = p->attr.kirby->star_bump_frames;
        }
    }
    return 0;
}

void Rider_CheckMachineBump(RdWork* p) {
    Vec3 va;
    Vec3 vb;
    f32 fb;
    f32 fa;
    HSD_GObj* gobj;
    VcWork* star;

    if (p->no_bump) {
        return;
    }
    for (gobj = HSD_GObjPLinkHead[9]; gobj != NULL; gobj = gobj->next) {
        star = gobj->user_data;
        if (p->no_bump) {
            continue;
        }
        if (star->no_hit_coll || star->no_bump) {
            continue;
        }
        if (star->rider_gobj == p->gobj) {
            continue;
        }
        if (Trigger_CheckColl(&star->hit_trigger, &p->hit_trigger)) {
            if (fn_Rider_CanKirbyBoardMachine(p, star->gobj)) {
                rdKirbyGetOn_Enter(star->gobj, p);
            } else if (!checkHold(p, star)) {
                if (Trigger_CalcPairPushback(star, &star->hit_trigger, &vb, &fa, p, &p->hit_trigger, &va, &fb)) {
                    Rider_RequestQuakeEffect(p, 0);
                    Rider_PlaySFX(p, (fa + fb >= stc_rdCommonParam->hit_sfx_l_min) ? SFX_char_hit_l : SFX_char_hit_s,
                                1.0f);
                }
                Rider_AddVel(p, &va);
            }
        } else {
            Trigger_ClearPairContact(p, &p->hit_trigger, star, &star->hit_trigger);
        }
    }
}

void Rider_CheckItemBump(RdWork* p) {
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
        if (Trigger_CheckColl(&obj->hit_trigger, &p->hit_trigger)) {
            if (Trigger_CalcPairPushback(obj, &obj->hit_trigger, &vb, &fa, p, &p->hit_trigger, &va, &fb)) {
                Rider_RequestQuakeEffect(p, 0);
                Rider_PlaySFX(p, (fa + fb >= stc_rdCommonParam->hit_sfx_l_min) ? SFX_char_hit_l : SFX_char_hit_s,
                            1.0f);
            }
            Rider_AddVel(p, &va);
        } else {
            Trigger_ClearPairContact(p, &p->hit_trigger, obj, &obj->hit_trigger);
        }
    }
}
