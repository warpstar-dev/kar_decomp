#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grwork.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "game/gryakulib.h"
#include "game/gryakucommon.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/wnlib.h"

void gryakulib_CollisionDamageEffectCallback(HSD_GObj* gobj, s32 damaged, HitResult* seg, HitCapsule* src, f32 damage, f32 amount) {
    GroundYaku* d = gobj->user_data;
    clobject_RequestDamageEffect(d->gobj, d->ef_group, damaged, seg, src, amount);
}

void fn_gryakulib_UpdateHitSlot(GroundYaku* d, s32 slot, s32 idx, struct HitInit* desc, s32 kind) {
    clobject_UpdateHitSlot(d->hit_coll, slot, gryakucommon_GetJobjByAnchorScope(d, idx, kind), desc);
}

void gryakulib_RefreshCollisionSegments(GroundYaku* gyp) {
    HurtTable* t = gyp->data->hurt;
    if (t != NULL) {
        s32 i;
        for (i = 0; i < t->count; i++) {
            HurtDesc* e = &t->descs[i];
            clobject_SetSegmentDesc(gyp->hit_coll, i, gryakucommon_GetJobjByAnchorScope(gyp, e->joint, gyp->anchor_scope), &e->desc);
        }
        gyp->var_coll_desc_dirty = 0;
    }
}

void grYakuInitHurtData(GroundYaku* d) {
    HurtTable* l = d->data->hurt;
    s32 n;
    if (l != NULL) {
        n = l->count;
        d->anchor_scope = l->anchor_scope;
    } else {
        n = 0;
        d->anchor_scope = -1;
    }
    d->hit_coll = clobject_AllocHandle(d->gobj, 6, 2, n, 0);
    if (l != NULL) {
        d->hit_coll->damage_cb = gryakulib_CollisionDamageEffectCallback;
    }
    gryakulib_RefreshCollisionSegments(d);
}

void gryakulib_FreeCollisionHandle(GroundYaku* gyp) {
    clobject_FreeHandle(gyp->hit_coll);
}

void gryakulib_CheckRiderCollision(GroundYaku* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[10]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->hit_coll, RiderGObj_GetHurtData(n));
    }
}

void gryakulib_CheckMachineCollision(GroundYaku* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[9]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->hit_coll, MachineGObj_GetHurtData(n));
    }
}

void gryakulib_CheckProjectileCollision(GroundYaku* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->hit_coll, WeaponGObj_GetHurtData(n));
    }
}

void gryakulib_UpdateAttackerPly(GroundYaku* d) {
    HitObject* ec = d->hit_coll;
    s32 r;
    if (ec->damage.amount) {
        HitObject* it = coGetDamageLog(ec, ec->damage.log_index)->attacker;
        struct HSD_GObj* data = it->owner;
        switch (it->kind) {
        case 0:
            r = RiderGObj_GetPly(data);
            break;
        case 1:
            r = MachineGObj_GetRiderPly(data);
            break;
        case 5:
            r = WeaponGObj_GetOwnerPly(data);
            break;
        case 3:
            r = 5;
            break;
        default:
            r = 5;
            break;
        }
        d->attacker_ply = r;
    }
}
