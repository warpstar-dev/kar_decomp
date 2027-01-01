#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/efrequest.h"
#include "game/lbairride.h"
#include "game/clobject.h"
#include "game/hitcoll.h"
#include "game/itdata.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/machine.h"
#include "game/wnlib.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/objalloc.h"

void fn_Item_SetMotionStateMode(HSD_GObj* gobj, s32 mode) { ItWork* p = gobj->user_data; p->var_motion_mode = mode; p->xF4 = p->xF8 = p->xFC = 0.0f; }

s32 Box_RequestHitEffect(HSD_GObj* g, s32 flag) {
    ItWork* p = g->user_data;
    HSD_JObj* j = GObj_GetJObjAtIndex(g, 1);
    s32 id = -1;
    s32 r;
    switch (p->kind) {
    case 0:
        if (flag) {
            id = EfKind_P_yakumono_ItemboxBlue1;
        } else {
            id = EfKind_P_yakumono_ItemboxBlue0;
        }
        break;
    case 1:
        if (flag) {
            id = EfKind_P_yakumono_ItemboxGreen0;
        } else {
            id = EfKind_P_yakumono_ItemboxGreen1;
        }
        break;
    case 2:
        if (flag) {
            id = EfKind_P_yakumono_ItemboxRed1;
        } else {
            id = EfKind_P_yakumono_ItemboxRed0;
        }
        break;
    }
    if (id != -1) {
        u64 r = efRequest(g, id, p->ef_group[0], 0xCD, j);
        return r;
    }
    return 0;
}

void Item_UpdateHitSlot(ItWork* p, s32 a, s32 b, HitInit* desc) {
    clobject_UpdateHitSlot(p->coll, a, p->joints[b], desc);
}

void Item_RefreshCollisionSegments(ItWork* p) {
    ItHurtTable* t;
    s32 i;
    ItHurtDesc* e;
    t = p->data->hurt;
    for (i = 0; i < t->count; i++) {
        e = &t->descs[i];
        clobject_SetSegmentDesc(p->coll, i, p->joints[e->joint], &e->desc);
    }
    p->coll_desc_dirty = 0;
}

void Item_CollisionDamageEffectCallback(HSD_GObj* gobj, s32 damaged, HitResult* seg, HitCapsule* src, f32 damage, f32 amount) { ItWork* d = gobj->user_data; clobject_RequestDamageEffect(d->gobj, d->ef_group[0], damaged, seg, src, amount); }

void CityItem_InitHurtData(ItWork* p) {
    p->coll = clobject_AllocHandle(p->gobj, 4, 2, p->data->hurt->count, 0);
    p->coll->damage_cb = Item_CollisionDamageEffectCallback;
    Item_RefreshCollisionSegments(p);
}

void Item_FreeCollisionHandle(ItWork* p) {
    clobject_FreeHandle(p->coll);
}

void Box_CheckRiderCollision(ItWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[10]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, RiderGObj_GetHurtData(n));
    }
}

void Box_CheckMachineCollision(ItWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[9]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, MachineGObj_GetHurtData(n));
    }
}

void Box_CheckProjectileCollision(ItWork* p) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, WeaponGObj_GetHurtData(n));
    }
}

void Box_CheckEventActorCollision(ItWork* p) {
    HSD_GObj* n;
    if (itIsEventActive(3)) {
        HitColl_SetDamageLogEnabled(0);
        for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
            HitColl_CheckCollision(p->coll, EventActorGObj_GetHurtData(n));
        }
    }
}

void Item_UpdateAttackerPly(ItWork* d) {
    HitObject* ec = d->coll;
    s32 r;
    if (ec->damage.amount) {
        HitObject* it = coGetDamageLog(ec, ec->damage.log_index)->attacker;
        HSD_GObj* data = it->owner;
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

void Item_AllocModelLists(ItWork* p) {
    p->joints = HSD_ObjAlloc(&item_joint_alloc_data);
    p->parts.dobjs = HSD_ObjAlloc(&item_dobj_alloc_data);
    p->parts.tobjs = HSD_ObjAlloc(&item_tobj_alloc_data);
}
