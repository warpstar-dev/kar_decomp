#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/clobject.h"
#include "game/hitcoll.h"
#include "game/mpcoll.h"
#include "game/gmglobal.h"
#include "game/machine.h"
#include "game/wnlib.h"
#include "game/emwork.h"
#include "game/gryakulib.h"
#include "game/cpdata.h"
#include "game/pltrick.h"
#include "game/plclearcheckerlib.h"
#include "game/plclearchecker.h"

void Rider_GiveInvincibility(RdWork* p, s32 frames) {
    HurtData_UpdateInvincibility(p->coll, frames);
    Rider_ApplyColAnim(p, 3, 0);
}

void Rider_GiveIntangibility(RdWork* p, s32 frames) {
    HurtData_UpdateIntangibility(p->coll, frames);
    Rider_ApplyColAnim(p, 2, 0);
}

void Rider_SetHurtState(RdWork* p, s32 a) {
    p->coll->base_state = a;
    switch (a) {
    case 0:
        a = 1;
        break;
    case 1:
        a = 3;
        break;
    case 2:
        a = 2;
        break;
    }
    Rider_ApplyColAnim(p, a, 0);
}

/* the hit sounds by HitInit.sfx (small / middle / large hit), and the ones of a hit that does no damage */
s32 rdHitMySfxTable[][3] = {
    { -1, -1, -1 },
    { SFX_hit_my_normal_s, SFX_hit_my_normal_m, SFX_hit_my_normal_l },
    { SFX_hit_my_sword, SFX_hit_my_sword, SFX_hit_my_sword },
    { SFX_hit_my_elec, SFX_hit_my_elec, SFX_hit_my_elec },
    { SFX_hit_my_fire, SFX_hit_my_fire, SFX_hit_my_fire },
    { SFX_hit_my_ice, SFX_hit_my_ice, SFX_hit_my_ice },
    { SFX_hit_my_bomb, SFX_hit_my_bomb, SFX_hit_my_bomb },
    { SFX_hit_my_needle, SFX_hit_my_needle, SFX_hit_my_needle },
    { SFX_hit_my_tornado, SFX_hit_my_tornado, SFX_hit_my_tornado },
    { SFX_hit_my_mike, SFX_hit_my_mike, SFX_hit_my_mike },
};
s32 rdMHitMySfxTable[] = {
    -1,
    SFX_mhit_my_normal,
    SFX_mhit_my_sword,
    SFX_mhit_my_elec,
    SFX_mhit_my_fire,
    SFX_mhit_my_ice,
    SFX_mhit_my_bomb,
    SFX_mhit_my_needle,
    SFX_mhit_my_tornado,
    SFX_mhit_my_mike,
};

/* the rider collision's damage callback (Rider_InitHurtData installs it at coll +0x8C); the collision object passes its
 * owner, the rider GObj (clobject_AllocHandle(rd->gobj, ..)), so the RdWork is its user_data. */
void Rider_CollisionDamageEffectCallback(HSD_GObj* gobj, s32 damaged, HitResult* seg, HitCapsule* src, f32 damage, f32 amount) {
    RdWork* rd = gobj->user_data;
    clobject_RequestDamageEffect(rd->gobj, rd->ef_group[0], damaged, seg, src, amount);
    clobject_RequestDamageSFX(rd->track, rd->emitter, damaged, src, rdHitMySfxTable, rdMHitMySfxTable, amount);
}

/* passes the hit-slot desc on to clobject_UpdateHitSlot (the callers hand it one) */
void Rider_UpdateHitSlot(RdWork* p, s32 a, s32 b, HitInit* desc) {
    clobject_UpdateHitSlot(p->coll, a, p->parts[b].jobj, desc);
}

void Rider_RefreshCollisionSegments(RdWork* p) {
    HurtTable* t;
    s32 i;
    t = p->data->hurt;
    for (i = 0; i < t->count; i++) {
        HurtDesc* e = &t->descs[i];
        clobject_SetSegmentDesc(p->coll, i, p->parts[e->joint].jobj, &e->desc);
    }
    p->coll_desc_dirty = 0;
}

void Rider_InitHurtData(RdWork* p) {
    p->coll = clobject_AllocHandle(p->gobj, 0, 4, p->data->hurt->count, 1);
    p->coll->damage_cb = Rider_CollisionDamageEffectCallback;
    Rider_RefreshCollisionSegments(p);
}

void Rider_FreeCollisionHandle(RdWork* p) {
    clobject_FreeHandle(p->coll);
}

