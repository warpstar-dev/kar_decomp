#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/wnwork.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "game/wnlib.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gmglobal.h"
#include "game/machine.h"
#include "game/emwork.h"
#include "game/gryakulib.h"

void wnCollisionDamageEffectCallback(HSD_GObj* gobj, s32 damaged, HitResult* seg, HitCapsule* src, f32 damage, f32 amount) {
    WnWork* d = gobj->user_data;
    clobject_RequestDamageEffect(d->gobj, d->ef_group[0], damaged, seg, src, amount);
}

/* passes the hit-slot desc on to clobject_UpdateHitSlot (the callers hand it one) */
void wnUpdateHitSlot(WnWork* p, s32 a, s32 b, HitInit* desc) {
    clobject_UpdateHitSlot(p->coll, a, p->joints[b], desc);
}

void wnRefreshCollisionSegments(WnWork* p) {
    HurtTable* t;
    s32 i;
    HurtDesc* e;
    t = p->data->hurt;
    if (t != NULL) {
        for (i = 0; i < t->count; i++) {
            e = &t->descs[i];
            clobject_SetSegmentDesc(p->coll, i, p->joints[e->joint], &e->desc);
        }
        p->coll_desc_dirty = 0;
    }
}

/* the weapon's hurt data (WnData.hurt, a HurtTable) and damage callback */
void wnInitHurtData(WnWork* p) {
    HurtTable* list = p->data->hurt;
    u32 v6;

    if (list != NULL) {
        v6 = list->count;
    } else {
        v6 = 0;
    }
    p->coll = clobject_AllocHandle(p->gobj, 5, 2, v6, 0);
    if (list != NULL) {
        p->coll->damage_cb = wnCollisionDamageEffectCallback;
    }

    wnRefreshCollisionSegments(p);
}

void wnResetCollisionHandle(WnWork* p) {
    clobject_ResetHandle(p->coll, 0, p->scale, p->coll_ground_or_air, 0);
    p->coll->offense = p->offense;
}

/* frees the weapon's hit object */
void wnFreeCollisionHandle(WnWork* p) {
    clobject_FreeHandle(p->coll);
}

void wnCheckRiderCollision(WnWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[10]; n != NULL; n = n->next) {
        if (HitColl_CheckIfSamePlayer(p->owner, n) == 0 || p->hits_owner) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(p->owner, n) == 0 || p->hits_team) {
                HitColl_CheckCollision(p->coll, RiderGObj_GetHurtData(n));
            }
        }
    }
}

void wnCheckMachineCollision(WnWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[9]; n != NULL; n = n->next) {
        if (HitColl_CheckIfSamePlayer(p->owner, n) == 0 || p->hits_owner) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(p->owner, n) == 0 || p->hits_team) {
                HitColl_CheckCollision(p->coll, MachineGObj_GetHurtData(n));
            }
        }
    }
}

void wnCheckProjectileCollision(WnWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        WnWork* o;
        if (n == p->gobj) {
            HitColl_SetDamageLogEnabled(1);
            continue;
        }
        o = n->user_data;
        if (HitColl_CheckIfSamePlayer(p->owner, o->owner) == 0 || o->own_weapons_can_hit || p->hits_own_weapons) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(p->owner, o->owner) == 0 || o->team_can_hit || p->hits_team) {
                HitColl_CheckCollision(p->coll, WeaponGObj_GetHurtData(n));
            }
        }
    }
}

void wnCheckEventActorCollision(WnWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, EventActorGObj_GetHurtData(n));
    }
}

void wnCheckStageHazardColl(WnWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[8]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, grYakuGetHitColl(n));
    }
}