void Rider_CheckRiderCollision(RdWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[10]; n != NULL; n = n->next) {
        RdWork* o;
        if (n == p->gobj) {
            HitColl_SetDamageLogEnabled(1);
            continue;
        }
        o = n->user_data;
        if (HitColl_CheckIfSamePlayer(p->gobj, n) == 0) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(p->gobj, n) == 0) {
                HitColl_CheckCollision(p->coll, o->coll);
            }
        }
    }
}

void Rider_CheckMachineHit(RdWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[9]; n != NULL; n = n->next) {
        if (HitColl_CheckIfSamePlayer(((void*)p->gobj), n) == 0) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(((void*)p->gobj), n) == 0) {
                HitColl_CheckCollision(p->coll, MachineGObj_GetHurtData(n));
            }
        }
    }
}

void Rider_CheckProjectileHit(RdWork* p) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        HSD_GObj* g = WeaponGObj_GetOwner(n);
        if (HitColl_CheckIfSamePlayer(((void*)p->gobj), g) == 0 || WeaponGObj_CanOwnerHit(n) != 0) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || WeaponGObj_CanTeamHit(n) != 0 || HitColl_CheckIfSameTeam(((void*)p->gobj), g) == 0) {
                HitColl_CheckCollision(p->coll, WeaponGObj_GetHurtData(n));
            }
        }
    }
}

void Rider_CheckEventCollision(RdWork* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->coll, EventActorGObj_GetHurtData(n));
    }
}

void Rider_CheckStageHit(RdWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[8]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, grYakuGetHitColl(n));
    }
}

void Rider_ActOnHitCollision(RdWork* p) {
    CoDamageLog* res;
    HitObject* ent;
    HSD_GObj* obj;
    HitAtkRec* mtx;
    s32 type;
    u8 port;
    HitObject* g = p->coll;
    s32 t;
    f32 zero = 0.0f;
    if (g->damage.amount != zero) {
        res = coGetDamageLog(g, g->damage.log_index);
        port = p->player;
        ent = res->attacker;
        obj = ent->owner;
        switch (ent->kind) {
        case 0:
            type = RiderGObj_GetPly(obj);
            mtx = RiderGObj_GetAtkRec(obj);
            break;
        case 1:
            type = MachineGObj_GetRiderPly(obj);
            mtx = MachineGObj_GetAtkRec(obj);
            break;
        case 5:
            type = WeaponGObj_GetOwnerPly(obj);
            mtx = WeaponGObj_GetAtkRec(obj);
            if (type != 5) {
                cpCheerRiderWeaponHit(p, obj->user_data);
            }
            break;
        case 6:
            type = 5;
            mtx = NULL;
            t = grYakuGetKind(obj);
            if (t == 0x3D) {
                plSetDragonBumped(port);
            } else if (t == 0x41) {
                cpCheerStationFireHit(port);
            }
            break;
        case 3:
            type = 5;
            mtx = NULL;
            if (Enemy_GetKind(obj) == 0x4D) {
                t = clobject_GetSlotIndex(ent, res->hit);
                if ((t == 1 || t == 2) && EnemyGObj_IsDynaLanding(obj) != 0) {
                    plSetDynaBladeTrampled(port);
                }
            }
            break;
        default:
            type = 5;
            mtx = NULL;
            break;
        }
        if (mtx != NULL) {
            Machine_StoreAttacker(type, port, mtx, &p->atk_rec);
        }
        if (type != 5) {
            Rider_CreateHitRiderIcon(p, type);
        }
    }
}

void Rider_ActivateHitSlot(RdWork* p, RdCollDesc* desc, HitCapsule* hit) {
    HitInit b;
    Trigger_ClearParameterStruct(&b);
    b.scale = desc->scale;
    b.offset = desc->offset;
    collision_ActivateMotionDesc(hit, &b, p->parts[desc->part].jobj);
    collision_ClearContactSlots(hit);
    collision_UpdateMotionDescFromModel(hit, p->base_scale);
}

void Rider_CreateHitRiderIcon(RdWork* p, s32 a) {
    fn_plCreateHitRiderIcon(a, p->kind, p->color);
}

void Rider_AllocModelLists(RdWork* r) {
    s32 i;
    r->parts = HSD_ObjAlloc(&rdPartsPool);
    r->dobjs.list = HSD_ObjAlloc(&rdModelDObjPool);
    r->tobjs = HSD_ObjAlloc(&rdModelTObjPool);
    for (i = 0; i < r->data->model->part_num; i++) {
        r->parts[i].x8_s16 = 0;
        r->parts[i].xC_s16 = 0;
    }
}
